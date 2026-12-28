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

In Stella, F2 is RESET and F1 is SELECT (on a Mac laptop, hold Fn too). The arrow keys are the stick and the space bar is fire. A second stick, if you want one, is Y, G, H and J, with F for fire.

On the title screen, up and down choose a line, left and right change it, and fire starts.

| Level | Money | Start |
| --- | --- | --- |
| EASY | $3000 | A starter town: a road, a power station and ten marked lots |
| NORMAL | $2000 | Bare land |
| HARD | $1500 | Bare land |

Michael agreed these on 2026-12-13. PICTURE is SOLID, which flickers, or SCANLINES, which do not.

YEARS is how long the game is, and the people to have by the end of it.

| Years | The goal | A bar of the charts | The town's pictures |
| --- | --- | --- | --- |
| 10 | 80 people | A year | Years 3, 6 and 10 |
| 25 | 200 people, a city | A year | Years 5, 15 and 25 |
| 50 | 500 people | Two years | Years 10, 30 and 50 |
| 99 | 1,000 people | Four years | Years 20, 60 and 99 |

A game starts at 25, as it was before there was a choice. Michael asked for the choice and picked the lengths and goals on 2026-12-28; the last goal came from [simulated games](../SIMULATIONS.md). On NORMAL, 99 years take 50 to 80 minutes.

FOCUS is what the game is about. A month into the goal's year the town gets a final grade, A to F, and the focus says what for. It has a screen of its own (below, The final grade's screen), the news line shows it too (`FINAL:  B`), and the town plays on.

| Focus | The final grade |
| --- | --- |
| MONEY | By the funds: A from $8000, B from $6000, C from $4000, D from $2000. In a game of 10 years, by what the last year made, its tax less its upkeep: A from $400, B from $300, C from $200, D from $100, and F if the town is in debt |
| LEARNING | The report card's LEARN grade; F if the town is in debt |
| LEISURE | The report card's LEISURE grade; F if the town is in debt |
| ALL ROUND | The worst of MONEY, SAFE, LEARN and LEISURE on the report card |

LAND is the ground the game is played on. Five are always the same, RANDOM is a new one each game, and right of RANDOM are `NO. 000` to `NO. 255`: any of the 256 lands RANDOM can draw, by its number. Left and right change the number, and a stick held runs through them.

| Land | What it has |
| --- | --- |
| RIVER BEND | A river down the west, one large lake, some woods |
| LAKELAND | Five lakes, no river |
| FOREST | Thick woods, a river across the south, a small lake |
| CROSSING | Wide rivers: one down the east and one across the north |
| PLAINS | Almost nothing: a few trees, no water, so no floods |
| RANDOM | Woods, up to four lakes and up to four rivers, by chance |

![The survey map of CROSSING: two wide rivers](shots/map-crossing.png) ![The survey map of LAKELAND: five lakes](shots/map-lakeland.png)

No map is stored in the cartridge. It draws each land from a number: clumps of woods, then lakes, then rivers that wander inside a band. A named land has its own number; RANDOM takes a number from 0 to 255 from how long the title screen was up, so it is different most games. The town office shows the number (`LAND NO. 137`), and after a RANDOM game it is the number waiting right of RANDOM on the title, so a good land can be played again or passed on. Michael asked for this on 2026-12-15. Nothing is drawn across the block the game starts in. Michael asked for a choice of lands with one random, on 2026-12-13, so that games differ and each land asks for a different town.

**Land value.** A house with water, woods or a park on one of its four sides has a view. Its name shows a plus, `HOUSE +2`, and its size counts twice for tax. So the riverbank is worth building on, a flood can take it away, and clearing woods for houses costs the houses beside them their view. A house notices a change beside it the next time it is looked at for growing, which can take a few months.

**Sound.** The news comes with four notes on the second voice: rising for a year in profit, falling for a loss, low in debt, an alarm for a fire, two low notes when the water is rising, a rumble for a flood and a fanfare for the final grade. A soft tick sounds when a building on the block in view grows, shrinks or burns. The tunes cost no memory: the note is worked out from how long the news has left to show. The test checks which notes reach the sound chip. It cannot hear them, so whether they are pleasant is for Michael's ears.

The focus cannot be changed during a game: a goal you can swap stops being a goal. The five choices are remembered until the console is switched off. The title no longer says FIRE TO START, to make room for the lines.

In the game:

| Control | What it does |
| --- | --- |
| Stick | Moves the cursor a lot at a time. Off an edge of the screen is the next block |
| Fire | Uses the tool shown at the bottom left |
| Fire held, with left or right | Chooses the tool |
| SELECT | The next tool |
| RESET, held for two seconds | Back to the title screen. A touch only says HOLD RESET, so one slip does not lose a town |
| TV type switch | Colour: the picture in the town's colour, its last two lines in blue and white, and a title like a sunset. Black and white: greens, and white |

**A second stick (2026-12-20).** A joystick in the right port is a short way to what the first stick and the office already do. It is never needed: the whole game plays on one stick, as before.

| Second stick | What it does |
| --- | --- |
| Left or right | Chooses the tool |
| Up | Opens the town office |
| Fire | Opens the survey map. Move the mark with the first stick; fire on either stick goes there |
| Fire, while the office, the card or the map is up | The same as fire on the first stick |

The 2600 cannot tell whether a stick is plugged in: an empty port reads as a stick nobody is pushing. So the game always listens to the right port, and with nothing there nothing happens. Michael asked for this on 2026-12-20, after the Raiders of the Lost Ark cartridge, which keeps its items on the second stick. Down is left free. To find the byte of memory it needed, the two flags for fire held (held, and held to change the tool) became one byte with three values. The test plays a game with a second stick as well as the rest with one.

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

### What a press may do

A tool builds on grass, on woods, and on a marked lot with nothing standing on it yet. Anything else has to be cleared first, and CLEAR takes whatever is there. Until 2026-12-22 a tool replaced what was under the cursor, so ROAD on a $500 power station took the station and HOUSE on a full-size house left an empty lot.

A press that does nothing costs nothing, plays a low note and gives the reason in the news' place for a second and a half: NO MONEY, NOT ON WATER, CLEAR FIRST, NOTHING HERE (CLEAR on grass) or ALREADY HERE. The town's own news is never covered by one.

### The town office

Fire with the OFFICE tool opens it over the block:

```
TOWN OFFICE RIVER BEND

  > TAX RATE      5%
    REPORT CARD
    SURVEY MAP  PLAIN
    PACE        NORMAL
    NEW TOWN    NO
    BACK TO TOWN
MONEY           BY YR 25
```

Up and down move the mark. The top line names the land. On the tax line, left and right change the rate, 0% to 9%; it starts at 5%. On the map's line they choose what the map shows: PLAIN, or the reach of PARKS, SAFETY, SCHOOL or HEALTH. On the pace's line they choose SLOW, NORMAL or FAST. On NEW TOWN they choose NO or YES, and fire at YES goes to the title screen; moving off the line makes it NO again. Fire on the card's line, the map's or the last opens it.

**Pace** is the least a month may take: 240 frames at SLOW, 120 at NORMAL (what the game had before), 60 at FAST. It is a floor and not a speed: the test's town of a few blocks gets its 60 frames at FAST, and a whole-world city needs about 12 seconds a month whatever the pace.

**A service's reach.** With the map's line on a service, the survey map turns over every block that service serves: the block is lit and what is built in it is dark. It reads the same numbers the rules use, which are counted at the year's end. This is for the player who could not see why a block was unserved. Fire on the report card, or on a block of the map, goes back to the town. The last line is the focus chosen on the title, and when the final grade comes; after that it shows the grade, as in `MONEY            FINAL B`. The office is there so that the strip of tools holds only things to build, however many buildings are added later.

### The final grade's screen

A month into the goal's year the block gives way to a screen with the year, YOUR FINAL GRADE, the grade and the focus. After about four seconds it shows the town at the start of year 5, then of year 15, then in year 25 (or the three years in the table above), and the grade again, round and round until fire, which puts the block back. Michael asked for the grade to mark the end, and for a slide show of the town early, midway and late, on 2026-12-15.

The pictures are the survey map's dots, a bit a lot, 768 bytes each, in three RAM banks of their own (9, 10 and 11), so the cartridge now asks for 12K of RAM where it asked for 9K. A picture is taken a few bytes a frame in the time the rules would have had; the town waits for it, about a second and a half.

The rules, each with what it is for. The numbers were first guesses, then tuned with simulated players: see How the numbers were checked and tuned, below. Where a later row changes an earlier one (fire houses became SAFETY, ranks are earned by people), the later row is the rule.

| Rule | Why it is there |
| --- | --- |
| A lot needs a road beside it. Without one it is not built on, and a building there shrinks until it is gone | Roads are what the player lays first, and taking one away should matter |
| The town wants houses while there is work for the people in them | Houses alone do not grow: people need jobs |
| It wants shops and works while there are people to use and staff them | Shops and works alone do not grow either |
| Past the smallest size, a building needs power. One station serves 48 sizes | A town outgrows its first station, and the player has to notice |
| A house beside a built works stays at the smallest size | Where things go should matter, not only how many there are |
| Each lot is looked at about one month in four, by chance | So a street fills a house at a time, not all at once |
| Twelve months make a year. At its end tax comes in: the rate, in dollars, for every size of every building | Money has to come from the town, so a bigger town can afford more |
| At a rate of 6 or more a building needs more luck to grow: three chances in eight at 6 and two at 7, where 5 has six. At 9 nothing grows but houses a park serves, or any house in a boom year | Found with simulated players, 2026-12-22: starting at 7 and dropping to 5 once rich beat every other line, with a city in year 18 and an A in every focus. A young town has no large buildings to lose, so the rule below cost it nothing. Now it gains nothing over 5 |
| At a rate of 6 or more nothing grows to its largest size | Found with simulated players, 2026-12-14: money is what holds a town back, so without this a high rate was always the best. Now a high rate is money sooner and a thinner town |
| And upkeep goes out: $4 for each lot of road, $64 for each power station, $5 for each park | So what is built has to earn its keep |
| The higher the tax, the less often a building grows. At 8% or 9%, now and then one shrinks: people leave | Tax is a choice with a cost, not a tap to turn full on |
| A park serves the block it stands in: houses there grow whatever the tax, and their people never leave because of it. $5 a year to keep | A park has to be worth its $50. It makes high tax a plan: served blocks put up with it |
| Now and then a building catches fire and burns down to its bare marked lot, which is built on again in time. About one building in 255 burns each month, so a town of 20 buildings loses one a year or so. The news says FIRE IN and the block, such as E4 | Something has to go wrong, or a town that makes money needs no more thought |
| A fire house serves the block it stands in: nothing there burns. It costs $200, and $20 a year to keep | Fire needs an answer that costs money |
| Fire and police are one building, SAFETY, which grows from watch house to station to headquarters. A fire now takes one size off a building and no longer razes it. In a town of 80 people or more (200 until 2026-12-22, when it was found that most games were over before it mattered), a shop outside a safety building's blocks is robbed now and then: the news says `ROBBERY E4`, and the shop pays no tax that year | Michael, 2026-12-14: two buildings placed the same way would be one decision made twice, and a real city has police. Crime costs money; fire costs buildings |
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
| The goal: be a city, 200 people, by the end of year 25. The report card shows it, and the news says NOW A CITY! In a game of another length it is a number of people, and the news says GOAL REACHED | A game needs an end to aim at. The town plays on after it |
| A town that cannot pay its upkeep has $0 and is in debt. In debt at two year ends running, it is bankrupt: the rules stop, and after three seconds of news a screen says so. Left and right there are the report card, the charts and the codes; fire is the title screen. It used to stop where it was, and Michael took it for a game that went on | The way to lose |

The bottom lines show the tool and its cost, the funds, the people (each size of house counts one), what is under the cursor with its size, and what the town needs: H for houses, S for shops, W for works, and PWR for power. At a year's end the bottom left shows the year's news for a few seconds, such as `YR02 +0185 B`: the year, tax less upkeep, and the year's grade.

## The report card

Michael asked for one after playing the money build, on 2026-12-13: a short one at each year's end, which is the news line above, and a full one when asked for, which the town office shows.

| Line | What it says |
| --- | --- |
| The second line | The rank: camp, village from 10 people, town from 40, city from 200. Beside it the goal: CITY BY YR25, then CITY IN and the year once it is one, or MISSED after year 25. In the other lengths the people take the place of CITY, as in 500 BY YR50 |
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

## The charts of the years

Michael asked for charts of how the town grew, on 2026-12-27. As each year ends the cartridge keeps its numbers, up to the final grade. Right and left on the report card show them, and go round: the card, the people, the money, the grades. They also come up by themselves after the final grade's screens.

![The people, year by year](shots/chart-people.png)

| Page | What it shows |
| --- | --- |
| PEOPLE | A bar a year, with a dotted line at the goal. Under it the year's fires, a dot high for each up to five, and its flood: low for a flood, high for a big one |
| MONEY | The funds as each year ended. Under it LOSS, a year that paid out more than it took in tax, and LUCK, a grant, a boom year or a fair |
| GRADES | A row for each subject on the report card, a bar a year: full height for an A, a single dot for an F, and nothing before the first count |

![The people of a game of 99 years, a bar for every four](shots/chart-long.png)

There is room for 25 bars, in the cartridge and in the code for a phone. So a bar is two years in a game of 50 and four in one of 99: the people, the money and the grades as the last of them ended, and the fires, floods, luck and losses of all of them. The 25th bar of 99 years is three. A game of 10 has bars three times as wide.

A plot counts to the smallest of a few tops that holds every year and the goal: 200, 400, 1,000, 2,000, 4,000 or 10,000 people, and $1,000, $2,000, $4,000 or $10,000. The top is written at its corner.

The grades were first to be five bars for the town as it is now. The report card already says that in letters, so they show every year instead.

Fifteen bytes a year are kept: people, shops, works, funds, the money grade, the four subjects, the fires, and a byte of flood, windfall, loss and debt. They sit after the pictures of the town, in two of those RAM banks, so the cartridge still asks for 12K. Shops and works are kept and not yet shown. `src/rooms/keep.inc` keeps them and `src/rooms/years.inc` draws them.

## The town on a phone

The last page after the charts is a QR code. A phone's camera opens it at https://reports.retroverse.studio/, which goes on to the page of this game: the town's charter, its years as charts, and its grades, to name, print and keep. Left on the report card is the quick way to it, and after the final grade it comes up by itself and stays for 25 seconds.

![The town as a code](shots/code.png)

The 6507 does all of it, in under two seconds:

1. The town is packed into bytes: 17, and 3 for each year. `tools/report.py` says what each one is.
2. They become letters, six bits each, after the page's address. Twenty-five years are 124 letters.
3. Forty more bytes are worked out from those, which let a phone mend squares it misreads.
4. The code of an empty message is copied from the ROM, and every 1 in the message turns one square over. The code is on show meanwhile, so it can be seen to settle.

The code is the fine one of [`qr-test/`](../qr-test/README.md): 45 squares across, drawn with the two players, three copies of each, a square one dot wide and two TV lines high. It does not flicker, whichever picture the title screen chose. Its squares sit in the RAM of the picture they replace. The loop that draws them has to read that RAM while the beam crosses, when no ROM slice is in reach, so it is copied into the same RAM and runs there. No more RAM is asked for than before.

The page is a room of its own to the kit, so that it can have its own kernel. The town waits underneath with its variables in place, and the page works in the bytes that are free while a chart is up.

A number picked by when fire was pressed on the title screen goes with the report, so that the web page knows the same town when it is scanned again. Nothing about the player is in the code.

### The town's own codes

Right of that code are the town's: every road and building, for the page to make a book of. Bare land is not sent, because the page can draw it from the land's number.

`src/rooms/city.inc` asks a string of yes or no questions about each block that has anything on it: is this lot built on, is it a road, how big is the house. Each question has a chance of a yes, which moves with every answer, and a likely answer takes much less than a bit (an arithmetic coder, as in the VP8 film format). `tools/city.py` does the same in Python. The ten simulated towns take 19 to 123 bytes, one or two codes of 90. Fourteen codes is the most, about 1,260 bytes, and a world built nearly full does not fit.

The packing starts as soon as the report's code is whole, while a phone is being pointed at it. For a town of six blocks it takes about four seconds. The packed bytes sit after the lots in five of the world's RAM banks, so the cartridge asks for no more RAM.

## The colours

Michael's idea of 2026-12-28: a colour for what the stick and fire will do, a colour for what there is to know, and a colour for the town that changes as it grows.

| Colour | For |
| --- | --- |
| Light blue | What the stick and fire will do: the tool's line, and the bottom line of the maps, charts and codes |
| White | What there is to know: the lot, the news, the needs |
| Brown, yellow, green, violet | The town, by its rank: a camp, a village from 10 people, a town from 40, a city from 200 |
| Red | The town, in debt or bankrupt |

![The same block as a camp, a village, a town and a city](shots/ranks.png)

The colour follows the size and not the focus, which never changes in a game, nor the money's grade, which is A or B nearly every year of a town that does well. Of 27 simulated games two fell back a rank, for a month or a few, as they passed 40.

The picture has one colour at a time, but the colour may change from one TV line to the next. The kit stops for one dark line above each of the two lines of text and changes the colour there (`KIT_TEXT_COLOUR`), and the frame's second share of time for the rules is two lines shorter. The three colours are worked out every eighth frame (`Colours` in `src/rooms/years.inc`). That line is felt only when nearly all of the 6,144 lots are built on: a month there takes 14.0 seconds and took 12.6. A simulated city of 330 people works its month out in 100 frames, inside the 120 a month is held to.

The name on the title screen runs from yellow to purple down its rows. The colours are in ROM, a byte a row, and so is the picture, so the title has a kernel of its own that reads both. Nothing is left to draw there but the four choices.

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

## How the numbers were checked and tuned

The rules are written twice, in Python (`tools/town.py`, class `Town`) and in the cartridge's assembly. The Python is used three ways.

**1. To hold the cartridge to the rules.** `make test` runs the cartridge in a model of the 6507 beside the Python town. After every frame the two must agree on every lot, every count and every sum: the tax, the upkeep, the people each service serves, the grades. So each calculation in the game is done twice by different code, and a difference stops the test. It also measures the time each step takes against what the picture leaves over. The test is in 25 parts that run side by side, about a minute in all, and `python3 tests/test_grow.py fire flood` runs only the parts named.

**2. To make the cartridge's tables.** The costs, the tax and upkeep numbers, the pictures and the lands' numbers are written once, in `town.py`, and `make` writes them into the assembly. A number is changed in one place.

**3. To play the game by the hundred.** `tools/tune.py` plays games of the Python rules as 18 kinds of simulated player: a planner, a hasty one, a careless one, one with no services, one with only parks, one with only schools, one at each rate of tax, four who change the tax part way, and so on. [The simulated games](../SIMULATIONS.md) has the results for all four lengths, and how to play the games again.

```
python3 tools/tune.py -n 16 -l NORMAL        16 games of every player, and a table
python3 tools/tune.py -p planner -s COST_SHOP=60     one player, with a number changed
python3 tools/search.py 120 out.jsonl        try 120 sets of numbers against the target
```

`tools/search.py` tries sets of numbers at random, then varies the best, and marks each set against a target Michael agreed on 2026-12-14: the planner has a city about year 15 to 20, the hasty and the careless do worse, HARD is harder and can still be won.

What that found, and what was done:

| Found | Done |
| --- | --- |
| With the first numbers every player ended with all the money the game counts, and the hasty one did best | Tax per size halved; a road costs $4 a year to keep and a power station $64; a shop costs $40 and a works $50; a city is 200 people; HARD starts with $1500 |
| No set of numbers made tax a real choice: money holds a town back, so the highest tax that keeps people was always best | A new rule: at a rate of 6 or more nothing grows to its largest size |
| The four services (park, safety, school, health) each have to earn their place | Checked with the players that leave some out: with none, a city in a quarter of games and about a hundred fires a game; schools alone or parks alone still make a city and end rich, and fail the ALL ROUND grade; all four give the planner an A all round |
| Low tax never pays; raising it once rich is the best line found for money, and costs people | Left for the player to find. The money for each final grade was left as it was |

Michael played the tuned build on 2026-12-15 and kept the numbers. The table of all 18 players is in the strategy guide on the web page (`site/strategy.html`); run `tune.py` again and update it if a number changes.

## Limits known

- The people shown stop making sense past 9,999. A town would need over 3,300 full house lots to get there.
- Power stations are counted to 255, so no more than 12,240 sizes of building can have power.
- A year's tax and a year's upkeep are each counted to $9,999 and no higher.
- The cartridge now uses 12K of its RAM. It has not been tried on a Harmony or UnoCart.

## How it is made

The look test, copied, and these additions.

| File | What |
| --- | --- |
| `tools/town.py` | The pictures, the starting world, the costs, and the rules in Python (class `Town`) |
| `tools/tune.py` | Simulated players, to tune the numbers: plays the Python rules for 10, 25, 50 or 99 years in 18 ways, prints what each gets, and saves every game if asked |
| `results/` | Its tables, for the four lengths. The games themselves are not kept: the command makes them again |
| `tools/search.py` | Tries sets of numbers with those players and marks each against what is wanted |
| `src/rooms/sim.inc` | The same rules in 6507 assembly, in a slice of their own. It looks at one lot each time it is called, and does the month's and the year's sums |
| `src/rooms/title.inc` | The title screen. Its picture is written by `tools/town.py`: big letters over a street of the game's own lots |
| `src/rooms/text.inc` | The two lines of text |
| `src/rooms/card.inc` | The report card, in a slice of its own |
| `src/rooms/keep.inc` | The years as they end, the pictures of the town, and the final grade's screens, in a slice of their own |
| `src/rooms/years.inc` | The charts of the years, the colours, and the end of a bankrupt town, in a slice of their own |
| `src/rooms/code.inc`, `src/rooms/pack.inc` | The town as a QR code: the page, its kernel and the squares, and in the next slice what the code says |
| `tools/report.py`, `tools/send.py` | What the report holds, and the same code made in Python, with the tables the cartridge starts from |
| `tools/city.py` | The town itself, every road and building, packed for the codes after the report's, as `src/rooms/city.inc` packs it. The report page makes a book of it |
| `tools/chart_shots.py` | Pictures of the charts, the ranks' colours and the end of a bankrupt town, for this page and the manual |
| `tests/test_grow.py` | Runs the cartridge and the Python rules side by side. It founds a town on bare land, lets it grow, puts the tax up, then spends everything until the town is bankrupt. After every frame the two must agree: all 6,144 lots, the counts, the needs, the money and the numbers kept for the report card. It asks for the card five times and reads every line of it, and checks the survey map dot for dot. It also runs a city that covers the whole world for two years beside the model, as the worst case for time. Four parts play a game of each length to its end, with every year kept beside the model, its charts dot for dot and its final grade, and another draws the charts of made-up years of every size. Another compares the QR code square for square, for towns of 0 to 25 years. Another runs 600 month ends in a town that fills the world, because the month's sums are the longest thing the rules do |

The console's 128 bytes of memory are full. What the report card needs from the last year's end (the three counts, the tax, the upkeep and the grade) is kept in the cartridge's RAM, after the first bank's lots, and `StatRd` and `StatWr` in `src/cart_fixed.inc` reach it. The rest of the town's numbers can move there the same way.

## A long frame at a month's end

In a town that fills the world, about one month end in a hundred ran a line or more over, which can show as a flicker. The world's last lot and the month's sums shared a step, and together they could take 55 ticks of the timer where 52 were left. The full test of the charts happened on it, and the build before the charts had it too. Since 2026-12-27 the sums are a step of their own, 34 ticks at most.

## A file Stella would not start

Opened as a file, the ROM did not start in Stella, though `make run` worked, because that names the cartridge type. Stella works the type out from the bytes, and takes three copies of the letters CDF as the mark of a CDF cartridge. The game had three tables of the grades' letters, ABCDF. Michael found it on 2026-12-27. One table is now stored with its bits turned over, and the test counts the letters.

## A fault this found in the kit

The kit reads two small tables, `PlaceP0` and `PlaceP1`, while it places the picture, and counts the cycles. The report card's code moved them so that one lay across the end of a page of memory, where reading it takes a cycle longer, and every other frame of the solid picture sat 3 dots to the right. The test did not see it, because it reads the picture from memory and not from the screen; a screenshot did. `src/main.asm` now stops the build if it happens again. The kit itself (`atari-lab-kit`) should carry that check.

## A dot that a car took with it

A lane has a lit dot at the edge of its lot when the road does not go on. If the next lot was cleared while a car stood on that very place, the car turned the dot off as it left, and the kerb had a hole until the block was drawn again. It was rare, and an old fault: the test came on it on 2026-12-28, when a change elsewhere gave its cars new luck. A car there now looks whether the road still goes on, and is taken away if not.
