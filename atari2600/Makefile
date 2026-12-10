# Makefile -- a convenience wrapper. build.sh is the real build.
#
# The root build (mekkogx) drives the cc65/cmoc-family C toolchains; this port
# is 6502 assembly under Macroassembler AS, which is a different toolchain
# entirely, so it stands alone next to intv/, arcadia/, astrocade/, coleco/
# and channelf/ rather than being forced through machinery it would only
# complicate.

ENDPOINT ?= https://fujitzee.carr-designs.com/
FUJI_FIRMWARE ?= $(HOME)/Workspace/fujinet-firmware
MAME_DIR ?= $(HOME)/Workspace/mame-a2600-tiles
SECS ?= 240

# MAME NUMBERS SNAPSHOTS UPWARD rather than overwriting, so every target that
# reads one back clears the directory first -- otherwise the checker reads
# whatever an earlier target left at 0000.png and reports on the wrong screen.
SRC := $(wildcard src/*.asm src/*.inc)
TOOLS := tools/checkbanks.py tools/mktail.py tools/mkdice.py

.PHONY: all run shots drive frames longframe menu reveal stack inplag \
        holdkeep gameover sound emu clean

all: build/fujitzee.bin

build/fujitzee.bin: $(SRC) build.sh $(TOOLS)
	ENDPOINT="$(ENDPOINT)" FUJI_FIRMWARE="$(FUJI_FIRMWARE)" ./build.sh

run: all
	MAME=$(MAME_DIR) ./run.sh fujitzee

# Every screen, printed row by row out of the cartridge's own model (MAME's
# k36text share, read by emu/k36.lua) and snapshotted.
shots: all
	rm -rf build/snap
	MAME=$(MAME_DIR) SECS=$(SECS) ./run.sh fujitzee shots

# Headless, against a server: join, ready up, roll, let the cursor park
# itself, take the row it parked on, and go round again. NOT -nothrottle: the
# server's start countdown and its move clock are wall clock.
drive: all
	MAME=$(MAME_DIR) SECS=$(SECS) ./run.sh fujitzee drive

# Every frame across a played game must be 262 lines. This is the gate that
# catches a compose that overran its vblank and a bank switched into from a
# hook that started a fresh frame.
frames: all
	MAME=$(MAME_DIR) SECS=$(SECS) DRIVE_LUA=$(PWD)/emu/drive.lua \
	    ./run.sh fujitzee frames
# ...and when one does, which bank was mapped when it happened.
longframe: all
	MAME=$(MAME_DIR) SECS=$(SECS) DRIVE_LUA=$(PWD)/emu/drive.lua \
	    ./run.sh fujitzee longframe

# The menu and its help page.
menu: all
	rm -rf build/snap
	MAME=$(MAME_DIR) SECS=60 DRIVE_LUA=$(PWD)/emu/drive.lua \
	    ./run.sh fujitzee menu
# A bot's chosen row, held up on their card.
reveal: all
	rm -rf build/snap
	MAME=$(MAME_DIR) SECS=$(SECS) DRIVE_LUA=$(PWD)/emu/drive.lua \
	    ./run.sh fujitzee reveal

# The stack lives in 44 bytes above the variables; this says it stays there.
stack: all
	MAME=$(MAME_DIR) SECS=$(SECS) DRIVE_LUA=$(PWD)/emu/drive.lua \
	    ./run.sh fujitzee stack

# A press begun while a poll or a compose is mapped -- which is up to
# twenty frames after every poll -- must still be latched within a frame.
inplag: all
	MAME=$(MAME_DIR) SECS=$(SECS) DRIVE_LUA=$(PWD)/emu/drive.lua \
	    ./run.sh fujitzee inplag

# A die you have held must STAY held until you roll: keepRoll is an echo of
# the last roll that went out, so restaging from it between rolls throws the
# hold away. The driver sits on the hold for 150 frames, which is longer than
# a poll -- without that wait the bug is invisible.
holdkeep: all
	MAME=$(MAME_DIR) SECS=$(SECS) DRIVE_LUA=$(PWD)/emu/drive.lua \
	    ./run.sh fujitzee holdkeep

# Play all thirteen rounds and print what the server calls it. Slow: a whole
# game against the bots is about eight minutes of wall clock.
gameover: all
	rm -rf build/snap
	MAME=$(MAME_DIR) SECS=$${SECS:-560} DRIVE_LUA=$(PWD)/emu/drive.lua \
	    ./run.sh fujitzee gameover

# A cue must end: the lobby's keys must not leave the speaker on.
sound: all
	MAME=$(MAME_DIR) SECS=$(SECS) ./run.sh fujitzee sound

# Re-graft the cartridge device into MAME. Needed after ANY edit to a shared
# firmware source -- MAME compiles its own copies.
emu:
	$(FUJI_FIRMWARE)/pico/atari-2600/emu/apply.sh $(MAME_DIR)
	$(MAKE) -C $(MAME_DIR) SUBTARGET=a2600 SOURCES=src/mame/atari/a2600.cpp \
	    -j$$(nproc) NOWERROR=1 REGENIE=1

clean:
	rm -rf build
