# agate 6.12 fixes (HyperOS 4 / Android 17)

Just keeping the kernel module diffs I needed to get HyperOS 4.0.1.0 (Android 17) booting cleanly on Xiaomi 11T (`agate`) with Linux `6.12.97-ksun` and Mali-G77 MC9 `r49p1-03bet0` under SELinux Enforcing.

## What's in `mt6893-device-modules.patch`

- `aw8697.c`: bounds check `predefined[effect_id]` and both `rtp_time[effect_id]` lookups. DTS has `vib_effect_max = 197` while `rtp_time` is 175 entries, so UBSAN traps on boot without this.
- `audio_messenger_ipi.h`: drop `MAX_IPI_MSG_BUF_SIZE` from 240 to 112 so `audio_ipi.ko` stops smashing the 112-byte stack buffer in 32-bit `audio.primary.mt6893.so`.
- `mtk_drm_crtc.c`: add the `SKIP_CONFIG` atomic CRTC property that MIUI 14/stock `hwcomposer.mt6893.so` expects.
- `mtk_drm_drv.c`, `mtk_layering_rule_base.{h,c}`: add a 4.19 `DRM_IOCTL_MTK_LAYERING_RULE` handler (`0xc0a86445`, 168 bytes, `LYE_CRTC=4`, 60-byte layer config) and set unused display slots with `gles_head == gles_tail == 0` to `-1/-1` so `check_disp_info()` doesn't reject `disp:3`. This fixed the `setupHwcLayers` null deref / black screen loop.
- `xmusb350.c`: switch probe default from `USBSW_CHG` to `USBSW_USB` so `agate_charger.ko` doesn't kill USB data/adb when it probes. Battery stats, charging, adb and MTP all work together now.
- `mtk_vcu.c`: handle 32-bit `vpud`'s 88-byte `share_obj` ioctls (`0xc058760a` / `0x40587600`) in `mtk_vcu_unlocked_compat_ioctl()` and clear the trailing 16 bytes on get. Stops the `[VCU] Invalid cmd_number` / `ipi get return -1` flood in dmesg and logcat.

## `mt6893-modules.patch`

- `connectivity/wlan/core/gen4m/build/connac2x/6893/Makefile`: don't prepend `$(KERNEL_SRC)/` when `M=` is already an absolute path.

## Other vendor-side changes (not in this patch)

- `init.mt6893.usb.rc` + `vendor_sepolicy.cil`: point `sys.usb.controller` at `11201000.usb0`, write `device` to `11201000.usb0-role-switch/role`, and add the matching `genfscon` entry.
- `vendor/build.prop` + `vendor_property_contexts` + `vendor_sepolicy.cil`: add the 56 `ro.vendor.arm.egl.*` / `ro.vendor.arm.gralloc.*` props, label them (and `vendor.mali.`) as `vendor_mtk_gpu_prop`, and allow domain read.
- `vendor/lib64/libgpud_shim.so`: keep real `GpuAuxBlitAHardwareBuffer`, stub the 213 missing `gpud*` hooks for `lyriq` Mali r49p1, and export `_ZNSt3__122__libcpp_verbose_abortEPKcz` for VNDK v31.

Credits to `@Sillycat_420` for the visual/blur reference and `akifakif32` for the MT6893 6.12 trees.
