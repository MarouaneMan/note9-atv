#!/bin/bash
# Run INSIDE the build container. Builds the flashable zip:
#   out/target/product/crownlte/lineage-20.0-<date>-UNOFFICIAL-crownlte.zip (+ recovery.img, boot.img)
# -j4: higher -j got java/soong steps OOM-killed with a 24 GB memory cap.
set -euo pipefail
cd "${SRC:-/src}"
export USE_CCACHE=1 CCACHE_EXEC=/usr/bin/ccache
ccache -M 50G >/dev/null || true
set +u # envsetup.sh and breakfast use unset variables
source build/envsetup.sh
breakfast crownlte
mka bacon -j"${JOBS:-4}"
