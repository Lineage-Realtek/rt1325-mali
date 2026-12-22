#!/bin/bash
# Build the Realtek r44p1-01eac0 Mali kernel module out of tree against
# ../rt1325-kernel with the device toolchain (same environment as kmake).
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/.." && pwd)
moddir="$here/source/driver/product/kernel/drivers/gpu/arm/midgard"
export OPENSSL_ENABLE_SHA1_SIGNATURES=1
export PATH="$root/toolchains/clang-r487747c/bin:$PATH"
# Keep __FILE__/debug paths identical to the device build (device source was at
# /mnt/work3/user01/rtk1325/kernel/rtk/src/modules/gpu/mali_bifrost_r44p1 and
# the kernel tree was compiled with relative paths).
DEVICE_MALI_SRC=${MALI_DEVICE_SRC:-/mnt/work3/user01/rtk1325/kernel/rtk/src/modules/gpu/mali_bifrost_r44p1}
export KCFLAGS="-ffile-prefix-map=$root/rt1325-kernel=. -ffile-prefix-map=$here/source=$DEVICE_MALI_SRC"
hostflags=(HOSTLDFLAGS=-no-pie)
if openssl version 2>/dev/null | grep -q '^OpenSSL [4-9]\.'; then
	hostflags+=(CRYPTO_LIBS=-l:libcrypto.so.3)
fi
make -C "$moddir" \
	KDIR="$root/rt1325-kernel" O="$root/rt1325-out" ARCH=arm64 LLVM=1 LLVM_IAS=1 \
	CONFIG_MALI_PLATFORM_NAME=rtk CONFIG_MALI_DEVFREQ=y \
	CONFIG_MALI_GATOR_SUPPORT=n \
	"${hostflags[@]}" -j"$(nproc)" "$@"
if [ "${1:-}" != clean ]; then
	llvm-strip --strip-unneeded "$moddir/mali_kbase.ko"
	cp "$moddir/mali_kbase.ko" "$here/mali_kbase.ko"
fi
