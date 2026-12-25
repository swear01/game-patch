"""Generate the opengl32 forwarding table, jump stubs and export list from exports.txt."""
import pathlib
import sys

HOOKED = {"glDrawElements": "my_glDrawElements@16", "wglGetProcAddress": "my_wglGetProcAddress@4"}

here, out = pathlib.Path(__file__).parent, pathlib.Path(sys.argv[1])
names = (here / "exports.txt").read_text().split()
quoted = ",".join('"%s"' % n for n in names)
(out / "tbl.c").write_text(
    "void *tbl[%d];const int nnames=%d;const char *const names[]={%s};\n" % (len(names), len(names), quoted))
(out / "stubs.S").write_text(
    ".text\n" + "".join(".globl _stub_%d\n_stub_%d: jmp *_tbl+%d\n" % (i, i, 4 * i) for i in range(len(names))))
(out / "proxy.def").write_text(
    "LIBRARY opengl32.dll\nEXPORTS\n"
    + "".join("  %s = %s\n" % (n, HOOKED.get(n, "stub_%d" % i)) for i, n in enumerate(names)))
