# Pocket-Core A9 Gold — corresponding source

Reference firmware commit: 3b0e6225f8b9e0d4c33e0baaae8a5c3cf380a2b2. Author-tested on the developer's unit. GPL-3.0; see COPYING and ATTRIBUTION.txt. This package is source code, not a universal stock installer.

The five original audio assets are not included. Obtain the official Ectocore ZIP directly from its upstream publisher. Use only material you are entitled to use. Original archive SHA-256: 6f6286ffd2d60a25fe006e79b2a5a2e7a5e2463d012af474a15a51cc1bf192a9.

## Build locally (Linux, ESP-IDF 5.4.2, Python 3, ffmpeg)
From source/a9:
```sh
curl -fL 'https://github.com/schollz/_core/releases/download/default-samples/2-ectocore-default-banks.zip' -o factory.zip
echo '6f6286ffd2d60a25fe006e79b2a5a2e7a5e2463d012af474a15a51cc1bf192a9  factory.zip' | sha256sum -c -
python3 tools/factory_bank.py factory.zip factory-output main
python3 tools/performance_bank.py factory-output main
python3 tools/make_demo.py main/demo.adpcm
bash tests/run.sh
idf.py set-target esp32s3
idf.py reconfigure
python3 tools/patch_uac_midi.py
idf.py build
```

The generated application is a local build, not a verified first-install package. Do not run idf.py flash on stock hardware. Developer-specific migration and recovery are distinct from a universal installer. No device backups, device-specific installers or raw flash images are published here.
