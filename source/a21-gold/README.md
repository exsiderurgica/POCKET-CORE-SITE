# Pocket-Core A21 GOLD

Author-tested on hardware, 14 December 2026. Firmware commit `2fcbde6c1a4dfe3c56c934850e106b5747d82ad8`; CI build #46 passed. Application size 757440 bytes (0xb8ec0). Seven acoustic breaks with fixed +4 dB gain, no added compressor. A20 jam-safe rhythm and ordered arpeggio; A19 real rests. Quick Update R2 is a development upgrade, not a universal stock installer.

## Source reconstruction (GPL-3.0)

The overlays contain the firmware source changes from A19 to A21. Run from the website repository root:

```sh
python3 - <<'PY'
import json, pathlib, shutil
root = pathlib.Path('source')
target = pathlib.Path('pocket-core-a21-src')
shutil.copytree(root/'a15-r2', target)
for version in ('a19-gold', 'a21-gold'):
    for name in ('overlay-1.json', 'overlay-2.json'):
        for entry in json.loads((root/version/name).read_text()):
            p = target / entry['path']
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(entry['content'], encoding='utf-8')
PY
```

The exact private A21 sample bank ZIP is not redistributed here. It contains third-party audio and three custom recordings; redistribution permission has not been verified. The included build tool validates the exact bank; without that archive the exact tested binary cannot be reproduced. Public stock installer remains pending. Preserve notices and backups; never flash a generic app or modify bootloader, partitions or eFuses from this source-only release.
