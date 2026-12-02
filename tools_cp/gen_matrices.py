"""Convertit les matrices de ChordGPT mini (cgm/matrices/*.json) en table C (src/cp_matrices.c).
Pour chaque style du corpus et chaque qualite d'accord precedente : la probabilite de chacune des
180 suites (intervalle 0-11 x 15 qualites), calculee exactement comme StyleModel.probs, en Q24
(probabilite x 2^24). Usage : python3 gen_matrices.py <dossier compodin2> <src>"""
import os, sys
sys.path.insert(0, sys.argv[1])
from cgm.corpus import load_all_models
from cgm.chords import QUALITIES

models = load_all_models(os.path.join(sys.argv[1], "cgm", "matrices"))
names = sorted(models)
quals = list(QUALITIES)
out = ["/* Genere par tools_cp/gen_matrices.py a partir de cgm/matrices (corpus Chordonomicon, MIT / Apache-2.0, arXiv:2410.22046).",
       " * Ne pas modifier a la main. GPT_PROBS[style][qualite precedente][intervalle * 15 + qualite suivante]",
       " * = probabilite x 2^24. Styles : %s. Qualites : %s. */" % (", ".join(names), ", ".join(quals)),
       '#include <stdint.h>', '',
       "const uint32_t GPT_PROBS[%d][15][180] = {" % len(names)]
for n in names:
    out.append("  { /* %s */" % n)
    for q in quals:
        p = models[n].probs(q)
        vals = [int(round(p[(i, nq)] * (1 << 24))) for i in range(12) for nq in quals]
        rows = []
        for k in range(0, 180, 12):
            rows.append("     " + ", ".join(str(v) for v in vals[k:k + 12]) + ",")
        out.append("    { /* %s */" % q)
        out.extend(rows)
        out.append("    },")
    out.append("  },")
out.append("};")
open(os.path.join(sys.argv[2], "cp_matrices.c"), "w").write("\n".join(out) + "\n")
print(names, quals)
