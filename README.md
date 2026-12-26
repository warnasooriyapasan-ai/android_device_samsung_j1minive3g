# Samsung Galaxy J1 Mini Prime (`SM-J106H` / `j1minive3g`) — LineageOS 14.1 (`cm-14.1`) Device Tree

**Current Release:** `v0.1.0-alpha.3` (Wi-Fi, HTTPS, Flashlight & Mic Stability Alpha — Android 7.1.2 / LineageOS 14.1)

Bringup device tree for the **Samsung Galaxy J1 Mini Prime (`SM-J106H`, `j1minive3g` / `j1minive3gjv`)**, reverse-engineered from verified live hardware dumps and stock `J106HDDS0AQH1` (Android 6.0.1) `boot.img` & `/system` extraction.

## Verified Hardware Specs
| Component | Spec |
| --- | --- |
| Model / Codename | `SM-J106H` / `j1minive3g` (`j1minive3gjv`) |
| SoC / Board | Spreadtrum `sc8830` / `SC7727SE` (ARMv7 Cortex-A7, 32-bit) |
| GPU | Mali-400 MP (`libGLES_mali.so` + built-in `CONFIG_MALI400=y`) |
| Display | `480x800` @ `240 dpi` (`ktd2801-bl` backlight) |
| RAM / Storage | `1 GB` RAM / `8 GB` eMMC (`sdio_emmc/by-name/*`) |
| Wi-Fi / BT | Spreadtrum Marlin SC2331 (`CONFIG_SC2331=m` `sprdwl.ko`, `download`, `wcnd`) |
| Telephony | Dual-SIM Spreadtrum WCDMA (`libreference-ril_sp.so`, `rild`, `modemd`, `modem_control`) |
| Kernel | Linux `3.10.65` (`warnasooriyapasan-ai/android_kernel_samsung_j1minive3g`, `APIE_MEA`) |

## `v0.1.0-alpha.3` Status (Live-Tested on `SM-J106H`)
### Working
- Boots cleanly to LineageOS 14.1 Setup Wizard & Trebuchet launcher (`boot_completed=1`)
- Display (`480x800 @ 240 dpi`) + Mali-400 hardware rendering (`SurfaceFlinger` + `libion`)
- Touchscreen + **Home (`172`), Back (`158`), Recents (`254`)** buttons (`sci-keypad.kl` + `sec_touchscreen.kl`)
- **Brightness slider** (open-source `liblight/lights.c` → `/sys/class/backlight/panel/brightness`)
- **Built-in Speaker Audio, Ringtones & Microphone** (`audio.primary.sc8830.so` + fixed `libsecaudioinfo` `GetAudioDataPath` shim + SC8830 audio libs)
- **Bluetooth + A2DP Audio** (`download` + `wcnd` + `bluetooth.default.so` + `audio.a2dp.default.so`)
- **Wi-Fi + Full HTTPS / Internet** (`sprdwl.ko` via `CONFIG_SC2331=m`, clean AOSP `wpa_supplicant` configs, `init.wifi.rc` IPv6 RA workaround for `SC2331` `NUD_FAILED`, and `lineage.mk` `BOOTCLASSPATH` fix so `core-oj.jar` precedes `telephony-ext.jar` preventing `boot*.art` `ArtMethod` corruption & `system_server`/browser/app HTTPS `SIGSEGV`)
- **Camera + Snap App Icon** (`camera.sc8830.so` + `libface_finder` shim)
- **Flashlight LED** (`cameraserver:system` `0666` on `/sys/class/camera/flash/rear_torch_flash` & `rear_flash`)
- USB Charging & ADB
- Block-based OTA flashing in TWRP 3.2.1-0 (no Error 7 `lsetfilecon` failures)

### Untested / Remaining
- **Cellular / SIM:** Untested yet (dual `rild` + `modemd` running)

## Companion Repositories
- **Kernel:** `warnasooriyapasan-ai/android_kernel_samsung_j1minive3g` (`APIE_MEA`, tag `v0.1.0-alpha.3`)
- **Vendor Blobs:** `warnasooriyapasan-ai/proprietary_vendor_samsung_j1minive3g` (`cm-14.1`, tag `v0.1.0-alpha.3`)
- **Local Manifest:** `local_manifests/j1minive3g.xml`

## Cloud Build (GitHub Actions)
Go to **Actions → Build LineageOS 14.1 for SM-J106H (j1minive3g) → Run workflow** and choose:
- `bootimage` — fast bringup check (verifies kernel, `sprdwl.ko`, Spreadtrum `dt.img`, ramdisk, v29 SEPolicy, `SEANDROIDENFORCE`).
- `bacon` — full flashable `lineage-14.1-*-UNOFFICIAL-v0.1.0-alpha.3-j1minive3g.zip` (auto-published to GitHub Releases).
