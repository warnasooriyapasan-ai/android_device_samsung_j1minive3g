# Samsung Galaxy J1 Mini Prime (`SM-J106H` / `j1minive3g`) — LineageOS 14.1 (`cm-14.1`) Device Tree

Bringup device tree for the **Samsung Galaxy J1 Mini Prime (`SM-J106H`, `j1minive3g` / `j1minive3gjv`)**, built from verified live hardware dumps and stock `J106HDDS0AQH1` (Android 6.0.1) `boot.img` & `/system` extraction.

## Verified Hardware Specs
| Component | Spec |
| --- | --- |
| Model / Codename | `SM-J106H` / `j1minive3g` (`j1minive3gjv`) |
| SoC / Board | Spreadtrum `sc8830` / `SC7727SE` (ARMv7 Cortex-A7, 32-bit) |
| GPU | Mali-400 MP (`libGLES_mali.so` + `mali.ko`) |
| Display | `480x800` @ `240 dpi` |
| RAM / Storage | `1 GB` RAM / `8 GB` eMMC (`sdio_emmc/by-name/*`) |
| Wi-Fi / BT | Spreadtrum Marlin SC2331 (`sprdwl.ko`, `download`, `wcnd`) |
| Telephony | Dual-SIM Spreadtrum WCDMA (`libreference-ril_sp.so`, `rild`, `modemd`, `modem_control`) |
| Kernel | Linux `3.10.65` (`warnasooriyapasan-ai/android_kernel_samsung_j1minive3g`, `APIE_MEA`) |

## Companion Repositories
- **Kernel:** `warnasooriyapasan-ai/android_kernel_samsung_j1minive3g` (`APIE_MEA`)
- **Vendor Blobs (199 extracted stock files):** `warnasooriyapasan-ai/proprietary_vendor_samsung_j1minive3g` (`cm-14.1`)
- **Local Manifest:** `local_manifests/j1minive3g.xml`

## Cloud Build (GitHub Actions)
Go to **Actions → Build LineageOS 14.1 for SM-J106H (j1minive3g) → Run workflow** and choose:
- `bootimage` — fast bringup check (verifies kernel, Spreadtrum `dt.img`, ramdisk, SEPolicy, `SEANDROIDENFORCE`).
- `bacon` — full flashable `lineage-14.1-*-UNOFFICIAL-j1minive3g.zip`.
