/** @file tests_main.cpp
 *  @brief trek_tests GAME-DIRECTORY WORK-DIRECTORY TEST...: runs tests of the readers and of the saved games; prints "NAME CHECKSUM"
 *  lines.  The exit code is 1 when a check failed.  tools/test_trek.py runs it for every kind of computer and compares the lines. */
#include "../platform/sdl/sdl_platform.h"
#include "../platform/sdl/crash.h"
#include "test_platform.h"
#include "readers_test.h"
#include "save_test.h"
#include "layout_test.h"
#include "walk_test.h"
#include "planets_test.h"
#include "star_map_test.h"
#include "battle_test.h"
#include "captain_test.h"
#include "fight_test.h"
#include "maneuver_test.h"
#include "flight_test.h"
#include "ship_systems_test.h"
#include "text_test.h"
#include "window_test.h"

int main(int argc, char **argv) {
    if (argc == 2 && std::string(argv[1]) == "layout") {
        layout_test();
    } else if (argc >= 4) {
        const std::string game = argv[1], work = argv[2];
        crash_enter_thread();
        crash_install(argv[0], work, true);
        game_start(game, work);
        for (int i = 3; i < argc; i++) {
            const std::string name = argv[i];
            if (name == "save") save_test(work);
            else if (name == "resave") resave_test(work);
            else if (name == "walk") walk_test();
            else if (name == "planets") planets_test();
            else if (name == "starmap") star_map_test();
            else if (name == "systems") ship_systems_test();
            else if (name == "flight") flight_test();
            else if (name == "battle") battle_test();
            else if (name == "maneuver") maneuver_test();
            else if (name == "captain") captain_test();
            else if (name == "fight") fight_test();
            else if (name == "text") text_test();
            else if (name == "windows") window_test();
            else if (!readers_test(name, game)) { fprintf(stderr, "no test %s\n", argv[i]); return 2; }
            fflush(stdout);
        }
    } else {
        fprintf(stderr, "trek_tests layout | GAME-DIRECTORY WORK-DIRECTORY TEST...\ntests: save resave walk planets starmap systems flight battle maneuver captain fight text windows");
        for (const std::string &name : readers_names()) fprintf(stderr, " %s", name.c_str());
        fprintf(stderr, "\n");
        return 2;
    }
    printf("checks %d failures %d\n", checks, failures);
    fflush(stdout);
    _Exit(failures != 0);
}
