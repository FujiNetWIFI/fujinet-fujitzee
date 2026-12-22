#!/usr/bin/env bash
# build.sh -- the C1P disk: both layouts of the program and the boot track,
# build/osic1p/fujitzee.65d.
#
# The layouts are separate programs of one source (OSI_LAYOUT), so each is built
# from scratch (build/osic1p/fz24.bin, fz48.bin); boot.s picks one at boot from
# the layout CONFIG saved on the card. The disk plays the live server; the rig
# (rig.sh) points the same disk at its private one through the prefs appkey.
# FUJINET_LIB is the fujinet-lib with the osic1p target. Needs cc65 (cl65, ca65,
# ld65).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../.." && pwd)
FUJINET_LIB=${FUJINET_LIB:-$HOME/Workspace/fnlib-osic1p}
cd "$REPO"
mkdir -p build/osic1p
for layout in 24 48; do
    # The objects don't depend on OSI_LAYOUT: start each layout from nothing
    rm -rf build/fujitzee/osic1p r2r/osic1p
    make FUJINET_LIB="$FUJINET_LIB" PLATFORMS=osic1p OSI_LAYOUT=$layout \
        osic1p > build/osic1p/make-$layout.log 2>&1 || { tail -20 build/osic1p/make-$layout.log; exit 1; }
    cp r2r/osic1p/fujitzee.bin build/osic1p/fz$layout.bin
    grep -E "^BSS " build/osic1p-$layout.map | awk -v l=$layout '{print "layout " l ": ends at $" $3}'
done

ca65 -I support/osic1p -o build/osic1p/boot.o support/osic1p/boot.s
ld65 -C support/osic1p/boot.cfg -S 0x0E00 -o build/osic1p/boot.bin build/osic1p/boot.o
python3 -I support/osic1p/mkdisk.py build/osic1p/boot.bin build/osic1p/fz24.bin \
    build/osic1p/fz48.bin build/osic1p/fujitzee.65d
