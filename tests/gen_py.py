"""Tests croises : genere des scenarios aleatoires, les joue avec le moteur Python (compodin2)
et ecrit scenarios.txt (entree du test C) et attendu.txt (sortie attendue)."""
import random, sys
sys.path.insert(0, sys.argv[1])            # dossier compodin2
import chords, degrees
from song import Song, Slot
from engine import Engine
from euclid import RESOLUTIONS, RESET_MODES
from arp import ARP_RESOLUTIONS, DIRECTIONS, SOURCES, INTERVAL_TYPES, BASS_MAX, MOTIFS

R = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1)
NSCEN = int(sys.argv[3]) if len(sys.argv) > 3 else 300
QN = [q for q, _ in chords.QUALITIES]

def rand_chord():
    k = R.random()
    if k < 0.6:
        return chords.build(R.randrange(12), R.choice(QN), R.randrange(40, 66))
    n = R.randint(1, 6)
    return tuple(sorted(set(R.randrange(30, 90) for _ in range(n))))

def ev_line(t, ev):
    if ev[0] == "click":
        return "%d click %d" % (t, 1 if ev[1] else 0)
    notes = " ".join(str(x) for x in sorted(ev[1]))
    delay = ev[4] if len(ev) > 4 else 0
    return "%d %s %d %d %d %s" % (t, ev[0], ev[2], ev[3], delay, notes)

scen, exp = [], []
# ---- 1. accords : nom, reconnaissance, degres
for _ in range(3000):
    c = rand_chord()
    rec = chords.recognize(c)
    tonic, minor = R.randrange(12), R.random() < 0.5
    root, color = degrees.analyse(tonic, minor, c)
    lab = degrees.label(tonic, minor, c).replace("°7", "o7").replace("°", "o").replace("ø7", "m7b5")
    scen.append("CHORD %d %d %d %s" % (tonic, int(minor), len(c), " ".join(map(str, c))))
    exp.append("CHORD %s|%d %s|%s|%d %d|%s" % (chords.chord_name(c), rec[0], rec[1], chords.notes_text(c), root, color, lab))
for _ in range(500):
    tonic, minor, root, color = R.randrange(12), R.random() < 0.5, R.randrange(12), R.randrange(7)
    d = R.choice([-1, 1]); chrom = R.random() < 0.3
    b = degrees.build(tonic, minor, root, color)
    scen.append("DEG %d %d %d %d %d %d" % (tonic, int(minor), root, color, d, int(chrom)))
    exp.append("DEG %s %d" % (" ".join(map(str, b)), degrees.step(tonic, minor, root, d, chrom)))
# ---- 2. morceaux joues
for k in range(NSCEN):
    s = Song()
    s.tempo = R.randint(40, 240)
    s.beats_per_bar = R.randint(2, 7)
    s.bars = R.randint(1, 8)
    s.metronome = R.random() < 0.5
    s.slots = []
    for _ in range(R.randint(0, 12)):
        notes = () if R.random() < 0.15 else rand_chord()
        s.slots.append(Slot(notes, R.choice([1, 2, 2, 3, 4, 4, 4, 6, 8])))
    e = s.euclid
    e.steps = R.randint(1, 32); e.hits = R.randint(0, e.steps); e.rotation = R.randint(0, 40)
    e.accents = R.randint(0, 8); e.resolution = R.choice(RESOLUTIONS)[0]; e.reset = R.choice(RESET_MODES)[0]
    e.gate_s = R.randint(10, 500) / 100.0; e.legato = R.random() < 0.3; e.ghosts = R.randint(0, 6)
    e.humanize = 0
    e.edits = {R.randrange(32): R.randint(0, 3) for _ in range(R.randint(0, 3))}
    e.clamp()
    a = s.arp
    a.on = R.random() < 0.7; a.motif = R.randrange(len(MOTIFS)); a.source = R.choice(SOURCES)[0]
    a.direction = R.choice([d for d, _ in DIRECTIONS if d != "random"])
    a.resolution = R.choice(ARP_RESOLUTIONS)[0]; a.octaves = R.randint(1, 4)
    a.interval_prob = 0; a.bass = R.randint(0, BASS_MAX); a.gate = R.randint(10, 100) / 100.0
    a.swing = R.randint(0, 50) / 100.0; a.retrig = R.random() < 0.7
    a.clamp()
    sl_pre = " ".join("%d:%s" % (x.beats, ",".join(map(str, x.notes)) or "-") for x in s.slots) or "-"
    s.fit()
    en = Engine(s)
    en.tonality = chords.detect_key([(x.notes, x.beats) for x in s.slots if not x.empty])
    if a.source == "free":
        en.free_notes = list(rand_chord()) if R.random() < 0.8 else []
        R.shuffle(en.free_notes)
    en.reset()
    ticks = min(2 * en.grid_ticks() + 50, 6000)
    lines = []
    for t in range(ticks):
        for ev in en.events_at(t):
            lines.append(ev_line(t, ev))
    sl = " ".join("%d:%s" % (x.beats, ",".join(map(str, x.notes)) or "-") for x in s.slots)
    edits = " ".join("%d:%d" % kv for kv in sorted(e.edits.items())) or "-"
    gate_cs = int(round(e.gate_s * 100)); gate_pct = int(round(a.gate * 100)); swing_pct = int(round(a.swing * 100))
    scen.append("SONG %d %d %d %d | %s | %d %d %d %d %d %d %d %d %d | %s | %d %d %d %d %d %d %d %d %d %d | %d %d | %s | %d"
        % (s.tempo, s.beats_per_bar, s.bars, int(s.metronome), sl_pre,
           e.steps, e.hits, e.rotation, e.accents, [r for r, _ in RESOLUTIONS].index(e.resolution),
           [m for m, _ in RESET_MODES].index(e.reset), gate_cs, int(e.legato), e.ghosts, edits,
           int(a.on), a.motif, [x for x, _ in SOURCES].index(a.source), [d for d, _ in DIRECTIONS].index(a.direction),
           [r for r, _ in ARP_RESOLUTIONS].index(a.resolution), a.octaves, a.bass, gate_pct, swing_pct, int(a.retrig),
           en.tonality[0], int(en.tonality[1]), ",".join(map(str, en.free_notes)) or "-", ticks))
    exp.append("SONG %d | %s | %d %d" % (len(lines), sl, en.tonality[0], int(en.tonality[1])))
    exp.extend(lines)
open("scenarios.txt", "w").write("\n".join(scen) + "\n")
open("attendu.txt", "w").write("\n".join(exp) + "\n")
print(len(scen), "scenarios,", len(exp), "lignes attendues")
