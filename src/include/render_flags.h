/** @file render_flags.h
 *  @brief The 3D renderer's drawing options, for lib3d (trek/3d) and the space combat. */
#ifndef RENDER_FLAGS_H
#define RENDER_FLAGS_H

/** The level of detail of the ship models, and the drawing flags that stand for it. */
enum DetailLevel { DETAIL_HIGH = 0, DETAIL_MEDIUM = 1, DETAIL_LOW = 2 };

enum DetailFlags {
    DETAIL_FLAGS_HIGH = 0,
    DETAIL_FLAGS_MEDIUM = 0x3000,  /**< no textures */
    DETAIL_FLAGS_LOW = 0x3800      /**< and no Gouraud shading */
};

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

#endif
