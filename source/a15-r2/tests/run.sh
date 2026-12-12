#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
cc -std=c99 -O2 -Wall -Wextra -Werror -fsanitize=undefined,address -fno-omit-frame-pointer -no-pie -I main main/amen.c main/exs_adpcm.c tests/test.c -o "$T/test"
"$T/test" main/demo.adpcm

cc -std=c99 -O2 -Wall -Wextra -Werror -fsanitize=undefined,address -fno-omit-frame-pointer -no-pie -I main main/amen.c main/exs_adpcm.c main/controls.c main/exs_fx.c tests/test_controls.c -o "$T/controls"
"$T/controls" main/demo.adpcm

if [[ -f main/factory.h && -f main/factory_amen.adpcm ]]; then
 cc -std=c99 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -I main main/amen.c main/exs_adpcm.c tests/test_factory_timing.c -o "$T/factory"
 "$T/factory" main/factory_amen.adpcm
fi

cc -std=c99 -O2 -Wall -Wextra -Werror -fsanitize=undefined,address -fno-omit-frame-pointer -no-pie -I main tests/test_jack.c -o "$T/jack"
"$T/jack"

cc -std=c99 -O2 -Wall -Wextra -Werror -fsanitize=undefined,address -fno-omit-frame-pointer -no-pie -I main main/performance.c main/exs_adpcm.c tests/test_performance.c -o "$T/performance"
"$T/performance" main/performance_bank.bin
