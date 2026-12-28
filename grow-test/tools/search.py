"""Search town.py's numbers for ones that make the simulated players come
out as wanted.

    python3 tools/search.py 120 out.jsonl       try 120 sets of numbers
    python3 tools/search.py 60 out.jsonl -c     start from the best in out.jsonl, and vary it

What is wanted (a set of numbers is marked down for each miss):
  - the planner has a city about year 15 to 20, does not go bankrupt, and
    does not end with all the money the game can count;
  - the hasty player and the careless one do clearly worse than the planner;
  - tax at 7 costs people and tax at 3 costs money, against tax at 5 (the
    first search showed no numbers make tax at 3 quicker to a city: money
    is what holds a town back, so that is not asked);
  - HARD is clearly harder than NORMAL, and can still be won; EASY is no harder.

A player's result in one game is 26 less the year it had a city, or 0 with
no city: so sooner is better. `value` below is the mean of that.
"""
import json, random, statistics, sys
from multiprocessing import Pool

import town, tune

GAMES = 6
SPACE = {
    "TAX_PER": [1],
    "LEAVE_RATE": [6, 7, 8],
    "DENSE_RATE": [6, 7, 8, 10],
    "KEEP_ROAD": [1, 2, 3, 4],
    "KEEP_STATION": [20, 40, 60, 80, 120],
    "KEEP_PARK": [5, 10, 15, 20],
    "COST_ROAD": [10, 20],
    "COST_HOUSE": [10, 20, 30],
    "COST_SHOP": [20, 30, 40],
    "COST_WORKS": [30, 50, 70],
    "COST_POWER": [500, 750, 1000],
    "CITY": [120, 160, 200, 250, 300],
    "FUNDS_HARD": [600, 800, 1000, 1200],
    "FUNDS_NORMAL": [1500, 2000],
}
NOW = {"TAX_PER": 2, "LEAVE_RATE": 8, "DENSE_RATE": 10, "KEEP_ROAD": 1, "KEEP_STATION": 20, "KEEP_PARK": 5, "COST_ROAD": 10,
       "COST_HOUSE": 10, "COST_SHOP": 20, "COST_WORKS": 30, "COST_POWER": 500, "CITY": 120, "FUNDS_HARD": 1000,
       "FUNDS_NORMAL": 2000}
RUNS = [("planner", 1), ("hasty", 1), ("careless", 1), ("tax 3", 1), ("tax 7", 1), ("no services", 1),
        ("planner", 0), ("planner", 2)]


def measure(pool, numbers, games=GAMES):
    overrides = sorted(numbers.items())
    jobs = [(name, level, i % len(town.LANDS), 7000 + i, overrides) for name, level in RUNS for i in range(games)]
    results = [game[0] for game in pool.map(tune.game, jobs, chunksize=2)]        # (one length of game each)
    out = {}
    for name, level in RUNS:
        g = [r for r in results if r["name"] == name and r["level"] == level]
        won = [r["won"] for r in g if r["won"]]
        out[f"{name}/{town.LEVELS[level][0]}"] = dict(
            value=statistics.mean(26 - r["won"] if r["won"] else 0 for r in g),
            win=100 * len(won) // len(g), year=statistics.median(won) if won else 0,
            funds=statistics.median(r["funds"] for r in g), broke=100 * sum(r["bankrupt"] for r in g) // len(g),
            pop=statistics.median(r["pop"] for r in g))
    return out


def score(m):
    """-> how far from what is wanted (0 is all met), and the misses by name."""
    p, e, h = m["planner/NORMAL"], m["planner/EASY"], m["planner/HARD"]
    v = max(p["value"], 0.01)
    miss = {}

    def over(name, amount):
        if amount > 0:
            miss[name] = round(amount, 2)

    over("planner wins", (80 - p["win"]) / 20)
    over("planner year", (14 - p["year"]) / 3 if p["win"] else 3)
    over("planner year late", (p["year"] - 20) / 3)
    over("planner broke", p["broke"] / 20)
    over("money capped", (p["funds"] - 9000) / 500)
    over("hasty too good", m["hasty/NORMAL"]["value"] / v - 0.6)
    over("careless too good", m["careless/NORMAL"]["value"] / v - 0.8)
    over("tax 7 keeps people", m["tax 7/NORMAL"]["value"] / v - 0.85)
    over("tax 7 no richer", 1.1 - m["tax 7/NORMAL"]["funds"] / max(1, p["funds"]))
    over("tax 3 no poorer", m["tax 3/NORMAL"]["funds"] / max(1, p["funds"]) - 0.8)
    over("hard too easy", h["value"] / v - 0.8)
    over("hard too hard", 0.3 - h["value"] / v)
    over("easy too hard", 1.0 - e["value"] / v)
    over("no services too good", m["no services/NORMAL"]["value"] / v - 0.7)
    return round(sum(miss.values()), 2), miss


def main():
    n, path = int(sys.argv[1]), sys.argv[2]
    climb = "-c" in sys.argv
    rng = random.Random()
    best = None
    if climb:
        rows = [json.loads(line) for line in open(path)]
        best = min(rows, key=lambda r: r["score"])
    with Pool() as pool, open(path, "a") as log:
        for i in range(n):
            if best is None and i == 0:
                numbers = dict(NOW)
            elif climb:
                numbers = dict(best["numbers"])
                for key in rng.sample(list(SPACE), rng.choice([1, 1, 2])):
                    at = SPACE[key].index(numbers[key])
                    numbers[key] = SPACE[key][max(0, min(len(SPACE[key]) - 1, at + rng.choice([-1, 1])))]
                if numbers == best["numbers"]:
                    continue
            else:
                numbers = {key: rng.choice(values) for key, values in SPACE.items()}
            m = measure(pool, numbers)
            s, miss = score(m)
            row = dict(score=s, numbers=numbers, miss=miss, m=m)
            log.write(json.dumps(row) + "\n")
            log.flush()
            if best is None or s < best["score"]:
                best = row
                print(f"{i:4d}  {s:6.2f}  {miss}", flush=True)


if __name__ == "__main__":
    main()
