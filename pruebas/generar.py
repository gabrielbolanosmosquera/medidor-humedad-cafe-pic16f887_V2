"""Convierte el firmware CCS en C estándar para el banco de pruebas (sin tocar los fuentes)."""
import os, re, sys
SRC = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src") + os.sep
out = []

def emit(fn):
    for line in open(SRC + fn, encoding="utf-8"):
        s = line.strip()
        if s.startswith('#include "'):
            emit(s.split('"')[1]); continue
        if s.startswith("#include <"):
            continue
        if re.match(r"#(INT_\w+|use|fuses|device|priority)\b", s):
            continue
        if re.match(r"#(byte|bit)\b", s):
            out.append("static unsigned char %s;\n" % s.split()[1]); continue
        line = line.replace("printf(lcd_putc,", "lcd_printf(")
        line = re.sub(r"\bprintf\(", "uart_printf(", line)
        line = line.replace("%04lu", "%04u").replace("%lu", "%u")
        line = line.replace("void main(void)", "void fw_main(void)")
        out.append(line)

emit("main.c")
open(sys.argv[1], "w", encoding="utf-8").write("".join(out))
