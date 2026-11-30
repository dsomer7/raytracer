#!/usr/bin/env bash
# Downloads the free test models and textures the scenes use into models/ (not in git).
# Needs curl, unzip and ImageMagick.
set -euo pipefail
cd "$(dirname "$0")/.."  # the project root, wherever the script is run from

# ImageMagick 7 calls its tool `magick`; version 6 (e.g. Ubuntu 24.04) calls it `convert`.
if command -v magick > /dev/null; then
    magick=magick
elif command -v convert > /dev/null; then
    magick=convert
else
    echo "Error: ImageMagick is needed (the magick or convert command)" >&2
    exit 1
fi

base=https://raw.githubusercontent.com/alecjacobson/common-3d-test-models/master/data
mkdir -p models

for model in stanford-bunny teapot xyzrgb_dragon suzanne; do
    if [[ ! -f models/$model.obj ]]; then
        echo "Downloading $model.obj"
        curl -fsSL -o "models/$model.obj" "$base/$model.obj"
    fi
done

if [[ ! -f models/spot.obj ]]; then
    echo "Downloading spot.zip"
    curl -fsSL -o models/spot.zip "$base/spot.zip"
    unzip -q -o models/spot.zip 'spot/*' -d models
    mv models/spot/spot_triangulated.obj models/spot.obj
    "$magick" models/spot/spot_texture.png models/spot_texture.ppm
fi

if [[ ! -f models/planet.ppm ]]; then
    echo "Generating planet.ppm"
    "$magick" -size 1024x512 -seed 7 plasma:blue-green -depth 8 models/planet.ppm
fi

echo "Models are in models/."
