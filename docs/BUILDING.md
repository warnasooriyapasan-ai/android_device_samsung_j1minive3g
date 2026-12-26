# Cloud Building Guide (GitHub Actions)

You do **not** need a high-spec PC or 150 GB of local storage to build LineageOS 14.1 for `SM-J106H`. This repository includes a complete GitHub Actions workflow ([`.github/workflows/build-lineage-14.1.yml`](../.github/workflows/build-lineage-14.1.yml)) that syncs, patches, compiles, packages, and publishes flashable ROM zips directly in the cloud.

---

## Architecture Overview

The build pulls all required repositories using [`local_manifests/j1minive3g.xml`](../local_manifests/j1minive3g.xml):

```xml
<manifest>
  <project name="warnasooriyapasan-ai/android_device_samsung_j1minive3g" path="device/samsung/j1minive3g" remote="github" revision="cm-14.1" />
  <project name="warnasooriyapasan-ai/android_kernel_samsung_j1minive3g" path="kernel/samsung/j1minive3g" remote="github" revision="APIE_MEA" />
  <project name="warnasooriyapasan-ai/proprietary_vendor_samsung_j1minive3g" path="vendor/samsung/j1minive3g" remote="github" revision="cm-14.1" />
  <project name="LineageOS/android_hardware_samsung" path="hardware/samsung" remote="github" revision="cm-14.1" />
</manifest>
```

---

## How to Trigger a Cloud Build

1. Fork or open this repository on GitHub.
2. Go to **Actions → Build LineageOS 14.1 for SM-J106H (j1minive3g) → Run workflow**.
3. Select the **`cm-14.1`** branch and choose your **`build_target`**:
   - **`bootimage`** — Fast (~15–20 min) bringup verification: compiles Linux `3.10.65`, `sprdwl.ko`, Spreadtrum `dt.img`, ramdisk, SEPolicy, and `SEANDROIDENFORCE`-signed `boot.img`.
   - **`bacon`** — Full (~45–75 min with `ccache`) flashable LineageOS 14.1 ROM zip (`lineage-14.1-*-UNOFFICIAL-<version>-j1minive3g.zip`) + `.md5sum` + `boot.img`.
4. When a **`bacon`** build completes, the workflow automatically creates/updates the matching GitHub Release using `TARGET_UNOFFICIAL_BUILD_ID` from [`lineage.mk`](../lineage.mk).

---

## Key Build Pipeline Steps (Automated in CI)

1. **Runner Disk Cleanup:** Frees ~30+ GB on `ubuntu-22.04` runners so the full Android 7.1.2 source + `out/` tree fits comfortably.
2. **Shallow Repo Sync + Selective Git LFS:** Syncs `LineageOS/android` (`cm-14.1`) with `--depth=1` and pulls only ARM WebView LFS objects.
3. **Spreadtrum Platform Patches:** Applies [`patches/apply_sprd-diff.sh`](../patches/apply_sprd-diff.sh) cleanly over AOSP/LineageOS frameworks & hardware.
4. **Prebuilt Toolchain & `ccache`:** Uses `arm-eabi-4.8` for kernel builds and a 4 GB GitHub Actions cache for fast incremental rebuilds.
5. **Jack Server Race Mitigation:** Pre-builds `org.cyanogenmod.platform-res` before starting the full `bacon` target.
6. **Custom `boot.img` Packaging:** [`bootimg.mk`](../bootimg.mk) runs `dtbToolLineage` on `arch/arm/boot/dts/`, downgrades SEPolicy when needed via [`tools/sepol_v29.c`](../tools/sepol_v29.c), and appends Samsung's 16-byte `SEANDROIDENFORCE` signature.

---

## Versioning Convention

To cut a new release version:
1. Update `TARGET_UNOFFICIAL_BUILD_ID` in [`lineage.mk`](../lineage.mk) (e.g., `v0.2.0-beta.2`).
2. Tag `device`, `kernel`, and `vendor` repositories with the matching tag.
3. Run the `bacon` workflow — the finished ROM zip will automatically publish under that release tag.
