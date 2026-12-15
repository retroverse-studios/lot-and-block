# Lot & Block: the colour look test

A third test ROM, tested and parked on 2026-12-15. It asked one question: would Lot & Block read better as chunky pictures in colour, on the full width of the screen, than as the fine one-colour picture the game has now? It has no rules in it.

The answer was no. Michael looked at it beside the game and kept the one-colour picture: the roads here are striped fat bars, and the block reads as a board of tokens, not as streets. The game in [`../grow-test/`](../grow-test/) is unchanged.

![One block of the sample town in colour](shots/board.png)

## Play it

    make            builds build/colourblock.bin
    make run        plays it in Stella
    make test       checks it against the Python model
    make shot       saves a screenshot from a second emulator

In Stella, F2 is reset and F1 is select (Fn+F2 and Fn+F1 on a Mac laptop).

| Control | What it does |
| --- | --- |
| Stick | Moves the cursor from lot to lot. The lot under it is lit behind its picture |
| Fire | Uses the chosen tool on the lot. On a house, shop or works lot of the same kind it steps through the sizes, so each can be looked at |
| Fire held, with left or right | Chooses the tool. The row of tools turns so that the chosen one is in the middle, under the mark |
| SELECT | The next tool |
| RESET | Lays the sample town out again |

## What is on the screen

One block of the town: 10 lots across by 8 down, where the game now has 12 by 8. A lot is 16 colour clocks wide and 16 TV lines tall. Its picture is made of playfield blocks, 3 across and 7 down; a road and water use a fourth block so that they join the next lot.

| Thing | How it is drawn |
| --- | --- |
| House, shop, works | A picture that grows taller with its size. Orange at the top, yellow at the bottom |
| Power, safety, school, health, levee | A bolt of lightning, a badge, a flag on a pole, a cross, a wall |
| Woods, park | Green, in the top rows of the lot |
| Water | Blue waves, in the bottom rows of the lot |
| Road | The only solid thing: lit on every line. It joins the roads beside it |
| Cursor | A grey lot-sized block behind the picture, which blinks |
| Tools | A row of the same pictures under the board, nine at a time |

## How the colour is done, and its limit

The 2600's playfield has one colour on a TV line. So the lines take turns: one line draws everything built, the next draws the land. Each of a picture's seven rows of blocks is those two lines, and each row has its own pair of colours. The built line runs from orange to yellow down the lot. The land's line is green for the top four rows and blue for the bottom three, which is why woods sit high in a lot and water low.

The limit: every lot on a line shares that line's colour. A lot cannot have a colour all of its own.

The method is County Seat's colour screen (`county-seat/colour-test/TECHNIQUE.md` in that repository), changed from two towns to built and land. The cursor is new here: a sprite twice its usual width, which is exactly one lot, drawn behind the playfield.

## Tried and dropped

| Tried | Why it was dropped |
| --- | --- |
| Three turns of lines: built, green, water | A picture was lit one line in three and was too thin to read |
| A road one row of blocks thick | Two TV lines across looked far thinner than a road going down. It is two rows now |

## Known weak spots

- Woods and water are thin and dim beside the buildings: each is lit on a few lines only.
- A road going down the screen is striped in several colours, and has two dark lines where one row of lots ends and the next begins.
- There are no cars, no numbers and no map. They were the next steps, and were not built.

## What has been checked

`make test` runs the ROM in the kit's cycle-exact 6507 and compares the bytes the display routine reads with the Python model in `tools/colour.py`: the sample town, every picture in each of the ten columns, roads joining and parting, and each tool. Every frame must be 262 lines. 20 checks pass. The kit's 6507 draws no picture, so the screenshot above comes from a second emulator, and I have looked at it by eye only.
