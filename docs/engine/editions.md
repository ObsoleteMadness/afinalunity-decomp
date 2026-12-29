# Editions of the game

Two CDs have been compared: ours (version 1.01a: `STTNG.ZIP` of 3 July 1995, the program of 3 August) and an English disc for the United Kingdom, mastered on 22 June 1995
(volume `STARTREK`, publisher's note `MPS-UK#11 (CHIPPY WOODS) ENGLISH VER`; `STTNG.ZIP` 653,379,061 bytes).

| | June 1995 | July 1995 |
|---|---|---|
| Movies (27 `.FVF`) | inside `STTNG.ZIP`, not compressed | loose on the CD; the same bytes |
| `STTNG.DIR`, the archive's directory as a file of its own | missing | there |
| `STTNG.INI` on the CD | there, with the sound switched off | not there |
| `STTNG.OVL`, the program | 21 June, 1,999,939 bytes | 3 August, 2,008,455 bytes |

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

## Checksums

**The decompiled program** is `STTNG.OVL` of version 1.01a. Every address in this repository belongs to it:

| Edition | `STTNG.OVL` | SHA-256 |
|---|---|---|
| **1.01a** | 3 August 1995, 2,008,455 bytes | `65b54cd24a5588ed5056685cf5687b8159c169e26c6835910546e97f047f0697` |
| June 1995, United Kingdom | 21 June 1995, 1,999,939 bytes | `e0c110e0d112c5ca71e8a3c07cb54f8a5018e5b3de2dc5608edf8e1a07860588` |
| German | 26 June 1995, 2,001,151 bytes | `b37b4d0199b6a35b039b195023ea0a0703926f3bdc8cb6217e2fc5cf81e72bfe` |

`python tools/re/checksums.py FILE` tells which one a file is. [checksums.tsv](../../tools/re/checksums.tsv) has the SHA-256, SHA-1 and MD5 of all the programs on these CDs and of the Mac version.
