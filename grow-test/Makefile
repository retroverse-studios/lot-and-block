# Lot & Block, the grow test: a town that grows by itself.
# `make` builds it, `make test` checks it in the kit's cycle-exact 6507,
# `make run` plays it in Stella, `make site` copies the ROM to the web page, `make shot` saves screenshots of the title and the start in shots/.

NAME     := growtown
KIT      := ../kit
ROM      := build/$(NAME).bin
GEN      := build/gen
DASM_INC := $(shell dirname $$(dirname $$(readlink -f $$(which dasm))))/machines/atari2600
PY       := python3
SRC      := $(wildcard src/*.asm src/*.inc src/rooms/*.inc $(KIT)/src/*.inc)
TABLES   := $(GEN)/font.inc $(GEN)/tiles.inc $(GEN)/send.inc
SLICES   := 16
CHECK    := $(HOME)/.claude/skills/atari-2600/scripts/check.mjs

all: $(ROM)

$(GEN)/font.inc: $(KIT)/tools/make_font.py
	@mkdir -p $(GEN)
	$(PY) $(KIT)/tools/make_font.py $@
$(GEN)/tiles.inc: tools/town.py
	@mkdir -p $(GEN)
	$(PY) tools/town.py $(GEN)

$(GEN)/send.inc: tools/send.py tools/report.py tools/city.py ../qr-test/tools/qr.py
	@mkdir -p $(GEN)
	$(PY) tools/send.py $(GEN)

# The ROM must be exactly SLICES x 2K.
$(ROM): $(SRC) $(TABLES)
	dasm src/main.asm -Isrc -I$(KIT)/src -I$(GEN) -I$(DASM_INC) -f3 -v0 -o$@ -lbuild/$(NAME).lst -sbuild/$(NAME).sym
	@size=$$(wc -c < $@); want=$$(( $(SLICES) * 2048 )); if [ $$size -ne $$want ]; then echo "FAIL: ROM is $$size bytes, not $$want"; exit 1; fi

test: $(ROM)
	$(PY) tests/test_grow.py

run: $(ROM)
	stella -bs 3E $(ROM)

# The solid picture draws half its columns each frame, so a screenshot is
# two frames laid over each other.
shot: $(ROM)
	node $(CHECK) $(ROM) --cart 3E --frames 420 --tap fire@150-155 --shots 120,121,400,401
	$(PY) $(KIT)/tools/look.py build/$(NAME)-f120.png build/$(NAME)-f121.png shots/title.png
	$(PY) $(KIT)/tools/look.py build/$(NAME)-f400.png build/$(NAME)-f401.png shots/start.png

# The web page plays this ROM and shows three of the screenshots.
site: $(ROM)
	cp $(ROM) ../site/lot-and-block.bin
	cp shots/code.png shots/chart-people.png shots/chart-long.png shots/chart-grades.png shots/title.png shots/card.png shots/map.png shots/town.png shots/office.png shots/final.png shots/memory.png shots/ranks.png shots/bankrupt.png ../site/assets/

.PHONY: all test run shot site
