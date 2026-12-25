/** @file files.cpp
 *  @brief The game's DOS paths on this machine's file system.
 *
 *  The game asks for "C:\STTNG\BRIDGE.RM" or "D:\TEASER.FVF".  The drive is dropped, a backslash is a slash and the letter case does not
 *  matter.  A file is looked for in the writable directory (options and saved games) and then in the player's copy of the game, first
 *  under its whole path and then without its leading directories, so that an installed game and a CD both work.
 *
 *  The CD can also be an image (platform/shared/cd.h); then there is no directory of the game, and files_find_on_cd finds its files.  So it is
 *  too when a platform's own archives give the CD's files. */
#include "platform/shared/modern/files.h"
#include "platform/shared/directory.h"
#include "platform/shared/cd.h"
#include "platform/shared/options.h"

namespace fs = std::filesystem;

namespace {

fs::path writable_directory = ".", game_directory = ".";

/** The parts of a DOS path without its drive. */
std::vector<std::string> path_parts(const char *path) {
    std::vector<std::string> parts;
    std::string part;
    if (path[0] && path[1] == ':') path += 2;
    for (;; path++) {
        if (*path && *path != '\\' && *path != '/') { part += *path; continue; }
        if (!part.empty() && part != ".") parts.push_back(part);
        part.clear();
        if (!*path) return parts;
    }
}

bool same_name(const std::string &a, const std::string &b) { return strcasecmp(a.c_str(), b.c_str()) == 0; }

/** The entry of a directory with this name in any letter case; an empty path when there is none. */
fs::path find_entry(const fs::path &directory, const std::string &name) {
    std::error_code error;
    if (fs::exists(directory / name, error)) return directory / name;
    for (const fs::directory_entry &entry : fs::directory_iterator(directory, error))
        if (same_name(entry.path().filename().string(), name)) return entry.path();
    return fs::path();
}

/** Follows parts[from...] from a directory. */
fs::path follow(fs::path at, const std::vector<std::string> &parts, size_t from) {
    for (size_t i = from; i < parts.size() && !at.empty(); i++) at = find_entry(at, parts[i]);
    return at;
}

/** Looks a file up in both directories, whole and then shortened. */
fs::path look_up(const std::vector<std::string> &parts) {
    std::error_code error;
    for (size_t from = 0; from < parts.size(); from++)
        for (const fs::path *root : {&writable_directory, &game_directory}) {
            if (root->empty()) continue;            /* the game is in an image */
            fs::path found = follow(*root, parts, from);
            if (!found.empty() && !fs::is_directory(found, error)) return found;
        }
    return fs::path();
}

/** parts[from...] as a name for the functions of cd.h. */
std::string cd_name(const std::vector<std::string> &parts, size_t from) {
    std::string name;
    for (size_t i = from; i < parts.size(); i++) name += (i > from ? "/" : "") + parts[i];
    return name;
}

/** The directory a search means: drive D is the player's copy of the game, everything else (C:\STTNG, the current directory) is the
 *  writable directory.  No subdirectory is tried in its place: a loose file replaces the one in sttng.zip, and a copy of the CD may hold
 *  other versions of the files in subdirectories. */
fs::path search_directory(const char *pattern, const std::vector<std::string> &parts) {
    if (toupper((unsigned char)pattern[0]) != 'D' || pattern[1] != ':') return writable_directory;
    return follow(game_directory, parts, 0);
}

/** The files of a search that is under way. */
struct Search { std::vector<std::pair<std::string, unsigned>> files; size_t next; };

/** DOS wild cards: "*.*" is every file. */
bool matches(const char *pattern, const char *name) {
    if (strcmp(pattern, "*.*") == 0) return true;
    for (; *pattern; pattern++, name++) {
        if (*pattern == '*') {
            for (; ; name++) {
                if (matches(pattern + 1, name)) return true;
                if (!*name) return false;
            }
        }
        if (!*name || (*pattern != '?' && tolower((unsigned char)*pattern) != tolower((unsigned char)*name))) return false;
    }
    return !*name;
}

}  // namespace

void files_set_directories(const std::string &writable, const std::string &game) {
    writable_directory = writable;
    game_directory = game;
    std::error_code error;
    if (fs::is_regular_file(game_directory, error)) {
        if (image_open(game.c_str())) game_directory.clear();
    } else if (find_entry(game_directory, "sttng.zip").empty())
        for (const fs::directory_entry &entry : fs::directory_iterator(game_directory, error))
            if (strcasecmp(entry.path().extension().string().c_str(), ".iso") == 0 && image_open(entry.path().string().c_str())) {
                game_directory.clear();
                break;
            }
}

std::string files_find(const char *dos_path, bool *exists) {
    std::vector<std::string> parts = path_parts(dos_path);
    fs::path found = look_up(parts);
    if (exists) *exists = !found.empty();
    if (!found.empty()) return found.string();
    return (writable_directory / (parts.empty() ? std::string() : parts.back())).string();
}

std::string files_find_on_cd(const char *dos_path) {
    std::vector<std::string> parts = path_parts(dos_path);
    if (!look_up(parts).empty()) return "";
    for (size_t from = 0; from < parts.size(); from++)
        if (cd_size(cd_name(parts, from).c_str()) >= 0) return cd_name(parts, from);
    return "";
}

/** Where a file is written: always the writable directory, in the same subdirectory. */
std::string files_find_for_writing(const char *dos_path) {
    std::vector<std::string> parts = path_parts(dos_path);
    fs::path at = writable_directory;
    std::error_code error;
    if (parts.empty()) return at.string();
    fs::path known = follow(at, parts, parts.size() - 1);
    return known.empty() ? (at / parts.back()).string() : known.string();
}

bool files_have_options(void) {
    std::error_code error;
    if (fs::exists(files_find_for_writing("sttng.ini"), error)) return true;
    return !game_directory.empty() && !find_entry(game_directory, "sttng.ini").empty() && !find_entry(game_directory, "sttng.ovl").empty();
}

void files_write_first_options(void) {
    if (files_have_options()) return;
    if (FILE *file = fopen(files_find_for_writing("sttng.ini").c_str(), "w")) {
        fprintf(file, FIRST_OPTIONS, "C:\\STTNG", "D:");
        fclose(file);
    }
}

unsigned _dos_findnext(struct find_t *found) {
    Search *search = (Search *)found->search;
    while (search && search->next < search->files.size()) {
        std::string name = search->files[search->next].first;
        found->size = search->files[search->next++].second;
        if (name.size() > 12) continue;                 /* not a DOS name: 8 letters, a dot and 3 */
        for (char &c : name) c = (char)toupper((unsigned char)c);
        strcpy(found->name, name.c_str());
        return 0;
    }
    delete search;
    found->search = 0;
    return 1;
}

unsigned _dos_findfirst(const char *pattern, unsigned, struct find_t *found) {
    std::vector<std::string> parts = path_parts(pattern);
    std::string wanted = parts.empty() ? "*.*" : parts.back();
    std::error_code error;
    if (!parts.empty()) parts.pop_back();
    Search *search = new Search();
    if (game_directory.empty() && toupper((unsigned char)pattern[0]) == 'D' && pattern[1] == ':') {
        const std::string directory = cd_name(parts, 0);
        char name[256];
        for (cd_list(directory.c_str()); cd_next(name, sizeof name);)
            if (matches(wanted.c_str(), name)) search->files.push_back({name, (unsigned)cd_size((directory + (directory.empty() ? "" : "/") + name).c_str())});
    } else for (const fs::directory_entry &entry : fs::directory_iterator(search_directory(pattern, parts), error)) {
        const std::string name = entry.path().filename().string();
        if (entry.is_regular_file(error) && matches(wanted.c_str(), name.c_str())) search->files.push_back({name, (unsigned)entry.file_size(error)});
    }
    std::sort(search->files.begin(), search->files.end());
    found->search = search;
    return _dos_findnext(found);
}
