/** @file lib3d.h
 *  @brief 3D renderer (lib3d): the types, globals and helpers its object modules share (trek/3d/load3d.c,
 *  trek/3d/render.c).  C, compiled with the modules' Watcom 10.0a `-5s -oneatx -s`. */
#ifndef LIB3D_H
#define LIB3D_H

#include <string.h>
#include "math3d.h"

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
    void *materials;         /**< +0x0c: its materials (material_load); released by material_lib_release */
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
} Object3D;

/** @brief Vertices to transform: count (negative: a billboard, turned to face the camera), then at +0x0c the points
 *  [asm: mesh_transform]. */
typedef struct Mesh {
    int count;
    int reserved_04;
    int reserved_08;
    float *points;          /**< +0x0c: count x 3 floats */
} Mesh;

/** @brief A block on g_lib3d_blocks [asm: lib3d_free_all]. */
typedef struct Block {
    void *data;
    struct Block *next;
} Block;

/** @brief A projected point; copied whole into polygon vertices [asm: part_draw]. */
typedef struct ScreenPos {
    int x;
    int y;
    int z;
} ScreenPos;

/** @brief Three floats, copied as one [asm: part_draw]. */
typedef struct Vec3 {
    float v[3];
} Vec3;

/** @brief A transformed model vertex in g_xverts, 0x1c bytes [asm: mesh_transform, part_draw]. */
typedef struct ScreenVertex {
    ScreenPos s;            /**< +0x00: projected */
    Vec3 cam;               /**< +0x0c: camera-space position */
    int code;               /**< +0x18: frustum outcode, bits 0-4 */
} ScreenVertex;

/** @brief A vertex of the polygon being drawn, 0x1c bytes, in g_poly_verts [asm: part_draw]. */
typedef struct PolyVertex {
    ScreenPos s;
    int fade;               /**< +0x0c: depth fade, 0..0x10000 */
    int light;              /**< +0x10 */
    int u;                  /**< +0x14: texel column */
    int v;                  /**< +0x18: texel row */
} PolyVertex;

/** @brief A vertex of the polygon being clipped, 0x10 bytes, in g_clip_verts [asm: part_draw]. */
typedef struct ClipVertex {
    Vec3 p;                 /**< camera-space position */
    int code;               /**< frustum outcode */
} ClipVertex;

/** @brief A vertex's texture coordinates, 0..1 in 16.16 [asm: part_draw]. */
typedef struct TexCoord {
    int u;
    int v;
} TexCoord;

struct Block;
struct ModelEntry;
struct MaterialLib;
extern int g_dirty;                     /**< DOS 0x236a08: something was drawn since dirty_reset */
extern int g_dirty_x0;                  /**< DOS 0x2369fc: bounding box of what was drawn */
extern int g_dirty_x1;                  /**< DOS 0x236a00 */
extern int g_dirty_y0;                  /**< DOS 0x236a04 */
extern int g_dirty_y1;                  /**< DOS 0x2369f8 */
extern char g_texture_dir[];            /**< DOS 0x16cad4: "TEXTURE\\" */
extern Texture *g_textures;             /**< DOS 0x2369f4: loaded textures, newest first */
extern char g_object_dir[];             /**< DOS 0x16cb24: the models' directory */
extern float g_fade_near;               /**< DOS 0x2369a4: depth_fade is 0 up to this distance */
extern float g_fade_far;                /**< DOS 0x2369b0: and 0x10000 from this one */
extern float g_fade_scale;              /**< DOS 0x2369ac: 1 / (far - near) */
extern struct Block *g_lib3d_blocks;    /**< DOS 0x2369a0 */
extern struct ModelEntry *g_models;     /**< DOS 0x2369a8: loaded models, newest first */
extern struct MaterialLib *g_material_libs; /**< DOS 0x23699c: loaded material files, newest first */
extern Object3D *g_cur_object;          /**< DOS 0x236984: the object object_draw is drawing */
extern float g_obj_rel[3];              /**< DOS 0x23698c: its position minus the camera's */
extern float g_obj_cam[3];              /**< DOS 0x236974: its position in camera space */
extern float g_obj_dist;                /**< DOS 0x236970: its distance from the camera */
extern float g_obj_matrix[9];           /**< DOS 0x2132cc: object-to-camera rotation */
extern char g_vert_used[];              /**< DOS 0x211f44: per vertex, nonzero when a drawn polygon uses it */
extern float g_cam_in_obj[3];           /**< DOS 0x236964: the camera in the current object's axes */
extern Material *g_part_materials;         /**< DOS 0x236988: the drawn model's materials */
extern int g_part_flags;                /**< DOS 0x2369dc: model_draw's flags | g_render_flags */
extern TexCoord *g_part_p10;            /**< DOS 0x2369ec: the drawn part's texture coordinates (+0x10), one a vertex */
extern short *g_part_p14;               /**< DOS 0x2369e0: its per-vertex light (+0x14), 8.8 */
extern void *g_part_p18;                /**< DOS 0x2369d8: +0x18, the colour source of kind-4 faces */
extern float *g_part_p20;               /**< DOS 0x2369cc: its vertex normals (+0x20), 3 floats a vertex */
extern PolyVertex g_poly_verts[];       /**< DOS 0x26184c: the polygon being drawn */
extern ClipVertex g_clip_verts[];       /**< DOS 0x261dc4: the same polygon's camera-space points, for clipping */
extern int g_clip_or;                   /**< DOS 0x2369bc: OR of the polygon's outcodes */
extern int g_clip_and;                  /**< DOS 0x2369c0: AND of the polygon's outcodes */
extern int g_faces_clipped;             /**< DOS 0x2369c4: faces dropped wholly outside the view */
extern int g_faces_culled;              /**< DOS 0x2369c8: faces dropped as hidden */
extern Bitmap *g_part_bitmap;           /**< DOS 0x2369e8: the texture of the face being drawn */
extern int g_zbuf_limit;                /**< DOS 0x16cb74: nonzero: a buffer over 1,000,000 bytes is cut to a quarter */
extern int g_zbuf_size;                 /**< DOS 0x16cb78: size of g_zbuf */
extern void *g_zbuf;                    /**< DOS 0x16cb7c: per-pixel buffer, 4 bytes a pixel of the screen [inf: depth] */
extern void *g_lib3d_work;              /**< DOS 0x16cb80: 64 KB work buffer */
extern int g_zbuf_external;             /**< DOS 0x16cb84: nonzero: the caller supplies both buffers */
extern void *g_zbuf_cur;                /**< DOS 0x236f0c: the buffer the fillers use */
extern int g_triangles_drawn;              /**< DOS 0x2369b8: cleared each frame */
extern char g_line_flags[];             /**< DOS 0x236a14: one byte a render-buffer row, cleared each frame */
extern int g_rb_height;                 /**< DOS 0x211ee8: render-buffer rows (trek/3d/camera.c) */
extern int g_canvas_width;              /**< DOS 0x2114c4 (trek/3d/camera.c) */
extern int g_canvas_height;             /**< DOS 0x2114c8 */
extern int g_poly_kind;                 /**< DOS 0x2369f0: shading kind of a polygon drawn by poly_flush */
extern int g_poly_colour;               /**< DOS 0x2369e4: its colour (lit in place by poly_flush) */
extern int g_poly_fill;                 /**< DOS 0x2369d0: the filler's colour argument for it */
extern float *g_part_normals;           /**< DOS 0x2369d4: the drawn part's face normals (+0x24), 3 floats a face */
extern float *g_part_planes;            /**< DOS 0x2369b4: its face plane distances (+0x28); part_cull advances it */
extern signed char g_face_vis[];      /**< DOS 0x2355dc: per face: 0 hidden, 1 front, 2 back of a two-sided face */
extern ScreenVertex g_xverts[];         /**< DOS 0x2132fc: transformed vertices */
extern float g_view_matrix[9];          /**< DOS 0x211e94 */
extern float g_camera_pos[3];           /**< DOS 0x211f2c: renderer axes */
extern unsigned g_camera_angle_z;       /**< DOS 0x211f24 */
extern int g_render_flags;              /**< DOS 0x236980: renderer option bits [inf] */
extern SharedTexture *g_shared_textures;    /**< DOS 0x236998: textures shared by materials, newest first */

/* the game's glue, trek/3d/sttng3d.cpp and the debug monitor */
void sttng3d_debug_enter_stub(void);                            /**< DOS 0x9a767 */
void sttng3d_mono_print_wrapper(const char *s);      /**< DOS 0x9a744 */
void bios_key_wait(void);                            /**< DOS 0x9a660 */
void sttng3d_debug_leave_stub(void);                            /**< DOS 0x9a778 */
void help_fatal_exit(void);                               /**< DOS 0x9a6a0: exits the program */
void help_format_string(char *buf, char *fmt, char *arg);    /**< DOS 0x9a5b8: sprintf with one argument */
unsigned sttng3d_read(void *dest, unsigned count);   /**< DOS 0x9a9ce */
unsigned sttng3d_getc(void);                         /**< DOS 0x9a950: next byte of the open file, 0xffffffff at its end */
void *sttng3d_alloc(unsigned size);                  /**< DOS 0x9a789 */
/** @brief A light [asm: light_add_dir, lights_to_object]. */
typedef struct Light {
    int directional;        /**< +0x00: 1 directional, 0 a point light */
    Vec3 v;                 /**< +0x04: world direction (unit) or position; y and z swapped, z negated */
    Vec3 local;             /**< +0x10: unit direction in the current object's space */
} Light;

extern Light g_lights[10];          /**< DOS 0x236f64 */
extern int g_light_count;           /**< DOS 0x23707c */
extern float g_light_ambient;       /**< DOS 0x237088: 0.4 after lights_reset */
extern int g_light_r;               /**< DOS 0x237098 */
extern int g_light_g;               /**< DOS 0x237094 */
extern int g_light_b;               /**< DOS 0x237090 */
extern int g_light_rmax;            /**< DOS 0x23708c: g_light_r >> 3 */
extern int g_light_gmax;            /**< DOS 0x237084 */
extern int g_light_bmax;            /**< DOS 0x237080 */

void light_set_colour(int r, int g, int b);          /**< DOS 0xbd8b0 */
void light_set_ambient(float a);                     /**< DOS 0xbd8f0 */
int light_add_dir(float x, float y, float z);        /**< DOS 0xbd8fc */
int light_add_point(float x, float y, float z);      /**< DOS 0xbd968 */
void lights_reset(void);                             /**< DOS 0xbd9bc */
void lights_to_object(Object3D *obj);                /**< DOS 0xbd9d4 */
void lights_to_world(void);                          /**< DOS 0xbda58 */
int light_colour(float *n, int colour);              /**< DOS 0xbdac4: lit 5:5:5 colour of a normal */
int light_level(float *n);                           /**< DOS 0xbdbd0: light of a normal, 16.16, at most 2.0 */
void light_tables_build(void);                       /**< DOS 0xc0384: 8-bit light shade tables (trek/3d/palette.c) */

void sttng3d_free(void *p);                          /**< DOS 0x9a7bf */
int sttng3d_open(char *path, char *mode);            /**< DOS 0x9a7ed */
void sttng3d_close(void);                            /**< DOS 0x9a8fb */
void sttng3d_strcpy_wrapper(char *dst, char *src);   /**< DOS 0x9ab20 */
void sttng3d_strcat_wrapper(char *dst, char *src);   /**< DOS 0x9ab41 */

SharedTexture *shared_texture_find(char *path);      /**< DOS 0xbb400 */
int texture_share(char *path, Material *m);          /**< DOS 0xbb2b8 */
void bitmap_free(Bitmap *bm);                        /**< DOS 0xbb430 */
void shared_texture_add(Bitmap *bm, char *path);     /**< DOS 0xbb384 */

void raster_reset_flag(void);                              /**< DOS 0xc8670 */
int sphere_is_visible(float *pos, float *centre);          /**< DOS 0xc86c0: visibility test [inf] */
void vertex_project(ScreenVertex *v);                   /**< DOS 0xc87b8: project [inf] */
void model_draw(Model *m, int flags);                /**< DOS 0xbb7ec */
void part_cull(ModelPoly *p);                        /**< DOS 0xbb938 */
void part_draw(ModelPoly *p);                        /**< DOS 0xbbbe8 */
void poly_flush(int n);                              /**< DOS 0xbc8e8 */
int zbuf_alloc(void);                                /**< DOS 0xbcc68 */
void screen_double(void);                              /**< DOS 0xbdc60 */
int fog_mix(int level, int c);                       /**< DOS 0xc0154: 5:5:5 colour moved toward the fog colour */
PolyVertex *polygon_clip(int mode, int *n);           /**< DOS 0xc8fb8: clip g_poly_verts; 0 when nothing is left */
void lib3d_fill_polygon_depth(PolyVertex *v, void *src, int mode, int n, int colour);    /**< DOS 0xbcd70: fill a polygon */
void lib3d_fill_polygon(PolyVertex *v, void *src, int mode, int n, int colour);    /**< DOS 0xbceb8: fill a polygon (flag 0x8000) */
void mesh_transform_used(Mesh *mesh);                /**< DOS 0xbb74c */
void material_lib_release(Material *mats);           /**< DOS 0xbb0a0 */
void bitmap_release(Bitmap *bm);                     /**< DOS 0xbb2fc */
void block_add(void *data);                          /**< DOS 0xba444 */
void materials_free(Material *mats, int count);      /**< DOS 0xbb1f4 */

Model *model_load(char *name);                       /**< DOS 0xba4a4 */
void material_load(Model *m, char *name);            /**< DOS 0xbaacc */
void material_lib_add(Material *mats, int count, char *name);   /**< DOS 0xbb140 */
MaterialLib *material_lib_find(char *name);          /**< DOS 0xbb1c4 */
void model_release(Model *m);                        /**< DOS 0xba96c */
void model_add(Model *m, char *name);                /**< DOS 0xba9f4 */
ModelEntry *model_find(char *name);                  /**< DOS 0xbaa70 */
int sttng3d_compare_names(char *a, char *b);                 /**< DOS 0x9ab62: stricmp */
unsigned sttng3d_seek(unsigned offset, unsigned whence);    /**< DOS 0x9aae3 */
void help_format_float(char *buf, char *fmt, float arg);    /**< DOS 0x9a5dd: sprintf with one float argument */
void help_format_int(char *buf, char *fmt, int arg);      /**< DOS 0x9a607: sprintf with one int argument */
void model_commands_run(void **blocks, int flag);           /**< DOS 0xc7d84 */

/** @brief memset as an inline `rep stosd` / `rep stosb` sequence, the form in model_load [asm 0xba93f]; Watcom 10.0a's
 *  own memset intrinsic (`#pragma intrinsic(memset)`) is a `rep stosw` sequence instead. */
void *lib3d_memset(void *p, int c, unsigned n);
#pragma aux lib3d_memset = \
    "mov edx,ecx"   \
    "shr ecx,2"     \
    "rep stosd"     \
    "mov ecx,edx"   \
    "and ecx,3"     \
    "rep stosb"     \
    parm [edi] [eax] [ecx] modify exact [ecx edx edi];

/** @brief depth_fade's body, written out where part_draw uses it (each use has its own temporaries in the original's
 *  frame, so it is a block, not a call).  @p out gets the fade of the camera-space point @p v. */
#define DEPTH_FADE(out, v) { \
    int r_; \
    float d_; \
    d_ = vec_length(v); \
    if (d_ <= g_fade_near) \
        r_ = 0; \
    else if (d_ >= g_fade_far) \
        r_ = 0x10000; \
    else { \
        d_ = (d_ - g_fade_near) * g_fade_scale; \
        r_ = (int)(d_ * 65536.0f); \
    } \
    out = r_; \
}

/** @brief 16.16 fixed-point a / b, inline [asm: tri_edges 0xbd1d8]. */
int fix_div(int a, int b);
#pragma aux fix_div = \
    "sub eax,eax"       \
    "shrd eax,edx,16"   \
    "sar edx,16"        \
    "idiv ecx"          \
    parm [edx] [ecx] value [eax] modify exact [eax edx];

/** @brief 16.16 fixed-point a * b, inline [asm: tri_grad_z 0xbd2a4]. */
int fix_mul(int a, int b);
#pragma aux fix_mul = \
    "imul edx"          \
    "shrd eax,edx,16"   \
    parm [eax] [edx] value [eax] modify exact [eax edx];

/** @brief a * b >> 19, inline (a gradient numerator times g_inv_cross) [asm: tri_grad_z 0xbd2a4]. */
int fix_mul19(int a, int b);
#pragma aux fix_mul19 = \
    "imul edx"          \
    "shrd eax,edx,19"   \
    parm [eax] [edx] value [eax] modify exact [eax edx];

/** @brief a * b >> 14, inline [asm: tri_grad_light 0xbd394]. */
int fix_mul14(int a, int b);
#pragma aux fix_mul14 = \
    "imul edx"          \
    "shrd eax,edx,14"   \
    parm [eax] [edx] value [eax] modify exact [eax edx];

/** @brief A 32.32 fixed-point value (Watcom 10.0a C has no 64-bit integer type). */
typedef struct Fix64 {
    unsigned lo;
    int hi;
} Fix64;

/** @brief *acc += a * b as 64 bits, inline [asm: grad_store 0xbd7e8]. */
void mul_add64(Fix64 *acc, int a, int b);
#pragma aux mul_add64 = \
    "imul edx"          \
    "add [esi],eax"     \
    "adc [esi+4],edx"   \
    parm [esi] [eax] [edx] modify exact [eax edx];

/** @brief A texture-coordinate step: 32.32, and the texture width it is scaled by [asm: tri_grad_uv]. */
typedef struct TexStep {
    Fix64 f;
    int w;
} TexStep;

/** @brief The polygon filler's state [asm: poly_fill, tri_setup, 0xbd12c]. */
typedef struct FillState {
    int reserved_00;
    void *src;              /**< +0x04: texture bitmap or colour source */
    int mode;               /**< +0x08: bits 0-4 the shading, 0x20 depth-shaded, 0x40 set by 0xbd12c */
    int dy;                 /**< +0x0c */
    int dy2;                /**< +0x10 */
    int x0;                 /**< +0x14: left edge x, 16.16 */
    int x1;                 /**< +0x18: right edge x, 16.16 */
    int dx_tb;              /**< +0x1c: x step a row along the long edge (top to bottom) */
    int xm;                 /**< +0x20: the middle vertex's x, 16.16 */
    int dx_tm;              /**< +0x24: x step along top to middle */
    int dx_mb;              /**< +0x28: x step along middle to bottom */
    int z_top;              /**< +0x2c: depth at the top vertex, << 11 */
    int z_mid;              /**< +0x30: depth at the middle vertex, << 11 */
    int dz_edge2;           /**< +0x34: depth step a row along the lower left edge */
    int dz_edge1;           /**< +0x38: depth step a row along the upper left edge */
    int dz_dx;              /**< +0x3c: depth step a pixel */
    int light_frac0;        /**< +0x40: 0x80000000 (rounding) */
    int light_frac1;        /**< +0x44 */
    Fix64 light_e2;         /**< +0x48: light step a row along the lower left edge; hi in table rows (<< 8) */
    Fix64 light_e1;         /**< +0x50: along the upper left edge */
    Fix64 light_dx;         /**< +0x58: a pixel */
    char *light_top;        /**< +0x60: light table row at the top vertex */
    char *light_mid;        /**< +0x64: at the middle vertex */
    int fade_frac0;         /**< +0x68 */
    int fade_frac1;         /**< +0x6c */
    Fix64 fade_e2;          /**< +0x70 */
    Fix64 fade_e1;          /**< +0x78 */
    Fix64 fade_dx;          /**< +0x80 */
    char *fade_top;         /**< +0x88: fade table row at the top vertex */
    char *fade_mid;         /**< +0x8c */
    int uv_frac[4];         /**< +0x90 */
    TexStep u_dx;           /**< +0xa0: texel steps; v's hi is folded into u's as rows of the texture */
    TexStep u_e1;           /**< +0xac */
    TexStep u_e2;           /**< +0xb8 */
    TexStep v_dx;           /**< +0xc4 */
    TexStep v_e1;           /**< +0xd0 */
    TexStep v_e2;           /**< +0xdc */
    char *tex_top;          /**< +0xe8: texel at the top vertex */
    char *tex_mid;          /**< +0xec: at the middle vertex */
} FillState;

extern FillState g_fill;                /**< DOS 0x236e14 */
extern FillState *g_fill_cur;           /**< DOS 0x236f50: &g_fill while filling */
extern char *g_screen_pixels;           /**< DOS 0x2114ac: the screen buffer [inf] */
extern int g_rb_offset;                 /**< DOS 0x211ed8 (trek/3d/camera.c) */
extern int g_rb_width2;                 /**< DOS 0x211ed4 */
void fill_rows_z(int rows);                          /**< DOS 0xbde24: fill a triangle's rows, with the per-pixel buffer */
void fill_rows(int rows);                            /**< DOS 0xbe0ac: fill a triangle's rows */

void image_get_ext(char *path, char *ext);           /**< DOS 0xbeb60: the extension after the first '.' */
short image_read_img(Image *img);                    /**< DOS 0xbeb94: a GIF (texture files named .IMG) */
short image_read_lbm(Image *img);                    /**< DOS 0xbf428: an IFF ILBM/PBM */
short image_read_pcx(Image *img);                    /**< DOS 0xbfa1c: a 256-colour PCX */

void blend_build(void);                              /**< DOS 0xbfca0 (trek/3d/palette.c) */
void pal_write(unsigned char *pal);                  /**< DOS 0xbfd5c: planar palette to the DAC */
void pal_fade_out(unsigned char *pal);               /**< DOS 0xbfdb4 */
void pal_fade(unsigned char *r, unsigned char *g, unsigned char *b);   /**< DOS 0xbfe30 */
void shade15_build(void);                            /**< DOS 0xbfff4 */
void palette_set(signed char *pal);                  /**< DOS 0xc00c8: new palette, tables rebuilt */
void fog_set(int r, int g, int b);                   /**< DOS 0xc01f4 */
void palette_load(signed char *pal);                 /**< DOS 0xc04b8 */
void inverse_build(void);                            /**< DOS 0xc065c */

#endif
