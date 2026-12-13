#!/bin/sh
# movie.sh - make twentysix.mp4 with reel. With no X display it starts a
# virtual one (Xvfb) for the fact windows and stops it after. Any
# arguments go to reel, e.g. sh tools/movie.sh -s 1 -o small.mp4
set -e
cd "$(dirname "$0")/.."
if [ -n "$DISPLAY" ]; then exec ./reel "$@"; fi
command -v Xvfb >/dev/null || { echo "movie.sh: no DISPLAY and no Xvfb" >&2; exit 1; }
n=26
while [ -e /tmp/.X$n-lock ]; do n=$((n + 1)); done
Xvfb :$n -screen 0 1920x1080x24 -nolisten tcp >/dev/null 2>&1 &
xvfb=$!
trap 'kill $xvfb 2>/dev/null' EXIT INT TERM
sleep 1
DISPLAY=:$n ./reel "$@"
