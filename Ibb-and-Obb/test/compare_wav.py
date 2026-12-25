"""Exit non-zero unless two 16-bit WAV files have identical, non-silent samples."""
import array
import sys


def samples(path):
    data = open(path, "rb").read()
    body = data[data.index(b"data") + 8:]
    return array.array("h", body[:len(body) // 2 * 2])


a, b = samples(sys.argv[1]), samples(sys.argv[2])
peak = max(map(abs, a), default=0)
worst = max((abs(x - y) for x, y in zip(a, b)), default=0)
print("  samples %d, peak %d, max difference %d" % (len(a), peak, worst))
sys.exit(not (len(a) == len(b) and 0 < peak < 32767 and worst == 0))
