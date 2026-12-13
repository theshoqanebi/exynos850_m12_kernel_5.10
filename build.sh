#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0
#
# Build the kernel images for the Samsung Galaxy M12 (SM-M127F).
#
# CLANG_DIR may point at a clang toolchain; otherwise clang and LLD are taken
# from PATH. The toolchain the tree targets is named in build.config.constants.

set -euo pipefail

usage() {
	cat <<EOF
Usage: ${0##*/} [--clean] [--recovery]

  --clean     remove the output directory first
  --recovery  build the reduced configuration for recovery images

Environment: CLANG_DIR, OUT_DIR (default: out, or out_recovery), JOBS
EOF
}

clean=0
recovery=0
for arg in "$@"; do
	case "$arg" in
	--clean)	clean=1 ;;
	--recovery)	recovery=1 ;;
	-h|--help)	usage; exit 0 ;;
	*)		usage >&2; exit 1 ;;
	esac
done

cd "$(dirname "${BASH_SOURCE[0]}")"

if [ -n "${CLANG_DIR:-}" ]; then
	export PATH="$CLANG_DIR/bin:$PATH"
fi

if [ "$recovery" -eq 1 ]; then
	out="${OUT_DIR:-out_recovery}"
else
	out="${OUT_DIR:-out}"
fi

if [ "$clean" -eq 1 ]; then
	rm -rf "$out"
fi

make_args=(O="$out" ARCH=arm64 LLVM=1 LLVM_IAS=1)

make "${make_args[@]}" exynos850-m12nsxx_defconfig
out="$(realpath "$out")"
if [ "$recovery" -eq 1 ]; then
	scripts/kconfig/merge_config.sh -m -O "$out" "$out/.config" \
		arch/arm64/configs/m12_recovery.config
	make "${make_args[@]}" olddefconfig
fi
make "${make_args[@]}" -j"${JOBS:-$(nproc)}" Image dtbs dtbo.img

boot="$out/arch/arm64/boot"

# The bootloader expects the base device tree in a DTBO table whose only entry
# covers every board revision.
python3 scripts/mkdtboimg.py create "$boot/dtb.img" --page_size=2048 \
	--custom1=0xff "$boot/dts/exynos/s5e3830.dtb"

# Overlays for userspace that does not control the touch screen power state.
python3 scripts/mkdtboimg.py cfg_create "$boot/dtbo_aosp.img" \
	arch/arm64/configs/dtbo/m12_aosp.cfg --dtb-dir "$boot/dts"

ls -l "$boot"/{Image,dtb.img,dtbo.img,dtbo_aosp.img}
