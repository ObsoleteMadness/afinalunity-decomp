/** @file astro.h
 *  @brief The astrogation state (ast_stat.dat, saved with the game) and the location record the astro module passes around.
 *  Layout from github.com/discully/afinalunity AFU/AstroState.py, checked against the offsets astro.cpp uses. */
#ifndef TREK_ASTRO_H
#define TREK_ASTRO_H

#include "codes.h"
#include "types.h"
#include "newwins.h"
#include "course_place.h"
#include "clip_rect.h"

/** A position in galaxy units (x, y, z). */
struct AstroPoint {
    long x;
    long y;
    long z;
};

void astgrid_drawgrids_screen_points(signed char planes, short x_cells, short y_cells, short z_cells,
                                     short cell_size, AstroPoint origin, ClipRect *clip_rect);
void astgrid_draw_selected_slices(int x_cells, int y_cells, int z_cells, int cell_width, AstroPoint origin,
                                  ClipRect *clip_rect, int cell_x, int cell_y, int cell_z);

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
/** What a dynamic trigger runs when it fires (trigger.h). */
struct TriggerHandler;
typedef void (*TriggerHandlerFunction)(TriggerHandler *handler);

/** TravelRow::kind of an entry with a course. */
#define TRAVEL_HAS_COURSE 0x10

struct TravelEntry {
  char  *name;       /**< +0x00 first string (place name) */
  char  *text;       /**< +0x04 second string, may be null */
  struct TravelRow {         /**< the entry as a line of a list */
    short unused_flags;
    short kind;              /**< +0x02 TRAVEL_HAS_COURSE when an AstroCourse follows the entry */
    char *text;              /**< +0x04 copies of the two strings */
    char *name;
    int   unused_value;
    union {
      AstroCourse *course;   /**< +0x10 the course that follows the entry */
      char *place;           /**< or the name again */
    };
  } row;             /**< +0x08 */
  short  sector, system, planet;
  short flags;
  short  body;
  short  untouched_after_body;   /**< +0x26 */
};
#define TRAVEL_ENTRY_FIELDS "p2 h2 p2 i p h6 "       /* in a file (file_layout.h) */
RECORD_FIELDS(TravelEntry, TRAVEL_ENTRY_FIELDS)
#define ASTRO_COURSE_FIELDS "p i7 h b4 h3 p"

/** What every place of the galaxy starts with: a system, a planet, a moon, a station or a body in open space.
 *  [data: astro.db: the index is right for all 2860 systems and 993 bodies; stations have 0] */
struct AstroThing {   /* 0x20 bytes */
    long index;                    /**< +0x00 its index in the sector or the system */
    union {
        short id;                  /**< +0x04 index into the body-state table (g_body_states) */
#if defined(TREK_BIG_ENDIAN)
        struct { byte _high_id, id_flags; };
#else
        byte id_flags;             /**< of a moon: MOON_KNOWN */
#endif
    };
    unsigned char kind;            /**< +0x06 a body's 'A', 'B', 'D' or 'E' (which voice line it gets), a station's ASTRO_KIND_*, a system's ' ' */
    byte _pad07;
    long seed;                     /**< +0x08 what its planets, picture and description are generated from */
    AstroPoint pos;                /**< +0x0c */
    char **text;                   /**< +0x18 its description lines (universe_describe_*), ended by "\x02" */
    char *name;                    /**< +0x1c */
};

/** A moon (0x28 bytes; AstroPlanet::moons). */
struct AstroMoon : AstroThing {
    byte moon_flags;               /**< +0x20 PLANET_INHABITED (universe_set_inhabited) */
    byte _pad21;
    signed char planet_class;/**< +0x22 PlanetClass; also the index into g_planet_sizes */
    byte _pad23;
    char *given_name;              /**< +0x24 a name of its own: shown as "name ( given name )" on the info panel, and in place of the name elsewhere */
};

/** A planet (0x34 bytes; AstroSystem::planets). */
struct AstroPlanet : AstroThing {
    union {
        short packed;
#if defined(TREK_BIG_ENDIAN)
      struct {                     /* the flags are the low byte of `packed` */
        byte _high_flags;
      union {
#endif
        byte flags;                /**< +0x20 PlanetFlag: 1 before an asteroid belt, 0x10 inhabited (system-view filter bit 1) */
        struct {
            BITS_4(unsigned char,
                before_belt : 1,           /**< 1: an asteroid belt lies beyond it (30% of the systems have one) */
                ringed : 1,                /**< 2: has a ring [inf]; set by universe_planet_init's 40% roll (never with a station) */
                : 2,                       /**< never used */
                inhabited : 1,             /**< 0x10 */
                : 3)
        } bits;
#if defined(TREK_BIG_ENDIAN)
      };
      };
#endif
    };
    short orbit;                   /**< +0x22 orbit slot; the system view spaces planets by it */
    signed char planet_class;/**< +0x24 PlanetClass; also the index into g_planet_sizes */
    byte _pad25[3];
    long moon_count;               /**< +0x28 */
    char *given_name;              /**< +0x2c */
    AstroMoon *moons;              /**< +0x30 */
};

/** A station (0x24 bytes; AstroSector::stations, and AstroSystem::station for one in a system). */
struct AstroStation : AstroThing {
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
struct AstroBody : AstroThing {
    short influence;               /**< +0x20 its zone of influence in light years */
    byte _pad22[2];
    TriggerHandlerFunction encounter;   /**< +0x24 what happens when the ship meets it, or 0; astro_plot_course and encountr.cpp copy it to the course */
};


/** A star system (0x44 bytes; AstroSector::systems).  Its planets are generated on demand (universe_gen_planets). */
struct AstroSystem : AstroThing {
    union {
        byte flags;                /**< +0x20 1 white dwarf, 2 binary, 4 has a station (at planet station_planet), 8 starbase (system-view filter bit 2) */
        struct {
            BITS_5(unsigned char,
                white_dwarf : 1,           /**< 1 */
                binary : 1,                /**< 2: it has a companion star */
                has_station : 1,           /**< 4 (universe_load) */
                starbase : 1,              /**< 8: its station is a starbase (kind 0x83) */
                inhabited : 1,             /**< 0x10: big hot stars here get planet classes 12/13 */
                : 3)
        } bits;                    /**< the original tests these as bit fields (test byte) */
    };
    byte _pad21;
    signed char station_planet;    /**< +0x22 the planet the system's station orbits */
    unsigned char station_kind;    /**< +0x23 its station's kind: 0x83 or 0x84 (picture on the system view) */
    short star_class;              /**< +0x24 spectral type * 10 + subclass: /10 is O B A F G K M (0..6), %10 the digit */
    short magnitude;               /**< +0x26 in tenths ("-1.5" on the system view) */
    short orbit_scale;              /**< +0x28 passed to the orbit placers (universe_orbit_position, universe_moon_orbit) */
    short _pad2a;
    long planet_count;             /**< +0x2c */
    char *given_name;              /**< +0x30 */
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
/* The records of astro.db and astromap.db (file_layout.h). */
#define ASTRO_THING_FIELDS "i h b2 i4 p2 "
RECORD_FIELDS(AstroSystem, ASTRO_THING_FIELDS "b4 h4 i p5")
RECORD_FIELDS(AstroBody, ASTRO_THING_FIELDS "h b2 p")
RECORD_FIELDS(AstroSector, "i5 p4")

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
#define ASTRO_SCREEN_FIELDS "b4 i9 d2 i11 h3 b10 h3 b6 i"

/** Which astrogation view is showing (a one-byte enum: the original compares it with cmp byte). */
enum AstroView { ASTRO_VIEW_SPACE, ASTRO_VIEW_SECTOR, ASTRO_VIEW_SYSTEM };

/** The astrogation screen's settings: ast_stat.dat +0x25c, copied to DOS 0x210258 while the screen is open.
 *  The first 0x84 bytes are saved (AstroState.py); the spin fields after them are runtime only (astro_idle_tick). */
struct AstroScreen {
    AstroView which_screen;        /**< +0x00 0 space, 1 sector, 2 system */
    signed char which_panel;       /**< +0x01 0 info, 1 course, 2 display */
    signed char speed_mode;        /**< +0x02 0 warp, 1 impulse */
    byte _pad03;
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
    short unused_state;                 /**< +0x68 set to 0, never read */
    byte unused_bytes[10];            /**< +0x6a */
    short show_filter;             /**< +0x74 tested, never set */
    short show_systems;            /**< +0x76 federation, romulan, neutral, nebula, non-aligned bits */
    short show_features;           /**< +0x78 grid, stars, inhabited, starbases bits */
    signed char rotating;          /**< +0x7a (0x2102d2) the space view is spinning */
    byte _pad7b;
    signed char fresh;             /**< +0x7c (0x2102d4) set on the first visit: astro_run resets the settings and selects the ship's place */
    byte _pad7d[3];
    long selected_sector;          /**< +0x80 */
    /* runtime only */
    AstroScreenSaved *saved;       /**< +0x84 the copy in g_ast_stat, which goes into a saved game */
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

/** A planet size's picture metrics (DOS 0x159ef6, indexed by AstroPlanet::planet_class). */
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
    byte _pad0d[3];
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
    short always_zero;                 /**< +0x78 always 0 */
    short destination_kind;        /**< +0x7a */
    char destination_name[64];     /**< +0x7c */
    byte globe_palette[128][3];    /**< +0xbc of the last planet that was shown (PlanetGlobe::palette) */
    byte flags[2];                 /**< +0x23c */
    signed char impulse;           /**< +0x23e travelling at impulse */
    byte untouched_after_impulse;                 /**< +0x23f */
    long journey_distance;         /**< +0x240 straight-line distance origin to destination (fistp: an integer) */
    AstroLocation selected;        /**< +0x244 the place last chosen on the astrogation screen (copy of 0x2102f0) */
    byte untouched_after_selected;              /**< +0x250 */
    byte lab_cowardice_raised;                 /**< +0x251 set once trigger 0x47 has been raised (astro_run) */
    short untouched_after_lab_cowardice_raised[5];          /**< +0x252 */
    AstroScreenSaved screen;       /**< +0x25c the astrogation screen's settings, copied to g_astro_screen */
#define ASTRO_STAT_FIELDS "i3 b4 i19 h6 h2 h6 h2 b64 b384 b4 i h6 b2 h5" ASTRO_SCREEN_FIELDS "h*"
    /* +0x2e0: where each sector's bodies start (513 shorts, g_sector_body_base), +0x6e2: the body states (g_body_states). */
};

#include <stdio.h>

/* functions of astro */
class NewwinsButton;
class NewwinsWindow;
struct WinHandler;
struct WinInput;
bool astro_at_location(int x,int y,int z);
void astro_build_system_boxes(void);
bool astro_can_engage(void);
bool astro_course_default_flag(void);
int astro_default_view_scale(void);
int astro_draw_screen_tabs(int window,int item,int event);
void astro_draw_sector_cursor(void);
void astro_draw_sector_view(void);
int astro_draw_tab_image(NewwinsWindow *window,WinHandler *item);
int astro_engage_pressed(NewwinsButton *button,int item,int event);
int astro_idle_tick(void);
void astro_journey_tick(void);
void astro_load_state(void);
void astro_mark_body(int i);
void astro_open(void);
int astro_open_computer(void);
int astro_open_engineering(void);
void astro_origin_kind(int *kind,byte **record);
void astro_pick_remark(int allegiance,int previous);
void astro_redraw_sector_grid(void);
int astro_redraw_space_cells(void);
void astro_reset_status(void);
int astro_result_space(void);
short astro_run(short sector,short system,short planet,short moon,short station,short body);
char *astro_sector_name(int n);
void astro_set_automatic(signed char on);
void astro_set_ship_place(long cell);
int astro_speed_window_draw(void);
int astro_stop_pressed(void);
int astro_toggle_warp_impulse(NewwinsWindow *window,WinHandler *item,WinInput *event);
int saveio_aststat(FILE *stream,int size);
void voice_play(char *name,int wait);
#endif
