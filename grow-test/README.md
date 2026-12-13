# The grow test

The second ROM. The look test's block of lots, with a town that grows by itself, money to found it with, tax, upkeep, a way to lose, and a report card. It is where the game's rules are tried.

![Bare land and $2000](shots/start.png)

![The report card](shots/card.png)

The world is still nine blocks, and there is no title screen, no levels and no disasters yet.

## Play it

```
make          build build/growtown.bin
make run      play it in Stella
make test     run it beside the rules in Python
make shot     save a screenshot in shots/
```

In Stella, F2 is RESET and F1 is SELECT (on a Mac laptop, hold Fn too). The arrow keys are the stick and the space bar is fire.

| Control | What it does |
| --- | --- |
| Stick | Moves the cursor a lot at a time. Off an edge of the screen is the next block |
| Fire | Uses the tool shown at the bottom left |
| Fire held, with left or right | Chooses the tool |
| SELECT | The next tool |
| RESET | Starts again |
| Right difficulty switch | B: bare land. A: the starter town, with a road, a power station and ten marked lots. Read when the game starts, so set it and press RESET |
| Left difficulty switch | B: the solid picture. A: scanlines |
| TV type switch | Colour: yellow. Black and white: green |

## What happens

You start on bare land with $2000. Nothing is built until you build it.

| Tool | Cost | What it does |
| --- | --- | --- |
| ROAD | $10 | A lot of road. Roads join up |
| HOUSE, SHOP, WORKS | $10, $20, $30 | Marks a lot, shown by four pegs and a sign. People build on it if the town wants one. A building has three sizes |
| POWER | $500 | A power station |
| PARK | $50 | A park. It does nothing yet but cost money |
| CLEAR | $5 | Back to grass |
| TAX UP, TAX DOWN | free | The rate of tax, 0% to 9%. It starts at 5% |
| REPORT | free | Shows the report card over the block. Fire again puts the block back. The town waits while the card is up |

The rules, each with what it is for. Every number is a first guess and easy to change.

| Rule | Why it is there |
| --- | --- |
| A lot needs a road beside it. Without one it is not built on, and a building there shrinks until it is gone | Roads are what the player lays first, and taking one away should matter |
| The town wants houses while there is work for the people in them | Houses alone do not grow: people need jobs |
| It wants shops and works while there are people to use and staff them | Shops and works alone do not grow either |
| Past the smallest size, a building needs power. One station serves 48 sizes | A town outgrows its first station, and the player has to notice |
| A house beside a built works stays at the smallest size | Where things go should matter, not only how many there are |
| Each lot is looked at about one month in four, by chance | So a street fills a house at a time, not all at once |
| Twelve months make a year. At its end tax comes in: the rate x $2 for every size of every building | Money has to come from the town, so a bigger town can afford more |
| And upkeep goes out: $1 for each lot of road, $20 for each power station, $5 for each park | So what is built has to earn its keep |
| The higher the tax, the less often a building grows. At 8% or 9%, now and then one shrinks: people leave | Tax is a choice with a cost, not a tap to turn full on |
| A town that cannot pay its upkeep has $0 and is in debt. In debt at two year ends running, it is bankrupt: the rules stop and nothing can be built | The way to lose |

The bottom lines show the tool and its cost, the funds, the people (each size of house counts one), what is under the cursor with its size, and what the town needs: H for houses, S for shops, W for works, and PWR for power. At a year's end the bottom left shows the year's news for a few seconds, such as `YR02 +0185 B`: the year, tax less upkeep, and the year's grade.

## The report card

Michael asked for one after playing the money build, on 2026-12-13: a short one at each year's end, which is the news line above, and a full one when asked for, which is the REPORT tool.

| Line | What it says |
| --- | --- |
| RANK | Camp, village from 10 people, town from 40, city from 120 |
| PEOPLE, SHOPS, WORKS | Each count now, and UP, DOWN or SAME against the last year's end |
| LAST YEAR TAX, UPKEEP, GAIN | The last year's books |
| FUNDS | The money now |
| GRADE | The last year's grade, and beside it the worst thing wrong now: NEEDS POWER, IN DEBT or BANKRUPT |

The grade starts at A and is one lower for each of these, so that it names what to fix:

| One grade lower if | Why |
| --- | --- |
| The year lost money | The town has to pay its way |
| The town could not pay | Debt is one year from losing |
| The power stations cannot serve the town | Nothing grows past the smallest size without power |
| The people are no more than a year before, while some house lot is below its largest size | A town that has stopped growing, or is driving people out with tax, should not get an A. A town whose house lots are all full size has nowhere to put more people, so it is let off: Michael asked for that on 2026-12-13 |

A bankrupt town gets F. Bare land with nothing built gets a C: no power and no people.

## What it measured

Flat out, one pass over all 864 lots of the test world, which the rules call a month, takes **35 frames: a little over half a second**, in the time left over from drawing the picture. A step costs 841 cycles at most.

Michael played it at that speed on 2026-12-13 and found it too fast. The rules now look at 8 lots a frame, so **a month takes 108 frames, nearly two seconds**. `B_SPEED` in `src/rooms/block.inc` sets it. The full game's world of 64 blocks is seven times the size: flat out, a month there would take about four seconds, so two seconds is not possible there without a change, such as working the town out a district at a time.

## What to look at

1. Is $2000 the right start? A first town of a power station, a street and a dozen lots costs about $700.
2. Is a year (about 22 seconds) the right wait for money?
3. Is tax worth thinking about? In the test, a small town earned $185 a year at 5%, and $209 at 9% with a third of its people gone. High tax may pay too well.
4. Is going bankrupt fair, and does the game tell you clearly enough that you are in debt?
5. Choosing TAX UP and TAX DOWN as tools is a stopgap. Where should tax be set?
6. What should a park do?
7. Does the grade feel fair?
8. REPORT as a tool costs no button. Is that where it belongs, and should the survey map go the same way?

## How it is made

The look test, copied, and these additions.

| File | What |
| --- | --- |
| `tools/town.py` | The pictures, the starting world, the costs, and the rules in Python (class `Town`) |
| `src/rooms/sim.inc` | The same rules in 6507 assembly, in a slice of their own. It looks at one lot each time it is called, and does the month's and the year's sums |
| `src/rooms/text.inc` | The two lines of text |
| `src/rooms/card.inc` | The report card, in a slice of its own |
| `tests/test_grow.py` | Runs the cartridge and the Python rules side by side. It founds a town on bare land, lets it grow, puts the tax up, then spends everything until the town is bankrupt. After every frame the two must agree: all 864 lots, the counts, the needs, the money and the numbers kept for the report card. It asks for the card five times and reads every line of it |

The console's 128 bytes of memory are full. What the report card needs from the last year's end (the three counts, the tax, the upkeep and the grade) is kept in the cartridge's RAM, after the world, and `StatRd` and `StatWr` in `src/cart_fixed.inc` reach it. The rest of the town's numbers can move there the same way.

## A fault this found in the kit

The kit reads two small tables, `PlaceP0` and `PlaceP1`, while it places the picture, and counts the cycles. The report card's code moved them so that one lay across the end of a page of memory, where reading it takes a cycle longer, and every other frame of the solid picture sat 3 dots to the right. The test did not see it, because it reads the picture from memory and not from the screen; a screenshot did. `src/main.asm` now stops the build if it happens again. The kit itself (`atari-lab-kit`) should carry that check.
