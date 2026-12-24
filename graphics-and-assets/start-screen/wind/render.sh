#!/bin/bash
set -eo pipefail
cd "$(dirname "$0")"
tmp=$(mktemp)
trap 'rm -f "$tmp"' EXIT
clang++ -O3 -std=c++17 -ffast-math loop.cpp -o "$tmp"
ff=${FFMPEG:-ffmpeg}
plates(){ for plate in source.png first-menu.png; do "$ff" -loglevel error -i "$plate" -vf crop=1672:940:0:0 -f rawvideo -pix_fmt rgb24 -; done; }
plates | "$tmp" 0 | "$ff" -loglevel error -y -f rawvideo -pix_fmt rgb24 -s 1672x940 -i - -frames:v 1 ../menu-aged-copper.png
plates | "$tmp" | "$ff" -loglevel error -y -f rawvideo -pix_fmt rgb24 -s 1672x940 -r 30 -i - -vf scale=out_color_matrix=bt709:flags=lanczos+accurate_rnd+full_chroma_int -pix_fmt yuv420p -colorspace bt709 -color_trc bt709 -color_primaries bt709 -c:v libx264 -crf 9 -g 60 -keyint_min 60 -sc_threshold 0 -tune grain -preset fast -movflags +faststart ../kromka-wind-loop.mp4
plates | "$tmp" | "$ff" -loglevel error -y -f rawvideo -pix_fmt rgb24 -s 1672x940 -r 30 -i - -vf scale=out_color_matrix=bt709:flags=lanczos+accurate_rnd+full_chroma_int -pix_fmt yuv420p -colorspace bt709 -c:v libvpx-vp9 -b:v 0 -crf 13 -g 60 -row-mt 1 -threads 4 -tile-columns 2 -speed 4 -deadline good -f ivf ../../../game/LavkaUE/Content/Movies/VT/Kromka-Wind.ivf
