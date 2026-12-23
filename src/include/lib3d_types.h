/** @file lib3d_types.h
 *  @brief The 3D renderer's data: images, textures, materials, models and placed objects.  Shared by lib3d (trek/3d) and the
 *  space combat that places the objects. */
#ifndef LIB3D_TYPES_H
#define LIB3D_TYPES_H

/** Drawing options: ObjectRec::draw_flags of a level of detail, and render_flags_set for everything. */
enum RenderFlag {
    RENDER_NO_LIGHT = 0x100,       /**< faces are not lit, only faded by the fog */
    RENDER_FACE_LIGHT = 0x200,     /**< one light for a whole face, not one for each corner; two-sided faces always */
    RENDER_BLACK = 0x400,          /**< the colour of the material is not used */
    RENDER_NO_SMOOTH = 0x800,      /**< smooth faces are drawn flat */
    RENDER_NO_TEXTURE = 0x1000,
    RENDER_PLAIN_TEXTURE = 0x2000, /**< the second kind of textured face is drawn like the first */
    RENDER_NO_FOG = 0x4000,        /**< no fading with the distance */
    RENDER_NO_DEPTH = 0x8000       /**< polygons are filled without the depth buffer */
};
/** The cheapest drawing, for ships far away. */
#define RENDER_FAR (RENDER_PLAIN_TEXTURE | RENDER_NO_TEXTURE | RENDER_NO_SMOOTH | RENDER_FACE_LIGHT | RENDER_NO_LIGHT)
/** ObjectRec::distance of the last level of detail: as far as anything is drawn. */
#define DRAWN_TO_THE_END 0x3e800

/** @brief An image as a reader returns it [asm: texture_load's locals]. */
typedef struct Image {
    short width;
    short height;
    short bpp;          /**< +0x04: bits a pixel: GIF colour-table bits, LBM planes, 8 for PCX */
    short flags;        /**< +0x06: GIF image-descriptor flags (0x40 interlaced) */
    short transparent;  /**< +0x08: GIF background colour, LBM transparent colour */
    short pad;
    void *palette;      /**< +0x0c: RGB triples; freed by texture_load */
    void *pixels;       /**< +0x10: width x height bytes */
} Image;

/** @brief A texture's pixels, 0x1c bytes [asm: texture_load]. */
typedef struct Bitmap {
    int unused_00;      /**< zeroed, never read */
    int reserved_04;
    int reserved_08;
    int width;          /**< +0x0c */
    int height;         /**< +0x10 */
    void *pixels;       /**< +0x14 */
    void *extra_pixels; /**< +0x18: zeroed; freed with the bitmap */
} Bitmap;

/** @brief A loaded texture, 0x58 bytes [asm: texture_load]. */
typedef struct Texture {
    Bitmap *bitmap;
    char path[0x4c];    /**< +0x04: the path it was opened under */
    int refs;           /**< +0x50 */
    struct Texture *next;   /**< +0x54 */
} Texture;

/** @brief A texture shared between materials, 0x5c bytes, on g_shared_textures [asm: shared_texture_add 0xbb384]. */
typedef struct SharedTexture {
    char path[0x50];
    int refs;               /**< +0x50: materials using it beyond the first */
    Bitmap *bitmap;         /**< +0x54 */
    struct SharedTexture *next;     /**< +0x58 */
} SharedTexture;

/** @brief A material, 0x24 bytes [asm: texture_attach, lib3d_free_all]. */
typedef struct Material {
    int base_colour;        /**< +0x00: the colour or shade table the lighting is applied to */
    int colour;           /**< +0x04: colour handed to the polygon filler (0 with flag 0x400) */
    int shading;           /**< +0x08: bits 0-4 the shading kind, the rest drawing flags */
    Bitmap *bitmap;         /**< +0x0c: 0 when untextured */
    char texture[0x14];     /**< +0x10: texture file name, empty for none */
} Material;

/** @brief A material file's materials, on g_material_libs [asm: lib3d_free_all]. */
typedef struct MaterialLib {
    char path[0x50];
    int refs;               /**< +0x50 [inf] */
    int count;              /**< +0x54 */
    Material *materials;    /**< +0x58 */
    struct MaterialLib *next;   /**< +0x5c */
} MaterialLib;

/** @brief A model part, 0x2c bytes; its pointers are file offsets until model_load relocates them [asm: model_load,
 *  model_draw].  It starts like a Mesh (count, points at +0x0c). */
typedef struct ModelPoly {
    int count;              /**< +0x00: vertices; negative for a billboard */
    int faces;              /**< +0x04 */
    unsigned type;          /**< +0x08: 2 and 3 are drawn */
    void *data;             /**< +0x0c: the vertices, always present */
    void *opt[7];           /**< +0x10..+0x28: tables, present when nonzero (model_draw loads them into g_part_*) */
} ModelPoly;

/** @brief A model: the body of a .3dv file read whole into memory (the file's first 30 bytes are a header, skipped), its
 *  offsets turned into pointers by model_load [asm]. */
typedef struct Model {
    void *palette;          /**< +0x00: zeroed on load; the first palette its textures bring (texture_attach) */
    int count;              /**< +0x04: polygons; negative for a model with a 4-pointer block at +0x28 */
    ModelPoly *polys;       /**< +0x08 */
    struct Material *materials;    /**< +0x0c: its materials (material_load); released by material_lib_release */
    float centre[3];        /**< +0x10: tested for visibility by object_draw */
    int reserved_1c[3];
    void **blocks;          /**< +0x28 */
} Model;

/** @brief A loaded model shared by name, on g_models (the layout of SharedTexture) [asm: lib3d_free_all]. */
typedef struct ModelEntry {
    char path[0x50];
    int refs;               /**< +0x50 */
    Model *model;           /**< +0x54 */
    struct ModelEntry *next;    /**< +0x58 */
} ModelEntry;

/** @brief One object of an object-list file, 0x34 bytes; the file holds a count, then count + 1 of these (the last all zero)
 *  [asm: object_list_load]. */
typedef struct ObjectRec {
    int distance;           /**< +0x00: used up to this distance from the camera; 0 ends the list */
    int draw_flags;           /**< +0x04: flags for model_draw */
    Model *model;           /**< +0x08: set when loaded */
    char model_name[0x14];  /**< +0x0c */
    char material_name[0x14];   /**< +0x20 */
} ObjectRec;

/** @brief A placed object [asm: object_draw, model_draw]. */
typedef struct Object3D {
    float pos[3];           /**< +0x00: world position */
    int angle[3];           /**< +0x0c: 14-bit angles */
    ObjectRec *lods;        /**< +0x18: levels of detail, nearest first, ended by a zero distance */
    float matrix[9];        /**< +0x1c: rotation, rebuilt by object_draw */
    float reserved_40[3];
    float inverse[9];       /**< +0x4c: the inverse rotation, rebuilt by model_draw */
    float reserved_70[3];   /**< to 0x7c bytes: the size the game allocates and the stride of the explosion fragments */
} Object3D;

#endif
