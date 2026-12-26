<div align="center">

# LineageOS 14.1 Custom ROM for Samsung Galaxy J1 Mini Prime (`SM-J106H`)

[![Release](https://img.shields.io/badge/Release-v0.2.0--beta.1-2ea44f?style=for-the-badge)](https://github.com/warnasooriyapasan-ai/android_device_samsung_j1minive3g/releases/tag/v0.2.0-beta.1)
[![Android](https://img.shields.io/badge/Android-7.1.2_Nougat-3DDC84?style=for-the-badge&logo=android&logoColor=white)](https://github.com/LineageOS/android/tree/cm-14.1)
[![Kernel](https://img.shields.io/badge/Kernel-Linux_3.10.65-blue?style=for-the-badge&logo=linux&logoColor=white)](https://github.com/warnasooriyapasan-ai/android_kernel_samsung_j1minive3g)
[![Built With](https://img.shields.io/badge/Engineered_by-Antigravity_(Google_DeepMind)-4285F4?style=for-the-badge)](https://deepmind.google)

**A clean, bloat-free LineageOS 14.1 (`cm-14.1`, Android 7.1.2 Nougat) custom ROM, verified TWRP 3.2.1-0 recovery, and open-source device tree for the Samsung Galaxy J1 Mini Prime / Galaxy J1 Mini VE (`SM-J106H` / `j1minive3g` / `j1minive3gjv`, Spreadtrum `SC8830`).** Reverse-engineered from scratch on real hardware and built automatically in the cloud via GitHub Actions.

[Download Latest Beta (`v0.2.0-beta.1`)](https://github.com/warnasooriyapasan-ai/android_device_samsung_j1minive3g/releases/tag/v0.2.0-beta.1) •
[Download Working TWRP (`3.2.1-0`)](https://github.com/warnasooriyapasan-ai/android_device_samsung_j1minive3g/releases/download/v0.2.0-beta.1/twrp-3.2.1-0-j1minive3g.img) •
[Installation Guide](docs/INSTALLATION.md) •
[Development Journey](docs/JOURNEY.md) •
[Cloud Build Guide](docs/BUILDING.md) •
[Report a Bug](https://github.com/warnasooriyapasan-ai/android_device_samsung_j1minive3g/issues/new/choose)

</div>

---

## Screenshots

Captured directly from a real **Samsung Galaxy J1 Mini Prime (`SM-J106H`)** running our LineageOS 14.1 build:

| Home Screen | Quick Settings | Settings | About Phone | Storage & MicroSD |
| :---: | :---: | :---: | :---: | :---: |
| ![Home Screen](docs/screenshots/01_homescreen.png) | ![Quick Settings](docs/screenshots/02_quick_settings.png) | ![Settings](docs/screenshots/03_settings.png) | ![About Phone](docs/screenshots/04_about_phone.png) | ![Storage & SD Card](docs/screenshots/05_storage.png) |

---

## Device Specifications

| Component | Verified Hardware Specification |
| :--- | :--- |
| **Model / Codename** | Samsung Galaxy J1 Mini Prime — `SM-J106H` (`j1minive3g` / `j1minive3gjv`) |
| **SoC / Platform** | Spreadtrum `SC7727SE` (`sc8830`), Quad-Core ARMv7 Cortex-A7 (32-bit) |
| **GPU** | ARM Mali-400 MP (`libGLES_mali.so`, built-in `CONFIG_MALI400=y`) |
| **Display** | `480 × 800` @ `240 dpi` (`ktd2801-bl` LED backlight) |
| **Memory & Storage** | `1 GB` RAM / `8 GB` eMMC (`sdio_emmc`) + MicroSD (`mmc1`) + USB OTG |
| **Wi-Fi & Bluetooth** | Spreadtrum Marlin `SC2331` (`sprdwl.ko`, `download`, `wcnd`) |
| **Telephony** | Dual-SIM Spreadtrum WCDMA/GSM (`SamsungSPRDRIL`, `rild`, `modemd`) |
| **Camera & Flash** | Rear 5 MP + Front VGA (`camera.sc8830.so`) + Rear LED Torch |
| **Sensors** | Bosch `BMA254` 3-Axis Accelerometer |
| **GPS** | Samsung LSI Harrier GNSS (`/dev/ttyS2`) |
| **Kernel** | Linux `3.10.65` ([`android_kernel_samsung_j1minive3g`](https://github.com/warnasooriyapasan-ai/android_kernel_samsung_j1minive3g), branch `APIE_MEA`) |

---

## Hardware Status (`v0.2.0-beta.1`)

| Feature | Status | Implementation / Notes |
| :--- | :---: | :--- |
| **Display & Mali-400 GPU** | ✅ Working | Smooth 60 FPS UI, `SurfaceFlinger` + `libion` |
| **Touchscreen & Hardware Keys** | ✅ Working | Home (`172`), Back (`158`), Recents (`254`) via `sci-keypad.kl` & `sec_touchscreen.kl` |
| **Brightness Slider** | ✅ Working | Open-source [`lights.sc8830`](liblight/lights.c) → `/sys/class/backlight/panel/brightness` |
| **Speaker, Earpiece, Mic & Ringtones** | ✅ Working | `audio.primary.sc8830` + fixed [`libsecaudioinfo`](libshims/shim_secaudioinfo.c) shim |
| **Bluetooth & A2DP Audio** | ✅ Working | `download` + `wcnd` + `bluetooth.default` + `audio.a2dp.default` |
| **Wi-Fi & Full HTTPS / Apps** | ✅ Working | `sprdwl.ko` + IPv6 RA fix + `BOOTCLASSPATH` `ArtMethod` fix (zero drops or reboots) |
| **Wi-Fi Hotspot & USB Tethering** | ✅ Working | `/system/bin/hostapd` (`NL80211`) + kernel `f_rndis` |
| **Dual-SIM, USSD & Voice Calls** | ✅ Working | DSDS enabled + [`SamsungSPRDRIL`](ril/telephony/java/com/android/internal/telephony/SamsungSPRDRIL.java) matched to stock `libril.so` |
| **Camera (Front/Rear) & Flashlight** | ✅ Working | `camera.sc8830` + Snap app + LED torch permissions |
| **Video Recording & HW Codecs** | ✅ Working | Open-source [`libstagefrighthw`](libstagefrighthw/) enabling `OMX.sprd.*` H.264/MPEG4/VP8 |
| **MicroSD (Portable & Adoptable)** | ✅ Working | Wildcard `voldmanaged=sdcard1:auto,encryptable=userdata` in [`fstab.sc8830`](rootdir/etc/fstab.sc8830) |
| **PC USB File Transfer (MTP)** | ✅ Working | Native AOSP `/dev/mtp_usb` (`CONFIG_USB_ANDROID_SAMSUNG_MTP=n`) |
| **Accelerometer & Auto-Rotate** | ✅ Working | Bosch `BMA254` sensor HAL live-verified |
| **Power HAL & Profiles** | ✅ Working | Open-source [`power.sc8830`](power/power_sc8830.c) (`interactive` governor + Power Save / Balanced / Performance) |
| **Clean Boot & Quiet Kernel Logs** | ✅ Working | Zero boot crashes (`persist.sys.engpc.disable=1`), `SC2331`/`SDIOTRAN` `dmesg` spam silenced |
| **GPS / GNSS HAL** | ⚠️ Partial | Full Nougat compatibility stack built in ([`libgps_shim`](libshims/shim_gps.c) + [`gps.sc8830`](gps/gps_wrapper.c)); satellite lock requires copying two stock Harrier firmware blobs (`HARRIER_ASIC_PATCH_RAM_IMAGE.bin` & `HARRIER_ASIC_PATCH_LPRAM_IMAGE.bin`) into `/system/etc/` |
| **SELinux** | ℹ️ Permissive | Device `file_contexts` & `.te` rules compiled and PIT-aligned (`CACHE=p25`, `SYSTEM=p26`, `userdata=p28`); enforcing audit in progress |

> **Bloat-Free Philosophy:** This ROM intentionally stays pure LineageOS 14.1 — no bundled GApps, root/Magisk, or proprietary Samsung bloatware.

---

## Project Repositories

| Repository | Branch | Purpose |
| :--- | :--- | :--- |
| [`android_device_samsung_j1minive3g`](https://github.com/warnasooriyapasan-ai/android_device_samsung_j1minive3g) | `cm-14.1` | Device tree, open-source HALs, shims, SEPolicy, GitHub Actions CI & Releases |
| [`android_kernel_samsung_j1minive3g`](https://github.com/warnasooriyapasan-ai/android_kernel_samsung_j1minive3g) | `APIE_MEA` | Linux `3.10.65` kernel (`j1minive3g-dt_defconfig`, `sprdwl.ko`, AOSP MTP, log cleanup) |
| [`proprietary_vendor_samsung_j1minive3g`](https://github.com/warnasooriyapasan-ai/proprietary_vendor_samsung_j1minive3g) | `cm-14.1` | Proprietary hardware blobs extracted from stock `J106HDDS0AQH1` (Android 6.0.1) |

---

## Documentation

- **[Development Journey & Stage Changelog (`docs/JOURNEY.md`)](docs/JOURNEY.md)** — Full history from empty repo to `v0.2.0-beta.1`, documenting what every stage achieved and every root cause solved.
- **[Installation Guide (`docs/INSTALLATION.md`)](docs/INSTALLATION.md)** — Step-by-step TWRP & ROM flashing instructions, mandatory EFS backup steps, and troubleshooting.
- **[Cloud Building Guide (`docs/BUILDING.md`)](docs/BUILDING.md)** — How to build this ROM yourself in GitHub Actions with zero local storage or RAM requirements.

---

## Found a Bug or Need a Fix?

If you run into any error, hardware issue, or crash while using this ROM, please open an issue on GitHub so I can review it and work on a fix:

👉 **[Open a GitHub Issue](https://github.com/warnasooriyapasan-ai/android_device_samsung_j1minive3g/issues/new/choose)**

Please include your ROM version (`v0.2.0-beta.1`), steps to reproduce, and (if possible) a `logcat` / `dmesg` snippet using the provided issue template!

---

## Credits & Attribution

### How This Project Was Built
This entire ROM bringup — from live hardware reverse engineering and kernel compilation to ARM binary disassembly, open-source HAL & shim development, SELinux policy fixes, and automated GitHub Actions cloud builds — was **engineered autonomously by [Antigravity](https://deepmind.google) (Google DeepMind)**.

- **[Antigravity (Google DeepMind)](https://deepmind.google)** — **Autonomous AI Engineer**: Performed all reverse engineering, device tree & manifest creation, kernel configuration & driver patches, C/C++/Java HAL & shim coding (`lights.sc8830`, `power.sc8830`, `gps.sc8830`, `libstagefrighthw`, `libsecaudioinfo`, `libgps_shim`, `SamsungSPRDRIL`), binary disassembly debugging (`boot*.art`, `libril.so`, `gps.default.so`), SELinux cleanup, and GitHub Actions CI/Release automation.
- **[@warnasooriyapasan-ai](https://github.com/warnasooriyapasan-ai)** — **Project Guide & Hardware Tester**: Initiated and guided the project direction, provided the physical `SM-J106H` device over USB, performed all real-world hardware testing, and maintains the GitHub repositories and issue tracker.

### Open-Source Projects & References Used
Massive thanks to the Android & Spreadtrum open-source communities whose work made this port possible:
- **[LineageOS](https://github.com/LineageOS)** & **[Android Open Source Project (AOSP)](https://source.android.com/)** — `cm-14.1` (Android 7.1.2) base OS and `android_hardware_samsung`.
- **[sc8830-Bringup](https://github.com/sc8830-Bringup)** — Reference [`android_device_samsung_scx35-common`](https://github.com/sc8830-Bringup/android_device_samsung_scx35-common) (`cm-14.1`) and [`android_hardware_sprd`](https://github.com/sc8830-Bringup/android_hardware_sprd) (`libstagefrighthw/sc8830` & Power HAL reference).
- **[MocaRafee](https://github.com/MocaRafee)** — Reference [`android_device_j1mini3g`](https://github.com/MocaRafee/android_device_j1mini3g) (`SM-J105H` SC8830 patches, `SamsungSPRDRIL` base, and bringup structure).
- **[TeamButter](https://github.com/TeamButter)** — Reference [`android_device_samsung_sprd-common`](https://github.com/TeamButter/android_device_samsung_sprd-common) (`cm-14.1`).
- **[Samsung Open Source](https://opensource.samsung.com/)** — Stock `SM-J106H` Linux `3.10.65` kernel source (`APIE_MEA`) and proprietary hardware libraries from firmware `J106HDDS0AQH1`.
- **[Team Win Recovery Project (TWRP)](https://twrp.me/)** — Custom recovery (`twrp-3.2.1-0-j1minive3g`) used for live partition backup and flashing.
- **[Mustaavalkosta](https://github.com/Mustaavalkosta/android_prebuilts_gcc_linux-x86_arm_arm-eabi-4.8)** — Prebuilt `arm-eabi-4.8` kernel cross-compiler toolchain used in GitHub Actions.
