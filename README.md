# Samsung Galaxy J1 Mini Prime (`SM-J106H` / `j1minive3g`) — LineageOS 14.1 (`cm-14.1`) Device Tree

**Current Release:** `v0.2.0-beta.1` (Daily-Driver Hardware & Stability Beta — Android 7.1.2 / LineageOS 14.1)

Clean, bloat-free LineageOS 14.1 device tree for the **Samsung Galaxy J1 Mini Prime (`SM-J106H`, `j1minive3g` / `j1minive3gjv`)**, reverse-engineered from verified live hardware dumps and stock `J106HDDS0AQH1` (Android 6.0.1) extraction.

## Verified Hardware Specs
| Component | Spec |
| --- | --- |
| Model / Codename | `SM-J106H` / `j1minive3g` (`j1minive3gjv`) |
| SoC / Board | Spreadtrum `sc8830` / `SC7727SE` (ARMv7 Cortex-A7, 32-bit) |
| GPU | Mali-400 MP (`libGLES_mali.so` + built-in `CONFIG_MALI400=y`) |
| Display | `480x800` @ `240 dpi` (`ktd2801-bl` backlight) |
| RAM / Storage | `1 GB` RAM / `8 GB` eMMC (`sdio_emmc/by-name/*`) + MicroSD (`mmc1`) |
| Wi-Fi / BT | Spreadtrum Marlin SC2331 (`CONFIG_SC2331=m` `sprdwl.ko`, `download`, `wcnd`) |
| Sensors | Bosch `BMA254` Accelerometer (auto-rotate) |
| GPS | Samsung LSI Harrier GNSS (`/dev/ttyS2`, `gps.sc8830` wrapper + `libgps_shim`) |
| Telephony | Dual-SIM Spreadtrum WCDMA (`SamsungSPRDRIL`, `libreference-ril_sp.so`, `rild`, `modemd`) |
| Kernel | Linux `3.10.65` (`warnasooriyapasan-ai/android_kernel_samsung_j1minive3g`, `APIE_MEA`) |

## `v0.2.0-beta.1` Highlights (Tier 1 & Tier 2 Complete)
### Working & Verified
- **Display & Graphics:** `480x800 @ 240 dpi` + Mali-400 hardware rendering (`SurfaceFlinger` + `libion`)
- **Touchscreen, Buttons & Brightness:** Home (`172`), Back (`158`), Recents (`254`), open-source `lights.sc8830` brightness slider
- **Audio & Mic:** Built-in speaker, earpiece, ringtones, Bluetooth A2DP, microphone (`audio.primary.sc8830` + fixed `libsecaudioinfo` `GetAudioDataPath` shim)
- **Wi-Fi, HTTPS & Hotspot:** `sprdwl.ko`, IPv6 RA workaround, `BOOTCLASSPATH` `ArtMethod` fix (full browser/app HTTPS stability), and `BOARD_HOSTAPD_DRIVER := NL80211` for `/system/bin/hostapd` Wi-Fi Hotspot
- **Dual-SIM Telephony:** DSDS (`persist.radio.multisim.config=dsds`), `ro.telephony.ril_class=SamsungSPRDRIL` with stock `libril.so`-matched `dial()` and `responseCallList()` (`CallDetails` parcel layout), USSD, carrier registration, and APNs
- **Storage & USB MTP:** MicroSD portable & adoptable storage + USB OTG (`fstab.sc8830` wildcard paths), native AOSP `/dev/mtp_usb` PC file transfer (`CONFIG_USB_ANDROID_SAMSUNG_MTP=n`), USB charging & ADB
- **Camera, Flashlight & Hardware Video Codecs:** Front/rear camera, Snap app icon, rear LED torch, and open-source `libstagefrighthw` (`SprdOMXPlugin` + `SprdSimpleOMXComponent`) enabling `OMX.sprd.*` hardware H.264/MPEG4/VP8 decode & camera video recording
- **Sensors:** Bosch `BMA254` Accelerometer & auto-rotate
- **Power HAL & Boot Cleanliness:** Open-source `power.sc8830` (`interactive` governor `boostpulse`, `io_is_busy`, Power Save/Balanced/Performance profiles), `persist.sys.engpc.disable=1` (zero boot crashes), silenced kernel `SC2331`/`SDIOTRAN` `dmesg` spam
- **SELinux:** Fixed `BOARD_SEPOLICY_DIRS` late expansion bug, updated `SM-J106H` PIT partition labels (`CACHE=mmcblk0p25`, `SYSTEM=mmcblk0p26`, `userdata=mmcblk0p28`), and cleaned `sepolicy/*.te` rules

### Notes
- **GPS Satellite Lock:** The full Nougat GPS HAL compatibility stack (`libgps_shim` ICU 55→56 + `gps.sc8830` 40-byte `GpsCallbacks` wrapper) is built in and initializes the Harrier HAL cleanly; full cold-start satellite lock additionally requires placing the two stock Harrier ASIC firmware binaries (`/system/etc/HARRIER_ASIC_PATCH_RAM_IMAGE.bin` and `/system/etc/HARRIER_ASIC_PATCH_LPRAM_IMAGE.bin` from any stock `SM-J106H` firmware) on `/system/etc/`.

## Companion Repositories
- **Kernel:** `warnasooriyapasan-ai/android_kernel_samsung_j1minive3g` (`APIE_MEA`, tag `v0.2.0-beta.1`)
- **Vendor Blobs:** `warnasooriyapasan-ai/proprietary_vendor_samsung_j1minive3g` (`cm-14.1`, tag `v0.2.0-beta.1`)
- **Local Manifest:** `local_manifests/j1minive3g.xml`

## Cloud Build (GitHub Actions)
Go to **Actions → Build LineageOS 14.1 for SM-J106H (j1minive3g) → Run workflow** and choose:
- `bootimage` — fast bringup check (verifies kernel, `sprdwl.ko`, Spreadtrum `dt.img`, ramdisk, v29 SEPolicy, `SEANDROIDENFORCE`).
- `bacon` — full flashable `lineage-14.1-*-UNOFFICIAL-v0.2.0-beta.1-j1minive3g.zip` (auto-published to GitHub Releases).
