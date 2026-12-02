"""Fabrique src/cp_dx7bank.c : les sons DX7 (format VCED, 155 octets) tires des fichiers .syx du FM-1.
Usage : python3 tools_cp/gen_dx7bank.py   (depuis le dossier du projet)
Harmodin v0.38 : les sons d'usine du FM-1 seulement (le pack 8-bit est retire) ; DX7_BANK_N reste 144 (les places
128-143 ne sont plus valides) pour que les sons retouches U1-U16 gardent leurs numeros 144-159."""
import pathlib
SYX = ["fm1-usine.syx"]  # dans tools_cp/syx/ (8-bit-pack.syx : retire en v0.38)
PLACES = 144


def voices(path):
    d = path.read_bytes()
    i = 0
    while True:
        a = d.find(b"\xf0", i)
        if a < 0:
            return
        b = d.find(b"\xf7", a)
        m = d[a : b + 1]
        i = b + 1
        if len(m) >= 6 + 155 and m[1] == 0x43:  # Yamaha ; le son commence a l'octet 6
            yield m[6 : 6 + 155]


here = pathlib.Path(__file__).parent
bank = [v for f in SYX for v in voices(here / "syx" / f)]
assert len(bank) <= PLACES
out = ["/* cp_dx7bank.c : FABRIQUE par tools_cp/gen_dx7bank.py, ne pas modifier a la main.",
       f" * {len(bank)} sons DX7 (VCED 155 octets ; le nom est aux octets 145-154) : " + ", ".join(SYX) + " */",
       '#include "cp_dx7bank.h"', "", "const uint8_t DX7_BANK[DX7_FACT_N][155] = {"]
for v in bank:
    name = v[145:155].decode("ascii", "replace").rstrip()
    out.append("    {" + ",".join(str(x & 0x7F) for x in v) + "}, /* " + name.replace("*", "") + " */")
out.append("};")
(here.parent / "src" / "cp_dx7bank.c").write_text("\n".join(out) + "\n")
(here.parent / "src" / "cp_dx7bank.h").write_text(
    "/* cp_dx7bank : les sons DX7 du Compodin (voir tools_cp/gen_dx7bank.py) */\n#ifndef CP_DX7BANK_H\n#define CP_DX7BANK_H\n"
    "#include <stdint.h>\n"
    "/* Harmodin v0.38 : les sons d'usine du FM-1 (M-VAVE) seulement ; le pack 8-bit (16 sons) est retire mais garde\n"
    " * sa place dans la numerotation (128-143 : plus valides), pour que les sons retouches U1-U16 restent 144-159 */\n"
    f"#define DX7_FACT_N {len(bank)}\n#define DX7_BANK_N {PLACES}\nextern const uint8_t DX7_BANK[DX7_FACT_N][155];\n#endif\n")
print(len(bank), "sons")
