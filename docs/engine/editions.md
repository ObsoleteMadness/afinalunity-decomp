# Editions of the game

Two CDs have been compared: ours (`STTNG.ZIP` of 3 July 1995, version 1.01a) and an English disc for the United Kingdom, mastered on 22 June 1995
(volume `STARTREK`, publisher's note `MPS-UK#11 (CHIPPY WOODS) ENGLISH VER`; `STTNG.ZIP` 653,379,061 bytes).

| | June 1995 | July 1995 |
|---|---|---|
| Movies (27 `.FVF`) | inside `STTNG.ZIP`, not compressed | loose on the CD; the same bytes |
| `STTNG.DIR`, the archive's directory as a file of its own | missing | there |
| `STTNG.INI` on the CD | there, with the sound switched off | not there |
| `STTNG.OVL`, the program | 21 June, 1,999,939 bytes | 2,008,455 bytes |

Of the other 14,647 files in `STTNG.ZIP`, seven differ, and none is missing from either:

| File | What differs |
|---|---|
| `ICON.MAP` | July adds two pictures of items: the emblem of the Garidian scout ship and that of the Chodak |
| `CREDIT1.TXT` | the order of names |
| `W002C016.BST` | a conversation; the June disc has July's version as a loose file, which the game prefers |
| `O_06061A.BST` | an object; 136 bytes longer in July |
| `W05FC022.BST` | a conversation; the same size, 276 bytes differ |
| `ENG00A.PIC` | the picture of Engineering |
| `COMPUTER.DB` | the ship's computer; one byte shorter in July |

**What our program does with it.** The July program opens the archive by `STTNG.DIR` only. Outside MS-DOS, `zip_open`
([dounzip.cpp](../../src/lib/dounzip.cpp)) reads the archive's own directory when that file is missing, with `find_end_central_dir`, which is still in the July program but
never called there. The `STTNG.INI` of a CD is not taken for the player's options. With that, [the script](../playthrough.md) plays the June disc from the start to the
credits. The MS-DOS version still needs `STTNG.DIR`, as the original does.
