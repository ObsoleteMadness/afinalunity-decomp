/** @file lib3d_api.h
 *  @brief Prototypes of what the game calls of the 3D library (src/3d) */
#ifndef TREK_LIB3D_API_H
#define TREK_LIB3D_API_H
#include "types.h"
#include "vec3f.h"

struct Model;
struct Object3D;

extern "C" {
void lib3d_frame_begin(void);
int lib3d_init(void);
void lib3d_present_double(void);
void lib3d_shutdown(void);
int light_add_dir(float x, float y, float z);
void light_set_ambient(float level);
MaterialLib *material_lib_find(char *name);
void material_load(Model *model, char *name);
void model_flag_clear(Model *m, int i);
void model_flag_set(Model *m, int i);
Model *model_load(char *name);
void model_release(Model *m);
void object_draw(Object3D *obj);
void object_set_angles(Object3D *obj, int a, int b, int c);
void palette_set(signed char *pal);
void render_flags_set(int f);
void screen_double(void);
void vec_from_angles(struct Vec3f *out, float length, int yaw, int pitch);
void vec_from_renderer(struct Vec3f *in, struct Vec3f *out);
void vec_to_renderer(struct Vec3f *out, struct Vec3f *in);
int zbuf_alloc(void);
}

#endif
