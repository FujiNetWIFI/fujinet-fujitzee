#!/bin/sh
# build.sh -- Fujitzee for the TRS-80 Model 4/4P under LS-DOS 6.3, talking to
# a FujiNet over the RS-232 port. Run by `make model4` from the repo root.
#
# FUJINET=nio (the default): a fujinet-nio, which may also have booted LS-DOS
#   r2r/model4/FUJITZEE.CMD   the program, with the FujiNet client at D000h
#   r2r/model4/fujitzee.img   an LS-DOS data disk holding FUJITZEE/CMD, for FMOUNT
#                        (only given LS-DOS 6.3.1's disk, below)
#
# FUJINET=fujinet: a FujiNet with the RS-232 firmware (fujinet-firmware)
#   r2r/model4-fujinet/FUJITZEE.CMD   the program, with fujinet-lib linked in
#   r2r/model4-fujinet/fujitzee.img   an LS-DOS data disk holding it
#
# Not a mekkogx platform: fujinet-lib has no Model 4 bus (src/model4/fujinet/
# supplies one), the nio build uses fujinet-nio-lib, and both link their own
# LS-DOS start-up (src/model4/crt0.asm) at 3000h.
#
# Needs z88dk (zcc, z88dk-z80asm), python3 and git, and for the nio build
# sjasmplus. Checkouts are fetched into _cache/model4/ unless given:
#   NIO_LIB=<dir>    fujinet-nio-lib      (nio: the legacy appkey calls, headers)
#   BOOT_4P=<dir>    boot-trs80-4p        (nio: nioclient; both: the data disk)
#   FN_LIB=<dir>     fujinet-lib          (fujinet: FujiBus, network and appkeys)
# and LSDOS_DSK=<L631NEW.DSK> gives the LS-DOS disk fujitzee.img is made from.
set -eu

FUJINET=${FUJINET:-nio}
case $FUJINET in
  nio|fujinet) ;;
  *) echo "build.sh: FUJINET=$FUJINET: nio or fujinet" >&2; exit 1 ;;
esac

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"

CACHE=_cache/model4
if [ "$FUJINET" = nio ]; then
  OBJ=build/fujitzee/model4
  OUT=r2r/model4
else
  OBJ=build/fujitzee/model4-fujinet
  OUT=r2r/model4-fujinet
fi

NIO_LIB_URL=https://github.com/fujinet-nio/fujinet-nio-lib.git
NIO_LIB_REV=4ec57e87055c342b697db8526620287b05b67197
BOOT_4P_URL=https://github.com/fujinet-nio/boot-trs80-4p.git
BOOT_4P_REV=78e21c36d8fe68939a0a3434ff0c80c5bc5b4965
FN_LIB_URL=https://github.com/FujiNetWIFI/fujinet-lib.git
FN_LIB_REV=7c2d96095fc6c38bfa159d1910a27cf0f63c077f

ZCCCFG=${ZCCCFG:-/usr/share/z88dk/lib/config}
export ZCCCFG

need() { command -v "$1" >/dev/null 2>&1 || { echo "build.sh: $1 not found ($2)" >&2; exit 1; }; }
need zcc "z88dk"
need z88dk-z80asm "z88dk"
need python3 ""

# fetch <dir> <url> <rev>: a checkout of url at rev in dir
fetch() {
  if [ ! -d "$1/.git" ]; then
    git clone --quiet "$2" "$1"
  fi
  if [ "$(git -C "$1" rev-parse HEAD)" != "$3" ]; then
    git -C "$1" fetch --quiet origin
    git -C "$1" checkout --quiet "$3"
  fi
}

mkdir -p "$CACHE" "$OBJ" "$OUT"

CFLAGS="+z80 -clib=classic -compiler=sccz80 -O3 -D__TRS80M4__ -DCUSTOM_FUJINET_CALLS"
OBJS=""
LIBS=""

# compile <source>...: objects into OBJS
compile() {
  for c in "$@"; do
    o=$OBJ/$(basename "${c%.c}").o
    zcc $CFLAGS -c -o "$o" "$c"
    OBJS="$OBJS $o"
  done
}

if [ "$FUJINET" = nio ]; then
  need sjasmplus "https://github.com/z00m128/sjasmplus"
  if [ -z "${NIO_LIB:-}" ]; then
    NIO_LIB=$CACHE/fujinet-nio-lib
    fetch "$NIO_LIB" "$NIO_LIB_URL" "$NIO_LIB_REV"
  fi
  if [ -z "${BOOT_4P:-}" ]; then
    BOOT_4P=$CACHE/boot-trs80-4p
    fetch "$BOOT_4P" "$BOOT_4P_URL" "$BOOT_4P_REV"
  fi

  # The FujiNet client, assembled for D000h with its buffers up to DFFFh
  CLIENT=$OBJ/nioclient.bin
  sjasmplus --nologo --msg=err -I "$BOOT_4P/fujinet/z80" --raw="$CLIENT" \
    "$BOOT_4P/fujinet/z80/nioclient_config.asm"

  CFLAGS="$CFLAGS -Isrc/model4/nio/include -I$NIO_LIB/include"
  compile src/*.c src/model4/*.c src/model4/nio/*.c "$NIO_LIB"/src/legacy/*.c
else
  if [ -z "${FN_LIB:-}" ]; then
    FN_LIB=$CACHE/fujinet-lib
    fetch "$FN_LIB" "$FN_LIB_URL" "$FN_LIB_REV"
  fi
  CLIENT=-

  # fujinet-lib has no Model 4 entry; the 4 takes the Model II's settings,
  # which are those of FujiBus on a serial port
  mkdir -p "$OBJ/include" "$OBJ/fnlib"
  sed 's/^#elif defined(__TRS80M2__)$/#elif defined(__TRS80M2__) || defined(__TRS80M4__)/' \
    "$FN_LIB/include/fujinet-platform.h" > "$OBJ/include/fujinet-platform.h"
  grep -q '__TRS80M4__' "$OBJ/include/fujinet-platform.h" ||
    { echo "build.sh: no Model II entry in $FN_LIB/include/fujinet-platform.h" >&2; exit 1; }
  CFLAGS="$CFLAGS -I$OBJ/include -I$FN_LIB/include -Isrc/model4/fujinet"

  # fujinet-lib as a library, so only the calls the game makes are linked
  FNOBJS=""
  for c in "$FN_LIB"/common/*.c "$FN_LIB"/bus/fujiversal/*.c; do
    o=$OBJ/fnlib/$(basename "${c%.c}").o
    zcc $CFLAGS -c -o "$o" "$c"
    FNOBJS="$FNOBJS $o"
  done
  rm -f "$OBJ/fujinet.lib"
  z88dk-z80asm -x"$OBJ/fujinet.lib" $FNOBJS
  LIBS="-L$OBJ -lfujinet"

  compile src/*.c src/model4/*.c src/model4/fujinet/*.c
fi

# -r0x3000: everything links at 3000h, crt0 first (assembled from a copy, so
# its object lands in the build directory)
cp src/model4/crt0.asm "$OBJ/crt0.asm"
z88dk-z80asm -b -mz80 -m -r0x3000 \
  $LIBS -L"$ZCCCFG/../clibs/z80" -L"$ZCCCFG/../clibs" -lz80_clib -lndos -lz80_crt0 \
  -o"$OBJ/fujitzee.bin" "$OBJ/crt0.asm" $OBJS

python3 -I support/model4/mkcmd.py "$OBJ/fujitzee.bin" "$OBJ/fujitzee.map" "$CLIENT" "$OUT/FUJITZEE.CMD"

# The data disk starts from LS-DOS 6.3.1's own disk, which boot-trs80-4p uses
# but does not carry: LSDOS_DSK=<L631NEW.DSK>, or a BOOT_4P checkout that has
# it in images/lsdos631l-upstream/. It is made for both builds: fujinet-nio
# FMOUNTs it, and for FujiNet it is a disk to copy the program from.
if [ -z "${BOOT_4P:-}" ]; then
  BOOT_4P=$CACHE/boot-trs80-4p
  fetch "$BOOT_4P" "$BOOT_4P_URL" "$BOOT_4P_REV"
fi
DSK=${LSDOS_DSK:-$BOOT_4P/images/lsdos631l-upstream/L631NEW.DSK}
if [ -f "$DSK" ]; then
  python3 -I support/model4/mkimg.py "$BOOT_4P" "$DSK" "$OUT/fujitzee.img" "$OUT/FUJITZEE.CMD"
else
  echo "No LS-DOS disk ($DSK): no $OUT/fujitzee.img. Set LSDOS_DSK, or copy FUJITZEE.CMD over with SERIAL and trs80put.py"
fi
