# The QR test

A small cartridge that asks one question: **can a phone read a finer QR code off a television?**

NUMERON draws its code with the background, whose dots are 4 wide, so the code cannot hold much. This one uses the two sprites, three copies of each side by side, which gives dots a quarter of that width. If phones read it, Lot & Block can send a whole report, and a finished city in one to three more codes. The plan is in the studio's own notes.

It is not a game, and it does nothing else. It is a plain 4K cartridge.

## Try it

```
make          build build/qrtest.bin
make run      show it in Stella
make test     check the picture and read the codes back
make shot     save the pictures in shots/
```

| | |
| --- | --- |
| Fire | The next code |
| Stick up, down | Brighter, dimmer white |

| Code | How to know it | Squares across | Room for a report |
| --- | --- | --- | --- |
| Fine | One bar under it | 45 | 93 bytes |
| Tougher | Two bars under it | 45 | 69 bytes, and more of it can be smudged |
| Coarse | Fills the screen | 33 | 24 bytes. The size NUMERON uses |

Point the phone's camera at the screen. The link offered should be to lot-and-block.retroverse.studio, and opening it shows the game's page. What follows the `#` is made up, to fill the code as a real report would.

## What to note down

For each code: did it read, how far away was the phone, and how bright was the white? On a tube, a glaring white can swell over the dark squares, so try a dimmer one if a code will not read.

| Date | Screen | Fine | Tougher | Coarse |
| --- | --- | --- | --- | --- |
| 2026-12-27 | Stella, on two screens at 60 frames a second | Read, with no flicker, and from a long way off: the code took up about 10 to 15% of the phone's picture | Read | Read |

So Lot & Block will use the fine code. A console on a television is the next thing to try it on.

## How it is checked

`make test` compares the codes with ones made by the [segno](https://github.com/heuer/segno) library, square for square. It compares the emulator's picture with the code, dot for dot, and checks that every frame is 262 lines. Then two QR readers read pictures of the screen that have been turned, blurred and speckled like a photo. That is an emulator's picture, and a television is the real test.

`tools/qr.py` makes the codes. It grew from NUMERON's. The way of drawing 48 dots with two sprites was worked out by the 2600 scene's programmers many years ago; [`PRIOR-ART.md`](../PRIOR-ART.md) has more.
