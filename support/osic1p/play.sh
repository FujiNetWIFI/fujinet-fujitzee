#!/usr/bin/env bash
# play.sh [24|48] [color] -- play Fujitzee on the Challenger 1P in a FujiNet Go
# OSI window, against a private server (never the live one).
#
#   support/osic1p/play.sh            the 24x24 program
#   support/osic1p/play.sh 48 color   the 48x12 program with the 630's color
#
# Builds the disk if it isn't there, starts the private server on
# 127.0.0.1:8080 and the GNOME app on a throwaway profile whose SD folder holds the
# disk, the prefs appkey that points the game at that server (debugFlag FFh) and
# CONFIG's screen setting. In CONFIG: RETURN on the SD host, D twice to
# fujitzee.65d, RETURN, RETURN (read only), then ESC twice to boot it. The
# server's tables against bots are AI ROOM - 4 BOTS and AI ROOM - 2 BOTS, the
# first two in the list. Close the window to end.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../.." && pwd)
OSI=${OSI:-$HOME/Workspace/fujinet-go-osi-desktop}
APP=$OSI/build-gnome/frontends/gnome/fujinet-go-osi-gnome
SERVER=${SERVER:-$HOME/Workspace/servers/fujinet-game-system/fujitzee/server}
PREFS=0
for arg in "$@"; do
    case $arg in
    24) ;;
    48) PREFS=$((PREFS | 1)) ;;
    color) PREFS=$((PREFS | 2)) ;;
    *) echo "play.sh: unknown argument $arg" >&2; exit 2 ;;
    esac
done
DISK=$REPO/build/osic1p/fujitzee.65d
[ -f "$DISK" ] || "$HERE/build.sh"
[ -x "$APP" ] || { echo "play.sh: no $APP (build the desktop)" >&2; exit 2; }
if ss -ltn | grep -q ":8080 "; then
    echo "play.sh: something already listens on 8080" >&2; exit 2
fi
PROFILE=$(mktemp -d "${TMPDIR:-/tmp}/fz-osi-play-XXXXXX")
trap 'kill $(jobs -p) 2>/dev/null; rm -rf "$PROFILE"' EXIT
( cd "$SERVER" && go build -o "$PROFILE/fzserver" . )
SD=$PROFILE/data/fujinet-go-osi/fujinet/SD
mkdir -p "$PROFILE/config/fujinet-go-osi" "$SD/FujiNet"
printf 'card_prefs=%d\n' "$PREFS" > "$PROFILE/config/fujinet-go-osi/settings.ini"
cp "$DISK" "$SD/fujitzee.65d"
# Fujitzee's prefs appkey (src/misc.h PrefsStruct, 42 bytes): the help seen,
# debugFlag FFh, one local player; the game asks for a name
python3 -I -c 'import sys
p = bytearray(42); p[0] = 1; p[2] = 0xFF; p[3] = 1
open(sys.argv[1], "wb").write(p)' "$SD/FujiNet/e41c0300.key"
( cd "$PROFILE" && PORT=8080 exec ./fzserver ) > "$PROFILE/server.log" 2>&1 &
for _ in $(seq 80); do ss -ltn | grep -q ":8080 " && break; sleep 0.25; done
XDG_CONFIG_HOME=$PROFILE/config XDG_DATA_HOME=$PROFILE/data "$APP"
