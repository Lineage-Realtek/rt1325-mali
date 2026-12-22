# rt1325-mali

Out-of-tree build of the Realtek RTD1325 Mali kernel module, adapted from
`BX304L01B-SW-99002-r44p1-01eac0.tar` to match the device's
`vendor_dlkm/lib/modules/mali_kbase.ko` (r44p1-01eac0, UK 11.39).

## Layout

- `source/` — extracted ARM Mali r44p1-01eac0 DDK tarball plus the Realtek
  adaptations below.
- `build.sh` — builds `source/driver/product/kernel/drivers/gpu/arm/midgard`
  against `../rt1325-kernel` with `O=../rt1325-out` and clang r487747c, then
  strips the module and copies it to `mali_kbase.ko`.
- `mali_kbase.ko` — built stripped module (device-style `--strip-unneeded`).

## Adaptations vs the ARM tarball

The device source tree was the ARM r44p1 tarball plus Realtek changes that were
still present in the initial r54p1 SDK snapshot (`bsp-history/initial`):

- `platform/rtk/` added (absent from the ARM tarball): Realtek devicetree
  platform ops for rtd1619/rtd1319/rtd1619b, simple GPU ops, clock rate trace
  ops and runtime PM callbacks. The r54 `eglSwapInterval` sysfs attribute was
  removed because the device module predates it (no `eglSwap` strings/imports).
- Realtek procfs files `mali_kbase_gpu_memory_procfs.[ch]` and
  `mali_kbase_gpu_load_procfs.[ch]` added, with `kbase_gpu_*_procfs_init/term`
  hooked into `kbase_driver_init`/`kbase_driver_exit` and both objects added to
  `Kbuild`.
- `backend/gpu/mali_kbase_devfreq.c`: Realtek `simple_ondemand` tuning data
  (`upthreshold=80`, `downdifferential=5`) and
  `dev_pm_opp_of_register_em()` registration before cooling registration.
- `mali_kbase_core_linux.c`: `dev_pm_opp_set_regulators()` receives
  `kbdev->nr_regulators` instead of `BASE_MAX_NR_CLOCKS_REGULATORS`.
- `mali_kbase_mem_pool.c`: `kbase_mem_alloc_page()` adds
  `__GFP_RETRY_MAYFAIL` on kernels > 4.14.

Build configuration matches the device module: `CONFIG_MALI_PLATFORM_NAME=rtk`,
`CONFIG_MALI_DEVFREQ=y`, `CONFIG_MALI_GATOR_SUPPORT=n`,
`CONFIG_MALI_TRACE_POWER_GPU_WORK_PERIOD=y`, non-CSF/JM r44p1 defaults.

## Build

```
./rt1325-mali/build.sh          # build
./rt1325-mali/build.sh clean    # clean module objects
```

The script uses the device clang r487747c and the same host-tool workarounds as
`rt1325-tools/kmake`. It also passes `-ffile-prefix-map` so source paths in
`__FILE__` match the original `/mnt/work3/.../mali_bifrost_r44p1` build.

## Verification against device `mali_kbase.ko`

`rt1325-tools/compare_ko.py` on the stripped output:

```
mali_kbase.ko  funcs 884/884 same-size, diff: funcs 0 data 0 lines 0 imports 0 exports 0 strings 31 modinfo 0
```

`rt1325-tools/insncheck.sh` reports zero differing instructions (0 lines).
All 884 global functions have matching sizes and instructions; data, imports,
exports, dyndbg line numbers and modinfo match. The 31 remaining string
differences are build-path strings only (clang CFI source-location metadata for
26 files and two kernel header paths still carry the current workspace path);
they do not affect code. Module BTF is absent because this host has no `pahole`
and `CONFIG_DEBUG_INFO_BTF_MODULES` is disabled (same limitation as the rest of
the tree).
