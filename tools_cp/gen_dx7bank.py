"""Fabrique src/cp_dx7bank.c : les sons DX7 (format VCED, 155 octets) tires des fichiers .syx du FM-1.
Usage : python3 tools_cp/gen_dx7bank.py   (depuis le dossier du projet)"""
import pathlib
SYX = ["fm1-usine.syx", "8-bit-pack.syx"]  # dans tools_cp/syx/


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
out = ["/* cp_dx7bank.c : FABRIQUE par tools_cp/gen_dx7bank.py, ne pas modifier a la main.",
       f" * {len(bank)} sons DX7 (VCED 155 octets ; le nom est aux octets 145-154) : " + ", ".join(SYX) + " */",
       '#include "cp_dx7bank.h"', "", f"const uint8_t DX7_BANK[DX7_BANK_N][155] = {{"]
for v in bank:
    name = v[145:155].decode("ascii", "replace").rstrip()
    out.append("    {" + ",".join(str(x & 0x7F) for x in v) + "}, /* " + name.replace("*", "") + " */")
out.append("};")
(here.parent / "src" / "cp_dx7bank.c").write_text("\n".join(out) + "\n")
(here.parent / "src" / "cp_dx7bank.h").write_text(
    "/* cp_dx7bank : les sons DX7 du Compodin (voir tools_cp/gen_dx7bank.py) */\n#ifndef CP_DX7BANK_H\n#define CP_DX7BANK_H\n"
    "#include <stdint.h>\n"
    f"#define DX7_BANK_N {len(bank)}\nextern const uint8_t DX7_BANK[DX7_BANK_N][155];\n#endif\n")
print(len(bank), "sons")
