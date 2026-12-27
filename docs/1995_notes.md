# Misleading names to fix

Names in `src/` that say something else than the code does. The original program has no symbols, so most of these names are ours and can be
changed freely: a new name does not change the compiled code. Each row was checked against the code. When a name is fixed, delete its row (and
correct `tools/re/labels.txt` and `docs/engine/` if they use the old name).

Wrong comments and documents are corrected at once and are not listed here. Mistakes of the original program itself are in
[engine/original-bugs.md](engine/original-bugs.md).

| Name now | Where | What it really is | Suggested name |
|---|---|---|---|

Everything found up to 2026-12-27 is fixed, with the same `dos-original` before and after.
