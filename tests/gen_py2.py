"""Tests croises 1b : densite (render), voix max, progressions, edition, variations, moteur avec rendu."""
import random, sys
sys.path.insert(0, sys.argv[1])
import chords, render, voices, progressions, editing, variations
from song import Song, Slot
from voices import VoiceEngine

R = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1)
N = int(sys.argv[3]) if len(sys.argv) > 3 else 200
QN = [q for q, _ in chords.QUALITIES]

def rand_chord(lo=40, hi=66):
    if R.random() < 0.65:
        return chords.build(R.randrange(12), R.choice(QN), R.randrange(lo, hi))
    return tuple(sorted(set(R.randrange(36, 84) for _ in range(R.randint(1, 6)))))

def set_color(s, k, v):
    c = {"d": (k + 1) // 2 if k > 0 else 0, "x": "doublures" if (k % 2 == 1 or k == 0) else "couleurs", "v": v}
    s.color = None if render.is_plain(c) else c

def slot_txt(s):
    c = render.color_of(s)
    return "%d:%s:%d:%d" % (s.beats, ",".join(map(str, s.notes)) or "-", render.step_of(c), c["v"])

def slots_txt(slots):
    return " ".join(slot_txt(s) for s in slots) or "-"

def ch_txt(n):
    return ",".join(map(str, n)) if n else "-"

def rand_slots(nmax=10, colors=True):
    out = []
    for _ in range(R.randint(0, nmax)):
        s = Slot(() if R.random() < 0.15 else rand_chord(), R.choice([1, 2, 2, 3, 4, 4, 4, 6, 8]))
        if colors and not s.empty and R.random() < 0.7:
            set_color(s, R.randint(0, 24), R.choice([-10, -10, 0]))
        out.append(s)
    return out

def rand_song(colors=True):
    s = Song()
    s.tempo = R.randint(40, 240); s.beats_per_bar = R.randint(2, 6); s.bars = R.randint(1, 8)
    s.slots = rand_slots(10, colors)
    s.fit()
    return s

def song_hdr(s):
    return "%d %d %d" % (s.tempo, s.beats_per_bar, s.bars)

scen, exp = [], []
# A. un voicing
for _ in range(N * 10):
    notes = rand_chord()
    d = R.randint(1, 12); x = R.choice(["doublures", "couleurs"])
    prev = rand_chord() if R.random() < 0.7 else None
    tonic = R.randrange(12); minor = R.random() < 0.5
    sc = None if R.random() < 0.3 else set((tonic + i) % 12 for i in (chords.MINOR_SCALE if minor else chords.MAJOR_SCALE))
    v = render.Renderer().voice_one(notes, d, x, prev, sc)
    mask = sum(1 << p for p in sc) if sc else 0
    scen.append("VOICE %s %d %d %s %d" % (ch_txt(notes), d, int(x == "couleurs"), ch_txt(prev), mask))
    exp.append("VOICE " + ch_txt(v))
# B. voix max
for _ in range(N * 5):
    notes = rand_chord(); n = R.randint(0, 6)
    scen.append("LIMIT %s %d" % (ch_txt(notes), n))
    exp.append("LIMIT " + ch_txt(voices.limit(notes, n)))
# C. rendu d'une grille
for _ in range(N * 2):
    s = rand_song()
    tonic, minor = R.randrange(12), R.random() < 0.5
    r = render.Renderer(); r.set_scale(tonic, minor)
    gv = r.grid_voicings(s.slots)
    scen.append("RENDER %s %d %d | %s" % (song_hdr(s), tonic, int(minor), slots_txt(s.slots)))
    exp.append("RENDER " + " ".join(ch_txt(v) for v in gv))
# D. progressions
for _ in range(N * 2):
    s = rand_song()
    tonic = R.randrange(12); p = R.randrange(len(progressions.BANK)); level = R.choice([0, 3])
    mode = R.randrange(3)
    targets = None if mode == 0 else set(i for i in range(len(s.slots)) if R.random() < 0.4)
    tail = R.random() < 0.5
    tg = "-" if targets is None else (",".join(map(str, sorted(targets))) or "x")
    scen.append("PROG %s %d %d %d %s %d | %s" % (song_hdr(s), tonic, p, level, tg, int(tail), slots_txt(s.slots)))
    n = progressions.apply(s, tonic, False, progressions.BANK[p], level, 0, targets=targets, tail=tail)
    s.fit()
    exp.append("PROG %d %d | %s" % (n, s.bars, slots_txt(s.slots)))
# E. duree
for _ in range(N * 2):
    s = rand_song()
    if not s.slots: continue
    lo = R.randrange(len(s.slots)); hi = R.randrange(lo, min(len(s.slots), lo + 3))
    d = R.choice([-3, -1, -1, 1, 1, 2, 5])
    scen.append("LEN %s %d %d %d | %s" % (song_hdr(s), lo, hi, d, slots_txt(s.slots)))
    editing.set_length(s, list(range(lo, hi + 1)), d)
    exp.append("LEN %d | %s" % (s.bars, slots_txt(s.slots)))
# F. coller
for _ in range(N * 2):
    s = rand_song()
    clip = rand_slots(4)
    at = R.randint(0, len(s.slots))
    scen.append("PASTE %s %d | %s | %s" % (song_hdr(s), at, slots_txt(s.slots), slots_txt(clip)))
    _, first, n = editing.paste(s, at, clip)
    exp.append("PASTE %d %d %d | %s" % (first, n, s.bars, slots_txt(s.slots)))
# G. variations
for _ in range(N * 3):
    sl = rand_slots(6)
    kind = R.choice(["nudge", "mix", "revoice"])
    if kind == "nudge":
        k = R.randint(0, 20); out = variations.nudge(sl, k)
    elif kind == "mix":
        k = R.randint(0, max(0, len(sl) - 1)); out = variations.mix(sl, k)
    else:
        k = R.choice([0, 1]); prev = rand_chord() if R.random() < 0.6 else None
        out = variations.revoice(sl, k, prev)
    pv = ch_txt(prev) if kind == "revoice" else "-"
    scen.append("VAR %s %d %s | %s" % (kind, k, pv, slots_txt(sl)))
    exp.append("VAR " + slots_txt(out))
# H. moteur avec rendu et voix max
for _ in range(N):
    s = rand_song()
    e = s.euclid
    e.steps = R.randint(1, 16); e.hits = R.randint(0, e.steps); e.resolution = R.choice(["1/16", "1/8", "1/4"]); e.clamp()
    s.arp.on = R.random() < 0.5; s.arp.bass = R.randint(0, 8); s.arp.interval_prob = 0; s.arp.clamp()
    s.metronome = False
    tonic, minor = R.randrange(12), R.random() < 0.5
    r = render.Renderer(); r.set_scale(tonic, minor)
    en = VoiceEngine(s, r)
    vv = [R.choice([0, 0, 2, 3, 4]) for _ in range(3)]
    en.voices = dict(zip(("chord", "arp", "bass"), vv))
    en.tonality = (tonic, minor); en.reset()
    ticks = min(en.grid_ticks() + 10, 4000)
    lines = []
    for t in range(ticks):
        for ev in en.events_at(t):
            lines.append("%d %s %d %d %s" % (t, ev[0], ev[2], ev[3], " ".join(map(str, sorted(ev[1])))))
    scen.append("ENG %s %d %d %d %d %d %d %d %d %d %d %d %d | %s" % (song_hdr(s), tonic, int(minor), vv[0], vv[1], vv[2],
        e.steps, e.hits, ["1/32","1/16","1/8T","1/8","1/4T","1/4","1/2","1/1"].index(e.resolution), int(s.arp.on), s.arp.bass, ticks, 0, slots_txt(s.slots)))
    exp.append("ENG %d" % len(lines)); exp.extend(lines)
open("scenarios2.txt", "w").write("\n".join(scen) + "\n")
open("attendu2.txt", "w").write("\n".join(exp) + "\n")
print(len(scen), "scenarios")
