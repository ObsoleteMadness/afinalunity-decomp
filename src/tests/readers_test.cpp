/** @file readers_test.cpp
 *  @brief Reads the resources of the game with the game's own loaders and prints a checksum of what is in memory for each group.
 *  Every computer must print the same; the resources that a plain program can read too are also compared with it (tools/test_trek.py). */
#include "../platform/sdl/sdl_platform.h"
#include <algorithm>
#include "test_platform.h"
#include "readers_test.h"
#include "classes.h"
#include "globals.h"
#include "dounzip.h"
#include "resmgr.h"
#include "sounds.h"
#include "results.h"
#include "loader.h"
#include "converse_data.h"
#include "converse.h"
#include "regions.h"
#include "screen.h"
#include "trigger.h"
#include "astro.h"
#include "universe.h"
#include "computer.h"
#include "tactics.h"
#include "anim.h"
#include "sprite.h"
#include "unpack.h"
#include "util.h"
#include "lib3d_types.h"
#include "lib3d_api.h"

extern ZipDir g_resource_zip;
extern ListNode *g_triggers;
extern ConvSituation *g_situations;
extern signed char *g_response_states;
extern AstroSector *g_sectors;
extern void *g_frame_buffer;
extern int g_game_clock;

namespace {
enum { PICTURE_HEADER_BYTES = 4 };         /* image_unpack puts the width and the height before the pixels */

bool has_ending(const std::string &name, const char *ending) {
    size_t length = strlen(ending);
    return name.size() > length && SDL_strcasecmp(name.c_str() + name.size() - length, ending) == 0;
}

/** The files of the archive whose names end so, sorted; only every nth. */
std::vector<std::string> files_ending(const char *ending, int every = 1) {
    std::vector<std::string> all, some;
    for (int i = 0; i < g_resource_zip.count; i++)
        if (g_resource_zip.entries[i].offset >= 0 && has_ending(g_resource_zip.entries[i].name, ending)) {
            std::string name = g_resource_zip.entries[i].name;
            for (char &c : name) c = (char)tolower((unsigned char)c);
            all.push_back(name);
        }
    std::sort(all.begin(), all.end());
    all.erase(std::unique(all.begin(), all.end()), all.end());
    for (size_t i = 0; i < all.size(); i += every) some.push_back(all[i]);
    return some;
}

/* ---- scripts of the objects ---- */
void digest_entries(Digest &digest, ListNode *node);

void digest_result(Digest &digest, const Result *result) {
    static const char *const FIELDS[] = {
        "i2 h b2 i6 b120 b4 h2 i2 h b2",                /* ALTER */
        "i h4 i3 b4",                                   /* REACTION */
        "i3 h2 b4",                                     /* COMMAND */
        "h b2 b2 h  h b2 i b4 i4 h2 b4  b2 h b2 h",     /* SCREEN */
        0,                                              /* PATH */
        "h2 b2 h",                                      /* GENERAL */
        "h4 b4",                                        /* CONVERSATION */
        "h b16 h b48",                                  /* BEAMDOWN */
        "i b4",                                         /* TRIGGER */
        "i h2 b4",                                      /* COMMUNICATE */
        "i3 b4",                                        /* PLANET */
        "h2 b132 i"                                     /* CHOICE */
    };
    if (result->type == RESULT_PATH) {
        digest.fields(result, "i2 b6 h2 b10");
        digest.fields(((const PathR *)result)->steps, "i2 h4", 16);
        return;
    }
    digest.fields(result, "i2 b6 h2 b2");
    if (!CHECK(result->type >= 0 && result->type < (int)SDL_arraysize(FIELDS))) return;
    digest.fields(result + 1, FIELDS[result->type]);
    if (result->type == RESULT_CHOICE)
        for (ListNode *branch : ((const ChoiceR *)result)->branches)
            for (; branch; branch = branch->next) digest_result(digest, (const Result *)branch->data);
}
void digest_entries(Digest &digest, ListNode *node) {
    for (; node; node = node->next) {
        const MajorOrd *entry = (const MajorOrd *)node->data;
        digest.number(entry->id);
        digest.number(entry->condition != 0);
        if (entry->condition) digest.fields(entry->condition, "i2 b6 h2 b2  b4 i2  i7b4i i7b4i i7b4i i7b4i  i6 h3 b2");
        for (ListNode *result = entry->results; result; result = result->next) digest_result(digest, (const Result *)result->data);
    }
    digest.number(-2);
}
void digest_object(Digest &digest, const Object *object) {
    digest.fields(object, "i2 b2 h3 i3 i3 i2 b4 i2 h4 p");
    digest.text(object->name);
    digest.text(object->talk);
    digest.fields(&object->region, "i b4 i h2");
    for (ListNode *node = object->descriptions; node; node = node->next) {
        const ObjectDescription *description = (const ObjectDescription *)node->data;
        digest.text((const char *)description->speakers);      /* and the text behind them */
        digest.fields(&description->speech, "i2 h");
    }
    for (ListNode *entries : object->entries) digest_entries(digest, entries);
}
int hex_id(const std::string &name) { return (int)strtol(name.c_str() + 2, 0, 16); }

void read_objects(void) {
    Digest objects, phasers;
    int count = 0;
    for (const std::string &name : files_ending(".bst")) {
        if (name.compare(0, 2, "o_") == 0) {
            Object *object = loader_load_object_file(name.c_str());
            if (!CHECK(object != 0)) continue;
            CHECK_EQUAL(object->id & 0xffffff, hex_id(name) & 0xffffff);
            digest_object(objects, object);
            count++;
        } else if (name.compare(0, 2, "p_") == 0) {
            PhaserData *phaser = loader_load_phaser_file(hex_id(name));
            if (!CHECK(phaser != 0)) continue;
            phasers.fields(phaser, "i h b10");
            for (ListNode *entries : phaser->entries) digest_entries(phasers, entries);
        }
    }
    objects.number(count);
    report("objects", objects);
    report("phaser_reactions", phasers);
}

/* ---- conversations ---- */
void read_conversations(void) {
    Digest digest;
    int count = 0;
    for (const std::string &name : files_ending(".bst")) {
        int world, id;
        if (sscanf(name.c_str(), "w%3xc%3d.bst", &world, &id) != 2) continue;
        Conversation conversation = Conversation();
        conversation.world = (signed char)world;
        conversation.id = (signed char)id;
        conversation.first_situation = -1;
        converse_load(&conversation, 1);
        CHECK(conversation.situation_count > 0);
        digest.fields(&conversation, "b2 h");
        for (int s = 0; s < conversation.situation_count; s++) {
            const ConvSituation &situation = conversation.situations[s];
            digest.number(situation.response_count);
            if (situation.states) digest.bytes(situation.states, situation.response_count);
            for (const Response *response = situation.responses; response; response = response->next) {
                digest.number(response->id);
                digest.text(response->text);
                digest.fields(&response->voice, "i2 h h i i i");
                for (const ChangeAct *act : {response->disables, response->sets, response->enables, response->locks}) {
                    for (; act; act = act->next) digest.fields(act, "h2");
                    digest.number(-2);
                }
                digest_entries(digest, (ListNode *)response->results);
                digest.fields(&response->responder, "i2");
                for (const ConvText *text = response->texts; text; text = text->next) {
                    digest.text(text->text);
                    digest.fields(&text->voice, "i2 h");
                }
            }
        }
        count++;
    }
    digest.number(count);
    report("conversations", digest);
}

/* ---- worlds ---- */
void read_worlds(void) {
    enum { SCREEN_FIELDS_BYTES = 0x24 };
    static const int WORLDS[] = {2, 3, 4, 5, 6, 7, 0x10, 0x5f};
    Digest digest;
    for (int world : WORLDS) {
        char name[32];
        snprintf(name, sizeof name, "w_%02xscrn.bst", world);
        if (!resmgr_exists(name)) continue;
        g_vmstate->world = world;
        ListNode *screens = screen_load_world_tables(world);
        CHECK(screens != 0);
        digest.number(world);
        for (ListNode *node = screens; node; node = node->next) {
            const WorldScreen *screen = (const WorldScreen *)node->data;
            digest.fields(screen, "i2 h b2 i b4 i4 h2 b4");
            digest.fields(screen->objects, "i", screen->count);
        }
        if (world >= 10) continue;
        const WorldEntrances *entrances = g_vmstate->screens;
        for (int i = 0; i < entrances->count; i++) {
            digest.number(entrances->screens[i].screen);
            if (!resmgr_exists(entrances->screens[i].entrances->picture_file)) { digest.number(-1); continue; }
            regions_load_screen(world, entrances->screens[i].screen);
            const ScreenRegions *regions = g_vmstate->screenData;
            digest.number(regions != 0);
            if (!regions) continue;
            for (int r = 0; r < regions->count; r++) {
                const RegionShape *shape = regions->regions[r].shape;
                digest.number(regions->regions[r].id);
                digest.fields(shape, "b4");
                digest.fields(shape->points, "h3", shape->count);
            }
            /* without the length of the picture's name, which nothing reads: in world 2 it is also the last byte of the table before it */
            digest.fields(entrances->screens[i].entrances->picture_file, "b28");
            digest.fields(entrances->screens[i].entrances->entrances, "b2 h8", entrances->screens[i].entrances->count);
        }
        digest.number(g_vmstate->adviceLength);
        digest.pixels(g_vmstate->advice, g_vmstate->adviceLength);
    }
    g_vmstate->world = -1;
    report("worlds", digest);

    Digest map;
    const int *phaser_map = (const int *)loader_load_phaser_map(1);
    if (CHECK(phaser_map != 0)) map.fields(phaser_map, "i", phaser_map[0] + 1);
    report("phaser_map", map);
}

void read_triggers(void) {
    Digest digest;
    int count = 0;
    for (ListNode *node = g_triggers; node; node = node->next, count++) {
        const Trigger *trigger = (const Trigger *)node->data;
        static const char *const KIND_FIELDS[] = {"", "i3", "h4 i2 b4", "i2"};
        digest.fields(trigger, "i b4 i2 b2 h");
        if (CHECK(trigger->kind >= 0 && trigger->kind < 4)) digest.fields(&trigger->timer, KIND_FIELDS[trigger->kind]);
    }
    CHECK(count > 100);
    digest.number(count);
    report("triggers", digest);
}

/* ---- the galaxy and the computer ---- */
void digest_place(Digest &digest, const AstroThing *thing) {
    digest.fields(thing, "i h b2 i i3");
    digest.text(thing->name);
}
void read_galaxy(void) {
    Digest digest;
    AstroSector *sectors;
    enum { SECTORS = 512 };
    int systems = 0, bodies = 0;
    universe_load(&sectors);
    for (int i = 0; i < SECTORS; i++) {
        const AstroSector &sector = sectors[i];
        digest.fields(&sector, "i5");
        digest.text(sector.description);
        for (int j = 0; j < sector.system_count; j++, systems++) {
            const AstroSystem &system = sector.systems[j];
            digest_place(digest, &system);
            digest.fields(&system.flags, "b4 h4 i");
            digest.text(system.given_name);
            digest.text(system.story_planet_name);
            digest.text(system.story_text);
            if (system.station) digest_place(digest, system.station);
        }
        for (int j = 0; j < sector.body_count; j++, bodies++) {
            digest_place(digest, &sector.bodies[j]);
            digest.fields(&sector.bodies[j].influence, "h b2 p");
        }
        for (int j = 0; j < sector.station_count; j++) digest_place(digest, &sector.stations[j]);
    }
    CHECK_EQUAL(systems, 2860);
    CHECK_EQUAL(bodies, 993);
    report("galaxy", digest);
}
void read_computer(void) {
    Digest digest;
    Computer *computer = new("test", 0) Computer();
    computer->load_database();
    CHECK(computer->entry_count > 0);
    for (int i = 0; i < computer->entry_count; i++) {
        const ComputerDbEntry *entry = (const ComputerDbEntry *)(computer->entries + computer->entry_offsets[i]);
        digest.fields(entry, "h b2");
    }
    computer->link_database();
    for (int i = 0; i < computer->entry_count; i++) {
        const ComputerDbEntry *entry = (const ComputerDbEntry *)computer->entry_ptr(i);
        digest.text(entry->title);
        digest.text(entry->heading);
        digest.text(entry->description);
        if (entry->has_position) digest.text(entry->picture);
        else if (entry->has_picture) {
            const short *picture = (const short *)entry->picture;
            digest.fields(picture, "h2");
            digest.pixels(picture + 2, picture[0] * picture[1]);
        }
        for (int j = 0; j < entry->child_count; j++) digest.text(entry->children[j]->title);
    }
    report("computer", digest);
}

/* ---- pictures ---- */
void digest_screen(Digest &digest) { digest.pixels(g_frame_buffer, 640 * 480); }

void read_picture_archives(void) {
    Digest digest;
    static const char *const ENDINGS[] = {".mrg", ".pic", ".anm"};
    for (const char *ending : ENDINGS)
        for (const std::string &name : files_ending(ending)) {
            int size;
            void *file = resmgr_load(name.c_str(), &size);
            resmgr_free(file);
            if (size == 640 * 480 || size == 640 * 480 + 768) continue;       /* a whole screen, no archive */
            MrgFile *archive = new("test", 0) MrgFile(name.c_str());
            CHECK(archive->count() > 0);
            for (short i = 0; i < archive->count(); i++) {
                const short *picture = (const short *)archive->entry(i);
                if (!picture) { digest.number(-1); continue; }
                digest.fields(picture, "h2");
                if (picture[0] > 0 && picture[1] > 0 && picture[0] <= 640 && picture[1] <= 480) digest.pixels(picture + 2, picture[0] * picture[1]);
            }
            delete archive;
        }
    report("picture_archives", digest);
}

/** Some animations that the game never starts jump to animations that do not exist (w6broddi.spr). */
bool jumps_nowhere(const Sprite *sprite, int animation, int animations) {
    const int TABLE_AT = 12;
    const char *at = (const char *)sprite->animations - TABLE_AT + FILE_32(sprite->animations[animation]);
    while (at + 12 <= sprite->file_end) {
        int block[3];
        memcpy(block, at, sizeof block);
        int type = FILE_32(block[0]), length = FILE_32(block[1]);
        if (type == 'JUMP') return FILE_32(block[2]) >= animations;
        if (type == 'EXIT' || length <= 0) return false;
        at += length;
    }
    return false;
}
/** Draws every animation's first images as the game does. */
void read_sprites(void) {
    Digest digest;
    int count = 0;
    for (const std::string &name : files_ending(".spr")) {
        std::vector<char> file(name.begin(), name.end());
        file.push_back(0);
        digest.text(name.c_str());
        memset(g_frame_buffer, 0, 640 * 480);
        Sprite *sprite = new("test", 0) Sprite(file.data(), 0);
        digest.number(sprite->animation_count);
        /* the table reaches to the first animation; the game counts on, but asks only for real ones */
        int animations = sprite->animation_count;
        for (int i = 0; sprite->animations && i < animations; i++) {
            int start = FILE_32(sprite->animations[i]);
            if (start > 0) animations = std::min(animations, start / 4 - 3);
        }
        for (int animation = 0; animation < animations; animation++) {
            if (!sprite->animations || FILE_32(sprite->animations[animation]) == 0) continue;
            if (jumps_nowhere(sprite, animation, animations)) { digest.number(-3); continue; }
            sprite->set_animation(animation);
            for (int step = 0; step < 3; step++) {
                sprite->run_script();
                g_game_clock += 0x123;
            }
            digest.fields(&sprite->state, "i2");
            digest.fields(&sprite->image_width, "h6");
            digest.fields(&sprite->mouth_x, "h12");
            digest.fields(&sprite->animation, "i4");
            /* a speaking sprite's image is the mouth, which is drawn over the remembered frame */
            const short *size = sprite->state & SPRITE_SPEAKING ? &sprite->speech_width : &sprite->image_width;
            if (sprite->image && size[0] > 0 && size[0] <= 640 && size[1] > 0) {
                std::vector<unsigned char> pixels(size[0] * size[1] + 1024);
                image_unpack(size[0], size[1], sprite->image, pixels.data());
                digest.pixels(pixels.data() + PICTURE_HEADER_BYTES, size[0] * size[1]);
            }
        }
        delete sprite;
        count++;
    }
    digest.number(count);
    report("sprites", digest);
}

void read_animations(void) {
    Digest digest;
    int count = 0;
    for (const char *ending : {"boom.spr", "phaser.spr", "shield.spr"})
        for (const std::string &name : files_ending(ending)) {
            std::vector<char> file(name.begin(), name.end());
            file.push_back(0);
            T3DANIM *animation = anim_load(file.data());
            digest.fields(&animation->frame_delay, "i6");
            int bytes = animation->width * animation->height;
            for (int i = 0; i < animation->frame_count; i++) {
                std::vector<unsigned char> pixels(bytes + 1024);
                image_unpack(animation->width, animation->height, animation->frames[i], pixels.data());
                digest.pixels(pixels.data() + PICTURE_HEADER_BYTES, bytes);
            }
            count++;
        }
    CHECK(count > 0);
    report("space_animations", digest);
}

/* ---- the 3D models ---- */
void digest_bitmap(Digest &digest, const Bitmap *bitmap) {
    digest.number(bitmap != 0);
    if (!bitmap) return;
    digest.fields(&bitmap->width, "i2");
    if (bitmap->pixels) digest.pixels(bitmap->pixels, bitmap->width * bitmap->height);
}
void read_models(void) {
    enum { MODEL_VERSION = 110 };
    Digest models, materials;
    static const char *const ENDINGS[] = {".3dv", ".3dr", ".dmg", ".pc1", ".pc2", ".pc3", ".pc4", ".pc5", ".pc6"};
    for (const char *ending : ENDINGS)
        for (const std::string &name : files_ending(ending)) {
            std::vector<char> file(name.begin(), name.end());
            file.push_back(0);
            int size;
            void *raw = resmgr_load(name.c_str(), &size);
            short version;
            memcpy(&version, (char *)raw + 4, 2);
            resmgr_free(raw);
            if (FILE_16(version) != MODEL_VERSION) { models.number(-1); continue; }       /* left over on the CD: the game refuses it */
            Model *model = model_load(file.data());
            if (!CHECK(model != 0)) continue;
            models.number(model->count);
            models.fields(&model->centre, "i6");
            for (int i = 0; i < abs(model->count); i++) {
                const ModelPoly &part = model->polys[i];
                int vertices = abs(part.count);
                models.fields(&part, "i3 p8");
                models.fields(part.data, "i3", vertices);
                if (part.opt[0]) models.fields(part.opt[0], "i2", vertices);
                if (part.opt[1]) models.fields(part.opt[1], "h", vertices);
                if (part.opt[3]) models.fields(part.opt[3], "h", part.faces * (part.type + 2));
                if (part.opt[4]) models.fields(part.opt[4], "i3", vertices);
                if (part.opt[5]) models.fields(part.opt[5], "i3", part.faces);
                if (part.opt[6]) models.fields(part.opt[6], "i", part.faces);
            }
            model_release(model);
        }
    report("models", models);

    for (const std::string &name : files_ending(".mtl")) {
        std::vector<char> file(name.begin(), name.end());
        file.push_back(0);
        int size, count;
        const int *raw = (const int *)resmgr_load(name.c_str(), &size);
        short version;
        memcpy(&version, raw + 2, 2);
        if (FILE_16(version) != MODEL_VERSION) { materials.number(-1); continue; }
        Model model = Model();
        material_load(&model, file.data());
        memcpy(&count, raw + 1, 4);
        count = FILE_32(count);
        materials.number(count);
        for (int i = 0; i < count && model.materials; i++) {
            const Material &material = model.materials[i];
            materials.fields(&material, "i3");
            materials.text(material.texture);
            digest_bitmap(materials, material.bitmap);
        }
    }
    report("materials", materials);
}

void read_tactics(void) {
    enum { HEADER_BYTES = 0x6b };
    Digest digest;
    int count = 0;
    for (const std::string &name : files_ending(".bin")) {
        int size;
        const char *raw = (const char *)resmgr_load(name.c_str(), &size);
        if (memcmp(raw, "TACTICS", 7) != 0) continue;
        std::vector<char> file(name.begin(), name.end());
        file.push_back(0);
        const SCRIPT *script = tactics_load(file.data());
        if (!CHECK(script != 0)) continue;
        for (const char *at = script->image + HEADER_BYTES; at < script->end;) {
            const TacticInstruction *instruction = (const TacticInstruction *)at;
            const char *fields = 0;
            int numbers = instruction->size / 4;
            if (instruction->kind == TACTIC_PAGE) numbers = 2, fields = "";
            else if (instruction->kind == TACTIC_BRANCH && instruction->code == TACTIC_BUTTON) numbers = 4, fields = "";
            else if (instruction->kind == TACTIC_ACTION && instruction->code == TACTIC_MENU) numbers = 4, fields = "";
            else if (instruction->kind == TACTIC_ACTION && (instruction->code == TACTIC_PRINT || instruction->code == TACTIC_MESSAGE)) numbers = 1, fields = "";
            digest.fields(instruction, "i3");
            digest.fields(instruction + 1, "i", numbers);
            if (fields) digest.pixels((const char *)(instruction + 1) + numbers * 4, instruction->size - numbers * 4);
            at += sizeof *instruction + instruction->size;
        }
        digest.number(script->kernel ? script->kernel - script->image : -1);
        count++;
    }
    CHECK(count > 0);
    report("tactics", digest);
}

/** Every file of the archive, unpacked: the runner compares these with Python's zipfile. */
void read_archive(void) {
    for (const char *ending : {".bst", ".spr", ".img", ".scr", ".mac", ".rac", ".mtl", ".3dv", ".dat", ".db", ".fon", ".lbm", ".pal"}) {
        Digest digest;
        for (const std::string &name : files_ending(ending)) {
            int size;
            void *file = resmgr_load(name.c_str(), &size);
            if (!CHECK(file != 0)) continue;
            digest.bytes(name.c_str(), name.size());
            digest.bytes(file, size);
            resmgr_free(file);
        }
        report(std::string("archive") + ending, digest);
    }
}

void read_sounds(void) {
    static const struct { const char *ending; int every; } KINDS[] = {{".mac", 1}, {".rac", 6}, {".vac", 150}};
    for (const auto &kind : KINDS) {
        Digest digest;
        std::vector<std::string> names = files_ending(kind.ending, kind.every);
        for (const std::string &name : names) {
            std::vector<char> file(name.begin(), name.end());
            file.push_back(0);
            sound_digest(file.data(), &digest);
        }
        digest.number((int)names.size());
        report(std::string("sounds") + kind.ending, digest);
    }
}

void read_movies(const std::string &game) {
    enum { FRAMES = 12 };
    int count = 0;
    if (SDL_PathInfo info; !SDL_GetPathInfo(game.c_str(), &info)) return;
    int found = 0;
    char **names = SDL_GlobDirectory(game.c_str(), "*.fvf", SDL_GLOB_CASEINSENSITIVE, &found);
    std::vector<std::string> movies;
    for (int i = 0; i < found; i++) movies.push_back(names[i]);
    SDL_free(names);
    for (std::string &name : movies) for (char &c : name) c = (char)tolower((unsigned char)c);
    std::sort(movies.begin(), movies.end());
    for (const std::string &name : movies) {
        Digest pictures, sound;
        int shown = movie_digest(name.c_str(), FRAMES, &pictures, &sound);
        CHECK(shown > 0);
        pictures.number(shown);
        report("movie_" + name + "_pictures", pictures);
        report("movie_" + name + "_sound", sound);
        count++;
    }
    printf("movies %d\n", count);
}

const struct { const char *name; void (*run)(void); } TESTS[] = {
    {"archive", read_archive}, {"objects", read_objects}, {"conversations", read_conversations}, {"worlds", read_worlds},
    {"triggers", read_triggers}, {"galaxy", read_galaxy}, {"computer", read_computer}, {"archives", read_picture_archives},
    {"sprites", read_sprites}, {"animations", read_animations}, {"models", read_models}, {"tactics", read_tactics}, {"sounds", read_sounds}
};
}  // namespace

bool readers_test(const std::string &name, const std::string &game) {
    if (name == "movies") { read_movies(game); return true; }
    for (const auto &test : TESTS)
        if (name == test.name) { test.run(); return true; }
    return false;
}
std::vector<std::string> readers_names(void) {
    std::vector<std::string> names;
    for (const auto &test : TESTS) names.push_back(test.name);
    names.push_back("movies");
    return names;
}
