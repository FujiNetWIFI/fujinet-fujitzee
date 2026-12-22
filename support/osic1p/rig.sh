#!/usr/bin/env bash
# rig.sh STEPS OUTDIR -- a scenario on the C1P disk in FujiNet Go OSI's headless
# runner (osi_headless: the emulated C1P with the FujiNet card and the
# in-process FujiNet) against a private Fujitzee server, in a network namespace:
# never the production server, which isn't even reachable from it. The disk is
# the release's own: the rig sets the prefs appkey's debugFlag, so the game
# plays on src/main.c's localServer, http://127.0.0.1:8080/, the server here.
#
# The runner boots CONFIG from the card, which mounts the disk from the SD
# folder; scenarios/boot.inc does that and STEPS go on from the table list
# (or, with NAME=- or HELP=1, from the name prompt or the help). In STEPS,
# "shot @/NAME.ppm" writes OUTDIR/NAME.png, and "include FILE" takes the steps
# of scenarios/FILE.
#
# Env:
#   DISK    the disk (default build/osic1p/fujitzee.65d: make osic1p-dist)
#   PREFS   CONFIG's saved screen settings: 0 24x24 (default), 1 48x12, 2 24x24 in
#           color, 3 48x12 in color (the 630 board is always there)
#   NAME    the player's name (default Zed; "-": none, so the game asks)
#   HELP=1  the help not seen yet, so the game shows it first (the prefs are
#           then empty, which loadPrefs() ignores: the game would play the live
#           server, which the namespace doesn't reach)
#   PLAYED=0  the game not played yet, so the first turn shows the turn help
#   TMO     seconds before the runner is stopped (default 900)
#   SERVER  the server's source (default ~/Workspace/servers/fujinet-game-system/
#           fujitzee/server)
#   OSI     the desktop's tree (default ~/Workspace/fujinet-go-osi-desktop, built
#           in build-gnome)
#   RUNNER  another runner of the same steps (default the desktop's osi_headless)
#   FNLIB   libfujinet (default the desktop's tools/fujinet/work/out/libfujinet.so)
set -euo pipefail
HERE=$(cd "$(dirname "$0")/../.." && pwd)
STEPS=$(realpath -m "$1")
OUT=$(realpath -m "$2")
DISK=$(realpath -m "${DISK:-$HERE/build/osic1p/fujitzee.65d}")
SERVER=${SERVER:-$HOME/Workspace/servers/fujinet-game-system/fujitzee/server}
OSI=${OSI:-$HOME/Workspace/fujinet-go-osi-desktop}
RUNNER=${RUNNER:-$OSI/build-gnome/core/tests/osi_headless}
FNLIB=${FNLIB:-$OSI/tools/fujinet/work/out/libfujinet.so}
[ -f "$DISK" ] && [ -f "$STEPS" ] && [ -x "$RUNNER" ] || {
    echo "rig.sh: need $DISK, $STEPS, $RUNNER" >&2; exit 2; }
rm -rf "$OUT"; mkdir -p "$OUT/data/fujinet/SD/FujiNet"
cp "$DISK" "$OUT/fujitzee.65d"

# The appkeys: the lobby's name (creator 1, app 1, key 0) and Fujitzee's prefs
# (creator E41Ch, app 3, key 0; src/misc.h PrefsStruct, 42 bytes): seenHelp,
# color, debugFlag FFh, one local player, four names, disableSound, hasPlayed
KEYS=$OUT/data/fujinet/SD/FujiNet
NAME=${NAME:-Zed}
[ "$NAME" = - ] || printf '%s' "$NAME" > "$KEYS/00010100.key"
if [ "${HELP:-}" != 1 ]; then
    python3 -I -c 'import sys
p = bytearray(42); p[0] = 1; p[2] = 0xFF; p[3] = 1; p[41] = int(sys.argv[2])
open(sys.argv[1], "wb").write(p)' "$KEYS/e41c0300.key" "${PLAYED:-1}"
fi

# The boot steps, then the scenario's, with shots written to OUTDIR
cat "$HERE/support/osic1p/scenarios/boot.inc" "$STEPS" |
awk -v dir="$HERE/support/osic1p/scenarios" '$1 == "include" {
        while ((getline line < (dir "/" $2)) > 0) print line; next } { print }' |
sed "s|@/|$OUT/|g" > "$OUT/steps"
( cd "$SERVER" && go build -o "$OUT/fzserver" . )
export OUT RUNNER FNLIB TMO="${TMO:-900}" PREFS="${PREFS:-0}"
unshare -rn bash -c '
    ip link set lo up
    ( cd "$OUT" && PORT=8080 exec ./fzserver ) > "$OUT/server.log" 2>&1 &
    trap "kill -9 \$(jobs -p) 2>/dev/null; true" EXIT
    for i in $(seq 80); do ss -ltn | grep -q ":8080 " && break; sleep 0.25; done
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout -s KILL "$TMO" \
        "$RUNNER" --data "$OUT/data" --fujinet-lib "$FNLIB" --set card_prefs="$PREFS" \
        --set enable_gamepad=0 --set enable_audio=0 --import "$OUT/fujitzee.65d" \
        --steps "$OUT/steps" > "$OUT/stdout.txt" 2>&1; echo "exit $?" >> "$OUT/stdout.txt"
'
for f in "$OUT"/*.ppm; do
    [ -e "$f" ] || continue
    # 384x192 frames, shown 4:3
    magick "$f" -filter point -resize 768x576! "${f%.ppm}.png" && rm -f "$f"
done
grep -E "^(PASS|FAIL)|exit [0-9]" "$OUT/stdout.txt" | tail -n 3
