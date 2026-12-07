#!/bin/sh
set -eu
cd "$(dirname "$0")"
inc=$(mktemp -d)
trap 'rm -rf "$inc"' EXIT
curl -fsSL https://wokwi.com/api/chips/wokwi-api.h > "$inc/wokwi-api.h"
echo "f72cbb878f7b54017b3eae0450a410905759934e00fbb508cad198951a016c57  $inc/wokwi-api.h" | shasum -a 256 -c -
"${WASI_SDK_PATH:-$HOME/.wokwi/wasi-sdk}/bin/clang" -I"$inc" -O2 -nostartfiles -Wl,--import-memory -Wl,--export-table -Wl,--no-entry "${1:-rain}.c" -o "${1:-rain}.chip.wasm"
