# The simulated games

The numbers of *Lot & Block*, such as what things cost, what a town pays in tax and how many people the goal asks for, were set by letting programs play the game. This page says how that works, what came out, and how to play the same games again.

## What plays, and by what rules

The game's rules are written twice: in the cartridge's own code, and in Python (`grow-test/tools/town.py`). A test runs the two side by side and stops at the first difference, so a game played by the Python rules is a game the cartridge would play. It is also far quicker: 25 years take a fraction of a second.

`grow-test/tools/tune.py` plays the Python rules as 18 kinds of simulated player. Each follows one fixed habit for the whole game and never looks at the map.

| Player | What it does |
| --- | --- |
| planner | Builds up to three lots a month where the town asks for them, keeps works away from houses, buys power early and all four services as the town grows, and leaves tax at 5% |
| slow planner | The same, one lot a month |
| no services, parks only, schools only | The planner without the services, or with one kind |
| careless | The planner, with works beside the houses |
| hasty | Builds up to four lots a month whether or not the town asks, and keeps no money back |
| houses only | Marks no shops and no works |
| late power | Buys a power station only once the town has run short |
| miser | No services, and never goes under $1,000 |
| tax 3, tax 7, tax 9 | The planner, at that rate all game |
| low when rich, high when rich | The planner, moving to 3% or 7% once it has $3,000 |
| low at start, high at start | The planner, starting at 3% or 7%, and moving to 5% once it has $1,500 or $3,000 |
| idle | Builds nothing |

They are simple. A person can do better than the best of them, and can do things none of them tries.

## Play the same games again

You need Python 3 and nothing else.

```
git clone https://github.com/retroverse-studios/lot-and-block
cd lot-and-block/grow-test
python3 tools/tune.py -n 10 -y all -o results
git diff --stat results
```

The third line plays 540 games of 99 years, 10 for each player on each level. It uses every core of the computer; `-j 2` keeps it to two. It takes about two and a half minutes on a Mac with eight cores, and half a minute with PyPy.

Chance in each game starts from a fixed number, its seed. The games of a level have the seeds 1000 × the level (0 is EASY, 1 NORMAL, 2 HARD) and on from there, and take the six lands in turn. So with the same rules the same games come out, and the last line shows no change to the tables. If a rule has changed since 2026-12-28, or you play another number of games, the figures will be a little different. What matters is whether the players still come out in much the same order.

One game holds all four lengths. The players do not look ahead to the end, so the first 10 years of a game of 99 are a game of 10, and the program takes down how the town stood at the end of each length.

Other questions to ask it:

| Command | What it does |
| --- | --- |
| `python3 tools/tune.py -y 10 -n 40` | Games of 10 years only, 40 of each |
| `python3 tools/tune.py -p planner,hasty -l NORMAL` | Two players on one level |
| `python3 tools/tune.py -p planner -s COST_SHOP=60` | A number of the game changed: any in capitals in `town.py` |
| `python3 tools/search.py 120 out.jsonl` | 120 sets of numbers tried against a target |

To try a player of your own, add a line to `PLAYERS` in `tune.py`.

## What it writes

For each length there are two files in `results`. `years-NN.txt` is the table the program prints, and [those tables are in the repository](https://github.com/retroverse-studios/lot-and-block/tree/main/grow-test/results). `years-NN.csv` has a line for every game, to open in a spreadsheet. The games are not in the repository, because the command makes them again.

| Column | What it is |
| --- | --- |
| player, level, land, seed | Which game it was |
| goal met in year | The first year that ended with the goal's people. Empty: it was not met |
| bankrupt in year | Empty: it was not |
| people, most people | At the end, and the most as any year ended |
| money, least money | At the end, and the least in any month |
| spent, lots | What the player paid to build, and the houses, shops and works it marked |
| money, learning, leisure and all round grade | The final grade for each focus |
| fires, sickness, floods, robberies | How many in the game |
| people 5, money 5, and on | As year 5 ended, and every fifth year (every year in a game of 10) |

The tables give the middle game of the ten: half did better, half worse.

## What came out

How many games in ten met the goal on EASY, NORMAL and HARD:

| Player | 10 years, 80 people | 25 years, 200 | 50 years, 500 | 99 years, 1,000 |
| --- | --- | --- | --- | --- |
| planner | 10, 7, 4 | 10, 10, 8 | 10, 10, 9 | 10, 10, 10 |
| slow planner | 10, 8, 2 | 10, 10, 6 | 10, 7, 4 | 10, 10, 9 |
| careless | 10, 3, 0 | 10, 9, 5 | 10, 8, 8 | 10, 10, 10 |
| hasty | 10, 2, 0 | 10, 7, 2 | 10, 10, 8 | 10, 10, 10 |
| schools only | 10, 8, 3 | 10, 10, 8 | 10, 3, 2 | 0, 0, 0 |
| parks only | 10, 7, 0 | 10, 9, 5 | 7, 2, 0 | 1, 0, 0 |
| no services | 8, 2, 2 | 9, 1, 1 | 0, 0, 0 | 0, 0, 0 |
| idle | 0, 0, 0 | 0, 0, 0 | 0, 0, 0 | 0, 0, 0 |

- **The goals.** I chose 10, 25, 50 and 99 years, with 80, 200 and 500 people for the first three. The games of 99 years were played to find the fourth: at 1,000 the players who look after a town get there, and those who leave the services out do not.
- **The longer the game, the more the services count.** Schools alone win most games of 25 years and none of 99.
- **MONEY in a short game.** In the first count of 10-year games the player who built nothing got the best MONEY grade, for still having the $2,000 it started with. In a game of 10 years that grade is now for what the last year made, tax less upkeep: A from $400, B from $300, C from $200 and D from $100. The planner gets an A, a B and a D on the three levels, and the idle player an F.
- **MONEY in a long game** is not much of a test. By year 50 nearly every careful town has the $9,999 the game counts to.

How the first numbers were found, before this page was written, is in [the notes on the rules](grow-test/README.md#how-the-numbers-were-checked-and-tuned).
