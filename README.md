# Pocket-Core website

Minimal responsive static site for Synido Scale Pocket / Pocket-Core V1.0 GOLD (A15 R2).
No build dependencies. In GitHub Settings → Pages select **Deploy from a branch**, **main**, **/ (root)**, then Save.

## Demo

The Web Audio demo uses synthetic breaks and approximates the A9 controls. It is not a native ESP32 emulator or a port of its DSP. No factory samples are distributed. Verify playback and touch controls on Android/iOS and desktop before announcement.

## V1.0 GOLD reference — A15 R2

Author-tested on hardware after updating from A14, including an extended live jam without reported problems. Exact firmware source commit: 62f6912dbd4cebcfd69675c31510317009675999. App SHA-256: a68a2aa96a8436317259194633870d988b6e3e41ad0cb12daea71e78461fefcc; 664656 bytes. The public universal stock installer and embedded audio redistribution clearance are not yet verified. The older A9 tester installer is not the V1.0 GOLD download.

## Historical A9 release gate (same safety principles apply to A15 R2)

Reference source commit: 3b0e6225f8b9e0d4c33e0baaae8a5c3cf380a2b2 (A9, author-tested).
CI artifact POCKET-CORE-A9-CANDIDATE is not the final installer. Never expose it as a directly flashable public package.

1. Retrieve the exact tested POCKET_CORE_A9_INSTALL.zip; audit its installer and BOOT instructions, preflight, encrypted app write, backup, readback and rollback. Do not change eFuses, bootloader or partition table, or erase flash.
2. Confirm stock recovery for the supported hardware and verify the exact package on physical hardware. Include a GPL-3.0 corresponding-source distribution, attribution and notices, and clearance for every embedded audio asset.
3. Upload the reviewed ZIP to firmware/POCKET_CORE_A9_INSTALL.zip with a binary-aware Git client. Compute the exact SHA-256 and byte count from this ZIP.
4. Only then change release.json: approved=true, validation="hardware-tested-recovery-verified", sha256=the actual SHA-256, bytes=actual byte length, notices=true. Update public release copy and add the exact audited installation/rollback commands. The site verifies size and SHA-256 before download; it never flashes hardware. A hash is an integrity check, not a signature.
5. Test the HTTPS download, invalid hash, disabled checklist, free download without a donation, and recovery instructions.

Counters use Abacus and may be temporarily unavailable. The donation dialog is shown only when the release gate is open. Donations are entirely optional.

Official hardware: https://www.synido.com/en-eu/collections/midi-keyboard/products/scale-pocket-portable-mini-piano-midi-controller-learn-scales-play-music
Inspiration: https://getectocore.com/ and https://github.com/schollz/_core
