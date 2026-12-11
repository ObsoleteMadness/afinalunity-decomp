# 3D assets (space combat) and converting them to glTF

The space battles are the only 3D part of the game. Ships, debris, weapon effects and the shield bubble are small textured triangle meshes in an in-house format, version "1.10". This page documents the formats and how the engine uses them. It also shows how to convert everything to `.glb` for Blender and Godot with [`tools/ship_models.py`](../../tools/ship_models.py).

## Which files a ship uses

Asset names come from the ship's class, via table `0x167ff0`: `chodak romulan enterprs klingon probe ferengi starbase garidian shuttle klingon2 bx` [dec `shields_093ac8`]. Class 9 ("mother") uses the `klingon2` assets.

| File | Use | Loaded when |
|---|---|---|
| `<cls>.3dv` + `<cls>.mtl` | Full-detail model and its materials | Always |
| `<cls>.3dr` + `<cls>.mtr` | Low-detail model and materials, for the far LOD | Capability bit 0x8000 |
| `<cls>.dmg` | Material list with damaged-hull textures, swapped in when the ship is hurt | Bit 0x800 |
| `<cls>.pc1` … `.pc6` | Six exploded pieces | Bit 0x1000; otherwise generic debris (below) |
| `[a-z]board.3dv/.mtl` | Billboard drawn beyond the last LOD distance. The first letter is a per-class code (C, R, E, K, P, F, B, S). | Always |
| `shield_1` … `shield_9` (.3dv/.mtl) | Shield-hit bubble | When a shield is hit |
| `phaser.3dv/.mtl`, `phaser1.lbm` | Phaser beam | Bit 0x200 |
| `photon.3dv/.mtl`, `photon.lbm` | Photon torpedo | Bit 0x400 |
| `shield.lbm`, `boom.lbm` | Shield and explosion textures | |

**LOD.** A ship has 2 or 3 detail levels. The switch distances come from table `0x167f98`; for the Enterprise they are 0x2710 and 0x1f400. Beyond the last level the billboard is drawn, at 0x3e800.

### Debris

When a ship is destroyed, `space\fx` builds its debris (around line 1775 of `build/re/vm_space.c`) [dec]:

1. If capability bit 0x1000 is set (byte +0x29 & 0x10), it loads `<cls>.pc1`…`.pc6`.
2. Otherwise it loads `generic.pc1`…`.pc6`, **scaled by this ship's size divided by the Enterprise's size**.
3. If neither loads, it falls back to `DAMAGE.pcn`. If that is missing too, the game stops with "No default damage file".

The pieces reuse the ship's own material list. Each piece spins at a random rate of `rand(0xa80) − 0x564` per axis and flies outward from the centre. Music cue 0x70 plays.

## Model files: `.3dv`, `.3dr`, `.pc1`–`.pc6`

All values are little-endian. A model file starts with a 0x1e-byte header:

| Offset | Type | Field |
|---|---|---|
| 0x00 | u32 | data size (file size − 0x1e) |
| 0x04 | u16 | format, always 110 ("1.10") |
| 0x06 | u16 | maximum vertices in any mesh (≤ 5000) |
| 0x08 | u16 | maximum faces in any mesh (≤ 5000) |
| 0x0a | char[] | name of the original source file (e.g. `lenter2a.txt`), zero-padded to 0x1e |

The data starts at 0x1e. **All offsets inside the data are relative to 0x1e.**

```
u32 0
u32 meshes_n
u32 meshes_offset
u32 0                  ; holds a pointer to the material list once loaded
f32 size[3]            ; bounding box size
f32 centre[3]
u32 offset_of_here     ; self-check
pad with 0 up to meshes_offset
meshes_n × mesh header (11 × u32):
    s32 vertices_n     ; negative = a flag of unknown meaning; |n| is the count
    u32 faces_n
    u32 2
    u32 vertices_offset        -> |n| × f32[3]
    u32 uvs_offset             -> |n| × u32[2], 16.16 fixed point (divide by 65536), or 0
    u32 0
    u32 0
    u32 faces_offset           -> faces_n × { u16 material | 0x8000 flag; u16 v0, v1, v2 }
    u32 vertex_normals_offset  -> |n| × f32[3]
    u32 face_normals_offset    -> faces_n × f32[3]
    u32 face_distances_offset  -> faces_n × f32   (plane distance, for back-face culling)
```

The data blocks follow one another in that order. Every face is a triangle, and its material index selects an entry in the `.mtl` list.

**Axes.** The game uses **+Y down and +Z forward**: the saucer is at +Z, and the bottom of the hull has the larger Y. To get glTF's +Y up and +Z forward, rotate 180° about Z, mapping `(x, y, z)` to `(−x, −y, z)`. A pure rotation keeps the triangle winding and the normals valid.

## Materials

`.mtl` (full detail), `.mtr` (low detail) and `.dmg` (damaged) all use this format [data, discully `Graphics.material`]:

```
u32 data_size          ; = n × 36
u32 n
u16 110
char txt[20]           ; a development file name, ignored
n × 36-byte entry:
    u32 junk
    u32 0 (non-zero only in shield_*.mtl)
    u32 type           ; 1 .IMG, 2 .LBM, 3 no texture (only in .mtr), 2561 test files
    u32 0
    char img_file[13]  ; texture file name
    char obj_name[7]
```

The engine chooses the texture loader from the **file extension**, not from `type`. For example, `station.mtl` names `STATW.IMG` but gives it type 2. Some models have faces whose material index is past the end of the list. `ship_models.py` adds grey placeholder materials for those.

### Textures

- `.img` files are **GIFs**. A transparent palette index marks cut-out areas.
- `.lbm` files are **IFF PBM**, with chunks BMHD, CMAP and BODY, and sometimes TINY and CRNG (colour cycling).

UVs run from 0 to 1 inclusive, so sample with clamp-to-edge to avoid bleeding at the edges.

## Converting to glTF

[`tools/ship_models.py`](../../tools/ship_models.py) converts every model the game can build:

```bash
python tools/ship_models.py                         # all models -> assets/extracted/ships/
python tools/ship_models.py --only enterprs,romulan
python tools/ship_models.py --data <unzipped STTNG.ZIP> --out <dir>
```

For each base name it writes:

| Output | Built from |
|---|---|
| `<name>.glb` | `.3dv` + `.mtl` |
| `<name>_lod.glb` | `.3dr` + `.mtr` |
| `<name>_damaged.glb` | `.3dv` + `.dmg` |
| `<name>_debris.glb` | `.pc1`–`.pc6` + `.mtl`, one node per piece (`pieceN_k`). `generic` uses `enterprs.mtl`, because it has no material list of its own. |
| `manifest.json` | Header name, size, centre, mesh and face counts, materials, missing textures |

How the output is built:

- Textures are embedded as PNG in the `.glb` binary chunk.
- Cut-out textures use alpha mode MASK.
- Each mesh becomes one node, with one primitive per material.
- Parsing reuses discully's `AFU.Graphics` and `afu_to_gltf._convert`.

The output folder is gitignored, because it is derived from the original art.

**Godot:** copy the `.glb` files into the project, and they import as scenes. Tested with a headless `--import` in Godot 4.7.2: no errors.

**Blender:** use File › Import › glTF 2.0, or import everything at once:

```powershell
& "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b -P tools/ship_models.py -- --blend
```

That imports every `.glb` into `assets/extracted/ships/ships.blend`, one collection per file. Tested with Blender 5.3: all 74 files imported.

A full run produces 74 `.glb` files (5.8 MB) with no missing textures. For example, `enterprs.glb` has 16 meshes and 600 faces, its LOD has 1 mesh and 209 faces, and its debris has 6 meshes and 650 faces.
