"""Simulated players, to tune the rules' numbers.

    python3 tools/tune.py                 every player, 12 games each on each level
    python3 tools/tune.py -n 40           40 games each
    python3 tools/tune.py -p planner,hasty -l NORMAL
    python3 tools/tune.py -s CAP=64 -s GRANT=300     try other numbers
    python3 tools/tune.py -y 50           games of 50 years: 10, 25 (as it is without -y), 50, 99, or all
    python3 tools/tune.py -n 10 -y all -o results    all four lengths, saved: a line a game, and the tables

Each player is a simple way of playing, written down: where it puts lots,
what it buys and when, what rate of tax it sets. A game runs the rules in
town.py for 25 years, or another length, with the player building a few lots
a month, as a person with a joystick can. Games differ by the land, by where
chance starts, and by the player's pace.

The players do not look ahead to the end, so the first 10 years of a game of
99 are a game of 10. That is why -y all plays each game once, to year 99,
and takes down how it stood at the end of each length.

Chance comes from a seed: a level's games have the seeds 1000 x the level
(0 easy, 1 normal, 2 hard) and on, and the lands in turn. So the same command
gives the same games, on any computer. SIMULATIONS.md tells how to repeat
them, and what the columns of the saved files are.

The table shows what each way of playing gets. The numbers are right when
the careful players do well, the careless do worse, and no one simple way
wins everything.
"""
import argparse, csv, os, random, statistics, sys
from multiprocessing import Pool

import town
from town import (BW, BH, NBX, NBY, WW, WH, START_BX, START_BY, GRASS, TREES, WATER, ROAD, HOUSE, SHOP, WORKS,
                  POWER, PARK, FIRE, SCHOOL, HEALTH, S_PARK, S_FIRE, S_SCHOOL, S_HEALTH)

TOOL = {kind: (i, cost) for i, (name, kind, cost) in enumerate(town.TOOLS) if kind is not None}

# A player: what it does differently from the planner.
#   rate      the rate of tax it sets, or None to leave it
#   rich      (money, rate): once it has this much money it sets this rate instead, and goes back under half of it
#   pace      lots it builds in a month, at most
#   kinds     the zones it builds
#   apart     keeps works and power away from houses
#   follow    builds a zone only when the town wants it (else: houses, shop, works in turn)
#   power     buys power stations before they are needed (else only once the card says NEEDS POWER)
#   services  each service, and the people the town has when it starts buying them
#   reserve   money it will not spend
PLANNER = dict(rate=None, rich=None, pace=3, kinds=(HOUSE, SHOP, WORKS), apart=True, follow=True, power=True,
               services={PARK: 8, SCHOOL: 16, FIRE: 40, HEALTH: 60}, reserve=50)
PLAYERS = {
    "planner": {},
    "slow planner": dict(pace=1),
    "no services": dict(services={}),
    "parks only": dict(services={PARK: 8}),
    "schools only": dict(services={SCHOOL: 16}),
    "careless": dict(apart=False),
    "hasty": dict(follow=False, pace=4, reserve=0),
    "houses only": dict(kinds=(HOUSE,)),
    "late power": dict(power=False),
    "miser": dict(services={}, reserve=1000),
    "tax 3": dict(rate=3),
    "tax 7": dict(rate=7),
    "tax 9": dict(rate=9),
    "low when rich": dict(rate=5, rich=(3000, 3)),
    "low at start": dict(rate=3, rich=(1500, 5)),
    "high at start": dict(rate=7, rich=(3000, 5)),
    "high when rich": dict(rate=5, rich=(3000, 7)),
    "idle": dict(pace=0),
}

# Where a player builds in a block: two streets, each a road with a row of
# lots on either side, and two rows left free for services and power.
STREETS = [(1, (0, 2)), (5, (4, 6))]
SVC_AT = {PARK: (2, 3), SCHOOL: (4, 3), HEALTH: (6, 3), FIRE: (10, 3)}
POWER_AT = [(11, 7), (10, 7), (9, 7), (8, 7), (11, 3), (9, 3)]
SLOW = False                            # step through every lot, to check the quick way
HOUSE_LOTS = 8                          # with `apart`, houses keep to the first lots of a row


class Player:
    def __init__(self, t, how, level, rng):
        self.t, self.rng = t, rng
        self.__dict__.update(PLANNER)
        self.__dict__.update(how)
        order = sorted(((bx, by) for bx in range(NBX) for by in range(NBY)),
                       key=lambda b: (abs(b[0] - START_BX) + abs(b[1] - START_BY), b[1], b[0]))
        if town.LEVELS[level][2]:
            order.remove((START_BX, START_BY))      # the starter town is there
        self.streets = [(bx, by, s) for bx, by in order for s in STREETS]
        self.rows = []                  # [wy, x0, houses from the left, others from the right, the inner one's kind]
        self.todo = []                  # roads still to lay
        self.mine = []                  # zone lots built: (x, y)
        self.used = []                  # blocks with lots in
        self.turn = 0
        self.spent = 0
        self.isrich = False

    def buy(self, kind, x, y):
        tool, cost = TOOL[kind]
        if self.t.funds < cost + self.reserve or not self.t.use(tool, x, y):
            return False
        self.spent += cost
        return True

    def month(self):
        want = self.rate
        if self.rich:
            if self.t.funds >= self.rich[0]:
                self.isrich = True
            elif self.t.funds < self.rich[0] // 2:
                self.isrich = False
            if self.isrich:
                want = self.rich[1]
        if want is not None and self.t.rate != want:
            self.t.retax(1 if want > self.t.rate else -1)
        n = self.pace
        if n > 1:
            n = self.rng.randint(n - 1, n)
        for _ in range(n):
            if not self.act():
                break

    def act(self):
        """Build one thing. -> was anything built?"""
        t = self.t
        while self.todo:
            x, y = self.todo[0]
            if t.w[y][x] == WATER:
                self.todo.pop(0)
                continue
            if not self.buy(ROAD, x, y):
                return False
            self.todo.pop(0)
            return True
        sizes = t.pop + t.shops + t.works
        stations = sum(1 for row in t.w for lot in row if lot == POWER)
        short = stations * town.CAP <= sizes + (8 if self.power else -1)
        if short and len(self.mine) >= 4:
            if self.place(POWER, POWER_AT):
                return True
            if stations * town.CAP <= sizes:
                return False            # nothing grows without it: save up
        for kind, least in self.services.items():
            if t.pop >= least:
                for bx, by in self.used:
                    x, y = bx * BW + SVC_AT[kind][0], by * BH + SVC_AT[kind][1]
                    if t.w[y][x] & 15 != kind and t.w[y][x] != WATER:
                        return self.buy(kind, x, y)
        if self.follow:
            empty = [0, 0, 0]
            for x, y in self.mine:
                if t.w[y][x] >> 4 & 3 == 0:
                    empty[(t.w[y][x] & 15) - HOUSE] += 1
            for kind in self.kinds:
                if t.want[kind - HOUSE] and empty[kind - HOUSE] < 2:
                    return self.zone(kind)
            return False
        kind = self.kinds[self.turn % len(self.kinds)] if self.turn % 5 else HOUSE
        if self.zone(kind):
            self.turn += 1
            return True
        return False

    def place(self, kind, spots):
        for bx, by in self.used or [(START_BX, START_BY)]:
            for dx, dy in spots:
                x, y = bx * BW + dx, by * BH + dy
                if self.t.w[y][x] in (GRASS, TREES):
                    return self.buy(kind, x, y)
        return False

    def zone(self, kind):
        """Mark out a lot of this kind in the first row with room, or open a street."""
        t = self.t
        if t.funds < TOOL[kind][1] + self.reserve:
            return False
        for row in self.rows:
            wy, road, x0, left, right, inner = row
            while left + right < BW:
                if self.apart and kind != HOUSE:
                    if kind == WORKS and left + right == BW - 1 and left:
                        break           # the last lot of the row is beside a house
                    x, slot = x0 + BW - 1 - right, 4
                else:
                    if self.apart and (left >= HOUSE_LOTS or left + right == BW - 1 and inner == WORKS):
                        break
                    x, slot = x0 + left, 3
                row[slot] += 1
                left, right = row[3], row[4]
                if t.w[wy][x] == WATER or t.w[road][x] != ROAD:
                    continue            # no lot here: the next
                if slot == 4:
                    row[5] = kind
                if not self.buy(kind, x, wy):
                    return False
                self.mine.append((x, wy))
                if (x // BW, wy // BH) not in self.used:
                    self.used.append((x // BW, wy // BH))
                return True
        if not self.streets:
            return False
        bx, by, (road, lots) = self.streets.pop(0)
        self.todo = [(bx * BW + i, by * BH + road) for i in range(BW)]
        self.rows += [[by * BH + ly, by * BH + road, bx * BW, 0, 0, None] for ly in lots]
        return self.act()


DEFAULTS = {}


def setup(overrides):
    """Set town.py's numbers for a game: its own, then the ones given.
    COST_HOUSE is a tool's cost, FUNDS_HARD a level's money, CITY the people a city has."""
    if not DEFAULTS:
        DEFAULTS.update(tools=list(town.TOOLS), levels=list(town.LEVELS), ranks=list(town.RANKS),
                        final=list(town.FINAL_FUNDS),
                        rest={k: v for k, v in vars(town).items() if k.isupper() and isinstance(v, int)})
    town.TOOLS[:], town.LEVELS[:], town.RANKS[:] = DEFAULTS["tools"], DEFAULTS["levels"], DEFAULTS["ranks"]
    town.FINAL_FUNDS[:] = DEFAULTS["final"]
    for key, value in DEFAULTS["rest"].items():
        setattr(town, key, value)
    for key, value in overrides:
        if key.startswith("COST_"):
            i = next(i for i, tool in enumerate(town.TOOLS) if tool[0] == key[5:])
            town.TOOLS[i] = (town.TOOLS[i][0], town.TOOLS[i][1], value)
        elif key.startswith("FUNDS_"):
            i = next(i for i, lv in enumerate(town.LEVELS) if lv[0] == key[6:])
            town.LEVELS[i] = (town.LEVELS[i][0], value, town.LEVELS[i][2])
        elif key == "CITY":
            town.RANKS[0] = (value, "CITY")
        elif key == "FINAL_A":
            town.FINAL_FUNDS[:] = [value, value * 3 // 4, value // 2, value // 4]
        elif key in DEFAULTS["rest"]:
            setattr(town, key, value)
        else:
            sys.exit(f"town.py has no number called {key}")
    TOOL.update({kind: (i, cost) for i, (name, kind, cost) in enumerate(town.TOOLS) if kind is not None})


def month(t):
    """One month of the rules. The same as stepping through every lot, but
    quicker: a step does nothing on grass, woods or water, so those are
    passed over. (The last lot of each row is always stepped: it ends the row.)"""
    for y in range(WH):
        row = t.w[y]
        for x in [x for x in range(WW - 1) if row[x] > WATER] + [WW - 1]:
            t.x = x
            t.step()
    t.step()                            # and the month's sums


def game(job):
    """Play one game to the end of its last length. -> a result for each of the lengths"""
    name, level, land, seed, overrides, *more = job
    terms = more[0] if more else [town.TERM_25]
    setup(overrides)
    rng = random.Random(seed)
    w = town.world(land, None if land != town.L_RANDOM else rng.randrange(1, 65536))
    if town.LEVELS[level][2]:
        for x, y, lot in town.starter():
            if w[y][x] != WATER:
                w[y][x] = lot
    t = town.Town(w, funds=town.LEVELS[level][1], term=max(terms))
    t.rnd = rng.randrange(1, 256)
    p = Player(t, PLAYERS[name], level, rng)
    low, years, grades = t.funds, {}, []
    done, results = 0, []
    for term in sorted(terms):
        last_year, goal, _, _ = town.TERMS[term]
        while done < last_year * 12 + 1 and not t.bankrupt:
            p.month()
            if SLOW:
                while t.months == done:
                    t.step()
            else:
                month(t)
            done += 1
            low = min(low, t.funds)
            if t.mon == 0:
                years[t.year] = (t.pop, t.funds)
                grades.append(t.grade)
        finals, was = [], (t.focus, t.term)
        t.term = term
        for focus in range(4):
            t.focus = focus
            finals.append(4 if t.bankrupt else t.final_grade())
        t.focus, t.term = was
        met = min((y for y, (people, _) in years.items() if people >= goal), default=0)
        assert term != t.term or met == t.won, (job, met, t.won)
        results.append(dict(
            name=name, level=level, land=land, seed=seed, term=term, won=met, top=max(y[0] for y in years.values()) if years else 0, pop=t.pop, funds=t.funds,
            low=low, bankrupt=t.bankrupt, broke=t.year if t.bankrupt else 0, finals=finals, years=dict(years), grades=list(grades), fires=len(t.fires), sick=len(t.sick),
            floods=len(t.floods), robs=len(t.robs), spent=p.spent, tax=t.tax, keep=t.keep, lots=len(p.mine), subj=list(t.subj)))
    return results


def med(values):
    values = [v for v in values if v is not None]
    return statistics.median(values) if values else 0


def letters(games, focus):
    return "".join(town.GRADES[int(med([g["finals"][focus] for g in games]) + 0.5)])


def report(results, out=None):
    """The table of games of one length, for each level."""
    last, goal, _, snaps = town.TERMS[results[0]["term"]]
    early = (5, 10) if last == 25 else snaps            # two years on the way, besides the last
    levels = sorted({r["level"] for r in results})
    for level in levels:
        print(f"\n{town.LEVELS[level][0]}: ${town.LEVELS[level][1]} to start"
              f"{', with the starter town' if town.LEVELS[level][2] else ''}", file=out)
        print(f"{'player':<14}{goal:>5}{'year':>5}{f'ppl {early[0]}':>7}{f'ppl {early[1]}':>7}{f'ppl {last}':>7}{'funds':>6}{'low':>5}"
              f"{'tax':>5}{'keep':>5}{'broke':>6}  final grade: money learn leisure all   fire sick flood rob", file=out)
        for name in PLAYERS:
            games = [r for r in results if r["name"] == name and r["level"] == level]
            if not games:
                continue
            n = len(games)
            won = [g["won"] for g in games if g["won"]]
            print(f"{name:<14}{100 * len(won) // n:>4}%{med(won):>5.0f}"
                  f"{med([g['years'].get(early[0], (0, 0))[0] for g in games]):>7.0f}"
                  f"{med([g['years'].get(early[1], (0, 0))[0] for g in games]):>7.0f}"
                  f"{med([g['pop'] for g in games]):>7.0f}{med([g['funds'] for g in games]):>6.0f}"
                  f"{med([g['low'] for g in games]):>5.0f}{med([g['tax'] for g in games]):>5.0f}"
                  f"{med([g['keep'] for g in games]):>5.0f}"
                  f"{100 * sum(g['bankrupt'] for g in games) // n:>5}%"
                  f"{letters(games, 0):>20}{letters(games, 1):>6}{letters(games, 2):>8}{letters(games, 3):>4}"
                  f"{med([g['fires'] for g in games]):>7.0f}{med([g['sick'] for g in games]):>5.0f}"
                  f"{med([g['floods'] for g in games]):>6.0f}{med([g['robs'] for g in games]):>4.0f}", file=out)


def save(results, folder, command):
    """The games of one length: a line a game in years-NN.csv, and the table in years-NN.txt."""
    last, goal, _, _ = town.TERMS[results[0]["term"]]
    os.makedirs(folder, exist_ok=True)
    at = [y for y in range(5, last + 1, 5)] + ([last] if last % 5 else [])
    if last == 10:
        at = list(range(1, 11))
    with open(os.path.join(folder, f"years-{last}.csv"), "w", newline="") as f:
        out = csv.writer(f, lineterminator="\n")
        out.writerow(["player", "level", "land", "seed", "goal met in year", "bankrupt in year", "people", "most people", "money", "least money", "spent", "lots",
                      "money grade", "learning grade", "leisure grade", "all round grade", "fires", "sickness", "floods", "robberies"]
                     + [f"{what} {y}" for y in at for what in ("people", "money")])
        for g in results:
            out.writerow([g["name"], town.LEVELS[g["level"]][0], town.LANDS[g["land"]][0], g["seed"], g["won"] or "", g["broke"] or "", g["pop"], g["top"], g["funds"], g["low"],
                          g["spent"], g["lots"]] + [town.GRADES[k] for k in g["finals"]] + [g["fires"], g["sick"], g["floods"], g["robs"]]
                         + [v for y in at for v in g["years"].get(y, ("", ""))])
    with open(os.path.join(folder, f"years-{last}.txt"), "w") as f:
        print(f"{last} years, the goal {goal} people. {len(results)} games.\n{command}", file=f)
        report(results, f)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("-n", type=int, default=12, help="games for each player on each level")
    ap.add_argument("-p", default="", help="players, with commas between (default: all)")
    ap.add_argument("-l", default="", help="levels, with commas between (default: all)")
    ap.add_argument("-s", action="append", default=[], metavar="NAME=VALUE", help="set one of town.py's numbers")
    ap.add_argument("-y", default="25", choices=[str(t[0]) for t in town.TERMS] + ["all"], help="how many years a game is (default: 25)")
    ap.add_argument("-o", default="", metavar="FOLDER", help="save every game and the tables here too")
    ap.add_argument("-j", type=int, default=0, metavar="N", help="play N games at once (default: one for each of the computer's cores)")
    a = ap.parse_args()
    names = [n.strip() for n in a.p.split(",") if n.strip()] or list(PLAYERS)
    levels = [i for i, lv in enumerate(town.LEVELS) if not a.l or lv[0] in a.l.upper().split(",")]
    overrides = [(item.split("=")[0], int(item.split("=")[1])) for item in a.s]
    setup(overrides)
    terms = [i for i, t in enumerate(town.TERMS) if a.y in ("all", str(t[0]))]
    jobs = [(name, level, i % len(town.LANDS), 1000 * level + i, overrides, terms)
            for name in names for level in levels for i in range(a.n)]
    with Pool(a.j or None) as pool:
        played = pool.map(game, jobs, chunksize=1)
    if overrides:
        print("with " + ", ".join(f"{k} = {v}" for k, v in overrides))
    for k, term in enumerate(terms):
        results = [g[k] for g in played]
        if len(terms) > 1:
            print(f"\n{town.TERMS[term][0]} years, the goal {town.TERMS[term][1]} people")
        report(results)
        if a.o:
            args = [arg for i, arg in enumerate(sys.argv[1:]) if "-j" not in (arg, sys.argv[i])]
            save(results, a.o, "python3 tools/tune.py " + " ".join(args))


if __name__ == "__main__":
    main()
