# Lot & Block, a brief

A city-building game for the Atari 2600. You found a town on empty land and grow it one lot at a time: roads, houses, shops, works, power. The town is too big for one screen, so it is cut into blocks, and each block is a screen. The name is Lot & Block, chosen 2026-12-12.

**Status, 2026-12-13:** this brief, a web page in `site/` where an early build plays in the browser, one painting in `art/`, and two test ROMs: `look-test/`, which draws a block of lots, and `grow-test/`, where marked lots are built on by themselves, everything costs money, tax comes in each year, a town that cannot pay goes bankrupt, and a report card grades each year. Its world is the full 64 blocks, with a survey map, and it has a title screen with three levels.

The name is the surveyor's term for how town land is written down: every parcel is a lot inside a block. It is also the shape of the game.

## What is settled

Michael settled these on 2026-12-12.

| Choice | Reason |
| --- | --- |
| A game of its own, not one of the Keepers | Keepers has Roadside, a town along one road, and a keeper who walks. This game has a cursor and a grid, and no figure |
| The name Lot & Block | It says what the game is made of. A search on 2026-12-12 found no game of that name |
| One world of blocks, each block one screen, each screen a grid of lots | His idea from the start. Moving off an edge of the screen shows the next block |
| A cursor moves over the lots and fire builds | As in Collateral and Last Spur |
| The tools are in a strip along the bottom, chosen with left and right | His idea. It needs no second button |
| No ARM chip | The rule for every cartridge here |
| It is not a copy of any one city builder | See below |
| A block is 12 lots across by 8 down, each lot 8 by 8 dots, in one colour | He played the look test on 2026-12-13: the lots can be told apart at a glance, and 96 lots is a great size for a screen |
| Light on a black background | The same day. Ink on paper looked washed out, and its black was not black |
| The solid picture, which flickers, is the one shown at first. The title screen offers scanlines | The same day |
| The tool is chosen with fire held and left or right, or with SELECT | The same day: "tool selection is great" |
| The game starts on bare land, with no starter town | 2026-12-13: "be good to start with a blank slate". A starter town may be one of the levels |
| Three levels. Easy: $3000 and a starter town. Normal: $2000 and bare land. Hard: $1500 and bare land | He asked for levels on 2026-12-13 and agreed these the same day |
| A month of about four seconds in the full game is fine | The same day |
| Build towards the full brief in this order: parks that are worth something and a goal, then things that go wrong with the services that answer them, then sound, then the manual. Stop if the machine cannot do it | 2026-12-13 |
| The tool strip holds only things to build. Tax, the report card and the map go in one OFFICE tool that opens a menu | 2026-12-13. He was worried the strip would get long as buildings are added. Built the same day |
| Floods: buildings touching water, river or lake alike; a rare big flood reaches two lots; a month's warning; the water goes by itself and the building is a size smaller; a levee is the answer to buy | 2026-12-13. He asked for an answer he could buy, and agreed the rest as proposed. Built the same day |
| Few buildings, each one deeper: three services (park, fire house, school) that serve their block and are promoted by ratio as their numbers grow, four subjects on the report card, and a focus chosen on the title screen. No police, museums or research buildings; crime is kept as a possible later disaster | 2026-12-13. He wants depth and a short tool list, and a rule a player can see. Details in `TODO.md` |
| A choice of lands on the title screen: five named lands that are always the same, and RANDOM, drawn from a number so it is new each game | 2026-12-13. He first pictured RANDOM as picking one of the fixed lands, and preferred this. Built the same day |
| Traffic is a few cars, each one dot, in the two lanes of a road, both ways | 2026-12-14. He asked for more than one, going different ways. First agreed, 2026-12-13, as one car drawn with the ball; dots in the picture need no new display routine and give four |
| What is done and what is next is tracked in [`TODO.md`](TODO.md) | 2026-12-13 |
| A report card: a short one at each year's end, and the full one when asked for | The same day, after he played the grow test with money in it. The grow test has both: a grade in the year's news, and a REPORT tool |
| The manual says it was inspired by the city-building programs of the past, most of all those on the Commodore 64 | His wording, 2026-12-12 |

Everything below this line is a proposal.

## What the machine can draw

The 2600's video chip has no screen memory. The program rebuilds the picture from the cartridge's memory sixty times a second, one TV line at a time. So a lot can change the moment the player builds on it: the program changes one byte, and the next frame shows the new lot. Two limits shape the picture.

1. **One background colour per TV line.** The lots in a row cannot each have a colour of their own. Lots are told apart by shape, drawn in dot patterns, and colour changes by row or by block. Michael prefers detail to colour in any case.
2. **Sharp pictures are narrow.** The background blocks are coarse, four dots wide. The sharp method is to draw six sprites side by side, 48 dots across, a method the 2600 scene worked out years ago. That gives six lots of 8 dots each across the screen.

So a block was first proposed as 6 lots across by 6 down.

**The look test found better (2026-12-13).** The studio's lab kit already draws a picture of 96 dots by 64. That is 12 lots across by 8 down, **96 lots a screen**, each still 8 by 8 dots. The price is one colour for the whole picture. The kit draws it in two ways: solid, which flickers, or steady, with a dark line under every row of dots. `look-test/` draws a block both ways. Michael played it and settled the size, the colours and the solid picture (see the table above).

The cursor is a frame that blinks round the lot. Roads join up: the picture of a road lot depends on its neighbours.

## The world

Proposed: **8 blocks by 8**, so 64 screens. At 12 by 8 lots a block that is 6,144 lots, 6 of the cartridge's 32 banks of RAM at a byte a lot. The world has edges. Some lots are water, hill or wood when the game starts, made from a seed so each game has different land.

Holding fire, or a console switch, shows the survey map: the whole world on one screen, one square per block, shaded by how built-up it is. A second view could show where power reaches or where land is dear.

## The game

You are the town's surveyor and its council in one. You start with empty land, a sum of money and one road in from the edge of the world.

| The player does | What happens |
| --- | --- |
| Lays road | Lots beside a road can be reached. Nothing grows on a lot that cannot |
| Marks lots for houses, shops or works | People build there by themselves if the town gives them a reason, and leave if it stops |
| Builds a power station and lines | Lots without power stay small |
| Builds a school, a fire house, a police house, a park | Land near them is worth more, fires are put out, crime falls |
| Sets the rate of tax once a year | More tax pays for more, and drives people away |
| Pulls down | Clears a lot, at a cost |

Under this are a few numbers kept for each lot or each block: who lives there, what the land is worth, how dirty the air is, how safe it is. Houses want work and shops nearby and clean air. Shops want customers. Works want workers and roads, and make the air dirty.

Things go wrong: fire, flood, a works closing, a storm that brings lines down.

There is no winning screen in the usual sense. Proposed: the town is ranked by head count (camp, village, town, city), and the manual sets goals, such as a city of a given size by a given year. An arcade mode with a clock and a score is a parked idea.

## How the town is worked out

The 6507 processor is slow, about a million small steps a second, and most of each frame goes on drawing. The spare time each frame is enough to work out one block. With 64 blocks, the whole town is worked through in about a second, so a month of game time can pass every second or two. Finding which lots have power is the costly sum, and is spread over many frames.

**Measured (2026-12-13).** The grow test works out one lot at a time in the time left after drawing. A pass over its first world of 864 lots took 35 frames flat out, a little over half a second. Michael found that too fast to follow, so the test now holds a month to nearly two seconds. The full world of 64 blocks is seven times the size, and the grow test now has it: a month is held to two seconds, and a pass takes longer than that only for a very big town (6.5 seconds with nearly every lot built on). He has said about four seconds is fine. Power there is a count (one station serves so many buildings), not a search along the lines; a search would cost more and is not yet tried.

The rules the grow test uses are in `grow-test/README.md`. They are guesses, there to be played with.

## Machine

- No ARM chip. The 6507 does all the work.
- Memory is the question. The console has 128 bytes, and the grow test has filled them: what the game keeps next goes in the cartridge's RAM. The world needs about 6K for the lots, and more for the numbers kept per block.
- Proposed: a **3E cartridge**, the kind Last Spur and Collateral use, built on the lab kit (copied into `kit/`). ROM in 2K slices, and up to 32K of RAM in 1K banks. The look test is one: 32K of ROM, with the world kept in a RAM bank.
- A Superchip cartridge (128 more bytes) is too small for this world. It would hold one block.
- Dot & Dash moved to a plain 32K cartridge because larger kinds did not run on most flash carts. Whether a 3E cartridge with RAM runs on Michael's Harmony, UnoCart and Wi-Fi cartridge must be tested early, before the game depends on it.
- Saving a town: not possible on a plain cartridge when the power goes off. A SaveKey or AtariVox would hold a town, if the town fits. Open.

## It is not someone else's game

Lot & Block takes a kind of game, the city builder, and nothing from any one published game: no name, map, picture, sound, text or rule table. Its own things are the world cut into blocks, the lots told apart by shape, the surveyor's map and the surveyor's words.

[`PRIOR-ART.md`](PRIOR-ART.md) names the games it learns from and their makers.

## Parked ideas

- An arcade mode: a fixed piece of land, a clock and a score.
- Set scenarios: a town in trouble to put right.
- A second player who takes turns, or who brings the disasters.
- A printed survey sheet in the box to plan a town on.

## Open questions

1. Settled: see the table at the top.
2. Is the world 8 by 8 blocks, or smaller for a first game?
3. Does the 3E cartridge run on the flash carts Michael has?
4. Where and when is the town? A period and a place would give it a look and a voice.
5. Settled: fire held with left or right, or SELECT.
6. Are the numbers (land value, dirt, safety) kept per lot or per block? Per block is far cheaper.
7. Can a town be saved?

## Next step

Michael plays the grow test from its title screen: the three levels, the full world, the report card and the survey map (`grow-test/README.md` says what to look at). The build is on the web page as an early build, in the studio's browser player (he asked for that on 2026-12-13). It has still to run from a Harmony cartridge.
