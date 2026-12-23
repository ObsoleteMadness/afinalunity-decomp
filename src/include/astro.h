/** @file astro.h
 *  @brief The astrogation state (ast_stat.dat, saved with the game) and the location record the astro module passes around.
 *  Layout from vendor/afinalunity/AFU/AstroState.py, checked against the offsets astro.cpp uses. */
#ifndef TREK_ASTRO_H
#define TREK_ASTRO_H

#include "codes.h"
#include "types.h"
#include "newwins.h"

/** A position in galaxy units (x, y, z). */
struct AstroPoint {
    long x;
    long y;
    long z;
};

void astgrid_drawgrids_screen_points(signed char planes, short x_cells, short y_cells, short z_cells,
                                     short cell_size, AstroPoint origin, void *clip_rect);
void astgrid_draw_selected_slices(int x_cells, int y_cells, int z_cells, int cell_width, AstroPoint origin,
                                  void *clip_rect, int cell_x, int cell_y, int cell_z);

/** A place in the galaxy: indices into the universe tables, -1 where the place is not that specific. */
struct AstroLocation {
    short sector;
    short system;
    short planet;
    short moon;
    short station;
    short body;
};

/** One travel-history entry (header only; the strings follow in the same block).  [dec] 0x28 bytes. */
class AstroCourse;

/** TravelRow::kind of an entry with a course. */
#define TRAVEL_HAS_COURSE 0x10

struct TravelEntry {
  char  *name;       /**< +0x00 first string (place name) */
  char  *text;       /**< +0x04 second string, may be null */
  struct TravelRow {         /**< the entry as a line of a list */
    short unused_00;
    short kind;              /**< +0x02 TRAVEL_HAS_COURSE when an AstroCourse follows the entry */
    char *text;              /**< +0x04 copies of the two strings */
    char *name;
    int   unused_0c;
    union {
      AstroCourse *course;   /**< +0x10 the course that follows the entry */
      char *place;           /**< or the name again */
    };
  } row;             /**< +0x08 */
  short  sector, system, planet;
  short flags;
  short  body;
  short  reserved_26;
};

/** A moon (0x28 bytes; AstroPlanet::moons). */
struct AstroMoon {
    byte reserved_00[4];
    byte flags;                    /**< +0x04 2 passed to the course record by astro_plot_course [asm] 0x44c10 */
    byte _pad05[3];
    long picture;                  /**< +0x08 its picture (astro_draw_planet_image) [inf] */
    AstroPoint pos;                /**< +0x0c */
    char **text;                   /**< +0x18 its description lines, made by universe_describe_moon, ended by "\x02" */
    char *name;                    /**< +0x1c */
    byte moon_flags;               /**< +0x20 0x10 inhabited (universe_set_inhabited) */
    byte reserved_21;
    signed char size;              /**< +0x22 index into g_planet_sizes */
    byte _pad23;
    char *class_name;              /**< +0x24 shown as "name ( class )" on the info panel */
};

/** A planet (0x34 bytes; AstroSystem::planets). */
struct AstroPlanet {
    long index;                    /**< +0x00 its index in the system (planets made before it) */
    short id;                      /**< +0x04 index into the body-state table (g_body_states) */
    byte _pad06[2];
    long picture;                  /**< +0x08 its picture (astro_draw_planet_image) [inf] */
    AstroPoint pos;                /**< +0x0c */
    char **text;                   /**< +0x18 its description lines (universe_describe_planet) */
    char *name;                    /**< +0x1c */
    union {
        short packed;
        byte flags;                /**< +0x20 1 has a ring, 0x10 inhabited (system-view filter bit 1) */
        struct {
            unsigned char bit_01 : 1;      /**< 1: cleared when universe_planet_init finishes */
            unsigned char bit_02 : 1;      /**< 2: set by universe_planet_init's 40% roll (never with a station) */
            unsigned char bit_04 : 1;
            unsigned char bit_08 : 1;
            unsigned char inhabited : 1;   /**< 0x10 */
        } bits;
    };
    short orbit;                   /**< +0x22 orbit slot; the system view spaces planets by it */
    signed char size;              /**< +0x24 index into g_planet_sizes */
    byte _pad25[3];
    long moon_count;               /**< +0x28 */
    char *class_name;              /**< +0x2c */
    AstroMoon *moons;              /**< +0x30 */
};

/** A station (0x24 bytes; AstroSector::stations, and AstroSystem::station for one in a system). */
struct AstroStation {
    short reserved_00;
    short reserved_02;
    short id;                      /**< +0x04 index into the body-state table (g_body_states) */
    unsigned char kind;            /**< +0x06 0x83 and 0x84 draw beside their planet in the system view */
    byte _pad07;
    long seed;                     /**< +0x08 random seed of its description */
    AstroPoint pos;                /**< +0x0c */
    char **text;                   /**< +0x18 its description lines (universe_describe_station) */
    char *name;                    /**< +0x1c */
    union {
        long sector;               /**< +0x20 a station in open space: its sector */
        struct {
            short sector;          /**< +0x20 */
            signed char system;    /**< +0x22 */
            unsigned char planet;  /**< +0x23 the planet it orbits */
        } in_system;               /**< a station in a system */
    } at;
};

/** A body in open space (0x28 bytes; AstroSector::bodies). */
struct AstroBody {
    short reserved_00;
    short reserved_02;
    short id;                      /**< +0x04 index into the body-state table (g_body_states) */
    char type;                     /**< +0x06 'A', 'B', 'D', 'E': which voice line a scanned body gets (astro_selection_to_cursor) */
    byte _pad07;
    long seed;                     /**< +0x08 random seed of its description */
    AstroPoint pos;                /**< +0x0c */
    char **text;                   /**< +0x18 its description lines (universe_describe_phenomenon) */
    char *name;                    /**< +0x1c */
    short influence;               /**< +0x20 its zone of influence in light years */
    byte _pad22[2];
    long type_value;               /**< +0x24 passed to the course record by astro_plot_course [asm] 0x4535e */
};

/** Where the ship is (DOS 0x210340): the place it is at, as the universe code reports it. */
struct ShipPlace {
    long reserved_00;
    short sector;                  /**< +0x04 */
    short system;                  /**< +0x06 */
    short planet;                  /**< +0x08 */
    short kind;                    /**< +0x0a (kind & 0xf0) == 0x40: index is a body, else a station */
    short index;                   /**< +0x0c */
};

/** A star system (0x44 bytes; AstroSector::systems).  Its planets are generated on demand (universe_gen_planets). */
struct AstroSystem {
    short index;                   /**< +0x00 its index in the sector */
    short reserved_02;
    short id;                      /**< +0x04 index into the body-state table (g_body_states) */
    byte _pad06[2];
    long seed;                     /**< +0x08 random seed its planets are generated from */
    AstroPoint pos;                /**< +0x0c */
    char **text;                   /**< +0x18 its description lines (universe_system_text) */
    char *name;                    /**< +0x1c (astro_ship_text) */
    union {
        byte flags;                /**< +0x20 1 white dwarf, 2 binary, 4 has a station (at planet station_planet), 8 starbase (system-view filter bit 2) */
        struct {
            unsigned char white_dwarf : 1; /**< 1 */
            unsigned char binary : 1;      /**< 2: it has a companion star */
            unsigned char has_station : 1; /**< 4 (universe_load) */
            unsigned char starbase : 1;    /**< 8: its station is a starbase (kind 0x83) */
            unsigned char bit_10 : 1;      /**< 0x10: big hot stars here get planet classes 12/13 */
        } bits;                    /**< the original tests these as bit fields (test byte) */
    };
    byte reserved_21;
    signed char station_planet;    /**< +0x22 the planet the system's station orbits */
    unsigned char station_kind;    /**< +0x23 its station's kind: 0x83 or 0x84 (picture on the system view) */
    short star_class;              /**< +0x24 spectral type * 10 + subclass: /10 is O B A F G K M (0..6), %10 the digit */
    short magnitude;               /**< +0x26 in tenths ("-1.5" on the system view) */
    short orbit_scale;              /**< +0x28 passed to the orbit placers (universe_orbit_position, universe_moon_orbit) */
    short _pad2a;
    long planet_count;             /**< +0x2c */
    char *class_name;              /**< +0x30 */
    char *story_planet_name;               /**< +0x34 "n?name": the name the story gives planet n (0 if none) */
    char *story_text;               /**< +0x38 "n?text" or "m?text": what the story tells of planet n or the station (0 if none) */
    AstroPlanet *planets;          /**< +0x3c */
    AstroStation *station;         /**< +0x40 */
};

/** A sector (0x24 bytes; the table at g_sectors, DOS 0x210694). */
struct AstroSector {
    long index;                    /**< +0x00 */
    long system_count;             /**< +0x04 */
    long body_count;               /**< +0x08 */
    long station_count;            /**< +0x0c */
    long allegiance;               /**< +0x10 0 federation, 1 romulan, 2 neutral, 3 nebula, 4 non-aligned (show_systems bit) */
    AstroSystem *systems;          /**< +0x14 */
    struct AstroBody *bodies;      /**< +0x18 */
    AstroStation *stations;        /**< +0x1c */
    char *description;             /**< +0x20 extra text after the allegiance line, or 0 */
};

/** A fixed place of the story (DOS 0x159f38, 23 entries of 0x10 bytes), found by its space cell. */
struct AstroKnownPlace {
    long cell;                     /**< +0x00 x * 1000000 + y * 1000 + z of its space cell */
    short sector;                  /**< +0x04 */
    short system;                  /**< +0x06 -1 for a place in open space */
    short planet;                  /**< +0x08 */
    short kind;                    /**< +0x0a 0x21 planet, 0x20 system, 0x48/0x49 body, 0x83/0x84 station */
    short index;                   /**< +0x0c */
    short _pad0e;
};

class AstroBox;

/** Size of g_universe_text_buf, where the descriptions of places are put together. */
#define UNIVERSE_TEXT_BYTES 3000

/** The part of AstroScreen that is saved, copied as a whole. */
struct AstroScreenSaved { unsigned long words[33]; };

/** Which astrogation view is showing (a one-byte enum: the original compares it with cmp byte). */
enum AstroView { ASTRO_VIEW_SPACE, ASTRO_VIEW_SECTOR, ASTRO_VIEW_SYSTEM };

/** The astrogation screen's settings: ast_stat.dat +0x25c, copied to DOS 0x210258 while the screen is open.
 *  The first 0x84 bytes are saved (AstroState.py); the spin fields after them are runtime only (astro_idle_tick). */
struct AstroScreen {
    AstroView which_screen;        /**< +0x00 0 space, 1 sector, 2 system */
    signed char which_panel;       /**< +0x01 0 info, 1 course, 2 display */
    signed char speed_mode;        /**< +0x02 0 warp, 1 impulse */
    byte pad_03;
    long warp;                     /**< +0x04 hundredths */
    long impulse;                  /**< +0x08 */
    long max_warp;                 /**< +0x0c hundredths */
    long distance_parts[6];        /**< +0x10 light years, months, days, hours, minutes, seconds */
    double distance_km;            /**< +0x28 distance * 87600000.0 */
    double distance;               /**< +0x30 in galaxy units */
    long impulse_power;               /**< +0x38 */
    long warp_power;               /**< +0x3c */
    AstroPoint space_cell;         /**< +0x40 cursor cell on the space grid, each axis 0..7 */
    AstroPoint sector_cell;        /**< +0x4c cursor cell on the sector grid, each axis 0..19 */
    AstroPoint selected_system;    /**< +0x58 */
    short azimuth;                 /**< +0x64 (0x2102bc) space-view rotation, degrees 0..359 */
    short elevation;               /**< +0x66 (0x2102be) degrees 0..359 */
    short zero_68;                 /**< +0x68 set to 0, never read */
    byte unused_6a[10];            /**< +0x6a */
    short show_filter;             /**< +0x74 tested, never set */
    short show_systems;            /**< +0x76 federation, romulan, neutral, nebula, non-aligned bits */
    short show_features;           /**< +0x78 grid, stars, inhabited, starbases bits */
    signed char rotating;          /**< +0x7a (0x2102d2) the space view is spinning */
    byte pad_7b;
    signed char fresh;             /**< +0x7c (0x2102d4) set on the first visit: astro_run resets the settings and selects the ship's place */
    byte pad_7d[3];
    long selected_sector;          /**< +0x80 */
    /* runtime only */
    long reserved_84;               /**< +0x84 */
    long spin_start;               /**< +0x88 (0x2102e0) game time the spin started */
    short spin_azimuth;            /**< +0x8c azimuth when the spin started */
    short spin_azimuth_dir;        /**< +0x8e sign: which way azimuth turns, 0 = not */
    short spin_elevation;          /**< +0x90 */
    short spin_elevation_dir;      /**< +0x92 */
    AstroBox *boxes;               /**< +0x94 (0x2102ec) the system view's click boxes, new[]'d by astro_build_system_boxes; g_selected follows at 0x2102f0 */
};

/** A click box on the astrogation system view (0x20 bytes): which place it selects and where it is.  Constructed by
 *  astromap's 0x51f64 (clears it: place -1, the rest 0); its empty inline destructor is emitted at 0x50af0, after astro.cpp's code.
 *  astro_build_system_boxes builds an array of them with new[] (Watcom's array type signature at 0x508ec, element size 0x20). */
class AstroBox {
public:
    AstroBox();                    /**< DOS 0x51f64: clear() */
    ~AstroBox();                   /**< DOS 0x50af0: inline, defined below (an in-class {} would be trivial: no array destructor call) */
    AstroLocation loc;             /**< +0x00 */
    long special;                  /**< +0x0c */
    short x;                       /**< +0x10 centre */
    short y;                       /**< +0x12 */
    short base_x;
    short base_y;
    short w;                       /**< +0x18 */
    short h;                       /**< +0x1a */
    short colour;                  /**< +0x1c the sector's allegiance colour (space view) */
    short filter;                  /**< +0x1e the display-filter bits that applied to it */
    AstroBox &operator=(const AstroBox &source);   /**< DOS 0x51f8c: all but base_x, colour and filter */
    void clear();                  /**< DOS 0x5204c: no place, no size */
    void clear_places();           /**< DOS 0x520c9: as clear(), but keeps the sector */
    void clear_inside_sector();    /**< DOS 0x5213e: keeps the sector and the system */
};

inline AstroBox::~AstroBox() {}

/** A cell of the space grid. */
class SpaceCorner {
public:
    unsigned short x, y, z;
    void set(unsigned short x, unsigned short y, unsigned short z);   /**< DOS 0x51e4c */
    int equals(SpaceCorner *other);                                   /**< DOS 0x51e7a */
};

/** A cell inside a sector.  The same code as SpaceCorner, which the compiler emitted twice: two classes in the original.  It is kept z first. */
class SectorCorner {
public:
    unsigned short z, y, x;
    void set(unsigned short z, unsigned short y, unsigned short x);   /**< DOS 0x51ed8 */
    int equals(SectorCorner *other);                                  /**< DOS 0x51f06 */
};

/** A place: the cell of the space grid and the cell inside it (12 bytes): built from the default corners by astromap's 0x51ad4; astro_plot_course fills it from a
 *  system's and a planet's positions.  Its empty inline destructor is emitted at 0x50b0c; locals of it get Watcom's
 *  construction flag and a destructor call at scope end. */
class AstroCoordPair {
public:
    AstroCoordPair();              /**< DOS 0x51ad4: both from the default corners, which are 0 */
    AstroCoordPair(const AstroCoordPair &source);              /**< DOS 0x51b4d */
    ~AstroCoordPair();             /**< DOS 0x50b0c */
    void set(short a0,short a1,short a2,short b0,short b1,short b2);  /**< DOS 0x51b81 */
    void set_corners(unsigned short *first, unsigned short *second);   /**< DOS 0x51bd7 */
    void set_first_corner(unsigned short *first);               /**< DOS 0x51c4f */
    AstroCoordPair &operator=(const AstroCoordPair &source);    /**< DOS 0x51caa */
    AstroCoordPair &assign_first_corner(SpaceCorner *corner);    /**< DOS 0x51cde */
    AstroCoordPair &assign_second_corner(SectorCorner *corner);   /**< DOS 0x51d1b */
    int equals(AstroCoordPair *other);                          /**< DOS 0x51d58 */
    short *read(short *source);                                 /**< DOS 0x51dc5 */
    SpaceCorner space;             /**< +0x00 */
    SectorCorner sector;           /**< +0x06 */
};

inline AstroCoordPair::~AstroCoordPair() {}

/** A record with a place in it; the only one is g_static_coord_pair (DOS 0x210338), which nothing uses. */
class AstroPlace {
public:
    AstroPlace();                  /**< DOS 0x509c8 */
    ~AstroPlace();                 /**< DOS 0x50998 */
    AstroCoordPair place;
};

/** Watcom's array new with a file and line (DOS 0x279e0); delete[] frees with 0x279d0. */
void *operator new[](size_t size, const char *file, int line);
void operator delete[](void *p);

/** A planet size's picture metrics (DOS 0x159ef6, indexed by AstroPlanet::size). */
struct PlanetSize {
    short radius;                  /**< +0 the planet's box is radius*2 square */
    short spacing;                 /**< +2 the room its orbit slot takes */
};

/** ast_stat.dat: the ship's journey and the astrogation screen's settings.  The game keeps it at g_ast_stat (DOS 0x210764). */
struct AstroStat {
    dword journey_start;           /**< +0x00 game time at "engage" */
    float journey_total;           /**< +0x04 the trip's duration in days (at least 25 at warp, 8.5 at impulse) */
    float journey_progress;        /**< +0x08 */
    signed char moving;            /**< +0x0c the ship is travelling */
    byte pad_0d[3];
    long speed;                    /**< +0x10 */
    AstroPoint current_space;      /**< +0x14 */
    AstroPoint origin_space;       /**< +0x20 */
    AstroPoint destination_space;  /**< +0x2c */
    AstroPoint current_system;     /**< +0x38 position inside the system */
    AstroPoint origin_system;      /**< +0x44 */
    AstroPoint destination_system; /**< +0x50 */
    AstroLocation origin;          /**< +0x5c where the ship set off from (or is, when not travelling) */
    short origin_system_id;        /**< +0x68 */
    short origin_kind;             /**< +0x6a */
    AstroLocation destination;     /**< +0x6c */
    short zero_78;                 /**< +0x78 always 0 */
    short destination_kind;        /**< +0x7a */
    char destination_name[64];     /**< +0x7c */
    byte globe_palette[128][3];    /**< +0xbc of the last planet that was shown (PlanetGlobe::palette) */
    byte flags[2];                 /**< +0x23c */
    signed char impulse;           /**< +0x23e travelling at impulse */
    byte flag_23f;                 /**< +0x23f */
    long journey_distance;         /**< +0x240 straight-line distance origin to destination (fistp: an integer) */
    AstroLocation selected;        /**< +0x244 the place last chosen on the astrogation screen (copy of 0x2102f0) */
    byte reserved_250;              /**< +0x250 */
    byte flag_251;                 /**< +0x251 set once trigger 0x47 has been raised (astro_run) */
    short reserved_252[5];          /**< +0x252 */
    /* +0x25c: the astrogation screen's settings (0x84 bytes, copied to 0x210258), the sector table and the body states. */
};

#endif
