# Lot & Block, a brief

A city-building game for the Atari 2600. You found a town on empty land and grow it one lot at a time: roads, houses, shops, works, power. The town is too big for one screen, so it is cut into blocks, and each block is a screen. The name is Lot & Block, chosen 2026-12-12.

**Status, 2026-12-13:** this brief, a "coming soon" web page in `site/` and one painting in `art/`. No code and no test ROM.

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
| The manual says it was inspired by the city-building programs of the past, most of all those on the Commodore 64 | His wording, 2026-12-12 |

Everything below this line is a proposal.

## What the machine can draw

The 2600's video chip has no screen memory. The program rebuilds the picture from the cartridge's memory sixty times a second, one TV line at a time. So a lot can change the moment the player builds on it: the program changes one byte, and the next frame shows the new lot. Two limits shape the picture.

1. **One background colour per TV line.** The lots in a row cannot each have a colour of their own. Lots are told apart by shape, drawn in dot patterns, and colour changes by row or by block. Michael prefers detail to colour in any case.
2. **Sharp pictures are narrow.** The background blocks are coarse, four dots wide. The sharp method is to draw six sprites side by side, 48 dots across, a method the 2600 scene worked out years ago. That gives six lots of 8 dots each across the screen.

So a block is proposed as **6 lots across by 6 down**, each lot an 8 by 8 picture drawn tall enough to look square. The cursor is a frame or a blinking lot. Roads join up: the picture of a road lot depends on its neighbours.

The first test ROM must show whether six rows of six sharp lots can be drawn with a cursor on top and no flicker. If not, the fallback is coarse lots made from background blocks, about ten across.

## The world

Proposed: **8 blocks by 8**, so 64 screens and 2,304 lots. The world has edges. Some lots are water, hill or wood when the game starts, made from a seed so each game has different land.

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

This is reasoning from the hardware references, not a measurement. The second test ROM measures it.

## Machine

- No ARM chip. The 6507 does all the work.
- Memory is the question. The console has 128 bytes. The world needs at least 2,304 bytes for the lots, and more for the numbers kept per block.
- Proposed: a **3E cartridge**, the kind Last Spur and Collateral use. ROM in 2K slices, and up to 32K of RAM in 1K banks.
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

1. Is a block 6 by 6 sharp lots, or more lots drawn coarsely? The first test ROM answers it.
2. Is the world 8 by 8 blocks, or smaller for a first game?
3. Does the 3E cartridge run on the flash carts Michael has?
4. Where and when is the town? A period and a place would give it a look and a voice.
5. How does the player choose a tool: move the cursor down into the strip, or hold fire and push left or right?
6. Are the numbers (land value, dirt, safety) kept per lot or per block? Per block is far cheaper.
7. Can a town be saved?

## Next step

Draw a block as a picture in Python: 6 by 6 lots, the tool strip, the cursor, in the 2600's colours. Michael judges it by eye. Then test ROM 1 draws the same thing on the machine.
