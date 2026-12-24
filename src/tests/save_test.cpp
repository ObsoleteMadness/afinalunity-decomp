/** @file save_test.cpp
 *  @brief Saved games: the file must be the same on every computer, and what one computer saved another must load and save again unchanged. */
#include "../platform/sdl/sdl_platform.h"
#include "test_platform.h"
#include "save_test.h"
#include "save_changes.h"
#include "adminmnu.h"

namespace {
std::vector<unsigned char> contents(const std::string &path) {
    size_t size;
    std::vector<unsigned char> bytes;
    if (void *data = SDL_LoadFile(path.c_str(), &size)) {
        bytes.assign((unsigned char *)data, (unsigned char *)data + size);
        SDL_free(data);
    }
    return bytes;
}
void report_file(const std::string &name, const std::string &path) {
    Digest digest;
    std::vector<unsigned char> bytes = contents(path);
    if (CHECK(!bytes.empty())) digest.bytes(bytes.data(), bytes.size());
    digest.number(bytes.size());
    report(name, digest);
}
/** Saves in slot @p slot and gives the file's name. */
std::string save(const std::string &work, int slot) {
    write_savegame(slot);
    return work + "/savegame." + std::to_string(slot + 1);
}
}  // namespace


void save_test(const std::string &work) {
    save_name_slots();
    report_file("save_new_game", save(work, 0));
    report_file("save_index", work + "/savegame.idx");
    CHECK(save_change_the_world() != 0);
    std::string changed = save(work, 1);
    report_file("save_changed_game", changed);

    /* what was saved must come back */
    CHECK(load_savegame(1) != -1);
    std::string again = save(work, 2);
    report_file("save_loaded_game", again);
    std::string last = again;
    for (int slot = 3; slot < 5; slot++) {                /* each load may turn round the order of objects in a list: compare after two */
        CHECK(load_savegame(slot - 1) != -1);
        last = save(work, slot);
        CHECK(contents(last).size() == contents(again).size());
    }
    CHECK(contents(last) == contents(again));
}

bool resave_test(const std::string &work) {
    std::string files[3];
    save_name_slots();
    for (int i = 0; i < 3; i++) {                  /* two loads bring lists that a load turns round back into order */
        if (!CHECK(load_savegame(i + 1) != -1)) return false;
        files[i] = save(work, i + 2);
    }
    CHECK(contents(files[0]) == contents(files[2]));
    report_file("resaved_game", files[0]);
    return true;
}
