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
| Flickering | Half the screen wide, and it shimmers | 77 | 286 bytes |

Point the phone's camera at the screen. The link offered should be to lot-and-block.retroverse.studio, and opening it shows the game's page. What follows the `#` is made up, to fill the code as a real report would.

## The flickering code

Two sprites, three copies each, make 48 dots and no more. The flickering code is 77 squares, so one frame draws half of it, in strips of 8 dots, and the next frame draws the other half. An eye sees them together, as grey on white. A camera may not: a bright screen makes it take a quick photo, which can hold one frame and little of the other.

`make test` gives two QR readers the two frames blended in several shares. One reader read all eight photos with the shares at 60 and 40, seven of eight at 70 and 30, and none at 80 and 20. So a photo needs roughly a third of its light from the weaker frame. A cartridge cannot tell what kind of screen it is on.

Blending in the screen does not always help. On 2026-12-28 Michael's phone read this code from Stella both ways, but with Stella's phosphor effect on it failed at the first try and took longer at the second. Neither way was as quick as the fine code. The likely reason for the phosphor's delay: a phosphor glow keeps some of the light of the frame before, so a dark square, which is dark in one frame of two, never gets fully dark. Modelled with half the light kept, dark squares are at 75% of the white instead of 50%, and the readers read fewer of the uneven photos.

What it would be for: a town of Lot & Block and its report, together, are 61 to 371 letters in the eleven simulated games, and this code has room for 382. That is one scan where the fine code needs two to four. A town that fills a quarter of the land needs about 5 or 6 fine codes, half the land 7 to 10, and all of it 13 or more.

## What to note down

For each code: did it read, how far away was the phone, and how bright was the white? On a tube, a glaring white can swell over the dark squares, so try a dimmer one if a code will not read.

| Date | Screen | Fine | Tougher | Coarse | Flickering |
| --- | --- | --- | --- | --- | --- |
| 2026-12-27 | Stella, on two screens at 60 frames a second | Read, with no flicker, and from a long way off: the code took up about 10 to 15% of the phone's picture | Read | Read | Not made yet |
| 2026-12-28 | Stella on a MacBook, phosphor effect off | | | | Read |
| 2026-12-28 | The same, phosphor effect on | | | | Not read at the first try. Read at the second, after a longer wait to find the corners |
| 2026-12-28 | Both of these, beside the fine code | Quicker than flickering either way | | | Slower |

So Lot & Block will use the fine code. A console on a television is the next thing to try it on.

## How it is checked

`make test` compares the codes with ones made by the [segno](https://github.com/heuer/segno) library, square for square. It compares the emulator's picture with the code, dot for dot, and checks that every frame is 262 lines. Then two QR readers read pictures of the screen that have been turned, blurred and speckled like a photo. That is an emulator's picture, and a television is the real test.

`tools/qr.py` makes the codes. It grew from NUMERON's. The way of drawing 48 dots with two sprites was worked out by the 2600 scene's programmers many years ago; [`PRIOR-ART.md`](../PRIOR-ART.md) has more.
