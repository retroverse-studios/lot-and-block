# The grow test

The second ROM. The look test's block of lots, with a town that grows by itself, money to found it with, tax, upkeep, a way to lose, a report card and a survey map of the whole world. It is where the game's rules are tried.

![The title screen](shots/title.png)

![Bare land and $2000](shots/start.png)

![The report card](shots/card.png)

![The survey map of RIVER BEND: a river and a lake](shots/map.png)

The world is the full size: 8 blocks by 8, which is 6,144 lots. It has a title screen with three levels, four things to aim for and six lands, and fires and floods.

## Play it

```
make          build build/growtown.bin
make run      play it in Stella
make test     run it beside the rules in Python
make shot     save screenshots of the title and the start in shots/
make site     copy the ROM and screenshots to the web page
```

In Stella, F2 is RESET and F1 is SELECT (on a Mac laptop, hold Fn too). The arrow keys are the stick and the space bar is fire.

On the title screen, up and down choose a line, left and right change it, and fire starts.

| Level | Money | Start |
| --- | --- | --- |
| EASY | $3000 | A starter town: a road, a power station and ten marked lots |
| NORMAL | $2000 | Bare land |
| HARD | $1500 | Bare land |

Michael agreed these on 2026-12-13. PICTURE is SOLID, which flickers, or SCANLINES, which do not.

FOCUS is what the game is about. A month into year 25 the town gets a final grade, A to F, and the focus says what for. The news line shows it (`FINAL:  B`), and the town plays on.

| Focus | The final grade |
| --- | --- |
| MONEY | By the funds: A from $8000, B from $6000, C from $4000, D from $2000 |
| LEARNING | The report card's LEARN grade; F if the town is in debt |
| LEISURE | The report card's LEISURE grade; F if the town is in debt |
| ALL ROUND | The worst of MONEY, SAFE, LEARN and LEISURE on the report card |

LAND is the ground the game is played on. Five are always the same, and RANDOM is a new one each game.

| Land | What it has |
| --- | --- |
| RIVER BEND | A river down the west, one large lake, some woods |
| LAKELAND | Five lakes, no river |
| FOREST | Thick woods, a river across the south, a small lake |
| CROSSING | Wide rivers: one down the east and one across the north |
| PLAINS | Almost nothing: a few trees, no water, so no floods |
| RANDOM | Woods, up to four lakes and up to four rivers, by chance |

![The survey map of CROSSING: two wide rivers](shots/map-crossing.png) ![The survey map of LAKELAND: five lakes](shots/map-lakeland.png)

No map is stored in the cartridge. It draws each land from a number: clumps of woods, then lakes, then rivers that wander inside a band. A named land has its own number; RANDOM takes its number from how long the title screen was up, so it is different every game. Nothing is drawn across the block the game starts in. Michael asked for a choice of lands with one random, on 2026-12-13, so that games differ and each land asks for a different town.

**Land value.** A house with water, woods or a park on one of its four sides has a view. Its name shows a plus, `HOUSE +2`, and its size counts twice for tax. So the riverbank is worth building on, a flood can take it away, and clearing woods for houses costs the houses beside them their view. A house notices a change beside it the next time it is looked at for growing, which can take a few months.

**Sound.** The news comes with four notes on the second voice: rising for a year in profit, falling for a loss, low in debt, an alarm for a fire, two low notes when the water is rising, a rumble for a flood and a fanfare for the final grade. A soft tick sounds when a building on the block in view grows, shrinks or burns. The tunes cost no memory: the note is worked out from how long the news has left to show. The test checks which notes reach the sound chip. It cannot hear them, so whether they are pleasant is for Michael's ears.

The focus cannot be changed during a game: a goal you can swap stops being a goal. The four choices are remembered until the console is switched off. The title no longer says FIRE TO START, to make room for the lines.

In the game:

| Control | What it does |
| --- | --- |
| Stick | Moves the cursor a lot at a time. Off an edge of the screen is the next block |
| Fire | Uses the tool shown at the bottom left |
| Fire held, with left or right | Chooses the tool |
| SELECT | The next tool |
| RESET | Back to the title screen |
| TV type switch | Colour: yellow. Black and white: green |

## What happens

On the normal level you start on bare land with $2000. Nothing is built until you build it.

| Tool | Cost | What it does |
| --- | --- | --- |
| ROAD | $10 | A lot of road. Roads join up |
| HOUSE, SHOP, WORKS | $10, $40, $50 | Marks a lot, shown by four pegs and a sign. People build on it if the town wants one. A building has three sizes |
| POWER | $500 | A power station |
| PARK | $50 | A park. Houses in its block grow whatever the tax, and their people do not leave because of tax |
| SAFETY | $200 | A watch house: fire and police in one. In its block nothing burns and no shop is robbed |
| HEALTH | $150 | A doctor. Houses in the blocks it serves do not get sick |
| SCHOOL | $100 | A school. Houses in its block can reach full size; elsewhere they stop at size 2 |
| LEVEE | $30 | A levee. A building beside one is never flooded |
| CLEAR | $5 | Back to grass |
| OFFICE | free | Opens the town office: a menu of the tax rate, the report card and the survey map. The town waits while it is up |

### The town office

Fire with the OFFICE tool opens it over the block:

```
      TOWN OFFICE

  > TAX RATE      5%
    REPORT CARD
    SURVEY MAP
    BACK TO TOWN
MONEY           BY YR 25
```

Up and down move the mark. On the tax line, left and right change the rate, 0% to 9%; it starts at 5%. Fire on another line opens it. Fire on the report card, or on a block of the map, goes back to the town. The last line is the focus chosen on the title, and when the final grade comes; after that it shows the grade, as in `MONEY            FINAL B`. The office is there so that the strip of tools holds only things to build, however many buildings are added later.

The rules, each with what it is for. Every number is a first guess and easy to change.

| Rule | Why it is there |
| --- | --- |
| A lot needs a road beside it. Without one it is not built on, and a building there shrinks until it is gone | Roads are what the player lays first, and taking one away should matter |
| The town wants houses while there is work for the people in them | Houses alone do not grow: people need jobs |
| It wants shops and works while there are people to use and staff them | Shops and works alone do not grow either |
| Past the smallest size, a building needs power. One station serves 48 sizes | A town outgrows its first station, and the player has to notice |
| A house beside a built works stays at the smallest size | Where things go should matter, not only how many there are |
| Each lot is looked at about one month in four, by chance | So a street fills a house at a time, not all at once |
| Twelve months make a year. At its end tax comes in: the rate, in dollars, for every size of every building | Money has to come from the town, so a bigger town can afford more |
| At a rate of 6 or more nothing grows to its largest size | Found with simulated players, 2026-12-14: money is what holds a town back, so without this a high rate was always the best. Now a high rate is money sooner and a thinner town |
| And upkeep goes out: $4 for each lot of road, $64 for each power station, $5 for each park | So what is built has to earn its keep |
| The higher the tax, the less often a building grows. At 8% or 9%, now and then one shrinks: people leave | Tax is a choice with a cost, not a tap to turn full on |
| A park serves the block it stands in: houses there grow whatever the tax, and their people never leave because of it. $5 a year to keep | A park has to be worth its $50. It makes high tax a plan: served blocks put up with it |
| Now and then a building catches fire and burns down to its bare marked lot, which is built on again in time. About one building in 255 burns each month, so a town of 20 buildings loses one a year or so. The news says FIRE IN and the block, such as E4 | Something has to go wrong, or a town that makes money needs no more thought |
| A fire house serves the block it stands in: nothing there burns. It costs $200, and $20 a year to keep | Fire needs an answer that costs money |
| Fire and police are one building, SAFETY, which grows from watch house to station to headquarters. A fire now takes one size off a building and no longer razes it. In a town of 200 people or more, a shop outside a safety building's blocks is robbed now and then: the news says `ROBBERY E4`, and the shop pays no tax that year | Michael, 2026-12-14: two buildings placed the same way would be one decision made twice, and a real city has police. Crime costs money; fire costs buildings |
| Health is the fourth service: DOCTOR, CLINIC, HOSPITAL, $150 and $20 a year. It reaches further than the others: a block each way, then two, then the whole world. Sickness makes a house a size smaller and the news says `SICKNESS`. It has two causes: a works next door, which a park serving the block prevents, and crowding in a house of size 3, which only health answers | Michael, 2026-12-14: a city without a hospital is missing something, and there are fewer hospitals than police stations. Parks buffer industry; a hospital lets the town grow up |
| Ranks are earned by the town's people and not by how many you build: a middle rank for every 64 people, a top rank for every 256. One is lost only when the people fall under half of that, so a town on the edge does not go up and down | Sixteen schools should not buy a university. The gap stops a hospital being lost, sickness rising, people leaving, and so on round |
| A rank goes up only on a building with the right thing beside it: a built shop or works for safety, a built house for the others. It comes down first on a building with nothing beside it | A well placed school is the one that becomes the college |
| Bad neighbours: houses beside a power station stay small, as beside a works. Houses beside an ARENA or a HOSPITAL stop at size 2. A works catches fire twice as often as anything else | Where a thing goes should matter for every building, and safety belongs near industry |
| Cars: up to four dots drive the roads of the block shown, in two lanes, keeping left. They turn at junctions by chance. One from the first person, more at each rank: 10, 40 and 200 people. No rule reads them | Michael, 2026-12-14: a dot or two on the roads makes the town feel alive |
| Windfalls, as news two months into the year: STATE GRANT, $500, in one year of grade A in four. BOOM YEAR, one year in eight when the town wants houses: houses grow whatever the tax. TOWN FAIR, one in eight when leisure is graded A or B: no one leaves over tax that year | Michael, 2026-12-14: good things should happen too |
| A school serves the block it stands in: houses there can reach size 3. Elsewhere a house stops at size 2. It costs $100, and $10 a year to keep | It gives the biggest houses, and so the most people and tax, a price |
| The three services work the same way. Each serves its own block, from the month after it is built: "cover your blocks" is a rule you can see on the map | One rule to learn for three buildings |
| Services grow with their numbers. You build only the basic one. Of every 4 of a kind the town makes one the middle rank, and of every 16 one the top rank: park, sports ground, arena; fire house, fire station, hospital; school, college, university. One change a year for each kind, and chance picks the building. Clear some and one comes back down | Michael asked for a mix that follows the town's size, on 2026-12-13: more schools give more colleges, and more colleges a university |
| The middle rank also serves the eight blocks round its own, and the top rank two blocks each way | A higher rank has to be worth having, in a way the map shows |
| About one year in four has a flood. In its fifth month the news says WATER RISING, and a month later every building on a lot that touches water goes under. One flood in four is a BIG FLOOD, which also reaches buildings two lots from water in a straight line. Rivers and lakes are the same. Roads, parks and bare lots are not harmed | Land by the water has to cost something, and the warning makes it a risk you chose, not a bolt from nowhere |
| A building under water counts for nothing: no people, no tax. Four months on the water goes by itself and the building is one size smaller. Nothing has to be cleared | Clearing each lot with the cursor would be a chore on a joystick, and would feel the same as fire |
| A building beside a levee is never flooded, even in a big flood. A levee costs $30 and nothing to keep | The answer you can buy. It leaves three ways to live by water: stay two lots back for free, sit one lot back and take the rare big flood, or pay for levees and build on the bank |
| The goal: be a city, 200 people, by the end of year 25. The report card shows it, and the news says NOW A CITY! | A game needs an end to aim at. The town plays on after it |
| A town that cannot pay its upkeep has $0 and is in debt. In debt at two year ends running, it is bankrupt: the rules stop and nothing can be built | The way to lose |

The bottom lines show the tool and its cost, the funds, the people (each size of house counts one), what is under the cursor with its size, and what the town needs: H for houses, S for shops, W for works, and PWR for power. At a year's end the bottom left shows the year's news for a few seconds, such as `YR02 +0185 B`: the year, tax less upkeep, and the year's grade.

## The report card

Michael asked for one after playing the money build, on 2026-12-13: a short one at each year's end, which is the news line above, and a full one when asked for, which the town office shows.

| Line | What it says |
| --- | --- |
| The second line | The rank: camp, village from 10 people, town from 40, city from 200. Beside it the goal: CITY BY YR25, then CITY IN and the year once it is one, or MISSED after year 25 |
| PEOPLE, SHOPS, WORKS | Each count now, and UP, DOWN or SAME against the last year's end |
| LAST YEAR TAX, UPKEEP | The last year's books |
| SAF, HLT, LRN, FUN | A grade for each service: safety, health, schools, parks. It is by the share of the people who live in a block the service does not serve: A up to an eighth, B up to a quarter, C up to a half, D up to three quarters, F beyond. Counted once a year, in the eleventh month, so a new town shows a dash until then |
| FUNDS | The money now |
| MONEY | The last year's grade, and beside it the worst thing wrong now: NEEDS POWER, IN DEBT or BANKRUPT |

The subjects are there so that the card grades more than money, and each has a plain way to raise it: serve more of the town's blocks. Michael asked for this on 2026-12-13.

The MONEY grade starts at A and is one lower for each of these, so that it names what to fix:

| One grade lower if | Why |
| --- | --- |
| The year lost money | The town has to pay its way |
| The town could not pay | Debt is one year from losing |
| The power stations cannot serve the town | Nothing grows past the smallest size without power |
| The people are no more than a year before, while some house lot is below its largest size | A town that has stopped growing, or is driving people out with tax, should not get an A. A town whose house lots are all full size has nowhere to put more people, so it is let off: Michael asked for that on 2026-12-13 |

A bankrupt town gets F. Bare land with nothing built gets a C: no power and no people.

## The survey map

The world is 96 lots by 64, and the picture is 96 dots by 64, so the map is one dot a lot with nothing left over. Roads and everything built are lit, water is every other dot, and land and woods are dark. Under it is the name of the block marked: columns A to H, rows 1 to 8. It takes about a second to draw.

The map is a tool because every button is taken. It is also the quick way across the world: 8 blocks by stick is 96 pushes.

## What it measured

The first test world was nine blocks. Flat out, one pass over its 864 lots, which the rules call a month, took **35 frames: a little over half a second**, in the time left over from drawing the picture. A step costs 841 cycles at most.

Michael played it at that speed on 2026-12-13 and found it too fast, so a month was held to nearly two seconds.

**The full world (2026-12-13).** The world is now seven times the size, in eight of the cartridge's RAM banks, a row of blocks to a bank. Looked at one lot at a time, a month there took 268 frames, 4.5 seconds. Most of the world is bare land or road, which the rules have nothing to work out for, so a step now goes over a whole run of those at once. With that:

| Town | A pass over the world, flat out |
| --- | --- |
| A dozen lots | 36 frames, 0.6 seconds |
| Nearly every lot built on: 5,905 of 6,144 | 390 frames, 6.5 seconds |

A month is held to **at least 120 frames, two seconds** (`B_SPEED` in `src/rooms/block.inc`), and takes longer only when the pass does. A big town, a third of the world, should stay near two or three seconds; that is worked out from the two rows above and not yet measured.

## What to look at

1. Are the three levels far enough apart? A first town of a power station, a street and a dozen lots costs about $700, so hard leaves $300.
2. Is a year (about 22 seconds) the right wait for money?
3. Is tax worth thinking about? In the test, a small town earned $185 a year at 5%, and $209 at 9% with a third of its people gone. High tax may pay too well.
4. Is going bankrupt fair, and does the game tell you clearly enough that you are in debt?
5. Tax, the report card and the map are in the town office, so the tools are only things to build. Is the office quick enough to reach?
6. Is "a service serves its block" clear in play? Are $50, $200 and $100 fair prices, and is one promotion a year too slow?
7. Are fires too many or too few, and is $200 for a fire house a fair price? Is "FIRE IN E4" on the news line enough to notice, with no sound yet?
8. Are floods too often, and too hard or too soft? Is a levee at $30 a lot worth it against staying back from the water?
9. Do the four grades and the focus make four different games? Are the MONEY marks ($8000 for an A) and year 25 right?
10. Is the title clear without FIRE TO START? Do the lands play differently, and is a RANDOM land ever unfair (too much water)?
11. Does the grade feel fair? And is a city by year 25 too easy or too hard? The year is a guess.
12. Is the map readable? Woods are not shown, and a marked lot looks the same as a full building.
13. Does a month of two seconds still feel right on the big world?

## Limits known

- The people shown stop making sense past 9,999. A town would need over 3,300 full house lots to get there.
- Power stations are counted to 255, so no more than 12,240 sizes of building can have power.
- A year's tax and a year's upkeep are each counted to $9,999 and no higher.
- The cartridge now uses 9K of its RAM. It has not been tried on a Harmony or UnoCart.

## How it is made

The look test, copied, and these additions.

| File | What |
| --- | --- |
| `tools/town.py` | The pictures, the starting world, the costs, and the rules in Python (class `Town`) |
| `tools/tune.py` | Simulated players, to tune the numbers: plays the Python rules for 25 years in 14 ways and prints what each gets |
| `tools/search.py` | Tries sets of numbers with those players and marks each against what is wanted |
| `src/rooms/sim.inc` | The same rules in 6507 assembly, in a slice of their own. It looks at one lot each time it is called, and does the month's and the year's sums |
| `src/rooms/title.inc` | The title screen. Its picture is written by `tools/town.py`: big letters over a street of the game's own lots |
| `src/rooms/text.inc` | The two lines of text |
| `src/rooms/card.inc` | The report card, in a slice of its own |
| `tests/test_grow.py` | Runs the cartridge and the Python rules side by side. It founds a town on bare land, lets it grow, puts the tax up, then spends everything until the town is bankrupt. After every frame the two must agree: all 6,144 lots, the counts, the needs, the money and the numbers kept for the report card. It asks for the card five times and reads every line of it, and checks the survey map dot for dot. It also runs a city that covers the whole world for two years beside the model, as the worst case for time |

The console's 128 bytes of memory are full. What the report card needs from the last year's end (the three counts, the tax, the upkeep and the grade) is kept in the cartridge's RAM, after the first bank's lots, and `StatRd` and `StatWr` in `src/cart_fixed.inc` reach it. The rest of the town's numbers can move there the same way.

## A fault this found in the kit

The kit reads two small tables, `PlaceP0` and `PlaceP1`, while it places the picture, and counts the cycles. The report card's code moved them so that one lay across the end of a page of memory, where reading it takes a cycle longer, and every other frame of the solid picture sat 3 dots to the right. The test did not see it, because it reads the picture from memory and not from the screen; a screenshot did. `src/main.asm` now stops the build if it happens again. The kit itself (`atari-lab-kit`) should carry that check.
