/** @file star_map_test.cpp
 *  @brief The pictures of planets, and where the star map draws the places of the galaxy. */
#include "../platform/sdl/sdl_platform.h"
#include "test_platform.h"
#include "star_map_test.h"
#include "astgrid.h"
#include "astro.h"
#include "astro_codes.h"
#include "globe.h"
#include "screen_point.h"

namespace {
enum { LOOKS = 16, MAP_BYTES = 256 * 168, GLOBE_BYTES = 120 * 120, SIZE_BYTES = 4 };

/** One planet of every class and look: its colours, its map, and its globe in one position. */
void globes(void) {
    static PlanetGlobe globe;
    Digest digest;

    globe.alloc_surface();
    for (int kind = 0; kind <= CLASS_T; kind++)
        for (int look = 0; look < LOOKS; look++) {
            globe.set_kind(kind);
            globe.set_system(look);
            globe.set_picture(kind * 7 + look * 3);
            globe.generate(0);
            digest.pixels(globe.palette, sizeof(globe.palette));
            digest.pixels(globe.pixels + SIZE_BYTES, MAP_BYTES);
            globe.rotation = kind * 40 + look;
            globe.render((char)0x80);
            digest.pixels(globe.image_pixels() + SIZE_BYTES, GLOBE_BYTES);
        }
    globe.free_buffer();
    report("globes", digest);
}

void projection(void) {
    Digest digest;
    AstroPoint space = {80, 80, 80}, sector = {30, 50, 70};

    for (int azimuth = 0; azimuth < DEGREES; azimuth += 7)
        for (int elevation = 0; elevation < DEGREES; elevation += 31)
            for (int view = 0; view < 2; view++) {
                astgrid_set_view(azimuth, elevation, view ? &sector : &space, ScreenPoint(0xc2, 0xb8), view ? 210 : 0x780);
                for (int i = 0; i < 27; i++) {
                    int step = view ? 10 : 80, first = view ? 1 : 0;
                    AstroPoint point = {(i % 3 + 2 * first) * step, (i / 3 % 3 + 4 * first) * step, (i / 9 + 6 * first) * step};
                    ScreenPoint place;
                    float depth;
                    astgrid_project_with_depth(point, place, depth);
                    digest.number(place.get_x());
                    digest.number(place.get_y());
                    digest.number((long)depth);
                }
            }
    report("star_map_projection", digest);
}
}  // namespace

void star_map_test(void) {
    globes();
    projection();
}
