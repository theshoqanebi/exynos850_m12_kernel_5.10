# SPDX-License-Identifier: GPL-2.0
# Makefile of cpif

ccflags-y += -Wformat
ccflags-y += -Wformat-zero-length
ccflags-y += -DCONFIG_OPTION_REGION=\"$(PROJECT_REGION)\"
subdir-ccflags-y += -I$(srctree)/$(src)

obj-$(CONFIG_MCU_IPC) += mcu_ipc.o
obj-$(CONFIG_SHM_IPC) += shm_ipc.o

obj-$(CONFIG_CPIF_PAGE_RECYCLING) += cpif_page.o

obj-$(CONFIG_EXYNOS_MODEM_IF) += cpif.o
cpif-y += modem_main.o modem_variation.o
cpif-y += modem_io_device.o net_io_device.o bootdump_io_device.o ipc_io_device.o modem_toe_device.o
cpif-y += modem_utils.o modem_dump.o
cpif-y += link_device.o link_device_memory_flow_control.o
cpif-y += link_device_memory_debug.o modem_notifier.o
cpif-y += link_device_memory_snapshot.o link_device_memory_legacy.o

cpif-$(CONFIG_LINK_DEVICE_WITH_SBD_ARCH) += link_device_memory_sbd.o

cpif-$(CONFIG_SEC_MODEM_S5000AP) += modem_ctrl_s5000ap.o modem_ctrl.o
cpif-$(CONFIG_SEC_MODEM_S5100) += modem_ctrl.o

cpif-$(CONFIG_CP_BTL) += cp_btl.o

