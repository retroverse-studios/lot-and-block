# The look test

The first ROM. It is here to be looked at, and it answers one question from the brief: does a screen of lots read as a town?

It draws one block of the town, 12 lots across and 8 down, each lot a picture of 8 by 8 dots, in one colour. There is a sample world of nine blocks to walk about in, a cursor, seven tools, and two lines of text. Nothing grows and nothing costs money: there is no game here yet.

![The middle block](shots/block-b2-lamp.png)

## Play it

```
make          build build/lookblock.bin
make run      play it in Stella
make test     check it against the model
make shot     save a screenshot beside the ROM
```

Needs `dasm`, Python 3 and, to play, Stella. In Stella, F2 is RESET and F1 is SELECT (on a Mac laptop, hold Fn too). The arrow keys are the stick and the space bar is fire.

| Control | What it does |
| --- | --- |
| Stick | Moves the cursor a lot at a time. Hold it to keep moving. Off an edge of the screen is the next block |
| Fire | Builds with the tool shown at the bottom left. Not on water |
| Fire held, with left or right | Chooses the tool |
| SELECT | The next tool |
| RESET | Puts the sample world back |
| TV type switch | Colour: light on black. Black and white: ink on paper |
| Left difficulty switch | B: scanlines. A: flicker |

The bottom lines show the tool, the block's name (A1 to C3) and what is under the cursor.

## What to look at

1. **The lots.** Can you tell a house from a shop from a works at a glance? Do roads read as roads?
2. **Scanlines or flicker.** The kit draws its fine picture in two ways. Scanlines is steady, with a dark line under every row of dots. Flicker is solid, and flickers. The left difficulty switch changes between them.
3. **Light on black, or ink on paper.** Paper with scanlines has a comb of black bars down the left edge. That comes from how the steady picture is made and cannot be removed; black hides it.
4. **The size of a block.** 96 lots a screen, where the brief first proposed 36.
5. **Moving.** Is a lot at a time right? Is changing block quick enough? It takes about a sixth of a second to draw.
6. **Choosing a tool.** Fire held with left or right, or SELECT. The brief's other idea, moving the cursor down into the strip, would get in the way of leaving the block by its bottom edge.

## How it is made

It is built on the lab kit, copied into [`../kit/`](../kit/). The kit gives the picture of 96 by 80 dots, the text, the frame and the 3E cartridge, and its picture comes from B3/S23. This folder adds:

| File | What |
| --- | --- |
| `tools/town.py` | The lots' pictures as text drawings, the sample world, and the model the test compares with |
| `src/rooms/seed.inc` | Copies the sample world from ROM into cartridge RAM, a byte a lot |
| `src/rooms/block.inc` | The block: the cursor, the tools, building, drawing lots, the text |
| `src/cart_fixed.inc` | Three small routines that read and write the world and the picture in cartridge RAM |
| `tests/test_look.py` | Walks every block, builds, and compares the picture with the model dot for dot |

The cartridge is 32K of ROM in the 3E format, with 2K of its RAM in use: 1K for the picture and 1K for the world.
