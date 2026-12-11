#!/bin/bash
# Apply our changes on top of a synced tree:
#   patches/<repo>.patch  changes to existing files (checked against the base commit in <repo>.base-commit)
#   tree/<repo>/...       new files, copied at their path
# Usage: scripts/apply-patches.sh [source-tree]   (default /src)
set -euo pipefail
here=$(cd "$(dirname "$0")/.." && pwd)
src=${1:-/src}
for repo in device/samsung/crownlte device/samsung/exynos9810-common frameworks/base kernel/samsung/exynos9810; do
  n=${repo//\//_}
  base=$(cat "$here/patches/$n.base-commit")
  head=$(git -C "$src/$repo" rev-parse HEAD)
  [ "$head" = "$base" ] || { echo "$repo is at $head, patch expects $base" >&2; exit 1; }
  git -C "$src/$repo" apply --whitespace=nowarn "$here/patches/$n.patch"
  if [ -d "$here/tree/$repo" ]; then
    (cd "$here/tree/$repo" && find . -type f | while read -r f; do
      [ ! -e "$src/$repo/$f" ] || { echo "$repo/${f#./} already exists in the source" >&2; exit 1; }
      install -D -m 0644 "$f" "$src/$repo/$f"
    done)
  fi
  echo "patched $repo"
done
