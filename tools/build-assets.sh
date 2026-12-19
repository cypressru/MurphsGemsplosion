#!/usr/bin/env bash
set -euo pipefail

project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$project_dir"

command -v magick >/dev/null 2>&1 || {
    echo "ImageMagick 7 is required to rebuild assets." >&2
    exit 1
}
python3 -c 'import PIL' 2>/dev/null || {
    echo "Python 3 with Pillow is required to rebuild assets." >&2
    exit 1
}

mkdir -p res

magick assets/images/gem_red.png assets/images/gem_blue.png \
    assets/images/gem_green.png assets/images/gem_yellow.png \
    assets/images/gem_pink.png +append -background transparent \
    -extent 128x16 -colors 16 PNG8:res/gems_sheet.png
magick assets/images/sparkle{1,2,3,4,5,6,7,8}.png +append \
    -background black -alpha remove -colors 16 PNG8:res/sparkle_sheet.png
magick assets/images/PuyoExploded{1,2,3,4,5,6}.png +append \
    -background transparent -colors 16 PNG8:res/explosion_sheet.png

magick assets/images/Background.png -alpha off -colors 16 PNG8:res/Background.png
magick assets/images/Title.png -alpha off -colors 16 PNG8:res/title.png
magick assets/images/Controlled.png -background '#080808' -gravity center \
    -extent 168x32 -alpha off -colors 16 PNG8:res/controlled.png
magick assets/images/Detonation.png -background '#080808' -gravity center \
    -extent 160x32 -alpha off -colors 16 PNG8:res/detonation.png
magick assets/images/PressStartMurphy.png -background black -gravity center \
    -extent 120x48 -alpha off -colors 16 PNG8:res/press_start.png
magick \
    \( assets/images/Border_Top_Left.png assets/images/Border_Top_Middle.png \
       assets/images/Border_Top_Right.png +append \) \
    \( assets/images/Border_Middle_Left.png assets/images/Border_Middle_Middle.png \
       assets/images/Border_Middle_Right.png +append \) \
    \( assets/images/Border_Bottom_Left.png assets/images/Border_Bottom_Middle.png \
       assets/images/Border_Bottom_Right.png +append \) \
    -append -background black -alpha off -colors 16 PNG8:res/border_tiles.png

asset_temp_dir=$(mktemp -d "${TMPDIR:-/tmp}/gemsplosion-assets.XXXXXX")
trap 'rm -rf -- "$asset_temp_dir"' EXIT

magick assets/images/Murph2.png assets/images/Murph2.png \
    assets/images/Murph2.png assets/images/Murph2.png assets/images/Murph2.png \
    assets/images/Murph2.png assets/images/Murph2.png +append "$asset_temp_dir/idle.png"
magick assets/images/Murph3.png assets/images/Murph4.png \
    assets/images/Murph5.png assets/images/Murph6.png assets/images/Murph5.png \
    assets/images/Murph4.png assets/images/Murph3.png +append "$asset_temp_dir/blink.png"
magick assets/images/Murph7.png assets/images/Murph8.png \
    assets/images/Murph9.png assets/images/Murph10.png assets/images/Murph7.png \
    assets/images/Murph8.png assets/images/Murph9.png +append "$asset_temp_dir/dizzy.png"
magick "$asset_temp_dir/idle.png" "$asset_temp_dir/blink.png" \
    "$asset_temp_dir/dizzy.png" -append -background black -alpha remove \
    -colors 16 PNG8:res/murph_sheet.png

magick \
    \( \( assets/images/Psyops1.png -gravity north -background black \
          -splice 0x1 -gravity south -chop 0x1 \) \
       assets/images/Psyops2.png +append \) \
    \( assets/images/Psyops3.png assets/images/Psyops4.png +append \) \
    -append -background black -alpha off -colors 16 PNG8:res/psyops_logo.png

python3 tools/remap-palettes.py res

echo "Assets rebuilt in res/."
