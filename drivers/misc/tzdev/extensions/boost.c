/*
 * Copyright (C) 2012-2019 Samsung Electronics, Inc.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/atomic.h>
#include <linux/fs.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/cpufreq.h>
#include <linux/cpumask.h>
#include <linux/pm_qos.h>

#include "tzdev_internal.h"
#include "core/cdev.h"
#include "core/log.h"
#include "core/notifier.h"
#include "core/subsystem.h"
#include "extensions/hotplug.h"

/*
 * The Exynos cpufreq driver takes limits only through the freq_qos constraints
 * of the cpufreq policy, so boost by requesting the maximum frequency as the
 * minimum of the policy that owns the high performance cluster.
 */
static int tz_boost_users = 0;
static struct freq_qos_request tz_boost_qos;
static unsigned int cpu_boost_mask;
static DEFINE_MUTEX(tz_boost_lock);

static int tz_boost_init_call(struct notifier_block *cb, unsigned long code, void *unused)
{
	(void)cb;
	(void)code;
	(void)unused;

	cpu_boost_mask = tzdev_sysconf()->swd_sysconf.big_cpus_mask;

	log_info(tzdev_boost, "Booster initialization done.\n");

	return NOTIFY_DONE;
}

static struct notifier_block tz_boost_init_notifier = {
	.notifier_call = tz_boost_init_call,
};

int tz_boost_init(void)
{
	int rc;

	rc = tzdev_blocking_notifier_register(TZDEV_INIT_NOTIFIER, &tz_boost_init_notifier);
	if (rc) {
		log_error(tzdev_boost, "Failed to register init notifier, error=%d\n", rc);
		return rc;
	}
	log_info(tzdev_boost, "Boost callbacks registration done\n");

	return 0;
}

tzdev_early_initcall(tz_boost_init);

static void tz_boost_add_request(void)
{
	struct cpufreq_policy *policy;
	unsigned int cpu;
	int rc;

	/* big_cpus_mask from the secure OS; else the last CPU (big cluster) */
	cpu = cpu_boost_mask ? __ffs(cpu_boost_mask) : nr_cpu_ids - 1;

	policy = cpufreq_cpu_get(cpu);
	if (!policy) {
		log_error(tzdev_boost, "No cpufreq policy for cpu%u\n", cpu);
		return;
	}

	rc = freq_qos_add_request(&policy->constraints, &tz_boost_qos,
				  FREQ_QOS_MIN, policy->cpuinfo.max_freq);
	if (rc < 0)
		log_error(tzdev_boost, "Failed to add boost request, error=%d\n", rc);

	cpufreq_cpu_put(policy);
}

void tz_boost_enable(void)
{
	mutex_lock(&tz_boost_lock);

	if (!tz_boost_users) {
		tz_hotplug_update_nwd_cpu_mask(cpu_boost_mask);
		tz_boost_add_request();
	}

	tz_boost_users++;

	mutex_unlock(&tz_boost_lock);
}

void tz_boost_disable(void)
{
	mutex_lock(&tz_boost_lock);

	tz_boost_users--;
	BUG_ON(tz_boost_users < 0);

	if (!tz_boost_users) {
		if (freq_qos_request_active(&tz_boost_qos))
			freq_qos_remove_request(&tz_boost_qos);
		tz_hotplug_update_nwd_cpu_mask(0x0);
	}

	mutex_unlock(&tz_boost_lock);
}
