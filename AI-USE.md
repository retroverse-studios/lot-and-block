# How AI was used to make Lot & Block

Some people in the Atari 2600 scene would rather not play or support games made with AI. This page is here so they can decide with the facts in front of them. It will be updated as the game is built.

## Where the project is

*Lot & Block* plays from its title screen to a final grade, in the browser and in Stella. The repository holds the brief, four test ROMs (the look test, the grow test, which is the game, a colour test that was parked, and a test of QR codes for a phone to read), the web page, a manual, two paintings, a box and cartridge labels, a book of survey maps, a planning pad, a strategy guide, a poster and models for a 3D printer.

## What generative AI models did

- **Design.** Drafted the brief ([`BRIEF.md`](BRIEF.md)), the prior-art list and the README, proposed the size of a block and of the world, the cartridge type and the rules of the town, and suggested the name from a short list.
- **Pictures.** The painting at the top of the web page was made by a generative image model run on my own machine. The painting on the box and the cartridge label was made the same way, and a script written by a model sets the type and lays out the box, the labels and their PDFs ([`tools/compose_print.py`](tools/compose_print.py)). [`art/README.md`](art/README.md) has the prompts.
- **Strategy guide.** Wrote [`site/strategy.html`](site/strategy.html) from the simulated players' results: sixteen games of each on the normal level.
- **Things to print.** Wrote the planning pad and the poster's layout, and made the manual's PDF from its page. Wrote the scripts that draw the book of survey maps ([`tools/survey_maps.py`](tools/survey_maps.py)) from the game's own rules, and that turn the game's pictures of the service buildings into tiles for a 3D printer ([`tools/service_models.py`](tools/service_models.py)). The four standing buildings ([`tools/building_models.py`](tools/building_models.py)) are new shapes a model wrote as sums, and so is the holder that joins two joysticks, with its full-size template ([`tools/holder.py`](tools/holder.py)). A program checked that each model is a closed solid.
- **Site.** Built the web page in [`site/`](site/), and set up its browser player from the one this studio's other games use. Also the template in [`pages/`](pages/) that turns this repo's documents into pages of the site, using the studio's [landing kit](https://github.com/retroverse-studios/landing-kit); [pandoc](https://pandoc.org/), which reads them, was made by other people. The "Open my report" button in the browser player, which takes the same letters from the cartridge's memory, was written with generative AI models too. Its code is in the [reports](https://github.com/retroverse-studios/reports/tree/main/button) repo.
- **Design.** Proposed the rules by which the town grows in the grow test, every cost, tax and upkeep number in it, and what the report card shows and how it grades a year. Michael put the rules for services to a second model twice, and its points changed them: sickness has two causes, ranks are earned by people, and a rank goes to the building that is well placed.
- **Code.** Wrote the 6507 assembly of the look test ([`look-test/`](look-test/)), the grow test ([`grow-test/`](grow-test/)) the colour look test ([`colour-test/`](colour-test/)) and the QR test ([`qr-test/`](qr-test/)), and the Python tool that turns text drawings of the lots into tables for the cartridge.
- **The town as a book.** Worked out how a whole town is packed for a phone ([`grow-test/tools/city.py`](grow-test/tools/city.py)), and made the book on the report page. Made *Ten Towns* ([`site/towns.html`](site/towns.html)), a book of towns played by a program, and wrote what each chapter says.
- **Tests.** Wrote a Python model of a block and a test that walks every block of the sample world, builds, and compares the picture with the model dot for dot. For the grow test, wrote the rules a second time in Python and a test that runs the cartridge beside them. Wrote simulated players that play those Python rules for 10 to 99 years in different ways, to show which numbers make the game too easy or leave no choice to make, and wrote down [how to repeat the games](SIMULATIONS.md). Ran the ROMs in two emulators with no window.
- **Pictures in the game.** The lots (house, shop, works and the rest) were drawn as text by a model.
- **Sound.** Chose the numbers of the two sounds in the look test. Wrote the grow test's sounds: seven four-note tunes that play with the news, and a tick when a building in view changes.
- **Manual.** Wrote the manual, [`site/manual.html`](site/manual.html), from the rules as built, with screenshots taken from the ROM.

More than one model may be used as the work goes on.

## What I did

I brought the idea: a city builder for the 2600 in which the world is cut into screens, each screen is a grid of lots, a cursor builds on them, and the tools sit in a strip along the bottom. I chose that it is a game of its own, chose the name, and chose what the manual says about where the idea comes from.

I am a long-time watcher of the 2600 scene who makes things with AI. I am not an expert on this machine. The people credited in [`PRIOR-ART.md`](PRIOR-ART.md) are.

## The song

*Give Them a Reason*, the song on the game's page, is not in the cartridge. Generative AI models wrote its words, from the game's rules, and made its music and singing. Michael Borck picked it by ear from three takes. [How the song was made](https://third-voice.retroverse.studio/making-of.html) is told in the Third Voice project, which keeps a song for each game.

## The trailer

The trailer at the top of the game's page was made with [Trailerwright](https://github.com/retroverse-studios/trailerwright). The gameplay in it is recorded from the cartridge, played by a program. Generative AI models wrote the narration and made the paintings, the music and the voice. Michael Borck chose the style, watched the first versions of the studio's trailers and asked for changes. [How the trailers are made](https://trailerwright.retroverse.studio/making-trailers.html).

## What AI did not make

The image model and the programs that run it, which other people made. The lab kit under the look test is this studio's own, made the same way as this game; its fine picture comes from B3/S23, and both stand on methods the 2600 scene's programmers worked out. The tools the game is built and run with: the [dasm](https://dasm-assembler.github.io/) assembler and the [Stella](https://stella-emu.github.io/) emulator. The emulator that plays the game on the web page, [6502.ts](https://github.com/6502ts/6502.ts) by Christian Speckner. The games this one learns from, credited with their makers in [`PRIOR-ART.md`](PRIOR-ART.md). No code, text, names, maps or artwork is taken from any of them.

## How the work is checked

- I play the builds: in Stella, in the browser, and from a Harmony cartridge on a real Atari 2600, early in the build and again when it is finished. I also have an UnoCart and a Wi-Fi cartridge and plan to test on those. I played the look test in Stella on 2026-12-13, and what I said settled the size of a block, the colours, the solid picture and how a tool is chosen. I played the first grow test the same day: it was too fast, and its P for power could have meant a park, and both were changed. I played it again with money in it, did not go bankrupt, and asked for a report card: a short one each year and a full one when asked for. I agreed what the three levels are. Playing the build on the web page, I found that the REPORT and MAP tools showed other tools' names, which the checks had missed; that was fixed, and every tool's name is now checked. On 2026-12-15 I played the build with its tuned numbers and kept them, and listened to its sound.
- I check the work by playing it. I do not review the code line by line; the automated checks below do that job.
- The look test is run in a cycle-exact model of the 6507 with a script at the joystick. Every frame must be 262 TV lines, no read or write may stray, and the picture of each of the nine blocks must match a model written in Python, dot for dot. The script also builds roads and a shop and checks that nothing can be built on water.
- The grow test is run beside the same rules written in Python. A script founds a town on bare land, lets it grow, puts the tax up, then spends everything until the town is bankrupt. After every frame the cartridge must agree with the model: all 6,144 lots, the counts, the needs, the money and the numbers kept for the report card. Its picture and text must match too, and every line of the report card, and the survey map dot for dot. A second script runs a city that covers the whole world, as the worst case for time. A third plays 25 years to check that each year is kept as the model keeps it, and the charts of the years are compared dot for dot, with made-up years of every size. The QR code of the town's report is compared square for square with one made in Python, for fourteen towns, and a QR reader read it from pictures of the screen in a second emulator. The title screen, its choices and each level's start are checked, and the cartridge is switched on eight times with its memory full of random bytes.
- The QR test's codes are compared with another program's, square for square, and its picture with the codes, dot for dot. Two QR readers read pictures of the screen blurred like a photo. I read all three codes with my phone, from Stella on two screens. On 2026-12-28 I scanned the code the game itself makes, and it opened my town.
- The codes for the town's map are made by the cartridge in the test and compared with the Python packer's, square for square: bare land, single lots, whole blocks, and a world too full to send. A QR reader has read a town's codes from the picture the cartridge made, and the report page opened them as a book.
- The web page was opened in Chrome with no window by a script, which switched the game on, chose a level, laid roads with the keys and pressed the page's SELECT button, and saved pictures of each step.

Mistakes may remain. If you find one, please [open an issue](https://github.com/retroverse-studios/lot-and-block/issues) or send a pull request.

## The project history

The commits carry a co-author line that names the model which helped. Treat the whole of *Lot & Block* as made with AI help.

More of this kind of work is at [2600.retroverse.studio](https://2600.retroverse.studio/) and [worlds.retroverse.studio](https://worlds.retroverse.studio/), and the way of working is the subject of the book [*Design the Game, Direct the AI*](https://michael-borck.github.io/design-the-game-direct-ai/).
