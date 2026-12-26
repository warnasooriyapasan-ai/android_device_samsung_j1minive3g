# Development Journey & Stage-by-Stage Changelog

This document chronicles how LineageOS 14.1 (`cm-14.1`, Android 7.1.2) for the **Samsung Galaxy J1 Mini Prime (`SM-J106H` / `j1minive3g`)** was built from zero — starting from an unrooted stock phone with no existing public device tree — through every bringup stage to **`v0.2.0-beta.1`**.

> **Project Roles:** [@warnasooriyapasan-ai](https://github.com/warnasooriyapasan-ai) guided every stage and tested on the physical phone; **Antigravity (Google DeepMind)** performed all reverse engineering, coding, disassembly debugging, kernel patching, and cloud CI automation.

---

## Stage 0 — Live Hardware Reverse Engineering & Safe Backups
**Goal:** Discover exact `SM-J106H` hardware, partition layout, and extract proprietary blobs safely before touching any system partition.

### What Was Achieved
- Dumped the exact 32-entry **PIT partition table** via Heimdall (`KERNEL=mmcblk0p20`, `RECOVERY=mmcblk0p21`, `CACHE=mmcblk0p25`, `SYSTEM=mmcblk0p26`, `userdata=mmcblk0p28`).
- Verified exact SoC (`SC7727SE` / `sc8830`), GPU (`Mali-400 MP`), display (`480×800 @ 240 dpi`), backlight (`ktd2801-bl`), Wi-Fi/BT chip (`Spreadtrum Marlin SC2331`), accelerometer (`Bosch BMA254`), and GPS (`Samsung LSI Harrier`).
- Created private local backups of sensitive device partitions (`efs.img`, `prodnv.img`, `wfixnv1.img`, `wfixnv2.img`, `stock_boot.img` — kept strictly local and never uploaded).
- Extracted 199 proprietary hardware libraries, firmware files, and configs from stock `J106HDDS0AQH1` (Android 6.0.1) into [`proprietary_vendor_samsung_j1minive3g`](https://github.com/warnasooriyapasan-ai/proprietary_vendor_samsung_j1minive3g).
- Set up all three public GitHub repositories (`device`, `kernel`, `vendor`) and a zero-local-storage **GitHub Actions cloud build pipeline** (using 4 GB persistent `ccache`, `repo` shallow sync, and automated artifact/Release uploads).

---

## Stage 1 — Recovery (TWRP) & Kernel Bringup
**Goal:** Boot custom recovery (`twrp-3.2.1-0-j1minive3g`), compile a working Linux `3.10.65` kernel with Spreadtrum `dt.img`, and satisfy Samsung bootloader signatures.

### What Was Achieved
- Flashed working TWRP 3.2.1-0 via Heimdall and established hands-free OpenRecoveryScript flashing for rapid debugging.
- Built [`android_kernel_samsung_j1minive3g`](https://github.com/warnasooriyapasan-ai/android_kernel_samsung_j1minive3g) (`APIE_MEA`) with `arm-eabi-4.8` and verified Spreadtrum device-tree packaging (`dtbToolLineage` → `dt.img`).
- Appended Samsung's mandatory 16-byte `SEANDROIDENFORCE` footer to `boot.img` in [`bootimg.mk`](../bootimg.mk) so the stock bootloader accepts custom kernels.

---

## Stage 2 — `v0.1.0-alpha.1` (First Boot!)
**Goal:** Compile a complete 33,000-file LineageOS 14.1 ROM in GitHub Actions, flash cleanly in TWRP, and reach the Android 7.1.2 Setup Wizard & Home Screen.

### Key Root Causes Solved
- **TWRP Error 7 (`lsetfilecon`):** Switched to `BLOCK_BASED_OTA := true` so TWRP flashes `system.new.dat` cleanly without per-file SELinux context failures.
- **SEPolicy Version Compatibility:** Added host tool [`tools/sepol_v29.c`](../tools/sepol_v29.c) to ensure policy compatibility during early kernel bringup.
- **Display & Graphics Bootloop:** Added open-source [`libion`](../libion/) so `SurfaceFlinger` and Mali-400 EGL initialize cleanly.
- **Cloud Build Reliability:** Pre-built `org.cyanogenmod.platform-res` to avoid CM-14.1 Jack server race conditions, fixed WebView Git LFS pull, and resolved `recovery.id` generation.

### Milestone Achieved
- First successful boot to LineageOS 14.1 boot animation, Setup Wizard, and Trebuchet Home Screen (`sys.boot_completed=1`) with working touchscreen, display, USB charging, and Bluetooth A2DP!

---

## Stage 3 — `v0.1.0-alpha.2` (Core Hardware Bringup)
**Goal:** Bring up all essential physical hardware that was non-functional on first boot.

### What Was Achieved
- **Hardware Navigation Keys:** Mapped Home (`172` in [`keylayout/sci-keypad.kl`](../keylayout/sci-keypad.kl)), Back (`158`), and Recents (`254` in [`keylayout/sec_touchscreen.kl`](../keylayout/sec_touchscreen.kl)).
- **Brightness Slider:** Implemented open-source [`liblight/lights.c`](../liblight/lights.c) (`lights.sc8830`) writing directly to `/sys/class/backlight/panel/brightness`.
- **Built-in Speaker Audio & Ringtones:** Wired Spreadtrum SC8830 audio HAL (`audio.primary.sc8830.so`) and shims (`libsecaudioinfo`, `libengfm`).
- **Camera & Snap App Icon:** Added [`libface_finder`](../libshims/shim_face_finder.c) shim and Snap camera package so both rear/front cameras and the launcher icon work.
- **Flashlight LED Torch:** Fixed permissions (`cameraserver:system 0666`) on `/sys/class/camera/flash/rear_torch_flash` and `rear_flash` in [`init.board.rc`](../rootdir/etc/init.board.rc).
- **Wi-Fi Driver Module:** Enabled `CONFIG_SC2331=m` in kernel defconfig so `sprdwl.ko` compiles alongside the kernel and installs into `/system/lib/modules/sprdwl.ko`.
- **Automated Versioned GitHub Releases:** Updated the CI workflow so every `bacon` build automatically publishes to its own versioned GitHub Release.

---

## Stage 4 — `v0.1.0-alpha.3` (Wi-Fi Stability, Deep ART HTTPS Fix & Microphone)
**Goal:** Solve the tough Wi-Fi disconnects, HTTPS soft reboots, and microphone recording crashes.

### Key Root Causes Solved
1. **Wi-Fi Dropping After ~4 Seconds (`IpReachabilityMonitor NUD_FAILED`):**
   - *Cause:* Spreadtrum's `sprdwl.ko` (`SC2331`) lacks IPv6 multicast/NDP receive filter support (`ndo_set_rx_mode` is NULL), causing IPv6 Neighbor Discovery to fail after ~3.5s.
   - *Fix:* Disabled IPv6 Router Advertisement auto-config on `default`/`wlan0` in [`init.wifi.rc`](../rootdir/etc/init.wifi.rc) and replaced stock Samsung supplicant overlays with clean AOSP configs in [`wifi/`](../wifi/).
2. **`system_server` Soft Reboots & App Crashes on Every HTTPS Connection (`SIGSEGV`):**
   - *Cause:* Deep binary analysis of `boot-core-oj.art` and `boot-okhttp.art` revealed that inheriting `common_full_phone.mk` before `device_j1minive3g.mk` in [`lineage.mk`](../lineage.mk) placed `telephony-ext.jar` (`0x14000` bytes) ahead of `core-oj.jar` in `BOOTCLASSPATH`, shifting `ArtMethod*` pointers for `X500Principal.<init>` and `Throwable.addSuppressed` by `-0x14000` and crashing `art::InvokeMethod` on every TLS certificate check!
   - *Fix:* Swapped the inherit order in [`lineage.mk`](../lineage.mk) so `core-oj.jar` comes first. Verified `VALIDATED` Wi-Fi (`Score 60`) and stable HTTPS across Jelly browser, YMusic, and Android captive portal checks with zero drops or crashes.
3. **Microphone Recording Crash (`audioserver SIGSEGV`):**
   - *Cause:* `AudioInfo::GetAudioDataPath(const char *filename)` passes a read-only filename in `r1` and expects a `char*` return in `r0`.
   - *Fix:* Rewrote [`libshims/shim_secaudioinfo.c`](../libshims/shim_secaudioinfo.c) to return a static path buffer (`"/system/etc/%s"`).

---

## Stage 5 — `v0.2.0-beta.1` (Daily-Driver Hardware, Power HAL, OMX, RIL, GPS, SELinux & Kernel Cleanup)
**Goal:** Complete all **Tier 1 (Core Daily-Driver Hardware)** and **Tier 2 (Stability, Power, SELinux & Log Hygiene)** polish items for a clean, official-style beta release.

### What Was Achieved
- **MicroSD Card (Portable & Adoptable) + USB OTG:** Added wildcard matching and adoptable encryption support (`voldmanaged=sdcard1:auto,encryptable=userdata`) in [`fstab.sc8830`](../rootdir/etc/fstab.sc8830).
- **PC USB File Transfer (MTP):** Disabled Samsung's proprietary MTP gadget (`CONFIG_USB_ANDROID_SAMSUNG_MTP=n`, kernel commit `9934b29`) so native AOSP `f_mtp.c` exposes `/dev/mtp_usb`.
- **Dual-SIM, Voice Calls & Mobile Data (`SamsungSPRDRIL`):**
  - Enabled DSDS properties (`persist.radio.multisim.config=dsds`, `ro.multisim.simslotcount=2`, `ro.telephony.ril_class=SamsungSPRDRIL`) in [`system.prop`](../system.prop).
  - Disassembled stock `libril.so` (`dispatchDial` at `0x9954` and `responseCallList` at `0x7384`) to verify the exact Samsung `CallDetails` parcel layout and added the exact matching `responseCallList()` + `startLceService()` to [`SamsungSPRDRIL.java`](../ril/telephony/java/com/android/internal/telephony/SamsungSPRDRIL.java).
- **Camera Video Recording & Hardware OMX Video Codecs:** Added open-source [`libstagefrighthw`](../libstagefrighthw/) (`SprdOMXPlugin`, `SprdOMXComponent`, `SprdSimpleOMXComponent`, `MemoryHeapIon.h`) and exposed `libmemoryheapion` as `BUILD_PREBUILT` in the vendor repo so `OMX.sprd.*` hardware H.264/MPEG4/VP8 encoders and decoders activate instead of falling back to software codecs.
- **Wi-Fi Hotspot (`hostapd`):** Added `BOARD_HOSTAPD_DRIVER := NL80211` and `HOSTAPD_VERSION := VER_2_1_DEVEL` in [`BoardConfig.mk`](../BoardConfig.mk) so `/system/bin/hostapd` builds and ships.
- **GPS / GNSS HAL Compatibility Stack:** Built [`libshims/shim_gps.c`](../libshims/shim_gps.c) (ICU 55→56 bridge for `gps.default.so`) and [`gps/gps_wrapper.c`](../gps/gps_wrapper.c) (`gps.sc8830.so`, adapting Nougat's 48-byte `GpsCallbacks` struct to stock Harrier HAL's 40-byte requirement).
- **Open-Source Power HAL (`power.sc8830`):** Added bug-fixed [`power/power_sc8830.c`](../power/power_sc8830.c) supporting `interactive` governor `boostpulse`, `io_is_busy` on screen state transitions, and LineageOS Power Save / Balanced / Performance profiles.
- **Zero Boot Crashes:** Disabled unused factory `engpc` auto-launch (`persist.sys.engpc.disable=1` in [`system.prop`](../system.prop)), verified clean `logcat -b crash`.
- **Silenced Kernel `dmesg` Spam:** Pushed kernel commits `75d100ec` (`sc2331` default `g_dbg=0`) and `9ab43d60` (`sdiodev` demoting routine Marlin wakeup/sleep logs from `pr_err` to `pr_debug`).
- **SELinux Policy & Labeling Fixes:** Fixed the `BOARD_SEPOLICY_DIRS += $(LOCAL_PATH)/sepolicy` late-expansion bug (which had prevented device `file_contexts` and `.te` rules from compiling), aligned block device labels to `SM-J106H` PIT partitions (`CACHE=p25`, `SYSTEM=p26`, `userdata=p28`), and cleaned `sepolicy/*.te` rules for zero `neverallow` errors.
