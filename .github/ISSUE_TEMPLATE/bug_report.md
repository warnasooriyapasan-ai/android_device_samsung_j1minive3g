---
name: Bug report
about: Report a hardware bug, crash, or error on SM-J106H (j1minive3g)
title: "[Bug] "
labels: bug
assignees: warnasooriyapasan-ai
---

## ROM & Device Information
- **Device Model:** SM-J106H (or specify variant)
- **ROM Release Version:** e.g., `v0.2.0-beta.1`
- **Flash Method:** Clean flash / Dirty flash
- **Any Extra Mods Installed?** (e.g., GApps, root — note: stock ROM is tested bloat-free)

## Describe the Bug
A clear description of what went wrong.

## Steps to Reproduce
1. Go to '...'
2. Tap on '...'
3. Observe error / crash

## Expected Behavior
What should happen instead.

## Logs (Very Helpful!)
If you can connect the phone via ADB, attach logs right after reproducing the issue:
```bash
adb logcat -b main -b radio -b crash -d > logcat.txt
adb shell dmesg > dmesg.txt
```
*(Attach `logcat.txt` / `dmesg.txt` or paste the relevant error lines below.)*
