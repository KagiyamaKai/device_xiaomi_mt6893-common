# agate 6.12 fixes (HyperOS 4 / Android 17)

Keeping all the patches and vendor changes I needed to boot HyperOS 4.0.1.0 (Android 17) on Xiaomi 11T | `agate` with Linux `6.12.97-ksun` and Mali-G77 MC9 `r49p1-03bet0` under enforcing SELinux.

- Donor: Redmi Note 14S (`emerald_r`)
- Ported for: Xiaomi 11T | `agate`

Verified working (`super v15` + `boot v13_iommu` + signed stock `OS1.0.17.0` `dtbo.img`): 120 Hz display, Mali r49p1 GLES + SkiaVK Liquid Glass, dual SIM (5G + VoLTE + **E911 `PackageTagsList.includes(String)` fixed**), Wi-Fi (`11ax`), Bluetooth, **NFC (`st21nfc` via `/dev/nq-nci` symlink, `mState=on`)**, GPS, fingerprint, **vibrator/haptics (`IVibrator/default` + `IVibrator/vibratorfeature`)**, audio (`mt6885-mt6359p`), **all continuous sensors (accel/gyro/mag/baro/gravity/linear/rotation)**, **Elliptic ultrasound proximity (auto mic index `0 → 1`)**, **camera (`1x`/`0.6x`/front/video/Portrait/Night/Documents)**, **5/5 HW video decoders (`H.264 1080p`, `HEVC 1080p`, `VP9 1080p`, `AV1 1080p`, `H.264 4K`) + clean HW VENC**, **idle thermals tuned (`rt_uclamp=0`, `schedutil/rate_limit_us=1000`)**, **neutral `MONOCHROMATIC` `#757575` Google apps theme (format-proof)**, charging + battery %, adb + MTP, no VCU/ADSP spam, no crashes.

## Kernel patches

- `mt6893-device-modules.patch`:
  - `aw8697.c`: bounds check `predefined[effect_id]` and `rtp_time[effect_id]`. DTS sets `vib_effect_max = 197` while `rtp_time` only has 175 entries, so UBSAN traps on boot without this.
  - `audio_messenger_ipi.h`: lower `MAX_IPI_MSG_BUF_SIZE` from 240 to 112 so `audio_ipi.ko` matches stock 32-bit `audio.primary.mt6893.so` instead of smashing its stack.
  - `mtk_drm_crtc.c`: add the `SKIP_CONFIG` atomic CRTC property that `hwcomposer.mt6893.so` looks for.
  - `mtk_drm_drv.c`, `mtk_layering_rule_base.{h,c}`: add 4.19 `DRM_IOCTL_MTK_LAYERING_RULE` support (`0xc0a86445`, 168 bytes, `LYE_CRTC=4`, 60-byte layer config), normalize unused display slots with `gles_head == gles_tail == 0` to `-1/-1` so `check_disp_info()` doesn't fail on `disp:3`, and force `CLIENT` (GPU) composition (`gles_head=0, gles_tail=layer_num-1`) to avoid HWC/AFBC overlay flicker.
  - `panel-k11t-42-02-0a-dsc-cmd.c`: scale normal backlight levels `16..1023` onto the panel's full normal `16..2047` (`0x7FF`) range inside `k11t_bl_level()` (keeping `<= 16`, doze, and HBM `0xFFF` intact), make `bl_tb` `static`, and send `0x51` with blocking `mtk_ddic_dsi_send_cmd(&cmd_msg, true)`.
  - `mtk_disp_aal.c`: keep `led_conf->aal_enable = 0` on `LED_BRIGHTNESS_CHANGED`. On 6.12, AAL userspace never calls back into `mtk_leds_brightness_set()`, so setting `aal_enable = 1` made `leds-mtk.c` silently drop every brightness write.
  - `ver02_legacy/vow.c`: return `true` (with `pr_info_once`) in `vow_service_SendSpeakerModel()` instead of sending `VOW_SET_MODEL`. The HyperOS 4 / Google hotword model (`ver 1bd1bfab`) faults `agate` SCP with `CAUSE_FAULT_LOAD`, and returning `false` makes `sound_trigger_hw` fail and kill `vendor.audio-hal` / `audioserver` every 5s.
  - `xmusb350.c`: switch probe default from `USBSW_CHG` to `USBSW_USB` so `agate_charger.ko` stops killing USB data/adb on probe.
  - `mtk_iommu.c`: keep `dom->cfg.coherent_walk = false` for PTE flush (eliminates L1/L2 translation faults on `6.12`).
  - `mtk_jpeg_core.c`, `mtk_jpeg_enc_hw.c`: JPEG encoder fixes for `6.12`.
  - `mtk_vcodec_enc_drv.c`, `venc/venc_vcu_if.c`: `4.19 ↔ 6.12` VENC VSI/IPI bridge for stock `4.19` `vpud` HW video encoding.
  - `vdec/vdec_vcu_if.c`: `4.19 ↔ 6.12` VDEC shadow VSI/IPI bridge (`vcu->failure` read from `hdr419->status`, `WAITISR` `core_id` at `+0x4`, `crop` at `0x1b78`, 48 B `vdec_fb_entry_419` with `static_assert`, ring `(read_idx, count)` sync-back, **and `vdec_vsi419_free(vcu)` in both the `4.19` `DEINIT_DONE` branch and `vcu_dec_deinit()`**, 32 slots).
  - `mtk_vcu.c`: handle 32-bit `vpud`'s 88-byte `share_obj` ioctls (`0xc058760a` / `0x40587600`), add `vcu_vdec_record_inst()` + 64-slot `(dbuf, fd)` cache installing `fb_fd` at `0x1a88` on both `0xA001` (`START`) and `0xC001`, track exact `deinit` `inst_addr` per wire ID (32 slots), and translate VDEC wire IDs (`2..13`) / msg IDs (`0xA002..0xA004`, `0xB003..0xB005`, `0xC000..0xC006`).
  - `mtk_vcodec_dec.c` (`v13u`): guard 4 `v4l2_m2m_buf_done()` sites (`lines 1010, 1114, 1231, 1916`) with `vb2_buf.state == VB2_BUF_STATE_ACTIVE`, and add `snprintf(f->description, sizeof(f->description), "%p4cc", &f->pixelformat)` fallback in `vidioc_enum_fmt()` (`line 3493`).
  - `mtk_vcodec_enc.c` (`v13z4`): add matching `%p4cc` `f->description` fallback at `line 1117` so HW `screenrecord` emits zero `v4l_enum_fmt` warnings.
  - `mtk-scp-ultra-platform-driver.c` (`v13w`): 7-field 4.14 `ultra_param_config` translation for `snd-soc-mtk-scp-ultra.ko`.
  - `drivers/misc/mediatek/sensor/xiaomi_agate/core/hf_sensor_io.h` (`v13y`): split `struct hf_manager_cmd`'s `uint8_t action;` into `uint8_t action : 4; uint8_t down_sample : 1;` (`sizeof = 52`, byte-identical `__versions` CRCs). `libhfmanager.so` packs `down_sample` into bit 4 (`0x11` = `17`), which caused `[hf_manager]Unknown action 17` / `-EPERM` on every continuous sensor (accel, gyro, mag, barometer, gravity, linear accel, rotation vectors, incl. GMS).
  - `adsp_logger.c`, `adsp_platform_driver.c`: cap logger resync retries to 3 per core so it doesn't loop at 10 Hz forever, and lower `done elapse` from `pr_info` to `pr_debug`.
  - `sound/soc/mediatek/audio_dsp_legacy/{mt6885/dsp-platform-mem-control.c,mtk-dsp-pcm.c,mtk-dsp-platform-driver.c}`: force `AUDIO_TASK_CAPTURE_UL1_ID` `default_enable = 0` (table default, after DT `mtk-dsp-capture1` read, and in `dsp_captureul1_default_set()`) so mic/Gemini/SoundRecorder use direct `Capture_1` (`pcm 10`) instead of stalling on `DSP_Capture_Ul1` (`-EBUSY` / `ADSP recovery 1`).
  - Rebuild `snd-soc-audiodsp-common.ko` and `snd-soc-mtk-common.ko` against the 112-byte `audio_messenger_ipi.h` so their CRCs match `audio_ipi.ko` and `mt6885-mt6359p` registers on boot.
- `mt6893-modules.patch`:
  - `connectivity/wlan/core/gen4m/build/connac2x/6893/Makefile`: don't prepend `$(KERNEL_SRC)/` when `M=` is already an absolute path.

## Vendor / userspace files (`vendor/`)

- `libgpud_shim.c` + `build_libgpud_shim.sh`: builds `vendor/lib64/libgpud_shim.so` with real `GpuAuxBlitAHardwareBuffer` (so video buffers don't break), `_ZNSt3__122__libcpp_verbose_abortEPKcz` for VNDK v31, and stubs for the 213 `gpud*` hooks imported by `lyriq`'s Mali r49p1 libs. Keep SELinux label `u:object_r:same_process_hal_file:s0`.
- `mali_r49p1_vendor.prop`: the 56 `ro.vendor.arm.egl.*` / `ro.vendor.arm.gralloc.*` props needed by Mali r49p1.
- `vendor_property_contexts.add`: labels for `ro.vendor.arm.egl.`, `ro.vendor.arm.gralloc.`, and `vendor.mali.`.
- `vendor_sepolicy.cil.add`: `genfscon` entry for `11201000.usb0-role-switch`, read rule for `vendor_mtk_gpu_prop`, `proc_perfmgr` ioctl rules (`0x6717`, `0x6718`, `0x671d`), 6 `vpud_native` `fd:use` rules (incl. `appdomain` so `vpud` can `mmap` app-allocated `dmabuf:vdec_bs` fds), plus `hal_mtk_bgs_client += priv_app_31_0` (so `MiuiCamera` can reach `ISPHal` for `raw2yuv`/`yuv2jpeg`) and `hal_mtk_mmagent_client += mtk_hal_camera`.
- `init.mt6893.usb.rc.snippet`: sets `sys.usb.controller` to `11201000.usb0` and writes `device` to `11201000.usb0-role-switch/role`.
- `vendor_ramdisk.modules.load`: ramdisk load list with `agate_charger.ko` enabled after `charger_class.ko`.
- `audio_device.xml.patch` (`v13x`): adds `<kctl name="Ultrasound Microphone Index" value="1" />` under both `ultrasound-proximity` (`980`) and `ultrasound-proximity-speaker` (`981`) `turnon` paths — fixes Elliptic ultrasound proximity (earpiece-facing mic on `agate` is `VUL3_R` / `AIN2`, channel `1`).
- `vendor.xiaomi.hardware.vibratorfeature.service.xml` (`v13z3`): adds `<fqname>IVibrator/default</fqname>` alongside `IVibrator/vibratorfeature` to match the dual-registration code-cave patch in `/vendor/bin/hw/vendor.xiaomi.hardware.vibratorfeature.service` (`0x1dc60`, `PHDR[3]` `0x13c60 → 0x13cc0`), fixing Android 17 `VibratorManagerService` (`vibratorIds = [0]`) while keeping `IVibratorExt`/RichTap intact.

## System_ext files (`system_ext/`)

- `zz_agate_visual.rc` (`v15`): SkiaVK/blur/level props; `symlink /dev/st21nfc /dev/nq-nci` under `on post-fs-data` (`v15` — stock Android 17 `NQNfcNci.apk` `[6c02dd51]` checks `/dev/nq-nci` before starting `NfcService`, then talks directly to `android.hardware.nfc@1.2-service-st`, `mState=on`); `sched_util_clamp_min_rt_default=0` + `policy{0,4,7}/schedutil/rate_limit_us=1000` under `sys.boot_completed=1` (`v13z5` — stops mainline 6.12 from pinning `cpu7` at `3.0 GHz` on brief RT wakes); `agate_postboot` runs as `user root`, `group shell`, `seclabel u:r:shell:s0` (`v13z2`); obsolete hardcoded ICCID `rm` lines removed (`v13v`).
- `zz_agate_postboot.sh` (`v13z4`): sets `deviceLevelList=v:1,c:3,g:3` (max tier accepted by `MiuiBooster.jar` regex `c:[1-3],g:[1-3]`), restores `com.android.contacts` / `com.android.incallui` + `READ_PHONE_STATE`, sets `DIALER=com.android.contacts` & `SMS=com.android.mms`, runs two-pass `neutralize_theme()` replacing empty/`null`/`{}`/`preset_brand`/`0A69FE`/`home_wallpaper+TONAL_SPOT` with `MONOCHROMATIC` `#757575` (`preset_neutral`) while preserving `adaptive_icon_shape`, and falls back to `LOG=/dev/null` if the log file is unwritable.

## Notes

- Reverted the two `disp_param` `genfscon` lines from `v9` — `displayfeature` already drives `crc[07]: 0` through `/dev/mi_display/disp_feature`.
- Marked `service iorapd` as `disabled` and commented out its `PrereadEnable=true` trigger in `system_ext/etc/init/init.launch_boost.rc` (`/dev/iorap_dev` is absent on 6.12, so it was restarting every 5s).
- Set `ro.surface_flinger.game_default_frame_rate_override=120` (`system/build.prop`) and `ro.vendor.display.default_fps=120` (`vendor/build.prop`) so games don't default to 60 Hz.
- Patched `vendor/lib64/com.xiaomi.plugin.rawsuperlight.so` directly (instead of relying on `persist.vendor.camera.sll.bypass=2`, which SELinux blocks `priv_app_36` from reading): force `m_BypassForDebug=2` (`0x52e4: nop`, `0x52ec: mov w0, #2`) to skip `libarcsoft_super_night_raw.so` (no Mali `r49p1` OpenCL blob), add the missing null check in `ArcsoftRawSuperlight::setSuperNightRawValue` (`0xa09c: cbz x0, 0xa0fc` + 5 `nop`s), and skip the unconditional 16–24 MB `*_arcsoftsll_output*.raw` dump (`0x6004: b 0x6048`, `0x6108: nop`).
- Fixed stock `agate` Camera on Mali `r49p1` (`v13m → v13t`):
  - `libcam.isptuning.so` (`0x790f4 → 0x134c80`, `v13t`): trampoline sets `i4RawType=1` and redirects `eIspProfile 159 → 12` (`Capture_Before_Blend`), tail-calling `prepareHw_PerFrame_All@plt` (`0x133320`) — fixes `#5C4185` violet blacks, heavy low-light grain (`5.2×` reduction on Night), purple/green blotches, and the `y=522` band.
  - `libcameracustom.so` (`0x25a28` `idx=35`: `0x206440 → 0x207fff`, enabling `OBC_D1` / `BPC_D1` / `DGN_D1` / `WB_D1` / `HLR_D1` / `LTM_D1` / `DM_D1` / `LDNR_D1`).
  - `vendor/etc/camera/jiiganmodel/{dof_model/capture_cache,rt_model/preview_cache}`: refreshed precompiled OpenCL caches for Mali `r49p1` (fixes Portrait `SIGABRT`).
  - `vendor/lib64/com.xiaomi.plugin.tetrassr.so`: patched `TetrasSrPlugin::IsEnabled` (`0x4370`) to `mov w0, #0; ret` (fixes `2x` zoom `SIGABRT` in `libsdk_sr.so`).
- Fixed 32-bit `vendor/lib/hw/audio.primary.mt6893.so`:
  - `0x2424f4` (`0x1a00000f → 0xea00000f`, `v13r`): eliminated `198,414` `pcm_read()` `-EPERM` errors in `AudioALSACaptureDataProviderDsp` (`task id:6`) and the `2.976708s` audio start delay on recorded videos (`start_time=0.000s–0.016s`).
  - `0x11c2ec` & `0x11c41c` (`mov r0, #0` / `0xe3a00000`, `v13w`): bypasses broken A17 HIDL `android.system.suspend@1.0` `acquire/release_wake_lock` calls that wedged `UltrasoundOutOfCallManager` (`Activation denied (Id:0 is active)`).
- Set `vendor.mtk.vdec.frame.layout.mode=0` in `vendor/build.prop` so `vpud` uses linear `lo:0` (`fb_sz[0]=3133440 ≤ gralloc 3136320`) instead of `UFO` (`3146048`, which caused `L4_VDEC_UFO_EXT_MDP` IOMMU read faults).
- Fixed E911 `ImsLocationHandler.isPackageInLocationSettingsWhitelist()` → `PackageTagsList.includes(String)` (`v14`/`v14b`): added `public boolean includes(String)` delegating to `containsPackageWithAllTags(String)` in `/system/framework/framework.jar` (`classes3.dex`, zipaligned), losslessly regenerated `/system/etc/boot-image.prof` via `profman` (`62,236` lines, `DIFF_LINES=0`), and rebuilt matching `arm64`/`arm` primary (31-jar) + extension (`boot-framework-adservices`, 36-jar) ART boot images (`dex2oat{64,32}` `RC=0`, zero `Dex checksum mismatch` errors). Stock `ImsService.apk` stays untouched (`[6c02dd51]`).
- Replaced unsigned `dtbo_k612.img` (`93,529` B) with signed stock `OS1.0.17.0` `dtbo.img` (`85,904` B, `v13z4`); `vbmeta.img` stays plain (`flags=1`, no `--disable-verity --disable-verification` rewrite).

## Final Build Hashes (`v15`)

- `super.img` (`v15`, `6,525,171,052` bytes): `72354e437b3112d9978e44b3f1ea964f16684ae4bb440360f593e65e29e4e5b0`
- `boot.img` (`v13_iommu`, `134,217,728` bytes): `477164a32d7c0c49c8a66222c57fc51f5e167a5961fbf7f5557349271edb1849`
- `dtbo.img` (signed stock `OS1.0.17.0`, `85,904` bytes): `07fcc718f1968f65b578dedfb037d60322dbb6bde389c85e479b034ae9bc6a20`

*(Binary images are not stored in this repo — only patches, configs, and notes.)*

- Everything here is for the 6.12 bring-up only. The earlier HyperOS 4 ROM port bits (overlays, `ImsService`, patched `MiuiCamera`, `libion.so`, `libutils.so`, etc.) live in the ROM images, not here.
## Credits

- **@Sillycat_420** — Advanced Textures fix.
- **@Turkishpatriot** (`akifakif32`) — MT6893 6.12 kernel/device trees ([akifakif32/device_xiaomi_mt6893-common](https://github.com/akifakif32/device_xiaomi_mt6893-common)).
- **All contributors of [xiaomi-mt6893-dev/device_xiaomi_mt6893-common](https://github.com/xiaomi-mt6893-dev/device_xiaomi_mt6893-common):**
  `rio004`, `bengris32`, `ItsVixano`, `Mashopy`, `alextrack2013`, `bgcngm`, `ziadtamer11`, `luk1337`, `mikeNG`, `claxten10`, `ChrisCatto`, `ArianK16a`, `martinliu628`, `Woomymy`, `SamarV-121`, `SebaUbuntu`, `surblazer`, `kdrag0n`, `nift4`, `basamaryan`, `me-cafebabe`, `Linux4`, `szuweilin`, `ngeoffray-ctrl`, `xboxfanj`, `edgararriagag`, `webgeek1234`, `adithya2306`, `theimpulson`, `luca020400`, `marstj`, `Astridxx`, `npjohnson`, `boedhack`, `Rickyiu`, `rpius`, `AquilesCanta`, `TheMysticle`, `TheScarastic`, `mvaisakh`, `victorhsieh`, `holio0`, `YagizErdemir06`, `zeelog`, `moetayuko`, `AbzRaider`, `adyabr`, `aleasto`, `balsini`, `aliceypkuo-blip`, `arco`, `cferris1000`, `Demon000`, `cyberknight777`, `drosen-google`, `EdwinMoq`, `ikicha`, `jiyongp`, `kevinjeon-g`, `AgentFabulous`, `leoliou-gtw`, `SENSEIIIII`.
