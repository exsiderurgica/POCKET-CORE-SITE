# EXS-POCKET-AMEN
Native A1 — experimental ESP32-S3 USB Audio prototype. Not flashable yet.
Synthetic demo, not Ectocore factory samples. The original renderer, effects, controls and full sample bank are not yet integrated.
Run python3 tools/make_demo.py main/demo.adpcm, then bash tests/run.sh. For ESP-IDF 5.4.2, idf.py set-target esp32s3 && idf.py build.
CI builds app only as a candidate. Do not flash any generated bootloader or partition table. B1R must remain intact; a verified rollback plan covering all changed sectors is required before installation. No eFuse changes.
GPL-3.0; see COPYING and ATTRIBUTION.txt.

## A2 controls development branch
Logical control layer integrated into the USB renderer. Physical matrix/ADC/LED pins remain unverified; no GPIO probing or hardware control is enabled. This branch is build-only, NOT a flash recommendation. See docs/CONTROLS.md. The A1 release reference is commit cac995583f84c4a4740b3f287b066f578baaef8f.
