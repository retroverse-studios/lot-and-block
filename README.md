# Lot & Block

A city-building game for the **Atari 2600**. You found a town on empty land and grow it one lot at a time. The town is cut into blocks, each block is one screen of lots, and you move from screen to screen across the edges. No ARM chip in the cartridge.

**The page:** https://lot-and-block.retroverse.studio/

**Status, 2026-12-28:** the game plays from title to final grade, in the browser and in Stella: a town that grows by itself on the lots you mark, money and tax, four services, fire and flood, six lands, sound, a report card, charts of the years, QR codes that take the town's report and its map to a phone, as a book to print, and a survey map, on a world of 64 blocks. Its numbers were tuned with simulated players. Around it are a manual, a box and cartridge labels, a book of survey maps, a planning pad, a strategy guide, a poster and models for a 3D printer, all on the page. Still to do: run it from a cartridge on a real console.

![The title screen](grow-test/shots/title.png)

## Read

| File | What |
| --- | --- |
| [`TODO.md`](TODO.md) | What is built and what is next, in order |
| [`BRIEF.md`](BRIEF.md) | The idea, what is settled and why, what the 2600 can draw, and the open questions |
| [`look-test/README.md`](look-test/README.md) | The first ROM: a block of lots, a cursor and tools. How to build and play it, and what to look at |
| [`grow-test/README.md`](grow-test/README.md) | The second ROM, which is the game: marked lots are built on by themselves, and everything costs money. The rules, each with its reason |
| [`colour-test/README.md`](colour-test/README.md) | A third ROM, tested and parked: the same block as chunky pictures in colour on the full width of the screen. No rules in it |
| [`qr-test/README.md`](qr-test/README.md) | A fourth ROM: can a phone read a fine QR code drawn with sprites? It can. The game draws the report of your town with it |
| [`kit/KIT.md`](kit/KIT.md) | The lab kit the ROM is built on, copied in |
| [`PRIOR-ART.md`](PRIOR-ART.md) | The games this one learns from, and their makers |
| [`art/README.md`](art/README.md) | The paintings and how they were made |
| [`tools/compose_print.py`](tools/compose_print.py) | Makes the box, the cartridge labels and their PDFs in `site/print/` |
| [`tools/survey_maps.py`](tools/survey_maps.py) | Draws the book of survey maps in `site/maps/`: the five named lands, with each screen marked |
| [`tools/service_models.py`](tools/service_models.py), [`tools/building_models.py`](tools/building_models.py) | Make STL files of the service buildings in `site/models/`, for a 3D printer: flat tiles of the game's pictures, and four standing buildings |
| [`tools/holder.py`](tools/holder.py) | Makes a holder that joins two joysticks into one twin-stick controller, in `site/models/`: trays and keys to print, and a full-size template to check the fit or build one in wood |
| [`site/`](site/) | The web page, published to GitHub Pages |
| [`pages/`](pages/) | Which documents become pages of the site, and their template. `node ../landing-kit/pages.mjs` remakes them from the [landing kit](https://github.com/retroverse-studios/landing-kit) |
| [`site/strategy.html`](site/strategy.html) | A strategy guide, marked as spoilers, written from the simulated players' results |
| [`site/towns.html`](site/towns.html) | Ten Towns: finished towns to study, a chapter each, [on the web page](https://lot-and-block.retroverse.studio/towns.html) and as a PDF. `tools/towns.py` in the [`reports`](https://github.com/retroverse-studios/reports) repo makes it |
| [`site/manual.html`](site/manual.html) | The manual, [on the web page](https://lot-and-block.retroverse.studio/manual.html) |
| [`MAKING-OF.md`](MAKING-OF.md) | How the game came to be as it is, step by step |
| [`AI-USE.md`](AI-USE.md) | Which parts generative AI models made, what Michael did, and how the work is checked |

## Related

- [Atari Lab Kit](https://github.com/retroverse-studios/atari-lab-kit): the picture, text and test tools the look test is built on.
- [Dot & Dash](https://github.com/retroverse-studios/dot-and-dash), [Last Spur](https://github.com/retroverse-studios/last-spur) and [Long Haul](https://github.com/retroverse-studios/long-haul): sibling cartridges.

## Who made this, and how

I have followed the Atari 2600 scene for years, mostly from the edges, and I am not an expert on this machine. The people credited in [`PRIOR-ART.md`](PRIOR-ART.md) are.

Working with generative AI models lets me make things I could not make on my own. The brief, the other documents, the code, the tests, the web page, the manual, the paintings, and the maps, models and other things to print here were made by generative AI models under my direction. I chose what the game is, and I check the work by playing it. I do not review the code line by line; automated checks do that job. [`AI-USE.md`](AI-USE.md) says which parts the models made and how the work is checked.

## Licence

Code under the MIT licence ([`LICENSE`](LICENSE)). Documents and pictures under CC BY-NC-SA 4.0 ([`LICENSE-DOCS`](LICENSE-DOCS)).
