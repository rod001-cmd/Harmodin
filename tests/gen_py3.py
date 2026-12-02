"""Tests croises ChordGPT : parties fixes (formes, placement, renversements doux, voicings, mouvement)
cas par cas ; parties tirees au hasard (Generer, Transformer) en statistiques."""
import random, sys, os
sys.path.insert(0, sys.argv[1])
import chords
import style_engine as se
from cgm.corpus import load_all_models
from cgm.chords import QUALITIES as CQ
se.set_models(load_all_models(os.path.join(sys.argv[1], "cgm", "matrices")))
R = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1)
NSTAT = int(sys.argv[3]) if len(sys.argv) > 3 else 1500
QN = [q for q, _ in chords.QUALITIES]
VT = ["open", "shell", "drop2", "rootless", "cluster", "quartal", "stab", "wide", "close"]
CQN = list(CQ)
def ct(n): return ",".join(map(str, n)) if n else "-"
scen, exp = [], []
def settings(style, L, tonic, minor):
    s = se.Settings(); s.style = style; s.character = L / 10.0; s.tonic = tonic; s.minor = minor; return s
# 1. formes
for qi, q in enumerate(QN):
    for vi, v in enumerate(VT):
        scen.append("SHAPE %d %d" % (qi, vi)); exp.append("SHAPE " + ct(se.shape(q, v)))
# 2. placement
for _ in range(1500):
    q = R.randrange(len(QN)); v = R.randrange(len(VT)); rel = se.shape(QN[q], VT[v]); root = R.randrange(12)
    den = R.choice([1, 2, 3, 4, 6, 8]); num = R.randrange(50 * den, 80 * den)
    prev = chords.build(R.randrange(12), R.choice(QN), R.randrange(40, 70)) if R.random() < 0.6 else None
    out = se.place(root, rel, num / float(den), prev)
    scen.append("PLACE %d %d %d %d %d %s" % (root, q, v, num, den, ct(prev))); exp.append("PLACE " + ct(out))
# 3. renversements doux
for _ in range(1500):
    notes = chords.build(R.randrange(12), R.choice(QN[:17]), R.randrange(45, 70))
    prev = chords.build(R.randrange(12), R.choice(QN), R.randrange(40, 70)) if R.random() < 0.6 else None
    scen.append("GENTLE %s %s" % (ct(notes), ct(prev))); exp.append("GENTLE " + ct(se.gentle(notes, prev)))
# 4. voicings complets
for _ in range(2000):
    st = R.randrange(9); q = R.randrange(len(QN)); root = R.randrange(12); gentle = R.random() < 0.3
    den = R.choice([1, 2, 4, 6]); num = R.randrange(55 * den, 75 * den)
    prev = chords.build(R.randrange(12), R.choice(QN), R.randrange(40, 70)) if R.random() < 0.6 else None
    s = settings(st, 5, 0, False)
    out = se.voice(root, QN[q], s, num / float(den), prev, "gentle" if gentle else None)
    scen.append("VOICE %d %d %d %d %d %d %s" % (st, q, root, int(gentle), num, den, ct(prev))); exp.append("VOICE " + ct(out))
# 5. mouvement (probabilites)
for _ in range(300):
    st = R.randrange(9); L = R.randint(-10, 10); pq = R.randrange(15)
    m = se.movement(CQN[pq], settings(st, L, 0, False), L)
    scen.append("MOVE %d %d %d" % (st, L, pq))
    exp.append("MOVE " + " ".join("%.7f" % m[(i, CQN[k])] for i in range(12) for k in range(15)))
# 6. famille diatonique
for _ in range(300):
    t, mi, r = R.randrange(12), R.random() < 0.5, R.randrange(12)
    f = se.diatonic_family(r, settings(0, 0, t, mi))
    scen.append("DIAT %d %d %d" % (t, int(mi), r)); exp.append("DIAT %s" % f)
# 7. statistiques : Generer et Transformer
FAM = ["maj", "min", "dom", "sus", "hdim", "dim", "aug"]
def fam_of(notes):
    r = chords.recognize(notes); return r[0], se.FAMILY_OF.get(r[1], "maj")
cases = [(st, L) for st in (0, 1, 3, 5, 8) for L in (-10, -5, -2, 0, 1, 3, 6, 10)]
for st, L in cases:
    tonic, minor = R.randrange(12), R.random() < 0.3
    s = settings(st, L, tonic, minor)
    rng = random.Random(1000 + st * 31 + L)
    hist, nn = {}, 0
    prev = chords.build(tonic, "m" if minor else "", 60)
    for i in range(NSTAT):
        n = se.next_chord(prev if i % 2 else None, s, rng)
        r, f = fam_of(n); key = "%d:%s" % ((r - tonic) % 12, f)
        hist[key] = hist.get(key, 0) + 1; nn += len(n)
    scen.append("GEN %d %d %d %d %d %s" % (st, L, tonic, int(minor), NSTAT, ct(prev)))
    exp.append("GEN %.3f " % (nn / float(NSTAT)) + " ".join("%s=%d" % kv for kv in sorted(hist.items())))
for st, L in cases:
    if L == 0: continue
    tonic, minor = R.randrange(12), R.random() < 0.3
    s = settings(st, L, tonic, minor)
    src = chords.build((tonic + 7) % 12, "7", 55); prev = chords.build(tonic, "m" if minor else "", 60)
    nxt = chords.build((tonic + 5) % 12, "", 60)
    from song import Slot
    hist, nn = {}, 0
    for v in range(1, NSTAT + 1):
        out = se.transform([Slot(src, 4)], s, v, prev, nxt)[0].notes
        r, f = fam_of(out); key = "%d:%s" % ((r - tonic) % 12, f)
        hist[key] = hist.get(key, 0) + 1; nn += len(out)
    scen.append("TRA %d %d %d %d %d %s %s %s" % (st, L, tonic, int(minor), NSTAT, ct(src), ct(prev), ct(nxt)))
    exp.append("TRA %.3f " % (nn / float(NSTAT)) + " ".join("%s=%d" % kv for kv in sorted(hist.items())))
open("scenarios3.txt", "w").write("\n".join(scen) + "\n")
open("attendu3.txt", "w").write("\n".join(exp) + "\n")
print(len(scen), "scenarios")
