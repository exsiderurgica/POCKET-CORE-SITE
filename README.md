# Pocket-Core website

Minimal responsive static site for Synido Scale Pocket / Pocket-Core V1.0 GOLD (A21).
No build dependencies. In GitHub Settings → Pages select **Deploy from a branch**, **main**, **/ (root)**, then Save.

## Demo

The Web Audio demo uses synthetic breaks and approximates the A9 controls. It is not a native ESP32 emulator or a port of its DSP. No factory samples are distributed. Verify playback and touch controls on Android/iOS and desktop before announcement.

## V1.0 GOLD reference — A21

Author-tested A21 GOLD on hardware, 14 December 2026. Exact firmware source commit: 2fcbde6c1a4dfe3c56c934850e106b5747d82ad8; CI build #46 passed. Seven acoustic breaks, three new loops, Funky Drummer removed, +4 dB fixed sample gain. A20 phase-locked cues, ordered arp and rhythmic motifs retained. Quick Update R2 verified by the author for the development upgrade. Public stock installer and redistribution clearance still pending. See [A21 source overlay and reconstruction](source/a21-gold/README.md).

## Previous V1.0 GOLD reference — A19

Author-tested A19 GOLD on hardware, 13 December 2026. Exact firmware source commit: 8d2fb5491652b265c39f3e762bb0941a5cc12efd. App SHA-256: f8ac24c36f8d2526523988a84bc84168bccf06c03344e756c53b9476e6a66c2c; 665376 bytes. See [A19 source and reconstruction instructions](source/a19-gold/README.md). Public universal stock installer and embedded audio redistribution clearance are not yet verified. Quick Update is not yet implemented. The older A9 tester installer is not the A19 GOLD download.

## Historical A9 release gate (same safety principles apply to A19)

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
