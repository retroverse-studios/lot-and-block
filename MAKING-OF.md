# How Lot & Block was made

Lot & Block is a city-building game for the Atari 2600, made with the help of generative AI models. It was not made in one request. This page tells how it went: what was tried, what was changed and why. [`AI-USE.md`](AI-USE.md) says who did which part.

This is the story as far as 15 December 2026, when the game played from title to final grade and had a manual and a box.

## The gap

I have watched the 2600 scene for a long time, and I could not find a city builder for the machine. That is no surprise. The console has 128 bytes of memory and no memory for the screen: the program rebuilds the picture sixty times a second, one TV line at a time. A town of thousands of lots does not fit in that.

It fits in a cartridge that carries its own memory, which is how the scene's people have stretched the machine for decades. The idea I brought was the shape: cut the town into blocks, make each block one screen, and make each screen a grid of lots. A surveyor writes land down the same way, as a lot inside a block, and that gave the game its name.

## Step 1: look before rules

The first cartridge had no game in it. It drew one block of lots and let me move a cursor and choose a tool. Its only job was to answer a question: can you tell a house from a shop on this machine?

The first plan was 6 lots across by 6 down. The test found that a picture this studio already had could show 12 by 8, which is 96 lots a screen, at the price of one colour. I played it and chose the size, light on black over ink on paper, and how the tool is picked. Those choices are in [`BRIEF.md`](BRIEF.md) with their dates.

## Step 2: the rules twice, once in Python

The second cartridge is the game so far. Every rule in it is written twice: in the 2600's assembly language, and in Python, a language that is easy to read and change.

The two run side by side in a test. After every frame the Python town and the cartridge's town must agree on all 6,144 lots, the money, the people and the grades. The picture must match dot for dot, and every frame must be exactly 262 TV lines, or a real TV would roll. The test has 146 checks today.

This is what let the game change quickly. A new rule is written in Python, built into the cartridge, and the test says within minutes whether the two agree. I do not read the assembly. I check the work by playing it, and the test does the line-by-line job.

The Python rules had a second use later: games played by the hundred, to tune the numbers. That is further down.

## Step 3: one small step at a time

The repository has more than 40 commits. Most are one step that I could play.

| Step | What it added |
| --- | --- |
| 1 | Marked lots are built on by themselves |
| 2 | Money: costs, tax, upkeep, bankruptcy |
| 3 | A report card that grades each year |
| 4 | The full world of 64 blocks, and a survey map |
| 5 | A title screen and three levels |
| 6 | Parks, and a goal: a city by year 25 |
| 7 | Fire and floods, and the buildings that answer them |
| 8 | Services that grow, and a focus chosen at the start |
| 9 | Six lands to choose from, one of them random |
| 10 | Land value: a house with a view pays double tax |
| 11 | Sound |
| 12 | Safety, health, sickness and robbery |
| 13 | Placement rules and windfalls |
| 14 | Cars on the roads |
| 15 | Numbers tuned by simulated players |
| 16 | A manual |
| 17 | A box and cartridge labels |
| 18 | Survey maps, models to print, a strategy guide, a planning pad and a poster |
| 19 | A last pass: a pace, a number for every random land, a map of what each service reaches, and a screen for the final grade with the town as it was |
| 20 | Charts of the people, the money and the grades, a bar for each year |

Most steps started with me playing the last one and saying what felt wrong.

## The test of each change: does it give the player a decision?

Sid Meier is credited with saying that a game is a series of interesting decisions. That became the question for every rule. A rule stayed if it gave the player a choice with a cost.

| What I asked or noticed | What changed | The decision it gives the player |
| --- | --- | --- |
| Tax was a tap to turn full on | High tax slows growth, and at the top rates people leave | How much to take now against how big the town gets |
| A park was not worth its price | Houses near a park put up with high tax | Where high tax can be afforded |
| The tool list would get long | Tax, the report card and the map moved into one OFFICE tool | None: it kept the tools to things you build |
| I wanted depth, and few buildings | You build only the basic park, school and so on. The town promotes some as it grows | Which building deserves to grow |
| Fire and police on every block would be a formula | They became one SAFETY building, and fire became milder | One building to place well, not two to stamp everywhere |
| A town with no hospital felt wrong | Health became the fourth service, with the widest reach | A few well placed, not one a block |
| Only bad things happened | Windfalls: a state grant, a boom year, a town fair | None: a good year should feel like one |
| A dot or two on the roads would make the town feel alive | Cars, in two lanes, more of them as the town grows | None: they are for show, and they show the town's size |

## A second opinion

When the four services were designed I worried the game would become a formula: put one of everything on every block. I gave the design to a second AI model and asked it to find the formula. It found several. Every service had the same reach, building more of a kind was rewarded, and only one building had a cost to its neighbours.

I took its reply back to the first model, and the two went back and forth through me three times. What came out: a rank is earned by how many people the town has and not by how many buildings you put down, a well placed building is promoted first, and the biggest buildings hold back the houses beside them.

## What the machine pushed back

Every step ran into the machine somewhere.

- **Memory.** The console's 128 bytes filled up early. The town's numbers moved into the cartridge's memory, a few at a time.
- **The stack.** The deepest chain of routines uses all 12 bytes that are left for it. One change went one byte over and the game crashed in the test.
- **Time.** The rules get what is left of each frame after the picture is drawn. Each new rule had to be measured.

The cars show how this goes. The first version worked, and the test showed it made a full city run a third slower. The second version moved the cars into time the rules were not using. That run then found two older rules that had always been slightly over their time and had passed by luck. Each was measured and given the time it needs. A one-line idea took four builds.

The last pass went the same way. I asked for four things I thought were small: a choice of pace, a number for a random land so it can be played again, a map of what each service reaches, and a proper screen for the final grade. For that last one I asked whether the game could keep pictures of the town early, midway and late, and show them at the end like a slide show. It can: each picture is the survey map's dots, kept in a memory bank of its own. The work was fitting it in. The block's part of the cartridge had three bytes free, so the town office moved to a part of its own. Asking "is a picture due?" at the start of each year cost seventeen cycles, and that made the year's end of a whole-world city run one TV line long. The test caught it; the question now gets asked inside time that was already set aside. The pace turned out to be a floor: it sets the least time a month may take, and a big city takes longer whatever it is set to. The manual says so.

## Tuning by the hundred

When the rules were in, the numbers were guesses: what a shop costs, what tax brings in, how many people make a city. I had played a few games, and a few games by one person say little.

The Python rules run a 25-year game in about a second, so the models wrote players for them. Each is a simple way of playing, written down: a planner who builds what the town asks for, a hasty one who builds as fast as possible, a careless one who puts works beside houses, one with no services, one at each rate of tax. Fourteen at first, and eighteen by the end.

The first 840 games showed the numbers were far too kind. Every player ended with all the money the game can count. Every one had a city years early. The hasty player did best, so thinking was not rewarded.

I agreed a target: the planner should reach a city around year 15 to 20, the hasty and the careless should do worse, and the hard level should be harder. A search then tried about 270 sets of numbers, some 14,000 games, and marked each against the target.

It found a set that fits, and it found something numbers could not fix. Money is what holds a town back, so high tax was always the best choice, whatever anything cost. That took a new rule: at a high rate of tax, buildings stop one size short of full. High tax is now money sooner and a thinner town.

Tax also turned out to have a best answer that a player can find: low tax never pays, and the best line the simulated players found is to grow at the starting rate and raise it once the town is rich. I chose to leave that for the player to work out.

The simulated players are cruder than a person. Their numbers are a place to start, and playing decides. I played the tuned game on 15 December and it played well, so the numbers stayed.

## An audit

On 22 December I asked for the game to be looked over again. The model read the code, tried every tool on every kind of lot, and ran the simulated players once more. It came back with a list, and I said yes to all of it.

One press could take a building away: ROAD on a $500 power station simply replaced it. Now anything standing has to be cleared first, and a press that does nothing says why. One touch of RESET lost the town; now it has to be held, and the office has a NEW TOWN line that asks. The simulated players had a line that beat all the others: start at a high tax and drop it once rich. The rule against high tax only stopped the largest buildings, and a young town has none, so a high rate now slows a young town too. And robbery started at 200 people, which most towns reach near the end, so few players would ever have met it. It starts at 80.

## An idea that was tested: colour

The game is one colour because that is the price of its fine picture. I asked whether it could be done the other way: chunky pictures in colour on the full width of the screen, as another of this studio's games draws its board.

So a third test cartridge was made, with no rules in it: one block of a sample town, ten lots across, buildings in orange and yellow, woods in green, water in blue, a cursor and a row of tool pictures. It took an afternoon, and one wrong turn on the way. The first try gave built things, green and water a turn of TV lines each, and every picture came out too thin to read.

The 2600 can give the background picture one colour on a TV line. Every lot on a line shares it, so a road cannot be grey beside a yellow house. The roads came out striped, and at three blocks by seven a house is a symbol and a road is a fat bar. The screen read as a board of tokens. In the one-colour game a road has lanes and junctions and the lots sit along it like a street, and the street pattern is what makes it look like a town.

I looked at the two side by side and kept the one-colour game. The test stays in [`colour-test/`](colour-test/) with its picture, for anyone who wants to see the road not taken.

## Round the game

A cartridge used to come in a box, with a manual, and sometimes a map or a poster folded inside. Making those by hand is weeks of work for one person, which is why a hobby game often has none of them. With the models they took one afternoon, and that changed what was worth asking for. Each of these was a short request and a look at the result.

| What | How it was made | What I decided |
| --- | --- | --- |
| The manual, "the founder's handbook" | Written from the rules as built, with pictures taken from the cartridge. Also a PDF booklet | It was written once the rules stopped changing. It does not give away the best tax |
| The landing page | "The job" had been one long paragraph beside the player | I asked for it to be a section of its own |
| The box and the cartridge labels | An image model on my own machine painted four pictures from one prompt, and one was kept. A script sets the type, because the model cannot spell | I asked whether the models could run the image tool themselves. They could |
| A book of survey maps | Drawn from the game's own Python rules, so each map is the land the cartridge makes, lot for lot | My idea: let people look over the five lands and choose. I asked for grid lines where the screens are. The screens fit the grid exactly |
| Buildings for a 3D printer | Flat tiles made from the game's own 8 by 8 pictures, then four standing buildings drawn as new shapes | My idea. The first try was the tiles; I had meant standing buildings, so both are offered |
| A strategy guide | Written from sixteen simulated games of each kind of player | It is a page of its own, marked as spoilers |
| A planning pad and a poster | A blank block and a blank world to plan on; the box painting at A3 | I said yes to a list of four |

Two ideas were talked through and left. A board game, played with the printed tiles: the game is a town that grows by itself while you watch, and on a table somebody would have to do the cartridge's sums by hand. Hiding the guide's answers upside down or behind a button: a hidden answer invites a look, and the guide already sits apart behind a warning.

This is the part of the project that shows most plainly what the models change for someone like me. The simulated players, the maps drawn from the rules and the printable buildings all come from the same place: the rules exist as a program that is easy to run, so anything that can be worked out from the rules can be made on request. Before, I could not have made any of them.

## A report to keep

The newest part began with a question of mine: the fortune machines I had made for the same console give their readings to a phone with a QR code, so could a game do that with a town? The plan was talked through before any code was written, and it went in steps I could look at. First a small cartridge with nothing in it but three QR codes, to find out whether a phone could read squares one dot wide. It could, on two screens. Then the game kept its yearly numbers and drew them as charts. Then a program played eight towns and made the web page's reports from them, so I could judge the page before the cartridge could make a code. I asked for each game to have a report page of its own, and the models had built one page for all of them, so that was changed.

Last the cartridge learned to make the code by itself. A console from 1977 works out the same error correction a phone's software checks, a byte at a time, in the gaps between pictures.

Then I asked for a book of my own town, with a page for each block. That needed the town itself on the phone, and a town is 6,144 lots. The page draws the bare land from its number, as the cartridge does, and the cartridge packs what stands on it into one or two more codes. A Python version came first, so that simulated towns could fill the book while I judged it, and the cartridge was then held to it square for square.

Playing it showed me two more things. The words under the picture were hard to tell from the map, so I asked for a colour for what the stick will do, another for what there is to know, and a third for the town that changes as it grows. I was not sure what the third should follow. The models ran simulated games to find out: the focus never changes and the money grade hardly moves, but the size steps up three times in a good game. The other thing was that a bankrupt town just stopped, with the word at the bottom of the screen, and I could not see how to start again. Now it has an ending.

## Short games and long ones

I asked whether a town could have more years than 25, or fewer. The first answer came from the simulated players and not from an opinion: how many people a careful town has by year 10, by 50, by 99. I picked the lengths and three of the goals from that, and the programs played 540 games of 99 years to find the fourth.

The same games caught a mistake before the new cartridge went out. The models had scaled the MONEY grade down for a game of 10 years, and the simulated player who builds nothing at all came first, because it still had the money it was given. In a short game the grade is now for what the last year made.

Then I asked whether the results of these games were being kept, and whether someone else could repeat them. They were not kept, and nobody could have repeated the last run. What I wanted was the second thing, so [the way it is done](SIMULATIONS.md) is written down, with one command that plays the games again.

## What is not done

The game has run in Stella and in the browser. It has still to run from a cartridge on a real console; its cartridge type is untried there. Nothing here has been printed yet, on paper or in plastic. [`TODO.md`](TODO.md) is the list.

## Who made this, and how

Working with generative AI models lets me make things I could not make on my own, and this is one of them. I am not an expert on this machine; the people credited in [`PRIOR-ART.md`](PRIOR-ART.md) are. [`AI-USE.md`](AI-USE.md) has the full account of what the models did, what I did, and how the work is checked.
