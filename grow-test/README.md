# The grow test

The second ROM. The look test's block of lots, with a town that grows by itself. It answers two questions from the brief: is it fun to mark lots and watch them fill, and how fast can the 6507 work a town out?

![The starting town, grown](shots/town-grown.png)

There is no money, no tax and no disaster yet, and the world is still nine blocks.

## Play it

```
make          build build/growtown.bin
make run      play it in Stella
make test     run it beside the rules in Python
make shot     save a screenshot in shots/
```

In Stella, F2 is RESET and F1 is SELECT (on a Mac laptop, hold Fn too). The arrow keys are the stick and the space bar is fire.

The controls are the look test's: the stick moves the cursor, fire builds, fire held with left or right (or SELECT) chooses the tool, RESET starts again. The picture is the solid one now; the left difficulty switch at A gives scanlines. The TV type switch at black and white gives green in place of yellow.

## What happens

The town starts with a road in from the east, a power station, and ten lots marked out: six for houses, two for shops, two for works. Leave it alone and they fill in a little over a minute.

HOUSE, SHOP and WORKS no longer put up a building. They mark a lot, shown by four pegs and a sign, and people build on it if the town wants one. A building has three sizes.

| Rule | Why it is there |
| --- | --- |
| A lot needs a road beside it. Without one it is not built on, and a building there shrinks until it is gone | Roads are what the player lays first, and taking one away should matter |
| The town wants houses while there is work for the people in them | Houses alone do not grow: people need jobs |
| It wants shops and works while there are people to use and staff them | Shops and works alone do not grow either |
| Past the smallest size, a building needs power. One station serves 48 sizes | A town outgrows its first station, and the player has to notice |
| A house beside a built works stays at the smallest size | Where things go should matter, not only how many there are |
| Each lot is looked at about one month in four, by chance | So a street fills a house at a time, not all at once |

The bottom lines show the tool, the people (each size of house counts one), the block's name, what is under the cursor with its size, and what the town needs: H for houses, S for shops, W for works, and PWR for power, spelt out because P could be a park.

## What it measured

Flat out, one pass over all 864 lots of the test world, which the rules call a month, takes **35 frames: a little over half a second**, in the time left over from drawing the picture. A step costs 841 cycles at most.

Michael played it at that speed on 2026-12-13 and found it too fast. The rules now look at 8 lots a frame, so **a month takes 108 frames, nearly two seconds**. `B_SPEED` in `src/rooms/block.inc` sets it. The full game's world of 64 blocks is seven times the size: flat out, a month there would take about four seconds, so two seconds is not possible there without a change, such as working the town out a district at a time.

## What to look at

1. Is marking lots and watching them fill the game you had in mind?
2. Do the three sizes of each building read as small, middling and large?
3. Is a month of two seconds about right?
4. Is NEED HSW PWR clear?
5. Do the rules feel fair? Each one is a guess and easy to change.

## How it is made

The look test, copied, and three additions.

| File | What |
| --- | --- |
| `tools/town.py` | The pictures, the starting world, and the rules in Python (class `Town`) |
| `src/rooms/sim.inc` | The same rules in 6507 assembly, in a slice of their own. It looks at one lot each time it is called |
| `tests/test_grow.py` | Runs the cartridge and the Python rules side by side. After every frame the two worlds must be the same, all 864 lots, through growing, building and shrinking |
