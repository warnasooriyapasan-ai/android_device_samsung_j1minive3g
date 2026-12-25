# Samsung Galaxy J1 Mini Prime (`SM-J106H` / `j1minive3g`) — TWRP Device Tree

Hardware specifications verified directly against a live `SM-J106H` (`J106HDDS0AQH1`, Android 6.0.1):

| Component | Spec |
| --- | --- |
| Model / Codename | `SM-J106H` / `j1minive3g` (`j1minive3gjv`) |
| SoC / Platform | Spreadtrum `sc8830` / board `SC7727SE` (ARMv7 Cortex-A7, 32-bit) |
| GPU | Mali-400 MP |
| Display | `480x800` (`240 dpi`, `portrait_hdpi`) |
| RAM | 1 GB (`984 MB` usable) |
| Kernel | Linux `3.10.65` (`warnasooriyapasan-ai/android_kernel_samsung_j1minive3g`, `j1minive3g-dt_defconfig`) |
| Wi-Fi / BT | Spreadtrum SC2331 (Marlin) |

## Cloud Build
This repository includes a GitHub Actions workflow (`.github/workflows/build-twrp.yml`) that:
1. Compiles `zImage` and DTBs from `warnasooriyapasan-ai/android_kernel_samsung_j1minive3g` with `arm-eabi-4.8`.
2. Packs Spreadtrum `dt.img` using `dtbtool/dtbtool.c`.
3. Syncs `minimal-manifest-twrp` (`twrp-7.1`) and builds `recovery.img` + Odin/Heimdall `recovery.tar` with `SEANDROIDENFORCE`.
