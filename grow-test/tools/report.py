"""The report of a town: what its link holds after the #. src/rooms/pack.inc
writes the same letters on the console, and the web page's
site/lot-and-block/link.js, in the reports repo, reads them.

The first letter is the game: A is Lot & Block. Then bytes, six bits a
letter, in the letters of SAFE:

  0      a number picked by chance on the title screen, by when fire was pressed
  1      land (3 bits), level (2), focus (2), bankrupt (1)
  2      the land's number, for a random or numbered land
  3      the year now
  4      the year it met its goal, or 0: 200 people, a city, in a game of 25 years
  5      bars kept, 0 to 25 (5 bits), the final grade (3 bits: A is 0, F is 4, 7 is not given yet)
  6      halvings of the people's bars (3 bits), and of the money's (3 bits), and how long
         the game is (2 bits): 0 is 25 years, 1 is 10, 2 is 99 and 3 is 50
  7, 8   the people now, high byte first
  9, 10  the money now
  11-16  eight letters of two grades each: money, safety, health, learning, fun for
         bar 5, then for bar 15, then for the last bar kept (3 and 6 in a game of 10 years). 5 is no grade, 7 is a year not reached
  17-    three bytes a bar, which is a year, or 2 years of 50, or 4 of 99: people halved, money halved, and events:
         fires 0 to 3 (2 bits), flood 0 to 2 (2), windfall 0 to 3 (2), a loss (1), in debt (1)

Twenty-five years are 124 letters, and there is room for them in the code (send.py).
"""
SAFE = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_"
GAME = "A"


def halvings(values):
    """How often to halve the numbers so that the largest fits a byte."""
    k = 0
    while max(values, default=0) >> k > 255:
        k += 1
    return k


def grades(year):
    """A kept year's five grades, in the charts' order."""
    park, safety, school, health = year["subj"]
    return [5 if g is None else g for g in (year["grade"], safety, health, school, park)]


def pack(r):
    years = r["years"]
    kp, km = halvings([y["pop"] for y in years]), halvings([y["funds"] for y in years])
    out = [r["chance"], r["land"] << 5 | r["level"] << 3 | r["focus"] << 1 | r["bankrupt"], r["number"], min(255, r["year"]), r["city"],
           len(years) << 3 | (7 if r["final"] is None else r["final"]), kp << 5 | km << 2 | r.get("term", 1) ^ 1,
           r["people"] >> 8, r["people"] & 255, r["money"] >> 8, r["money"] & 255]
    g = []
    for n in (3, 6, len(years)) if r.get("term", 1) == 0 else (5, 15, len(years)):
        g += grades(years[n - 1]) if 0 < n <= len(years) else [7] * 5
    bits = "".join(f"{v:03b}" for v in g) + "000"
    out += [int(bits[i:i + 8], 2) for i in range(0, 48, 8)]
    for y in years:
        out += [y["pop"] >> kp, y["funds"] >> km, min(3, y["fires"]) << 6 | y["flood"] << 4 | y["luck"] << 2 | y["loss"] << 1 | (1 if y["debt"] else 0)]
    bits = "".join(f"{v:08b}" for v in out)
    bits += "0" * (-len(bits) % 6)
    return GAME + "".join(SAFE[int(bits[i:i + 6], 2)] for i in range(0, len(bits), 6))
