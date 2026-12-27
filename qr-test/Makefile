# Lot & Block, the QR test: three codes for a phone to read off a television.
# `make` builds it, `make test` checks the picture and reads the codes back,
# `make run` shows it in Stella, `make shot` saves the pictures in shots/.

NAME     := qrtest
ROM      := build/$(NAME).bin
GEN      := build/gen
DASM_INC := $(shell dirname $$(dirname $$(readlink -f $$(which dasm))))/machines/atari2600
PY       := python3
CHECK    := $(HOME)/.claude/skills/atari-2600/scripts/check.mjs

all: $(ROM)

$(GEN)/codes.inc: tools/qr.py
	$(PY) tools/qr.py $(GEN)

$(ROM): src/main.asm $(GEN)/codes.inc
	dasm src/main.asm -I$(GEN) -I$(DASM_INC) -f3 -v0 -o$@ -lbuild/$(NAME).lst -sbuild/$(NAME).sym
	@size=$$(wc -c < $@); if [ $$size -ne 4096 ]; then echo "FAIL: ROM is $$size bytes, not 4096"; exit 1; fi

# Frames 30, 60 and 90 have the three codes. 120 is the first again, dimmer.
frames: $(ROM)
	node $(CHECK) $(ROM) --frames 125 --tap fire@40-45 --tap fire@70-75 --tap fire@100-105 --tap down@110-113 --shots 30,60,90,120

test: frames
	uv run --quiet --with segno --with zxing-cpp --with opencv-python-headless --with pillow python3 tests/test_qr.py

shot: frames
	@mkdir -p shots
	cp build/$(NAME)-f30.png shots/fine.png
	cp build/$(NAME)-f60.png shots/tougher.png
	cp build/$(NAME)-f90.png shots/coarse.png

run: $(ROM)
	stella $(ROM)

.PHONY: all frames test shot run
