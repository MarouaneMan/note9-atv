#!/bin/bash
# Run INSIDE the build container, in an empty /src. Syncs LineageOS 20 + device repos + vendor blobs,
# every project pinned to the exact commit our build used (manifest/note9-atv-pinned.xml).
# Needs ~100+ GB disk and a few hours of network. Run in a real terminal (repo prints progress only on a tty).
set -euo pipefail
here=$(cd "$(dirname "$0")/.." && pwd)
cd "${SRC:-/src}"
repo init -u https://github.com/LineageOS/android.git -b lineage-20.0 --git-lfs --depth=1 --no-use-superproject
# Use our pinned manifest instead of the branch head (copied into the manifest checkout, then selected with -m).
cp "$here/manifest/note9-atv-pinned.xml" .repo/manifests/note9-atv-pinned.xml
repo init -m note9-atv-pinned.xml --no-use-superproject
rm -f .repo/local_manifests/*.xml   # device repos are already in the pinned manifest
repo sync -c -j8 --no-tags --no-clone-bundle --fail-fast
# git-lfs content (prebuilt webview.apk etc.)
repo forall -c 'git lfs pull 2>/dev/null || true'
echo "sync done"
