# Lot & Block: done and to do

The one list of what is built and what is next. [`BRIEF.md`](BRIEF.md) says what the game is and why; [`grow-test/README.md`](grow-test/README.md) has the rules as built. Update this file in the same commit as the work.

## Done

In the order built. All of it is in `grow-test/`, and its test checks each item.

- [x] A block of lots with a cursor and tools (`look-test/`)
- [x] Lots that are built on by themselves: houses, shops and works, wanted in balance
- [x] Roads and power: a lot needs both
- [x] Money: costs, tax, upkeep, debt and bankruptcy
- [x] A report card: a grade in each year's news, and the full card on request
- [x] The full world: 64 blocks, with a survey map that jumps to a block
- [x] A title screen with three levels and the choice of picture
- [x] The early build playing in the browser on the web page
- [x] Parks worth something: a house beside one grows whatever the tax
- [x] A goal: a city, 200 people, by year 25 (120 until the numbers were tuned)
- [x] Fire, and fire houses: a building burns down now and then, unless its block has a fire house
- [x] Safety: fire and police in one building. A fire takes a size off; shops in a town of 200 or more are robbed and pay no tax that year
- [x] Floods, and levees: a flood year in four, a big flood now and then, and a building beside a levee stays dry
- [x] Services that grow: parks, fire houses and schools serve their block and are promoted by ratio
- [x] Four subjects on the report card (MONEY, SAFE, LEARN, LEISURE), and a focus chosen on the title that decides the final grade in year 25
- [x] A choice of six lands on the title, one of them RANDOM
- [x] The town office: one OFFICE tool opens the tax rate, the report card and the survey map, so the tool strip holds only things to build
- [x] A second stick, 2026-12-20: in the right port, left and right choose the tool, up opens the office, fire the survey map. Never needed; with the port empty the game plays as before. Checked by the test; still to try with a second joystick in Stella, in the browser and on the console
- [x] From an audit, 2026-12-22, all agreed with Michael: a tool never replaces a building (CLEAR first), a press that does nothing says why, RESET wants holding and the office has NEW TOWN, a high tax slows a young town, robberies start at 80 people, and SURVEYING THE LAND shows while a land is drawn
- [x] A holder for the two joysticks, 2026-12-20: two printed trays joined by keys, for the CX40 and the CX40+, and a full-size template to check the fit or build one in wood (`tools/holder.py`, the models page). The sticks' sizes are published outer sizes, not measured bases; nothing has been printed or built yet

## To do, in order

Agreed with Michael on 2026-12-13. Stop and say so if the machine cannot do one.

1. [x] **Things that go wrong, and the services that answer them.**
   - [x] Fire, and fire houses to build and pay for
   - [x] Flood on lots near water, with levees
   - [x] **Services that grow** (agreed 2026-12-13). Three services, each serving the block it stands in: a park (houses put up with tax), a fire house (nothing burns), a school (houses reach full size; without one they stop at size 2). You only build the basic one. One in four of a kind is the middle rank and one in sixteen the top: sports ground and arena, fire station and hospital, college and university. Chance picks which is promoted, once a year. The middle rank also serves the blocks touching it, the top rank two blocks each way. Built: SCHOOL is the one new tool.
   - [x] **Four subjects on the report card:** Money, Safety, Learning, Leisure, each graded by how much of the town is served.
   - [x] **A focus chosen on the title screen:** MONEY, LEARNING, LEISURE or ALL ROUND. It decides the final rating at year 25. The office shows it; it cannot be changed in a game.
2. [x] **A choice of lands.** Five named lands and one RANDOM, chosen on the title screen. The cartridge draws them from a number; no map is stored.
3. [x] **Land value:** a house beside water, woods or a park has a view. The lot reads `HOUSE +2`, and its size counts twice for tax. It fitted: every frame still keeps time. Not yet done: nothing on the block's picture marks a view, and the `+` in the lot's name is not checked by the test.
4. [x] **Sound:** a four-note tune with the news: rising for a year in profit, falling for a loss, low in debt, an alarm for a fire, two low notes for water rising, a rumble for a flood, a fanfare for the final grade. A soft tick when a building in view changes. Not done: bankruptcy and reaching the goal have no tune of their own, the test only checks which notes are sent to the sound chip. Michael listened on 2026-12-15: "Sound sound fine."
5. [x] **Four services, agreed 2026-12-14.** Safety (fire and police together), health, learning, leisure.
   - [x] Safety and crime
   - [x] Health: DOCTOR, CLINIC, HOSPITAL, with a wide reach: a block each way, then two, then the whole world. Sickness makes a house a size smaller. It comes from a works next door, which a park prevents, and from crowding at size 3, which only health answers
   - [x] Windfalls, posted as news two months into the year: STATE GRANT ($500, one year of grade A in four), BOOM YEAR (one year in eight when the town wants houses: houses grow whatever the tax), TOWN FAIR (one in eight when leisure is graded A or B: no one leaves over tax)
   - [x] Against formula building (agreed 2026-12-14, after Michael put the design to a second model twice): a power station holds the houses beside it small; an ARENA or HOSPITAL holds them at size 2; a works catches fire twice as often; a middle rank is earned for every 64 people and lost under 32, a top rank for every 256 and lost under 128; a rank goes up only on a building with the right thing beside it (a built shop or works for safety, a built house for the others) and comes down first on one with nothing beside it
6. [x] **Traffic:** up to four cars on the roads of the block shown, each one dot. A road has two lanes, and the cars keep left, so a street has traffic both ways. They turn at junctions by chance and turn back at a dead end. One car from the first person, then more at each rank: 10, 40 and 200 people. They are for show: no rule reads them. They are dots in the picture and not the ball, which is the kit's cursor. Not done: nobody has watched them on a TV or in the browser yet, only in screenshots; a car starts in the middle of a street and not at the block's edge.
7. [x] **Tune the numbers** with simulated players and by playing: costs, tax, the goal's year, the levels. `grow-test/tools/tune.py` plays the Python rules for 25 years as 14 kinds of player (a planner, a hasty one, one with no services, one at each rate of tax and so on) and prints what each gets. First run, 840 games, numbers as they are now:
   - Money is no worry. Every player who builds ends at the $9,999 limit and none goes bankrupt. A year's tax is about ten times its upkeep.
   - The goal is easy. Every player who builds all three zones has a city by year 8 to 16 of 25.
   - Building as fast as possible, whatever the town wants, is the best way to play.
   - Tax at 7 brings more money than 5 and loses no people. Only 9 hurts.
   - Works beside houses, and power bought late, cost almost nothing.
   - HARD ends the same as NORMAL.
   - Services do matter: with no fire house a town has over 100 fires, and schools with no doctor bring 350 cases of sickness.
   The target agreed: the planner has a city about year 15 to 20, the hasty and careless do worse, tax at 5 and at 7 each cost something, HARD is harder than NORMAL. `grow-test/tools/search.py` tries sets of numbers against it (two searches, about 270 sets).
   - Best set so far, in the model only: tax halved (the rate for each size, not twice it), a road $4 a year to keep and a station $60, a shop $40 and a works $50, a city is 200 people, HARD starts with $1,500.
   - No numbers made tax a choice, so the model has one new rule to try: at a rate of 6 or more nothing grows to the largest size (`DENSE_RATE`, off until agreed). With it, 7 ends rich with a city about year 23, and 5 has the city about year 20 with less money.
   - Still open: a rate of 3 or less never pays its way, and 9 never makes a city.
   Michael agreed on 2026-12-14, and that a rate of 3 or of 9 being a poor choice is for the player to find out. The numbers and the rule are in the cartridge (a station is $64 a year, not $60: one shift for the 2600), and the test passes with them.
   Four more players who change the tax part way (2026-12-15, 24 games each on NORMAL):
   - Lowering the tax to 3 once rich gains nothing: the same city in the same year, and $2,700 at the end where the planner has $6,100. Low tax is a poor choice at any time. Michael has said that is for the player to find out.
   - Starting at 3 fails, as a steady 3 does.
   - Raising it to 7 once rich is the best line found: a city in year 20 as the planner has, about 20 fewer people, and nearly all the money the game counts. Starting at 7 and dropping to 5 gets the city a year sooner with less money.
   The money for each final grade ($8,000 for an A, then $6,000, $4,000, $2,000) is left as it is. With the new numbers the planner's middle game ends on $6,600 (a B), the careless player's on $4,300 (C), the hasty one's on $900 (F), and tax at 7 or no services reach an A.
   Michael played the tuned build on 2026-12-15: "Looks good, plays well."
8. [x] **How the game was made:** a story for a lay reader, linked from the landing page (asked for 2026-12-14). From finding no city builder in the 2600's catalogue to the game as it stands: the rules worked out in Python first, each idea tried, what was changed and why, and how each change was meant to give the player an interesting decision. Sources: the decisions table in `BRIEF.md`, this file, `PRIOR-ART.md`, the commit history and the session records. A first draft is `MAKING-OF.md`, in Michael's voice. Linked from the landing page's "How it is made" section at his word, 2026-12-15.
9. [x] **Manual**, with the "About This Cartridge" page: `site/manual.html`, linked from the landing page, 2026-12-15. On the same day, at Michael's word, "The job" on the landing page moved out of the player into a section of its own. The manual prints as an A5 booklet; nobody has printed it yet.
10. [x] **Box art and cartridge label**, 2026-12-15: `art/box.png`, and `tools/compose_print.py` makes the box front and back, both labels and their PDFs in `site/print/`. Michael asked for them to be made; he has not yet said whether he likes the painting. Nothing has been printed.

11. [x] **A book of survey maps**, asked for 2026-12-15: the five named lands, a square a lot, heavy lines on the edges of each screen, blocks named A to H and 1 to 8, woods shown. `site/maps.html` with a tab for each land, and a PDF. `tools/survey_maps.py` draws them from `town.py`'s `world()`.
12. [x] **Service buildings to 3D print**, asked for 2026-12-15: the game's 8 by 8 pictures as raised tiles, all twelve ranks and one plate of the four top ranks. `site/models.html`, `tools/service_models.py`. Every file is a closed solid by a program's count of edges. None has been through a slicer or a printer. Michael wanted standing buildings too, so `tools/building_models.py` makes four: arena, headquarters, university, hospital, each a height above a 40 mm plate so nothing overhangs.

13. [x] **More to download**, all four at Michael's word, 2026-12-15: the manual as a PDF (`site/print/lot-and-block-manual.pdf`, 28 A5 pages, printed from the page by Chrome with no window; make it again when the manual changes), a founder's planning pad (`tools/survey_maps.py`), a strategy guide marked as spoilers (`site/strategy.html`; its table is `tune.py -n 16 -l NORMAL`, and must be run again if a number in the game changes), and an A3 poster (`tools/compose_print.py`; the painting is enlarged about 3.5 times, so it is soft close to). A board game was thought about and left: the game is the town growing by itself.

## A report of your town, started 2026-12-27

Michael's idea: see how the town went, in the game as charts, and on a phone or a computer through a QR code, to print and to keep. The city itself could be printed as a book.

1. [x] A finer QR code, drawn with sprites: `qr-test/`. His phone read it from Stella on two screens, 93 bytes in a code. A console on a television is still to try.
2. [x] The game keeps each year's numbers, 15 bytes a year: people, shops, works, money, the five grades, fires, flood, windfall, loss and debt (2026-12-27).
3. [x] Charts in the game: people, money and grades, a bar a year. Right and left on the report card, and after the final grade. Built 2026-12-27. On the page, with the manual, since the same day. The page's ROM before that did not start in Stella when opened as a file (`grow-test/README.md`, A file Stella would not start).
4. [x] The report's code, and a web page that shows it, prints it and keeps a history of games in the browser: https://reports.retroverse.studio/lot-and-block/, in the [`reports`](https://github.com/retroverse-studios/reports) repo. The cartridge makes the code since 2026-12-27, on a page after the charts. Michael scanned it on 2026-12-28, and that build is on the page, with the manual.
5. [x] The city's codes, and the book: the survey map and a page for each built block. The book is on the report page since 2026-12-28, with [simulated towns](https://reports.retroverse.studio/lot-and-block/samples.html), and `grow-test/tools/city.py` says how a town is packed: 50 to 150 bytes, one or two codes. The cartridge makes those codes since later the same day (`grow-test/src/rooms/city.inc`). Still to do: scan them with a phone.
6. [ ] The same report from the browser player, the manual and the page.
7. [x] Ten Towns, a book of finished towns to study: `site/towns.html` and a PDF, linked from the landing page. Asked for and made 2026-12-28.
8. [x] The bottom two lines of every screen in a colour of their own, to stand apart from the map, and the title in colours like a sunset. Asked for and made 2026-12-28.
9. [x] Blue for what the stick and fire will do, white for what there is to know, and the town's colour by its rank, red in debt. Asked for and made 2026-12-28. The slot of ROM that is always in reach has 6 bytes left, and the block's own 5.
10. [x] An end for a bankrupt town, with the way to a new one. Michael found that the game seemed to go on. Made 2026-12-28.
11. [x] Districts in the book: the parts of a town that no road joins, each with its own colour and its own count of people. Made 2026-12-28, with [a simulated city and its country towns](https://reports.retroverse.studio/lot-and-block/samples.html) to look at.

Michael's ideas of 2026-12-28, to settle:

- **A choice of how many years:** a short game or a long one. The town already plays on after year 25. The year stops counting at 99 and money at $9,999, so nothing overflows. Simulated players on NORMAL have about 90 people by year 10 and a city by about year 18, so a short game needs a smaller goal. By year 50 a careful one has about 680 people and all the money the game counts, so a long one needs a bigger goal. The report's code is full at 25 bars, so a long game would have a bar for every two or four years.
  Michael agreed 10, 25, 50 and 99 years on 2026-12-28, with goals of 80, 200 and 500 people for the first three. 540 simulated games of 99 years, 18 kinds of player and 10 games each on each level, were played the same day to find the last. Middle results on NORMAL:

  | Player | Year 10 | Year 25 | Year 50 | Year 99 |
  | --- | --- | --- | --- | --- |
  | Careful | 88 | 297 | 678 | 1,424 |
  | Careful, one lot a month | 82 | 242 | 534 | 1,103 |
  | Works beside the houses | 72 | 232 | 582 | 1,208 |
  | Parks and no other service | 82 | 244 | 468 | 852 |
  | No services | 62 | 182 | 328 | 536 |
  | Tax at 7 | 54 | 180 | 438 | 920 |
  | Builds all it can pay for | 62 | 226 | 1,023 | 2,280 |

  **Proposed for 99 years: 1,000 people.** The careful player got there in all 30 games and the slow one in 29. The ones with no services, or one kind, got there once in 90. To settle as well: from year 50 nearly every careful town has all the $9,999 the game counts, so money is no test in the second half. And 99 years last 50 to 80 minutes, because a month of a big town takes 4 to 7 seconds. Run it again with `python3 tools/tune.py -n 10 -s GOAL_YEAR=99`, where the column for year 25 is then the last year.
- **A name for the town:** on the report page, where it is now, or on the Atari as well.

## A colour version: tested and parked, 2026-12-15

Michael's idea, 2026-12-15: the same rules with County Seat's kind of screen: chunky pictures in colour on the full width, a HUD of pictures and no words, cars on sprites, and Dot & Dash's survey map that shows where regions join. A second ROM beside this game, which stays as it is.

Michael looked at step 1 and kept the one-colour game: the playfield has one colour on a TV line, so roads came out striped, and the block did not read as a city. The steps after it were not built. Two ideas from it may come back to the main game: a need hint in pictures, and a tool's price shown on a money bar.

1. [x] The board in colour, with a cursor and a row of tools: `colour-test/`.
2. [ ] Cars on sprites.
3. [ ] Money and people: sprite digits, or a money bar with the chosen tool's price marked on it in another colour. A tool that cannot be paid for is drawn broken, with a low note.
4. [ ] The survey map, in Dot & Dash's style.
5. [ ] The title in the colour kernel; try the options and office menu in it too. The report card stays as text.

## Small things known

- [ ] The test's first town has 7 people after three years. It has four house lots and no school, so 8 is the most it can hold. Before schools it could hold 12 and the test asked for 8.
- [ ] The cars cost time. They move in the time the rules leave over, with a sure move every other frame. In the test's worst-case city, every lot built, a month takes 11.9 seconds flat out; it was 10.5 before the cars.
- [ ] Two time allowances were too small and the cars' build exposed them: a hospital changing rank (28.2 timer ticks against 27 allowed), and a city's year end (49.4 against 44). Both are measured and allowed for now. The timing moves when code moves, so the test's worst cases are the guard, and a new rule needs its longest step measured.
- [ ] The stack is full: the console has 12 bytes for it and the deepest call chain uses all 12. A new routine must not nest deeper, or push anything, inside the rules.
- [ ] The report card's subjects are cut to SAF, HLT, LRN, FUN to fit four on a line.

- [ ] Run the build from a Harmony cartridge on a real console (Michael). Its cartridge type, 3E with 12K of RAM, is untried there.
- [x] Drawing a land takes 1 to 4 seconds. The screen says SURVEYING THE LAND while it does (2026-12-22).
- [x] A RANDOM land's number is shown in the town office, and the title has NO. 000 to NO. 255 right of RANDOM (2026-12-15). RANDOM draws from those 256 lands now, where it drew from 65,536.
- [ ] Woods are not shown on the survey map, and a marked lot looks the same as a full building.
- [ ] The people count breaks past 9,999, and power stations are counted to 255.
- [ ] The screen is black for about half a second at the start.
- [x] High tax paid too well at the start of a game. It slows growth more from a rate of 6 (2026-12-22).
- [ ] A flood has no sound either, and the first year never has one.
- [ ] The tool strip has eleven tools now, which is as many as its name table holds. It wants splitting or a quicker way round before another is added.
- [ ] The cartridge's always-present code (the "fixed slice") has 41 bytes left, the office's slice 40, the block's 21, and the rules' slice about 262. The years' slice has about 550, and six slices are empty.
- [x] The final grade has a screen of its own, followed by the town in years 5, 15 and 25 (2026-12-15). The pictures need three more RAM banks: 12K in all.
- [x] A pace in the town office: SLOW, NORMAL, FAST (2026-12-15). It is the least a month takes, so it changes a small town most.
- [ ] The whole-world worst-case city takes 12 seconds a month flat out, at any pace.
- [ ] The pictures of years 5 and 15 are shown with the final grade only; the office has no line to see them again.
- [x] The survey map shows the blocks a service serves, chosen on the map's line in the office (2026-12-15).
- [ ] A fire has no picture and no sound: the building is just gone, and the news line names the block. Sound comes with item 4.
- [ ] WORKS means workplaces: factories and yards. Michael read it as utilities; FACTORY may be a clearer name.
- [ ] When many lots change in one frame, a few are not drawn again until the block is next shown whole.
- [ ] How the solid picture's flicker looks in the browser player has been judged from screenshots only.
- [ ] The lab kit should carry the check that keeps its sprite tables off a page edge; this game has its own copy of it.
- [x] Lot & Block has a card on the 2600 site and is in the studio site's list of games, 2026-12-15.
