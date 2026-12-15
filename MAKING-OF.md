# How Lot & Block was made

Lot & Block is a city-building game for the Atari 2600, made with the help of generative AI models. It was not made in one request. This page tells how it went: what was tried, what was changed and why. [`AI-USE.md`](AI-USE.md) says who did which part.

The game is not finished. This is the story as far as 14 December 2026.

## The gap

I have watched the 2600 scene for a long time, and I could not find a city builder for the machine. That is no surprise. The console has 128 bytes of memory and no memory for the screen: the program rebuilds the picture sixty times a second, one TV line at a time. A town of thousands of lots does not fit in that.

It fits in a cartridge that carries its own memory, which is how the scene's people have stretched the machine for decades. The idea I brought was the shape: cut the town into blocks, make each block one screen, and make each screen a grid of lots. A surveyor writes land down the same way, as a lot inside a block, and that gave the game its name.

## Step 1: look before rules

The first cartridge had no game in it. It drew one block of lots and let me move a cursor and choose a tool. Its only job was to answer a question: can you tell a house from a shop on this machine?

The first plan was 6 lots across by 6 down. The test found that a picture this studio already had could show 12 by 8, which is 96 lots a screen, at the price of one colour. I played it and chose the size, light on black over ink on paper, and how the tool is picked. Those choices are in [`BRIEF.md`](BRIEF.md) with their dates.

## Step 2: the rules twice, once in Python

The second cartridge is the game so far. Every rule in it is written twice: in the 2600's assembly language, and in Python, a language that is easy to read and change.

The two run side by side in a test. After every frame the Python town and the cartridge's town must agree on all 6,144 lots, the money, the people and the grades. The picture must match dot for dot, and every frame must be exactly 262 TV lines, or a real TV would roll. The test has 146 checks today.

This is what let the game change quickly. A new rule is written in Python, built into the cartridge, and the test says within five minutes whether the two agree. I do not read the assembly. I check the work by playing it, and the test does the line-by-line job.

The Python rules had a second use later: games played by the hundred, to tune the numbers. That is further down.

## Step 3: one small step at a time

The repository has more than 30 commits. Most are one step that I could play.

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

## Tuning by the hundred

When the rules were in, the numbers were guesses: what a shop costs, what tax brings in, how many people make a city. I had played a few games, and a few games by one person say little.

The Python rules run a 25-year game in about a second, so the models wrote players for them. Each is a simple way of playing, written down: a planner who builds what the town asks for, a hasty one who builds as fast as possible, a careless one who puts works beside houses, one with no services, one at each rate of tax. Fourteen in all.

The first 840 games showed the numbers were far too kind. Every player ended with all the money the game can count. Every one had a city years early. The hasty player did best, so thinking was not rewarded.

I agreed a target: the planner should reach a city around year 15 to 20, the hasty and the careless should do worse, and the hard level should be harder. A search then tried about 270 sets of numbers, some 14,000 games, and marked each against the target.

It found a set that fits, and it found something numbers could not fix. Money is what holds a town back, so high tax was always the best choice, whatever anything cost. That took a new rule: at a high rate of tax, buildings stop one size short of full. High tax is now money sooner and a thinner town.

The simulated players are cruder than a person. Their numbers are a place to start, and playing decides.

## An idea that was tested: colour

The game is one colour because that is the price of its fine picture. I asked whether it could be done the other way: chunky pictures in colour on the full width of the screen, as another of this studio's games draws its board.

So a third test cartridge was made, with no rules in it: one block of a sample town, ten lots across, buildings in orange and yellow, woods in green, water in blue, a cursor and a row of tool pictures. It took an afternoon, and one wrong turn on the way. The first try gave built things, green and water a turn of TV lines each, and every picture came out too thin to read.

The 2600 can give the background picture one colour on a TV line. Every lot on a line shares it, so a road cannot be grey beside a yellow house. The roads came out striped, and at three blocks by seven a house is a symbol and a road is a fat bar. The screen read as a board of tokens. In the one-colour game a road has lanes and junctions and the lots sit along it like a street, and the street pattern is what makes it look like a town.

I looked at the two side by side and kept the one-colour game. The test stays in [`colour-test/`](colour-test/) with its picture, for anyone who wants to see the road not taken.

## What is not done

The tuned numbers still need playing. There is no manual, no box and no label. [`TODO.md`](TODO.md) is the list.

## Who made this, and how

Working with generative AI models lets me make things I could not make on my own, and this is one of them. I am not an expert on this machine; the people credited in [`PRIOR-ART.md`](PRIOR-ART.md) are. [`AI-USE.md`](AI-USE.md) has the full account of what the models did, what I did, and how the work is checked.
