#!/usr/bin/env bash
# Renders every gallery image into renders/. This takes a while (about a quarter of an hour
# on a 16-core laptop). With --quick, renders small, noisy versions into renders/quick/ instead,
# in seconds: to check that everything works before starting the real thing.
set -euo pipefail
cd "$(dirname "$0")/.."  # the project root, wherever the script is run from

raytracer=./build/raytracer
if [[ ! -x $raytracer ]]; then
    echo "Error: build the project first (cmake -B build && cmake --build build)" >&2
    exit 1
fi

out=renders
extra=()
if [[ "${1:-}" == "--quick" ]]; then
    out=renders/quick
    extra=(--spp 8 --width 320)  # given last, so they override each image's settings
fi
mkdir -p "$out"

render() {  # render OUTPUT_NAME SCENE [OPTIONS...]
    local name=$1
    shift
    echo "== $out/$name"
    "$raytracer" "$@" "${extra[@]}" -o "$out/$name"
}

render showcase.png scenes/showcase.json
render cornell-box.png scenes/cornell-box.json --spp 2000
render final.png final --spp 500
render models.png scenes/models.json --spp 300
render textures.png scenes/textures.json --spp 300
render checker-night.png scenes/checker-night.json --spp 500

echo "Done: $out/"
