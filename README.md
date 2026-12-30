# Common device tree for Xiaomi MT6893 devices

This branch (`17.0-6.12-agate-hyperos4`) keeps the extra patches and vendor files I needed to boot HyperOS 4.0.1.0 (Android 17) on Xiaomi 11T | `agate` with Linux `6.12.97-ksun` and Mali-G77 MC9 `r49p1-03bet0` under enforcing SELinux.

- Donor: Redmi Note 14S (`emerald_r`)
- Ported for: Xiaomi 11T | `agate`

Everything I added is under [`agate-6.12-hyperos4/`](agate-6.12-hyperos4/).

## Working on device

- 120 Hz display (60/120 switching)
- Mali-G77 MC9 r49p1 GLES + Liquid Glass UI
- Dual SIM (5G + VoLTE), Wi-Fi, Bluetooth
- Battery stats, charging, adb and MTP at the same time
- Audio (`mt6885-mt6359p` sound card registered at boot)
- SELinux enforcing, no VCU or ADSP log spam, no boot crashes

## What's in `agate-6.12-hyperos4/`

- `mt6893-device-modules.patch`
  - `aw8697.c`: bounds check `predefined[effect_id]` and `rtp_time[effect_id]` (fixes UBSAN trap on boot)
  - `audio_messenger_ipi.h`: `MAX_IPI_MSG_BUF_SIZE` 240 -> 112 (fixes audio hal stack smash)
  - `mtk_drm_crtc.c`: add `SKIP_CONFIG` atomic CRTC property
  - `mtk_drm_drv.c`, `mtk_layering_rule_base.{h,c}`: 4.19 `DRM_IOCTL_MTK_LAYERING_RULE` support (`0xc0a86445`, 168 B, `LYE_CRTC=4`), fix unused `disp:3` `gles_head`/`gles_tail` 0 -> -1, and force `CLIENT` (GPU) composition (`gles_head=0, gles_tail=layer_num-1`) to stop HWC/AFBC overlay flicker
  - `xmusb350.c`: probe default `USBSW_USB` instead of `USBSW_CHG` so `agate_charger.ko` doesn't drop USB data/adb
  - `mtk_vcu.c`: 88-byte `share_obj` compat (`0xc058760a` / `0x40587600`) for 32-bit `vpud`
  - `adsp_logger.c`, `adsp_platform_driver.c`: cap ADSP logger resync retries at 3 per core (stops 10 Hz wakeup loop) and move `done elapse` to `pr_debug`
  - Note: rebuild `snd-soc-audiodsp-common.ko` and `snd-soc-mtk-common.ko` after changing `audio_messenger_ipi.h` so CRCs match `audio_ipi.ko`
- `mt6893-modules.patch`: `gen4m` Makefile fix when `M=` is an absolute path
- `vendor/libgpud_shim.c` + `vendor/build_libgpud_shim.sh`: real `GpuAuxBlitAHardwareBuffer`, `__libcpp_verbose_abort` for VNDK v31, and 213 `gpud*` stubs for `lyriq` Mali r49p1 libs
- `vendor/mali_r49p1_vendor.prop`: the 56 `ro.vendor.arm.egl.*` / `ro.vendor.arm.gralloc.*` props
- `vendor/vendor_property_contexts.add`, `vendor/vendor_sepolicy.cil.add`: GPU prop labels/read rule, `11201000.usb0-role-switch` `genfscon`, and `proc_perfmgr` ioctl rules (`0x6718`, `0x671d`)
- `vendor/init.mt6893.usb.rc.snippet`: `sys.usb.controller` and role-switch setup for `11201000.usb0`
- `vendor/vendor_ramdisk.modules.load`: load list with `agate_charger.ko` re-enabled

The earlier HyperOS 4 ROM port bits (overlays, `ImsService`, patched `MiuiCamera`, `libion.so`, `libutils.so`, etc.) live in the ROM images, not this repo.

## Credits

- **@Sillycat_420** — Advanced Textures fix.
- **@Turkishpatriot** (`akifakif32`) — MT6893 6.12 kernel/device trees ([akifakif32/device_xiaomi_mt6893-common](https://github.com/akifakif32/device_xiaomi_mt6893-common)).
- **All contributors of [xiaomi-mt6893-dev/device_xiaomi_mt6893-common](https://github.com/xiaomi-mt6893-dev/device_xiaomi_mt6893-common):**
  `rio004`, `bengris32`, `ItsVixano`, `Mashopy`, `alextrack2013`, `bgcngm`, `ziadtamer11`, `luk1337`, `mikeNG`, `claxten10`, `ChrisCatto`, `ArianK16a`, `martinliu628`, `Woomymy`, `SamarV-121`, `SebaUbuntu`, `surblazer`, `kdrag0n`, `nift4`, `basamaryan`, `me-cafebabe`, `Linux4`, `szuweilin`, `ngeoffray-ctrl`, `xboxfanj`, `edgararriagag`, `webgeek1234`, `adithya2306`, `theimpulson`, `luca020400`, `marstj`, `Astridxx`, `npjohnson`, `boedhack`, `Rickyiu`, `rpius`, `AquilesCanta`, `TheMysticle`, `TheScarastic`, `mvaisakh`, `victorhsieh`, `holio0`, `YagizErdemir06`, `zeelog`, `moetayuko`, `AbzRaider`, `adyabr`, `aleasto`, `balsini`, `aliceypkuo-blip`, `arco`, `cferris1000`, `Demon000`, `cyberknight777`, `drosen-google`, `EdwinMoq`, `ikicha`, `jiyongp`, `kevinjeon-g`, `AgentFabulous`, `leoliou-gtw`, `SENSEIIIII`.

```
#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#
```
