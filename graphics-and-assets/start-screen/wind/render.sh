#!/bin/bash
set -eo pipefail
cd "$(dirname "$0")"
tmp=$(mktemp)
trap 'rm -f "$tmp"' EXIT
clang++ -O3 -std=c++17 -ffast-math loop.cpp -o "$tmp"
ff=${FFMPEG:-ffmpeg}
for plate in source.png first-menu.png; do "$ff" -loglevel error -i "$plate" -vf crop=1672:940:0:0 -f rawvideo -pix_fmt rgb24 -; done | "$tmp" | "$ff" -loglevel error -y -f rawvideo -pix_fmt rgb24 -s 1672x940 -r 30 -i - -vf scale=out_color_matrix=bt709 -pix_fmt yuv420p -colorspace bt709 -color_trc bt709 -color_primaries bt709 -c:v libx264 -crf 10 -tune grain -preset veryfast -movflags +faststart ../kromka-wind-loop.mp4
