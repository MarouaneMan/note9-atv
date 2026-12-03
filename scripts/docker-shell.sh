#!/bin/bash
# Build the image (once) and open a shell in the build container.
# Usage: scripts/docker-shell.sh <source-dir> [ccache-dir]
#   The source dir is mounted at /src, this repo at /note9-atv, ccache at /home/builder/.ccache.
set -euo pipefail
here=$(cd "$(dirname "$0")/.." && pwd)
src=$(realpath "${1:?source dir}"); cc=$(realpath "${2:-$HOME/.ccache-los20}")
mkdir -p "$src" "$cc"
docker image inspect lineage20 >/dev/null 2>&1 || docker build --build-arg UID="$(id -u)" -t lineage20 "$here/docker"
# Memory cap protects the host (soong_build peaks ~20 GB). Raise memory-swap if soong gets OOM-killed.
docker run -it --rm --name los20 --memory 24g --memory-swap 32g \
  -v "$src:/src" -v "$here:/note9-atv:ro" -v "$cc:/home/builder/.ccache" lineage20 bash
