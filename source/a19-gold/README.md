# Pocket-Core A19 GOLD

Author-tested on hardware, 13 December 2026. Firmware commit `8d2fb5491652b265c39f3e762bb0941a5cc12efd`; CI build #42 passed. App 665376 bytes, SHA-256 `f8ac24c36f8d2526523988a84bc84168bccf06c03344e756c53b9476e6a66c2c`.

Quantized MUTE/DROP rests, short-tap latch, 1–3+ step hold, record/replay on the sixteenth grid, live-only DROP slider, audio declick, A18 MIDI clock and speaker fixes. Quick Update is not implemented in A19.

## Corresponding source (GPL-3.0)

The public `../a15-r2` baseline plus the two JSON overlays in this folder contain the source changes from A15 R2 to A19. From a downloaded copy of this repository, run the following in the repository root to reconstruct the updated tree:

```sh
python3 - <<'PY'
import json, pathlib, shutil
root = pathlib.Path('source')
target = pathlib.Path('pocket-core-a19-src')
shutil.copytree(root/'a15-r2', target)
for name in ('overlay-1.json', 'overlay-2.json'):
    for entry in json.loads((root/'a19-gold'/name).read_text()):
        p = target / entry['path']
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(entry['content'], encoding='utf-8')
PY
```

See the reconstructed `.github/workflows/build.yml` for ESP-IDF 5.4.2, factory sample preparation and test commands. Factory audio is obtained separately from the official upstream source; it is not included here. Preserve COPYING and upstream notices. No public binary installer is approved yet: redistribution clearance for embedded audio and universal stock installation remain unresolved. Do not flash a generic build or alter bootloader, partitions or eFuses.
