#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if ! command -v emcmake >/dev/null && [[ -f build/emsdk/emsdk_env.sh ]]; then
    source build/emsdk/emsdk_env.sh
fi
emcmake cmake -S . -B build/wasm -DCMAKE_BUILD_TYPE=Release
cmake --build build/wasm --parallel 6

# Cache the slow conversions separately from the directory served to visitors.
packed=(build/packed/{mersin.bin.gz,kizkalesi.bin.gz,arm.webp,Diffuse.webp,nor_gl.webp,terrain.webp})
for asset in "${packed[@]}"; do
    if [[ ! -s "$asset" || -n $(find public/maps public/pbr tools/pack.py -newer "$asset" -print -quit) ]]; then
        python tools/pack.py build/packed
        break
    fi
done
font=build/packed/Inter.woff2
if [[ ! -s "$font" || public/Inter.ttf -nt "$font" ]]; then
    pyftsubset public/Inter.ttf --unicodes='U+0000-024F,U+2000-206F,U+20AC,U+2212' --flavor=woff2 --output-file="$font"
fi

site=${1:-build/site}
mkdir -p "$site"
cp build/wasm/mersin.{mjs,wasm} "${packed[@]}" "$font" \
    web/{index.html,style.css,mark.svg,interface.mjs,bridge.mjs} \
    public/{day,gold,dusk}.webp public/pbr/jacaranda.webp \
    public/{InstrumentSerif-Regular.ttf,Instrument-Serif-OFL.txt,Inter-OFL.txt} \
    public/maps/{README.txt,CDLA-Permissive-2.0.txt,COP-DEM-notice.txt} "$site/"
du -sh "$site"
