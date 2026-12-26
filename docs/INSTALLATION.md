# Installation Guide — LineageOS 14.1 (`SM-J106H` / `j1minive3g`)

> **⚠️ Disclaimer:** Flashing custom recoveries and ROMs carries inherent risk. Always back up your personal data and critical device partitions (`EFS`, `PRODNV`, `WFIXNV1/2`) before flashing. Neither `@warnasooriyapasan-ai` nor contributors are responsible for bricked devices or lost data.

---

## Prerequisites

1. **Device:** Samsung Galaxy J1 Mini Prime (**`SM-J106H`** only — verify under *Settings → About device*).
2. **Unlocked OEM Bootloader:**
   - Enable **Developer Options** (*Settings → About device → tap Build number 7 times*).
   - Enable **OEM unlocking** and **USB debugging**.
3. **Custom Recovery (Tested & Working):** Download [`twrp-3.2.1-0-j1minive3g.img`](https://github.com/warnasooriyapasan-ai/android_device_samsung_j1minive3g/releases/download/v0.2.0-beta.1/twrp-3.2.1-0-j1minive3g.img) ([MD5](https://github.com/warnasooriyapasan-ai/android_device_samsung_j1minive3g/releases/download/v0.2.0-beta.1/twrp-3.2.1-0-j1minive3g.img.md5sum)) directly from our Releases page.
4. **PC Flashing Tool:** [Heimdall](https://github.com/Benjamin-Dobell/Heimdall) (Linux/macOS/Windows) or Samsung Odin (Windows).
5. **Latest ROM Zip:** Download `lineage-14.1-*-UNOFFICIAL-v0.2.0-beta.1-j1minive3g.zip` (and optional `.md5sum`) from the **[GitHub Releases page](https://github.com/warnasooriyapasan-ai/android_device_samsung_j1minive3g/releases)**.

---

## Step 1 — Flash TWRP Recovery (First Time Only)

1. Power off the phone completely.
2. Boot into **Download Mode**: hold **Volume Down + Home + Power**, then press **Volume Up** to confirm.
3. Connect via USB and flash TWRP to the `RECOVERY` partition:
   ```bash
   heimdall flash --RECOVERY twrp-3.2.1-0-j1minive3g.img --no-reboot
   ```
   *(If using Odin on Windows, uncheck **Auto Reboot** before flashing so stock ROM does not overwrite TWRP on boot.)*
4. **Immediately** boot into TWRP by holding **Volume Up + Home + Power** until the TWRP splash screen appears.

---

## Step 2 — Back Up Critical Modem/IMEI Partitions (Strongly Recommended!)

Before wiping anything, take a backup in TWRP (**Backup → select EFS, Boot**) and copy the backup safely to your PC. **Never share your `efs` or `nv` backups publicly** — they contain your unique IMEI and MAC addresses.

---

## Step 3 — Clean Flash LineageOS 14.1

1. Copy the downloaded `lineage-14.1-*-UNOFFICIAL-v0.2.0-beta.1-j1minive3g.zip` to your phone's Internal Storage or MicroSD card.
2. Boot into **TWRP**.
3. Go to **Wipe → Advanced Wipe** and select:
   - `Dalvik / ART Cache`
   - `System`
   - `Data`
   - `Cache`
   *(Swipe to wipe. Do **not** wipe Internal Storage or MicroSD unless you want to erase your files.)*
4. Go back to the main menu → **Install** → select `lineage-14.1-*-UNOFFICIAL-v0.2.0-beta.1-j1minive3g.zip` → **Swipe to confirm Flash**.
5. Wait for flashing to complete (`done`), then tap **Reboot System**.
6. First boot takes **2–4 minutes** while ART optimizes system apps. Subsequent boots take ~35–45 seconds.

---

## Optional — Updating From an Earlier Alpha/Beta Build

If upgrading from a previous `v0.1.0-alpha.*` build, a **clean flash** (wiping `System`, `Data`, `Cache`, `Dalvik`) is **strongly recommended** for `v0.2.0-beta.1` so the updated SELinux `file_contexts`, `SamsungSPRDRIL` telephony database, and `libstagefrighthw` OMX caches initialize cleanly.

---

## Optional — Full GPS Satellite Lock (Harrier ASIC Firmware)

The Nougat GPS HAL compatibility stack (`libgps_shim` + `gps.sc8830`) is already included in `v0.2.0-beta.1`. To enable full Harrier GNSS cold-start satellite lock, extract these two firmware files from your own stock `SM-J106H` firmware (`system.img/etc/`) and copy them to `/system/etc/` (`chmod 0644`):
- `/system/etc/HARRIER_ASIC_PATCH_RAM_IMAGE.bin`
- `/system/etc/HARRIER_ASIC_PATCH_LPRAM_IMAGE.bin`

---

## Troubleshooting

- **Stuck on Samsung splash after flashing TWRP:** Make sure you used `--no-reboot` and immediately booted into Recovery (`Vol Up + Home + Power`) so stock ROM doesn't replace TWRP.
- **Need to report a bug?** Collect logs via ADB and open a [GitHub Issue](https://github.com/warnasooriyapasan-ai/android_device_samsung_j1minive3g/issues/new/choose):
  ```bash
  adb logcat -b main -b radio -b crash -d > logcat.txt
  adb shell dmesg > dmesg.txt
  ```
