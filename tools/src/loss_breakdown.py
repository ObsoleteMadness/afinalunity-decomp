"""loss_breakdown.py: where the similarity of the differing functions is lost.

Runs verify_trek.py over trek/ and scores every differing function four ways, each masking more than the last:
  measured            the match metric (verify_trek.similarity)
  offsets+immediates  `[ebp-n]` offsets and constants masked: what frame layout and constant forms cost
  +registers          register names masked too: what register allocation costs
  mnemonics only      operands dropped: what is left is instruction selection, statement order and block layout
Writes build/w10/loss_breakdown.tsv (bytes and the four scores per function).  Usage: python tools/src/loss_breakdown.py"""
import sys, re
import pathlib
HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE)); sys.path.insert(0, str(HERE.parent / "re"))
import verify_trek as V
from difflib import SequenceMatcher
rows = []
orig_sim = V.similarity
def masked(code):
    return [re.sub(r"\[ebp [-+] (0x[0-9a-f]+|\d+)\]", "[ebp#]", re.sub(r"(?<![\w\[])(0x[0-9a-f]+|\d+)(?![\w\]])", "#", t)) for t in V._tokens(code)]
def both(orig, mine):
    s = orig_sim(orig, mine)
    a, b = masked(orig), masked(mine)
    R_ = r"\b(e?[abcd]x|[abcd][lh]|e?[sd]i|e?bp|e?sp)\b"
    a2 = [re.sub(R_, "r", t) for t in a]; b2 = [re.sub(R_, "r", t) for t in b]
    a3 = [t.split()[0] for t in a]; b3 = [t.split()[0] for t in b]
    rows.append((len(orig), s, SequenceMatcher(None, a, b, autojunk=False).ratio() if a or b else 1.0,
                 SequenceMatcher(None, a2, b2, autojunk=False).ratio() if a2 or b2 else 1.0,
                 SequenceMatcher(None, a3, b3, autojunk=False).ratio() if a3 or b3 else 1.0))
    return s
V.similarity = both
sys.argv = ["verify_trek.py", "--report", "build/w10/loss_breakdown_report.tsv"]
try:
    V.main()
except SystemExit:
    pass
tot = sum(r[0] for r in rows)
print("functions %d bytes %d  measured %.1f%%  offsets+immediates masked %.1f%%  +registers masked %.1f%%  mnemonics only %.1f%%" % (
    len(rows), tot, *(100 * sum(r[0] * r[k] for r in rows) / tot for k in (1, 2, 3, 4))))
with open(HERE.parents[1] / "build/w10/loss_breakdown.tsv", "w") as f:
    f.write("bytes\tmeasured\toffsets_imm\tregisters\tmnemonics\n")
    for r in rows:
        f.write("%d\t%.4f\t%.4f\t%.4f\t%.4f\n" % r)
