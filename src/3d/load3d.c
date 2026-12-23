/** @file load3d.c
 *  @brief 3D renderer (lib3d): the screen's dirty rectangle, and the loaders of textures, materials and models.
 *  @compile optimised
 *
 *  DOS VA 0xb9b80-0xbcbd0, one object module: the original zero-fills after the camera module (trek/3d/camera.c) to
 *  0xb9b80 and after this one to 0xbcbd0 (the renderer setup and polygon fillers, trek/3d/render.c, follow).  Watcom 10.0a `-5s -oneatx -s`, C.  Files come through the game's glue
 *  (trek/3d/sttng3d.cpp): one file open at a time, read from STTNG.ZIP.
 *
 *  Textures [asm]: a texture is looked up as `TEXTURE\<name>`, then as `<name>`; its extension picks the reader (IMG, LBM or
 *  PCX).  The palette the reader returns is dropped (the game draws with its own); the pixels go into a Bitmap, kept on
 *  the list g_textures under the file's path. */

#include "lib3d.h"

/** @brief The library's fatal error: print, wait for a key on the debug monitor, and exit [asm: object_list_load]. */
#define LIB3D_FATAL(print) {                                                \
    sttng3d_debug_enter_stub();                                                        \
    print;                                                                  \
    sttng3d_mono_print_wrapper("\nPress any key to continue...\n");         \
    bios_key_wait();                                                        \
    sttng3d_mono_print_wrapper("\nProgram is terminated!\n");               \
    sttng3d_debug_leave_stub();                                                        \
    help_fatal_exit();                                                           \
}

/** @brief Free a model (its +0 block, its +0xc through material_lib_release, itself) [asm: the same code in model_free 0xbaaa0,
 *  lib3d_free_all and model_release: a macro]. */
#define MODEL_FREE(m) if ((m) != 0) {          \
    sttng3d_free((m)->palette);               \
    material_lib_release((m)->materials);                \
    sttng3d_free(m);                           \
}

/* the image readers (another object module) */

/** @brief Empty the dirty rectangle.  @note DOS VA 0xb9b80 [asm]. */
void dirty_reset(void)
{
    g_dirty = 0;
    g_dirty_y0 = 0xffff;
    g_dirty_x0 = 0xffff;
    g_dirty_y1 = -0xffff;
    g_dirty_x1 = -0xffff;
}

/** @brief Grow the dirty rectangle over n screen vertices.  @note DOS VA 0xb9bb0 [asm]. */
void dirty_add_vertices(PolyVertex *v, int n)
{
    g_dirty = 1;
    while (n-- != 0) {
        if (v->s.x < g_dirty_x0)
            g_dirty_x0 = v->s.x;
        if (v->s.x > g_dirty_x1)
            g_dirty_x1 = v->s.x;
        if (v->s.y < g_dirty_y0)
            g_dirty_y0 = v->s.y;
        if (v->s.y > g_dirty_y1)
            g_dirty_y1 = v->s.y;
        v++;
    }
}

/** @brief Load a texture file and put it on g_textures.  @return the texture, or 0 when the file is missing, unreadable or
 *  memory runs out.  @note DOS VA 0xb9c28 [asm]. */
Texture *texture_load(char *name)
{
    char path[0x50];
    Image img;
    char ext[12];
    int err;
    Bitmap *bm;
    Texture *t;

    sttng3d_strcpy_wrapper(path, g_texture_dir);
    sttng3d_strcat_wrapper(path, name);
    err = sttng3d_open(path, "rb");
    if (err == 0) {
        sttng3d_strcpy_wrapper(path, name);
        err = sttng3d_open(path, "rb");
    }
    if (err != 0) {
        image_get_ext(path, ext);
        err = -1;
        img.palette = 0;
        img.pixels = 0;
        if (strnicmp(ext, "IMG", 3) == 0)
            err = image_read_img(&img);
        else if (strnicmp(ext, "LBM", 3) == 0)
            err = image_read_lbm(&img);
        else if (strnicmp(ext, "PCX", 3) == 0)
            err = image_read_pcx(&img);
        sttng3d_close();
        if (err == 0) {
            sttng3d_free(img.palette);
            bm = sttng3d_alloc(sizeof(Bitmap));
            if (bm != 0) {
                t = sttng3d_alloc(sizeof(Texture));
                if (t != 0) {
                    bm->unused_00 = 0;
                    bm->width = img.width;
                    bm->height = img.height;
                    bm->pixels = img.pixels;
                    bm->extra_pixels = 0;
                    sttng3d_strcpy_wrapper(t->path, path);
                    t->bitmap = bm;
                    t->next = g_textures;
                    g_textures = t;
                    return t;
                }
                sttng3d_free(bm);
            }
            sttng3d_free(img.pixels);
        }
    }
    return 0;
}

/** @brief Load a material's texture, sharing one already loaded from the same file.  The first palette read is kept in
 *  model->palette (later ones are freed).  On failure m->bitmap is left alone.  @note DOS VA 0xb9dc8 [asm]. */
void texture_attach(char *name, Material *m, Model *model)
{
    char path[0x50];
    Image img;
    char ext[12];
    int err;
    Bitmap *bm;

    sttng3d_strcpy_wrapper(path, g_texture_dir);
    sttng3d_strcat_wrapper(path, name);
    err = sttng3d_open(path, "rb");
    if (err == 0) {
        sttng3d_strcpy_wrapper(path, name);
        err = sttng3d_open(path, "rb");
    }
    if (err != 0) {
        if (texture_share(path, m)) {
            sttng3d_close();
            return;
        }
        image_get_ext(path, ext);
        err = -1;
        img.palette = 0;
        img.pixels = 0;
        if (strnicmp(ext, "IMG", 3) == 0)
            err = image_read_img(&img);
        else if (strnicmp(ext, "LBM", 3) == 0)
            err = image_read_lbm(&img);
        else if (strnicmp(ext, "PCX", 3) == 0)
            err = image_read_pcx(&img);
        sttng3d_close();
        if (err == 0) {
            bm = sttng3d_alloc(sizeof(Bitmap));
            if (bm != 0) {
                if (model->palette != 0)
                    sttng3d_free(img.palette);
                else
                    model->palette = img.palette;
                bm->unused_00 = 0;
                bm->width = img.width;
                bm->height = img.height;
                bm->pixels = img.pixels;
                bm->extra_pixels = 0;
                m->bitmap = bm;
                shared_texture_add(bm, path);
                return;
            }
            sttng3d_free(img.pixels);
            sttng3d_free(img.palette);
        }
    }
}

/** @brief Set the directory textures are looked up in first.  @note DOS VA 0xb9fac [asm]. */
void texture_set_dir(char *dir)
{
    sttng3d_strcpy_wrapper(g_texture_dir, dir);
}

/** @brief Depth fade of a camera-space point: 0 up to g_fade_near, 0x10000 from g_fade_far, linear between (16.16).
 *  @note DOS VA 0xb9fc0 [asm]. */
int depth_fade(float *v)
{
    int r;
    float d;

    d = vec_length(v);
    if (d <= g_fade_near)
        r = 0;
    else if (d >= g_fade_far)
        r = 0x10000;
    else {
        d = (d - g_fade_near) * g_fade_scale;
        r = (int)(d * 65536.0f);
    }
    return r;
}

/** @brief Set the depth-fade range.  @note DOS VA 0xba034 [asm]. */
void depth_fade_set(float d0, float d1)
{
    g_fade_near = d0;
    g_fade_far = d1;
    g_fade_scale = 1.0f / (d1 - d0);
}

/** @brief Set the directory models are looked up in.  @note DOS VA 0xba05c [asm]. */
void object_set_dir(char *dir)
{
    sttng3d_strcpy_wrapper(g_object_dir, dir);
}

/** @brief Forget every loaded texture and model list (without freeing them), then reset 0xc8670's state.
 *  @note DOS VA 0xba070 [asm]. */
void lib3d_reset(void)
{
    g_material_libs = 0;
    g_shared_textures = 0;
    g_models = 0;
    g_lib3d_blocks = 0;
    g_textures = 0;
    raster_reset_flag();
}

/** @brief Free every loaded block, model, material file, shared texture and texture record.  @note DOS VA 0xba098 [asm]. */
void lib3d_free_all(void)
{
    Block *b;
    ModelEntry *me;
    Model *mo;
    MaterialLib *ml;
    Material *mt;
    Material *arr;
    int n;
    SharedTexture *st;
    Bitmap *bm;
    Texture *t;

    if (g_lib3d_blocks != 0) do {
        sttng3d_free(g_lib3d_blocks->data);
        b = g_lib3d_blocks;
        g_lib3d_blocks = b->next;
        sttng3d_free(b);
    } while (g_lib3d_blocks != 0);
    if (g_models != 0) do {
        mo = g_models->model;
        MODEL_FREE(mo)
        me = g_models;
        g_models = me->next;
        sttng3d_free(me);
    } while (g_models != 0);
    if (g_material_libs != 0) do {
        mt = g_material_libs->materials;
        arr = mt;
        n = g_material_libs->count;
        if (mt != 0) {
            while (n-- != 0) {
                if (mt->bitmap != 0)
                    bitmap_release(mt->bitmap);
                mt++;
            }
            sttng3d_free(arr);
        }
        ml = g_material_libs;
        g_material_libs = ml->next;
        sttng3d_free(ml);
    } while (g_material_libs != 0);
    if (g_shared_textures != 0) do {
        bm = g_shared_textures->bitmap;
        if (bm != 0) {
            sttng3d_free(bm->pixels);
            sttng3d_free(bm->extra_pixels);
            sttng3d_free(bm);
        }
        st = g_shared_textures;
        g_shared_textures = st->next;
        sttng3d_free(st);
    } while (g_shared_textures != 0);
    if (g_textures != 0) do {
        t = g_textures;
        g_textures = t->next;
        sttng3d_free(t);
    } while (g_textures != 0);
}

/** @brief Load an object-list file (from the models' directory, then as named) and each object's model and materials.
 *  The list is kept on g_lib3d_blocks.  A missing file or no memory is fatal.  @note DOS VA 0xba220 [asm]. */
ObjectRec *object_list_load(char *name)
{
    char msg[0x50];
    char path[0x50];
    int n;
    ObjectRec *list;
    ObjectRec *r;
    unsigned size;

    sttng3d_strcpy_wrapper(path, g_object_dir);
    sttng3d_strcat_wrapper(path, name);
    n = sttng3d_open(path, "rb");
    if (n == 0) {
        sttng3d_strcpy_wrapper(path, name);
        n = sttng3d_open(path, "rb");
    }
    if (n == 0)
        LIB3D_FATAL(help_format_string(msg, "Can not open file %s\n", path); sttng3d_mono_print_wrapper(msg))
    sttng3d_read(&n, 4);
    size = (n + 1) * sizeof(ObjectRec);
    list = sttng3d_alloc(size);
    if (list == 0) {
        sttng3d_close();
        LIB3D_FATAL(help_format_string(msg, "Can not allocate memory for %s\n", path); sttng3d_mono_print_wrapper(msg))
    }
    sttng3d_read(list, size);
    sttng3d_close();
    block_add(list);
    r = list;
    while (n-- != 0) {
        r->model = model_load(r->model_name);
        material_load(r->model, r->material_name);
        r++;
    }
    return list;
}

/** @brief Release an object list's models and drop it from g_lib3d_blocks (the list itself is not freed).
 *  @note DOS VA 0xba3e4 [asm]. */
void object_list_free(ObjectRec *list)
{
    Block *b;
    Block *prev;

    prev = 0;
    for (b = g_lib3d_blocks; b != 0; b = b->next) {
        if (b->data == list) {
            while (list->distance != 0) {
                model_release(list->model);
                list++;
            }
            if (prev != 0)
                prev->next = b->next;
            else
                g_lib3d_blocks = b->next;
            sttng3d_free(b);
            return;
        }
        prev = b;
    }
}

/** @brief Put a block on g_lib3d_blocks (lib3d_free_all frees it).  No memory is fatal.  @note DOS VA 0xba444 [asm]. */
void block_add(void *data)
{
    Block *b;

    b = sttng3d_alloc(sizeof(Block));
    if (b != 0) {
        b->data = data;
        b->next = g_lib3d_blocks;
        g_lib3d_blocks = b;
        return;
    }
    LIB3D_FATAL(sttng3d_mono_print_wrapper("Warning! Can not allocate memory for detail list.\n"))
}

/** @brief Load a model (a .3dv file) from the models' directory, or share the one already loaded under that name.
 *  Format [asm]: int size, short version (110, "v 1.10"), short vertices (at most 5000), short surfaces (at most 5000),
 *  then at offset 30 the model itself (size bytes).  Any error is fatal.  @note DOS VA 0xba4a4 [asm]. */
Model *model_load(char *name)
{
    char msg[0x50];
    char path[0x50];
    int size;
    int n;
    float ver;
    ModelEntry *found;
    Model *m;
    ModelPoly *p;
    void **b;
    int count;

    found = model_find(name);
    if (found != 0) {
        found->refs++;
        return found->model;
    }
    sttng3d_strcpy_wrapper(path, g_object_dir);
    sttng3d_strcat_wrapper(path, name);
    n = sttng3d_open(path, "rb");
    if (n == 0) {
        sttng3d_strcpy_wrapper(path, name);
        n = sttng3d_open(path, "rb");
    }
    if (n == 0)
        LIB3D_FATAL(help_format_string(msg, "Can not open file %s\n", path); sttng3d_mono_print_wrapper(msg))
    sttng3d_read(&size, 4);
    m = sttng3d_alloc(size);
    if (m == 0) {
        sttng3d_close();
        LIB3D_FATAL(help_format_string(msg, "Can not allocate memory for %s\n", path); sttng3d_mono_print_wrapper(msg))
    }
    n = 0;
    sttng3d_read(&n, 2);
    if (n != 110) {
        sttng3d_close();
        ver = n * 0.01;
        LIB3D_FATAL(help_format_float(msg, "Incompatible object format (v %.2f)!\n", ver); sttng3d_mono_print_wrapper(msg);
                    help_format_float(msg, "Current object format is v %.2f!\n", 1.1f); sttng3d_mono_print_wrapper(msg))
    }
    n = 0;
    sttng3d_read(&n, 2);
    if (n > 5000) {
        sttng3d_close();
        LIB3D_FATAL(help_format_int(msg, "Too many vertices (%d) per object!\n", n); sttng3d_mono_print_wrapper(msg);
                    help_format_int(msg, "Max vertices allowed per object is %d\n", 5000); sttng3d_mono_print_wrapper(msg))
    }
    n = 0;
    sttng3d_read(&n, 2);
    if (n > 5000) {
        sttng3d_close();
        LIB3D_FATAL(help_format_int(msg, "Too many surfaces (%d) per object!\n", n); sttng3d_mono_print_wrapper(msg);
                    help_format_int(msg, "Max surfaces allowed per object is %d\n", 5000); sttng3d_mono_print_wrapper(msg))
    }
    sttng3d_seek(30, 0);
    sttng3d_read(m, size);
    sttng3d_close();
    model_add(m, name);
    m->polys = (char *)m->polys + (int)m;
    m->palette = 0;
    m->blocks = (char *)m->blocks + (int)m;
    count = m->count;
    if (count < 0) {
        b = m->blocks;
        b[0] = (char *)b[0] + (int)m;
        b[1] = (char *)b[1] + (int)m;
        b[2] = (char *)b[2] + (int)m;
        b[3] = (char *)b[3] + (int)m;
        count = -count;
    }
    p = m->polys;
    for (n = 0; n < count; n++) {
        p->data = (char *)p->data + (int)m;
        if (p->opt[0] != 0)
            p->opt[0] = (char *)p->opt[0] + (int)m;
        if (p->opt[1] != 0)
            p->opt[1] = (char *)p->opt[1] + (int)m;
        if (p->opt[2] != 0)
            p->opt[2] = (char *)p->opt[2] + (int)m;
        if (p->opt[3] != 0)
            p->opt[3] = (char *)p->opt[3] + (int)m;
        if (p->opt[4] != 0)
            p->opt[4] = (char *)p->opt[4] + (int)m;
        if (p->opt[5] != 0)
            p->opt[5] = (char *)p->opt[5] + (int)m;
        if (p->opt[6] != 0)
            p->opt[6] = (char *)p->opt[6] + (int)m;
        p++;
    }
    if (m->count < 0) {
        b = m->blocks;
        lib3d_memset(b[0], 0, -m->count);
        model_commands_run(b, 0);
    }
    return m;
}

/** @brief Drop one use of a model: free it (and its g_models entry) when no other user is left.
 *  @note DOS VA 0xba96c [asm]. */
void model_release(Model *m)
{
    ModelEntry *e;
    ModelEntry *prev;

    prev = 0;
    for (e = g_models; e != 0; e = e->next) {
        if (m == e->model) {
            if (e->refs != 0) {
                e->refs--;
                return;
            }
            MODEL_FREE(m)
            if (prev != 0)
                prev->next = e->next;
            else
                g_models = e->next;
            sttng3d_free(e);
            return;
        }
        prev = e;
    }
}

/** @brief Put a loaded model on g_models under its name.  No memory is fatal.  @note DOS VA 0xba9f4 [asm]. */
void model_add(Model *m, char *name)
{
    ModelEntry *e;

    e = sttng3d_alloc(sizeof(ModelEntry));
    if (e != 0) {
        sttng3d_strcpy_wrapper(e->path, name);
        e->refs = 0;
        e->model = m;
        e->next = g_models;
        g_models = e;
        return;
    }
    LIB3D_FATAL(sttng3d_mono_print_wrapper("Warning! Can not allocate memory for object.\n"))
}

/** @brief The loaded model of that name, or 0.  @note DOS VA 0xbaa70 [asm]. */
ModelEntry *model_find(char *name)
{
    ModelEntry *e;

    for (e = g_models; e != 0; e = e->next)
        if (sttng3d_compare_names(e->path, name) == 0)
            return e;
    return 0;
}

/** @brief Free a model outright.  @note DOS VA 0xbaaa0 [asm]. */
void model_free(Model *m)
{
    MODEL_FREE(m)
}

/** @brief Load a model's material file (from the models' directory), or share the one already loaded, and attach each
 *  material's texture.  Format [asm]: int size, int count, short version (110), then at offset 30 count materials
 *  (0x24 bytes each).  Any error is fatal.  @note DOS VA 0xbaacc [asm]. */
void material_load(Model *model, char *name)
{
    char *p;
    char path[0x50];
    char msg[0x50];
    int size;
    int n;
    int count;
    float ver;
    MaterialLib *l;
    MaterialLib *found;
    Material *mats;
    Material *mt;

    found = material_lib_find(name);
    if (found != 0) {
        found->refs++;
        model->materials = found->materials;
        return;
    }
    sttng3d_strcpy_wrapper(path, g_object_dir);
    sttng3d_strcat_wrapper(path, name);
    n = sttng3d_open(path, "rb");
    if (n == 0) {
        sttng3d_strcpy_wrapper(path, name);
        n = sttng3d_open(path, "rb");
    }
    if (n == 0)
        LIB3D_FATAL(help_format_string(msg, "Can not open file %s\n", path); sttng3d_mono_print_wrapper(msg))
    sttng3d_read(&size, 4);
    mats = sttng3d_alloc(size);
    if (mats == 0) {
        sttng3d_close();
        LIB3D_FATAL(help_format_string(msg, "Can not allocate memory for %s\n", path); sttng3d_mono_print_wrapper(msg))
    }
    sttng3d_read(&count, 4);
    n = 0;
    sttng3d_read(&n, 2);
    if (n != 110) {
        sttng3d_close();
        ver = n * 0.01;
        LIB3D_FATAL(help_format_float(msg, "Incompatible material format (v %.2f)!\n", ver); sttng3d_mono_print_wrapper(msg);
                    help_format_float(msg, "Current material format is v %.2f!\n", 1.1f); sttng3d_mono_print_wrapper(msg))
    }
    sttng3d_seek(30, 0);
    sttng3d_read(mats, size);
    sttng3d_close();
    mt = mats;
    material_lib_add(mats, count, name);
    model->materials = mats;
    for (n = 0; n < count; n++) {
        p = mt->texture;
        mt->bitmap = 0;
        if (*p)
            texture_attach(p, mt, model);
        mt++;
    }
}

/** @brief Drop one use of a material file: free its materials' textures, the materials and the entry when no other user is
 *  left.  @note DOS VA 0xbb0a0 [asm]. */
void material_lib_release(Material *mats)
{
    MaterialLib *l;
    MaterialLib *prev;

    prev = 0;
    for (l = g_material_libs; l != 0; l = l->next) {
        if (mats == l->materials) {
            if (l->refs != 0) {
                l->refs--;
                return;
            }
            materials_free(l->materials, l->count);
            if (prev != 0)
                prev->next = l->next;
            else
                g_material_libs = l->next;
            sttng3d_free(l);
            return;
        }
        prev = l;
    }
}

/** @brief Put a loaded material file on g_material_libs.  No memory is fatal.  @note DOS VA 0xbb140 [asm]. */
void material_lib_add(Material *mats, int count, char *name)
{
    MaterialLib *l;

    l = sttng3d_alloc(sizeof(MaterialLib));
    if (l != 0) {
        sttng3d_strcpy_wrapper(l->path, name);
        l->refs = 0;
        l->count = count;
        l->materials = mats;
        l->next = g_material_libs;
        g_material_libs = l;
        return;
    }
    LIB3D_FATAL(sttng3d_mono_print_wrapper("Warning! Can not allocate memory for material list.\n"))
}

/** @brief The loaded material file of that name, or 0.  @note DOS VA 0xbb1c4 [asm]. */
MaterialLib *material_lib_find(char *name)
{
    MaterialLib *l;

    for (l = g_material_libs; l != 0; l = l->next)
        if (sttng3d_compare_names(l->path, name) == 0)
            return l;
    return 0;
}

/** @brief Release count materials' textures and free the array.  @note DOS VA 0xbb1f4 [asm]. */
void materials_free(Material *mats, int count)
{
    Material *mt;

    if (mats != 0) {
        mt = mats;
        while (count-- != 0) {
            if (mt->bitmap != 0)
                bitmap_release(mt->bitmap);
            mt++;
        }
        sttng3d_free(mats);
    }
}

/** @brief The bitmap of a model's material i.  @note DOS VA 0xbb230 [asm]. */
Bitmap *model_material_bitmap(Model *m, int i)
{
    return m->materials[i].bitmap;
}

/** @brief Give a model's material i the texture t (sharing it by path) if the material is textured.
 *  @return 1 when the material has no texture (nothing done), else 0.  @note DOS VA 0xbb24c [asm]. */
int model_material_set_texture(Model *m, Texture *t, int i)
{
    Material *mt;

    mt = &m->materials[i];
    if (mt->bitmap == 0)
        return 1;
    if (!texture_share(t->path, mt))
        shared_texture_add(t->bitmap, t->path);
    mt->bitmap = t->bitmap;
    return 0;
}

/** @brief Give m the texture already loaded from path, if any.  @return 1 if shared.  @note DOS VA 0xbb2b8 [asm]. */
int texture_share(char *path, Material *m)
{
    SharedTexture *st;

    st = shared_texture_find(path);
    if (st == 0)
        return 0;
    st->refs++;
    m->bitmap = st->bitmap;
    return 1;
}

/** @brief Drop one use of a shared texture's bitmap: free it (and its entry) when no other user is left.
 *  @note DOS VA 0xbb2fc [asm]. */
void bitmap_release(Bitmap *bm)
{
    SharedTexture *st;
    SharedTexture *prev;

    prev = 0;
    for (st = g_shared_textures; st != 0; st = st->next) {
        if (bm == st->bitmap) {
            if (st->refs != 0) {
                st->refs--;
                return;
            }
            bitmap_free(bm);
            if (prev != 0)
                prev->next = st->next;
            else
                g_shared_textures = st->next;
            sttng3d_free(st);
            return;
        }
        prev = st;
    }
}

/** @brief Put a texture's bitmap on g_shared_textures under its path.  No memory is fatal.  @note DOS VA 0xbb384 [asm]. */
void shared_texture_add(Bitmap *bm, char *path)
{
    SharedTexture *st;

    st = sttng3d_alloc(sizeof(SharedTexture));
    if (st != 0) {
        sttng3d_strcpy_wrapper(st->path, path);
        st->refs = 0;
        st->bitmap = bm;
        st->next = g_shared_textures;
        g_shared_textures = st;
        return;
    }
    LIB3D_FATAL(sttng3d_mono_print_wrapper("Warning! Can not allocate memory for texture list.\n"))
}

/** @brief The shared texture loaded from path, or 0.  @note DOS VA 0xbb400 [asm]. */
SharedTexture *shared_texture_find(char *path)
{
    SharedTexture *st;

    for (st = g_shared_textures; st != 0; st = st->next)
        if (sttng3d_compare_names(st->path, path) == 0)
            return st;
    return 0;
}

/** @brief Free a bitmap and its pixels.  @note DOS VA 0xbb430 [asm]. */
void bitmap_free(Bitmap *bm)
{
    if (bm != 0) {
        sttng3d_free(bm->pixels);
        sttng3d_free(bm->extra_pixels);
        sttng3d_free(bm);
    }
}

/** @brief Toggle render flags.  @note DOS VA 0xbb45c [asm]. */
void render_flags_toggle(int f)
{
    g_render_flags ^= f;
}

/** @brief Clear render flags.  @note DOS VA 0xbb468 [asm]. */
void render_flags_clear(int f)
{
    g_render_flags &= ~f;
}

/** @brief Set render flags.  @note DOS VA 0xbb480 [asm]. */
void render_flags_set(int f)
{
    g_render_flags |= f;
}

/** @brief Replace the render flags.  @note DOS VA 0xbb48c [asm]. */
void render_flags_load(int f)
{
    g_render_flags = f;
}

/** @brief Mark polygon i of a model (its flag byte set to 1).  @note DOS VA 0xbb498 [asm]. */
void model_flag_set(Model *m, int i)
{
    char *f;
    int n;

    n = m->count;
    if (n < 0) {
        n = -n;
        if (i < n && i >= 0) {
            f = m->blocks[0];
            f[i] = 1;
        }
    } else if (i < n && i >= 0) {
        f = m->blocks;
        f[i] = 1;
    }
}

/** @brief Clear polygon i's flag: 0 for an ordinary model; a billboard's flag is set to 1 (as the original does).
 *  @note DOS VA 0xbb4cc [asm]. */
void model_flag_clear(Model *m, int i)
{
    char *f;
    int n;

    n = m->count;
    if (n < 0) {
        n = -n;
        if (i < n && i >= 0) {
            f = m->blocks[0];
            f[i] = 1;
        }
    } else if (i < n && i >= 0) {
        f = m->blocks;
        f[i] = 0;
    }
}

/** @brief Draw an object: place it relative to the camera, build its rotation, pick the level of detail for its distance
 *  and draw that model if its centre is visible.  @note DOS VA 0xbb504 [asm]. */
void object_draw(Object3D *obj)
{
    float c[3];
    ObjectRec *lod;
    Model *m;

    g_cur_object = obj;
    dirty_reset();
    g_obj_rel[0] = obj->pos[0] - g_camera_pos[0];
    g_obj_rel[1] = obj->pos[1] - g_camera_pos[1];
    g_obj_rel[2] = obj->pos[2] - g_camera_pos[2];
    vec_mul_matrix(g_obj_cam, g_obj_rel, g_view_matrix);
    euler_to_matrix(obj->angle[0], obj->angle[1], obj->angle[2], obj->matrix);
    mat_mul(g_obj_matrix, obj->matrix, g_view_matrix);
    g_obj_dist = vec_distance(g_camera_pos, obj->pos);
    for (lod = obj->lods; lod->distance != 0; lod++) {
        if (lod->distance > g_obj_dist && (m = lod->model) != 0) {
            vec_mul_matrix(c, m->centre, g_obj_matrix);
            if (sphere_is_visible(g_obj_cam, c))
                model_draw(lod->model, lod->draw_flags);
            break;
        }
    }
    raster_reset_flag();
}

/** @brief Renderer axes (x, -z, y) to world axes.  @note DOS VA 0xbb638 [asm]. */
void vec_from_renderer(float *in, float *out)
{
    out[0] = in[0];
    out[1] = in[2];
    out[2] = -in[1];
}

/** @brief World axes to renderer axes (x, -z, y).  @note DOS VA 0xbb658 [asm]. */
void vec_to_renderer(float *out, float *in)
{
    out[0] = in[0];
    out[1] = -in[2];
    out[2] = in[1];
}

/** @brief An object's angles.  @note DOS VA 0xbb678 [asm]. */
void object_get_angles(Object3D *obj, int *a, int *b, int *c)
{
    *a = obj->angle[0];
    *b = obj->angle[1];
    *c = obj->angle[2];
}

/** @brief Set an object's angles (masked to 14 bits).  @note DOS VA 0xbb69c [asm]. */
void object_set_angles(Object3D *obj, int a, int b, int c)
{
    obj->angle[0] = a & 0x3fff;
    obj->angle[1] = b & 0x3fff;
    obj->angle[2] = c & 0x3fff;
}

/** @brief Transform a mesh's points by the current object into g_xverts (camera space) and project them.  A billboard
 *  (negative count) is first turned to face the camera.  @note DOS VA 0xbb6c8 [asm]. */
void mesh_transform(Mesh *mesh)
{
    float *in;
    int n;
    ScreenVertex *v;

    in = mesh->points;
    n = mesh->count;
    if (n < 0) {
        n = -n;
        euler_to_matrix_zxy(0, 0, g_camera_angle_z, g_obj_matrix);
    }
    v = g_xverts;
    while (n-- != 0) {
        vec_mul_matrix(v->cam.v, in, g_obj_matrix);
        v->cam.v[0] += g_obj_cam[0];
        v->cam.v[1] += g_obj_cam[1];
        v->cam.v[2] += g_obj_cam[2];
        vertex_project(v);
        in += 3;
        v++;
    }
}

/** @brief mesh_transform for the vertices marked in g_vert_used only.  @note DOS VA 0xbb74c [asm]. */
void mesh_transform_used(Mesh *mesh)
{
    float *in;
    int n;
    ScreenVertex *v;
    char *used;

    in = mesh->points;
    n = mesh->count;
    if (n < 0) {
        n = -n;
        euler_to_matrix_zxy(0, 0, g_camera_angle_z, g_obj_matrix);
    }
    v = g_xverts;
    used = g_vert_used;
    while (n-- != 0) {
        if (*used++ != 0) {
            vec_mul_matrix(v->cam.v, in, g_obj_matrix);
            v->cam.v[0] += g_obj_cam[0];
            v->cam.v[1] += g_obj_cam[1];
            v->cam.v[2] += g_obj_cam[2];
            vertex_project(v);
        }
        v++;
        in += 3;
    }
}

/** @brief Draw a model for the current object: build its inverse rotation and the camera in its axes, then draw every part
 *  of type 2 or 3 whose flag byte is clear (a billboard's flags are cleared first).  @note DOS VA 0xbb7ec [asm]. */
void model_draw(Model *m, int flags)
{
    int n;
    char *skip;
    ModelPoly *p;
    void **b;
    int k;

    euler_to_matrix_zxy(g_cur_object->angle[0], g_cur_object->angle[1], g_cur_object->angle[2], g_cur_object->inverse);
    vec_mul_matrix(g_cam_in_obj, g_obj_rel, g_cur_object->inverse);
    lights_to_object(g_cur_object);
    n = m->count;
    if (n < 0) {
        b = m->blocks;
        n = -n;
        skip = b[0];
        lib3d_memset(skip, 0, n);
        model_commands_run(b, 1);
    } else {
        skip = m->blocks;
    }
    p = m->polys;
    g_part_materials = m->materials;
    g_part_flags = flags | g_render_flags;
    while (n-- != 0) {
        if (*skip++ == 0) {
            g_part_p14 = p->opt[1];
            g_part_p10 = p->opt[0];
            g_part_p18 = p->opt[2];
            switch (p->type) {
            case PART_POINTS:
                break;
            case PART_TRIANGLES:
            case PART_QUADS:
                k = p->count;
                if (k < 0)
                    k = -k;
                lib3d_memset(g_vert_used, 0, k);
                g_part_normals = p->opt[5];
                g_part_p20 = p->opt[4];
                g_part_planes = p->opt[6];
                part_cull(p);
                mesh_transform_used(p);
                part_draw(p);
                break;
            }
        }
        p++;
    }
}

/** @brief The camera-side test of a face: its normal dotted with the camera position in object axes, against its plane. */
#define FACE_DOT(nrm) ((nrm)[1] * g_cam_in_obj[1] + (nrm)[0] * g_cam_in_obj[0] + (nrm)[2] * g_cam_in_obj[2])

/** @brief Classify a part's faces (triangles for type 2, quads for type 3) into g_face_vis and count in g_vert_used the
 *  vertices the shown faces use.  A face record is a flag short (bit 15: two-sided) and its vertex indices; a billboard's
 *  faces are never hidden.  g_part_planes is advanced in place (the original reads it through the global, which -oa
 *  keeps in edi).  @note DOS VA 0xbb938 [asm]. */
void part_cull(ModelPoly *p)
{
    int fl;
    signed char *vis;
    float *nrm;
    short *f;
    int n;

    vis = g_face_vis;
    nrm = g_part_normals;
    f = p->opt[3];
    n = p->faces;
    if (p->count < 0) {
        switch (p->type) {
        case PART_TRIANGLES:
            while (n-- != 0) {
                if (FACE_DOT(nrm) < *g_part_planes++)
                    *vis++ = 1;
                else
                    *vis++ = 2;
                f++;
                g_vert_used[*f++]++;
                g_vert_used[*f++]++;
                nrm += 3;
                g_vert_used[*f++]++;
            }
            break;
        case PART_QUADS:
            while (n-- != 0) {
                if (FACE_DOT(nrm) < *g_part_planes++)
                    *vis++ = 1;
                else
                    *vis++ = 2;
                f++;
                g_vert_used[*f++]++;
                g_vert_used[*f++]++;
                g_vert_used[*f++]++;
                nrm += 3;
                g_vert_used[*f++]++;
            }
            break;
        }
    } else {
        switch (p->type) {
        case PART_TRIANGLES:
            while (n-- != 0) {
                fl = *f++;
                if (FACE_DOT(nrm) < *g_part_planes++)
                    fl = 1;
                else if (fl & 0x8000)
                    fl = 2;
                else
                    fl = 0;
                nrm += 3;
                *vis++ = fl;
                if (fl != 0) {
                    g_vert_used[*f++]++;
                    g_vert_used[*f++]++;
                    g_vert_used[*f++]++;
                } else {
                    f += 3;
                }
            }
            break;
        case PART_QUADS:
            while (n-- != 0) {
                fl = *f++;
                if (FACE_DOT(nrm) < *g_part_planes++)
                    fl = 1;
                else if (fl & 0x8000)
                    fl = 2;
                else
                    fl = 0;
                nrm += 3;
                *vis++ = fl;
                if (fl != 0) {
                    g_vert_used[*f++]++;
                    g_vert_used[*f++]++;
                    g_vert_used[*f++]++;
                    g_vert_used[*f++]++;
                } else {
                    f += 4;
                }
            }
            break;
        }
    }
}

/** @brief Draw a part's faces.  Each face shown by part_cull is gathered into g_poly_verts / g_clip_verts with the
 *  shading its material asks for, rejected when every vertex is outside one frustum plane, clipped when some are, and
 *  handed to the polygon filler.
 *
 *  The material's flags (+0x08, ORed with the model's draw flags) pick what each vertex carries:
 *  - kind 1 (2 with flag 0x2000), textured: texel u/v, and with flag 0x100 a depth fade (unless 0x4000); without
 *    0x100 a light, from the face normal (0x200: two-sided, a back face uses the reversed normal) or the vertex
 *    normals.  No bitmap, or flag 0x1000, draws it as kind 3.
 *  - kind 3, smooth: unless 0x100/0x200/0x800, a light from each vertex normal (and a fade without 0x4000).
 *  - kind 4: the per-vertex light table (+0x14) as the light.
 *  - kind 0, flat: one colour for the face, lit by its normal unless 0x100, faded unless 0x4000.
 *  The filler's mode is the material's high bits with a shading number for what was gathered.
 *  @note DOS VA 0xbbbe8 [asm]. */
void part_draw(ModelPoly *p)
{
    int n;
    signed char *vis;
    float neg[3];
    int skip;
    int i;
    int nv;
    int kind;
    int vmax;
    int fade;
    int hi;
    void *src;
    ClipVertex *cv;
    int mode;
    int fl;
    int light;
    int colour;
    int umax;
    int k;
    short *f;
    int c;
    Material *mat;
    PolyVertex *sv;
    float *nrm;
    PolyVertex *pv;
    ScreenVertex *xv;

    vis = g_face_vis;
    nrm = g_part_normals;
    f = p->opt[3];
    n = p->faces;
    nv = p->type + 1;
    skip = p->type + 2;
    while (n-- != 0) {
        c = *vis++;
        if (c != 0) {
            mat = &g_part_materials[(short)(*f & 0x7fff)];
            mode = mat->shading;
            kind = mode & 0x1f;
            hi = mode & ~0x1f;
            f++;
            fl = g_part_flags | mode;
            if (c == 2)
                fl |= 0x200;
            if (fl & 0x400)
                colour = 0;
            else
                colour = mat->colour;
            g_clip_and = -1;
            g_clip_or = 0;
            sv = g_poly_verts;
            cv = g_clip_verts;
            k = nv;
            switch (kind) {
            case SHADE_TEXTURE2:
                if (fl & 0x2000) {
                    mode = hi | 1;
                    kind = 1;
                }
            case SHADE_TEXTURE:
                src = g_part_bitmap = mat->bitmap;
                if (src != 0 && !(fl & 0x1000)) {
                    umax = ((Bitmap *)src)->width - 1;
                    vmax = ((Bitmap *)src)->height - 1;
                    if (fl & 0x100) {
                        if (fl & 0x4000) {
                            while (k-- != 0) {
                                i = *f++;
                                xv = &g_xverts[i];
                                cv->p = xv->cam;
                                g_clip_or |= xv->code;
                                g_clip_and &= xv->code;
                                cv->code = xv->code;
                                sv->s = xv->s;
                                sv->u = g_part_p10[i].u * umax;
                                sv->v = g_part_p10[i].v * vmax;
                                sv++;
                                cv++;
                            }
                        } else {
                            while (k-- != 0) {
                                i = *f++;
                                xv = &g_xverts[i];
                                cv->p = xv->cam;
                                g_clip_or |= xv->code;
                                g_clip_and &= xv->code;
                                cv->code = xv->code;
                                sv->s = xv->s;
                                DEPTH_FADE(sv->fade, cv->p.v);
                                sv->u = g_part_p10[i].u * umax;
                                sv->v = g_part_p10[i].v * vmax;
                                sv++;
                                cv++;
                            }
                        }
                        mode = hi | (kind + ((fl & 0x4000) ? 9 : 7));
                    } else if (fl & 0x4000) {
                        if (fl & 0x200) {
                            if (c == 2) {
                                neg[0] = -nrm[0];
                                neg[1] = -nrm[1];
                                neg[2] = -nrm[2];
                                light = light_level(neg);
                            } else
                                light = light_level(nrm);
                            while (k-- != 0) {
                                i = *f++;
                                xv = &g_xverts[i];
                                cv->p = xv->cam;
                                g_clip_or |= xv->code;
                                g_clip_and &= xv->code;
                                cv->code = xv->code;
                                sv->s = xv->s;
                                sv->u = g_part_p10[i].u * umax;
                                sv->v = g_part_p10[i].v * vmax;
                                sv->light = light;
                                sv++;
                                cv++;
                            }
                        } else {
                            while (k-- != 0) {
                                i = *f++;
                                xv = &g_xverts[i];
                                cv->p = xv->cam;
                                g_clip_or |= xv->code;
                                g_clip_and &= xv->code;
                                cv->code = xv->code;
                                sv->s = xv->s;
                                sv->u = g_part_p10[i].u * umax;
                                sv->v = g_part_p10[i].v * vmax;
                                sv->light = light_level(&g_part_p20[i * 3]);
                                sv++;
                                cv++;
                            }
                        }
                        mode = hi | (kind + 4);
                    } else if (fl & 0x200) {
                        if (c == 2) {
                            neg[0] = -nrm[0];
                            neg[1] = -nrm[1];
                            neg[2] = -nrm[2];
                            light = light_level(neg);
                        } else
                            light = light_level(nrm);
                        while (k-- != 0) {
                            i = *f++;
                            xv = &g_xverts[i];
                            cv->p = xv->cam;
                            g_clip_or |= xv->code;
                            g_clip_and &= xv->code;
                            cv->code = xv->code;
                            sv->s = xv->s;
                            DEPTH_FADE(sv->fade, cv->p.v);
                            sv->u = g_part_p10[i].u * umax;
                            sv->v = g_part_p10[i].v * vmax;
                            sv->light = light;
                            sv++;
                            cv++;
                        }
                    } else {
                        while (k-- != 0) {
                            i = *f++;
                            xv = &g_xverts[i];
                            cv->p = xv->cam;
                            g_clip_or |= xv->code;
                            g_clip_and &= xv->code;
                            cv->code = xv->code;
                            sv->s = xv->s;
                            DEPTH_FADE(sv->fade, cv->p.v);
                            sv->u = g_part_p10[i].u * umax;
                            sv->v = g_part_p10[i].v * vmax;
                            sv->light = light_level(&g_part_p20[i * 3]);
                            sv++;
                            cv++;
                        }
                    }
                    break;
                }
                mode = hi | 3;
            case SHADE_SMOOTH:
                if (!(fl & 0xb00)) {
                    src = mat->base_colour;
                    if (fl & 0x4000) {
                        while (k-- != 0) {
                            i = *f++;
                            xv = &g_xverts[i];
                            cv->p = xv->cam;
                            g_clip_or |= xv->code;
                            g_clip_and &= xv->code;
                            cv->code = xv->code;
                            sv->s = xv->s;
                            sv->light = light_level(&g_part_p20[i * 3]);
                            sv++;
                            cv++;
                        }
                        mode = hi | 7;
                    } else {
                        while (k-- != 0) {
                            i = *f++;
                            xv = &g_xverts[i];
                            cv->p = xv->cam;
                            g_clip_or |= xv->code;
                            g_clip_and &= xv->code;
                            cv->code = xv->code;
                            sv->s = xv->s;
                            DEPTH_FADE(sv->fade, cv->p.v);
                            sv->light = light_level(&g_part_p20[i * 3]);
                            sv++;
                            cv++;
                        }
                    }
                    break;
                }
                goto flat;
            case SHADE_VERTEX_LIGHTS:
                if (g_part_p18 != 0) {
                    src = g_part_p18;
                    while (k-- != 0) {
                        i = *f++;
                        xv = &g_xverts[i];
                        sv->s = xv->s;
                        cv->p = xv->cam;
                        cv->code = xv->code;
                        g_clip_and &= xv->code;
                        g_clip_or |= xv->code;
                        sv->light = g_part_p14[i] << 16;
                        sv++;
                        cv++;
                    }
                    break;
                }
            flat:
                mode = hi;
            case SHADE_FLAT:
                if (fl & 0x100) {
                    if (fl & 0x4000)
                        src = mat->base_colour;
                    else
                        {
                        DEPTH_FADE(fade, g_xverts[*f].cam.v);
                        src = fog_mix(fade, mat->base_colour);
                    }
                } else {
                    if (c == 2) {
                        neg[0] = -nrm[0];
                        neg[1] = -nrm[1];
                        neg[2] = -nrm[2];
                        light = light_colour(neg, mat->base_colour);
                    } else
                        light = light_colour(nrm, mat->base_colour);
                    if (fl & 0x4000)
                        src = light;
                    else
                        {
                        DEPTH_FADE(fade, g_xverts[*f].cam.v);
                        src = fog_mix(fade, light);
                    }
                }
                while (k-- != 0) {
                    i = *f++;
                    xv = &g_xverts[i];
                    sv->s = xv->s;
                    sv++;
                    cv->p = xv->cam;
                    cv++;
                    cv[-1].code = xv->code;
                    g_clip_or |= xv->code;
                    g_clip_and &= xv->code;
                }
                break;
            }
            if (g_clip_and & 0x1f) {
            clipped:
                g_faces_clipped++;
            } else {
                *sv = g_poly_verts[0];
                if (g_clip_or != 0) {
                    *cv = g_clip_verts[0];
                    i = nv;
                    pv = polygon_clip(mode, &i);
                    if (pv == 0)
                        goto clipped;
                    dirty_add_vertices(pv, i);
                    if (fl & 0x8000)
                        lib3d_fill_polygon(pv, src, mode, i, colour);
                    else
                        lib3d_fill_polygon_depth(pv, src, mode, i, colour);
                } else {
                    dirty_add_vertices(g_poly_verts, nv);
                    if (fl & 0x8000)
                        lib3d_fill_polygon(g_poly_verts, src, mode, nv, colour);
                    else
                        lib3d_fill_polygon_depth(g_poly_verts, src, mode, nv, colour);
                }
            }
        } else {
            g_faces_culled++;
            f += skip;
        }
        nrm += 3;
    }
}

/** @brief Draw the polygon already gathered in g_poly_verts / g_clip_verts (n vertices, outcodes in g_clip_or /
 *  g_clip_and) with the shading g_poly_kind and the draw flags g_part_flags pick, as part_draw does for a model face:
 *  the texture is g_part_bitmap, the flat colour g_poly_colour (lit by g_part_normals, faded by the first vertex's
 *  distance).  @note DOS VA 0xbc8e8 [asm]. */
void poly_flush(int n)
{
    PolyVertex *pv;
    int fade;
    int mode;
    int kind;
    void *src;
    int cnt;

    mode = g_poly_kind;
    kind = mode;
    switch (mode) {
    case SHADE_TEXTURE2:
        if (g_part_flags & 0x2000) {
            mode = 1;
            kind = mode;
        }
    case SHADE_TEXTURE:
        if (g_part_bitmap != 0 && !(g_part_flags & 0x1000)) {
            src = g_part_bitmap;
            if (g_part_flags & 0x100) {
                if (g_part_flags & 0x4000)
                    mode = kind + 9;
                else
                    mode = kind + 7;
            } else if (g_part_flags & 0x4000)
                mode = kind + 4;
            break;
        }
        mode = 3;
    case SHADE_SMOOTH:
        if (!(g_part_flags & 0xb00)) {
            src = g_poly_colour;
            if (g_part_flags & 0x4000)
                mode = 7;
            break;
        }
        goto flat;
    case SHADE_VERTEX_LIGHTS:
        if (g_part_p18 != 0) {
            src = g_part_p18;
            break;
        }
    flat:
        mode = 0;
    case SHADE_FLAT:
        if (g_part_flags & 0x100) {
            if (g_part_flags & 0x4000)
                src = g_poly_colour;
            else {
                DEPTH_FADE(fade, g_clip_verts[0].p.v);
                src = fog_mix(fade, g_poly_colour);
            }
        } else {
            g_poly_colour = light_colour(g_part_normals, g_poly_colour);
            if (g_part_flags & 0x4000)
                src = g_poly_colour;
            else {
                DEPTH_FADE(fade, g_clip_verts[0].p.v);
                src = fog_mix(fade, g_poly_colour);
            }
        }
        break;
    }
    if (g_clip_and & 0x1f) {
    clipped:
        g_faces_clipped++;
        return;
    }
    g_poly_verts[n] = g_poly_verts[0];
    if (g_clip_or != 0) {
        g_clip_verts[n] = g_clip_verts[0];
        cnt = n;
        pv = polygon_clip(mode, &cnt);
        if (pv == 0)
            goto clipped;
        if (g_part_flags & 0x8000)
            lib3d_fill_polygon(pv, src, mode, cnt, g_poly_fill);
        else
            lib3d_fill_polygon_depth(pv, src, mode, cnt, g_poly_fill);
    } else if (g_part_flags & 0x8000)
        lib3d_fill_polygon(g_poly_verts, src, mode, n, g_poly_fill);
    else
        lib3d_fill_polygon_depth(g_poly_verts, src, mode, n, g_poly_fill);
}
