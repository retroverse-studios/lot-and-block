# How AI was used to make Lot & Block

Some people in the Atari 2600 scene would rather not play or support games made with AI. This page is here so they can decide with the facts in front of them. It will be updated as the game is built.

## Where the project is

*Lot & Block* is a brief, a "coming soon" web page and one painting. There is no code, no test ROM, no sound and no manual yet.

## What generative AI models did

- **Design.** Drafted the brief ([`BRIEF.md`](BRIEF.md)), the prior-art list and the README, proposed the size of a block and of the world, the cartridge type and the rules of the town, and suggested the name from a short list.
- **Pictures.** The painting at the top of the web page was made by a generative image model run on my own machine. [`art/README.md`](art/README.md) has the prompt.
- **Site.** Built the "coming soon" web page in [`site/`](site/).
- **Code, tests, sound, manual.** None yet.

More than one model may be used as the work goes on.

## What I did

I brought the idea: a city builder for the 2600 in which the world is cut into screens, each screen is a grid of lots, a cursor builds on them, and the tools sit in a strip along the bottom. I chose that it is a game of its own, chose the name, and chose what the manual says about where the idea comes from.

I am a long-time watcher of the 2600 scene who makes things with AI. I am not an expert on this machine. The people credited in [`PRIOR-ART.md`](PRIOR-ART.md) are.

## What AI did not make

The image model and the programs that run it, which other people made. The tools the game will be built and run with: the [dasm](https://dasm-assembler.github.io/) assembler and the [Stella](https://stella-emu.github.io/) emulator. The games this one learns from, credited with their makers in [`PRIOR-ART.md`](PRIOR-ART.md). No code, text, names, maps or artwork is taken from any of them.

## How the work is checked

- There is nothing to play yet. When there is, I play it: in Stella, in the browser, and from a Harmony cartridge on a real Atari 2600, early in the build and again when it is finished. I also have an UnoCart and a Wi-Fi cartridge and plan to test on those.
- I check the work by playing it. I do not review the code line by line; the automated checks will do that job. There are none yet, because there is no code.
- The sums in the brief (memory, and how fast the town can be worked out) are reasoning, not measurements. Test ROMs will measure them.

Mistakes may remain. If you find one, please [open an issue](https://github.com/retroverse-studios/lot-and-block/issues) or send a pull request.

## The project history

The commits carry a co-author line that names the model which helped. Treat the whole of *Lot & Block* as made with AI help.

More of this kind of work is at [2600.retroverse.studio](https://2600.retroverse.studio/) and [worlds.retroverse.studio](https://worlds.retroverse.studio/), and the way of working is the subject of the book [*Design the Game, Direct the AI*](https://michael-borck.github.io/design-the-game-direct-ai/).
