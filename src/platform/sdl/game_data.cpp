/** @file game_data.cpp
 *  @brief Reads the initial values of the game's globals from STTNG.OVL (game_data.h). */
#if defined(PLATFORM_SDL)
#include "game_data.h"
#include "exit_codes.h"
#include "sttng.h"

namespace {

typedef unsigned char Byte;

const unsigned DATA_ADDRESS = 0xF0000;      /**< where the data object of the program starts */
const int OBJECT_ENTRY = 24, PAGE_ENTRY = 4;
/** Offsets in the header of a linear executable (LE). */
enum LeHeader {
    LE_PAGES = 0x14, LE_PAGE_BYTES = 0x28, LE_LAST_PAGE_BYTES = 0x2c, LE_OBJECTS = 0x40, LE_OBJECT_COUNT = 0x44, LE_PAGE_MAP = 0x48,
    LE_FIXUP_PAGES = 0x68, LE_FIXUPS = 0x6c, LE_DATA_PAGES = 0x80
};
/** A fixup record: the kind of the source and the flags of the target. */
enum LeFixup { FIXUP_SOURCE_LIST = 0x20, FIXUP_KIND = 0x0f, FIXUP_SELECTOR = 2, FIXUP_WIDE_TARGET = 0x10, FIXUP_WIDE_OBJECT = 0x40, FIXUP_NOT_INTERNAL = 3 };

std::vector<Byte> image;                    /**< the data object; anonymous strings and tables stay in it */
std::string problem;

unsigned read16(const Byte *p) { return p[0] | p[1] << 8; }
unsigned read32(const Byte *p) { return read16(p) | read16(p + 2) << 16; }

int kind_bytes(char kind, bool here) {
    switch (kind) {
    case 'b': return 1;
    case 'h': return 2;
    case 'i': return 4;
    case 'q': return 8;
    }
    return here ? (int)sizeof(void *) : 4;
}

/** Walks a layout: calls visit(kind, address in the DOS program, place here) for each item until it returns false. */
template <class Visit> const char *walk(const char *s, unsigned &address, Byte *&place, bool &more, Visit &visit) {
    while (*s && *s != ')' && more) {
        int count = 0;
        while (*s >= '0' && *s <= '9') count = count * 10 + (*s++ - '0');
        if (count == 0) count = 1;
        if (*s == '(') {
            const char *group = s + 1, *end = group;
            for (int i = 0; i < count && more; i++) end = walk(group, address, place, more, visit);
            s = end + 1;
        } else {
            for (int i = 0; i < count && more; i++) {
                more = visit(*s, address, place);
                if (!more) break;
                address += kind_bytes(*s, false);
                place += kind_bytes(*s, true);
            }
            s++;
        }
    }
    return s;
}

struct FindPlace {
    unsigned wanted;
    void *found;
    bool operator()(char kind, unsigned address, Byte *place) {
        if (wanted >= address + kind_bytes(kind, false)) return true;
        found = place + (wanted - address);
        return false;
    }
};

/** The place here of an address in the DOS program's data: inside a global, or in the image. */
void *data_place(unsigned address) {
    int low = 0, high = game_variable_count;
    while (low < high) {
        int middle = (low + high) / 2;
        if (game_variables[middle].address <= address) low = middle + 1; else high = middle;
    }
    if (low > 0) {
        const GameVariable &variable = game_variables[low - 1];
        FindPlace find = {address, 0};
        unsigned at = variable.address;
        Byte *place = (Byte *)variable.storage;
        bool more = true;
        walk(variable.layout, at, place, more, find);
        if (find.found) return find.found;
    }
    return address - DATA_ADDRESS < image.size() ? &image[address - DATA_ADDRESS] : 0;
}

void function_missing(void) { sttng_fatal_error(EXIT_INTERNAL_ERROR, (char *)"A table calls a function that this build does not have\n", 0); }

void (*function_at(unsigned address))(void) {
    for (int i = 0; i < game_function_count; i++)
        if (game_functions[i].address == address) return game_functions[i].function;
    return function_missing;
}

struct Fill {
    bool operator()(char kind, unsigned address, Byte *place) {
        const Byte *from = &image[address - DATA_ADDRESS];
        switch (kind) {
        case 'b': *place = *from; break;
        case 'h': { unsigned short value = (unsigned short)read16(from); memcpy(place, &value, sizeof value); break; }
        case 'i': { unsigned value = read32(from); memcpy(place, &value, sizeof value); break; }
        case 'q': {
            uint64_t value = read32(from) | (uint64_t)read32(from + 4) << 32;
            memcpy(place, &value, sizeof value);
            break;
        }
        case 'p': { void *value = read32(from) ? data_place(read32(from)) : 0; memcpy(place, &value, sizeof value); break; }
        case 'f': {
            void (*value)(void) = 0;
            if (read32(from)) value = function_at(read32(from));
            memcpy(place, &value, sizeof value);
            break;
        }
        }
        return true;
    }
};

/** Loads the data object of the program and applies its fixups. */
bool load_image(const std::vector<Byte> &file) {
    size_t header = 0, inner = 0;
    while (header + 4 <= file.size() && memcmp(&file[header], "LE\0\0", 4) != 0) header++;
    if (header + 0xc4 > file.size()) return false;
    /* the pages count from the DOS header that belongs to this LE header */
    for (inner = 0; inner < header; inner += 2)
        if (file[inner] == 'M' && file[inner + 1] == 'Z' && inner + 0x40 <= header && inner + read32(&file[inner + 0x3c]) == header) break;
    if (inner >= header) inner = 0;
    const Byte *le = &file[header];
    unsigned page_bytes = read32(le + LE_PAGE_BYTES), pages = read32(le + LE_PAGES), last = read32(le + LE_LAST_PAGE_BYTES);
    unsigned count = read32(le + LE_OBJECT_COUNT);
    size_t data_pages = read32(le + LE_DATA_PAGES) + inner;
    const Byte *objects = le + read32(le + LE_OBJECTS), *map = le + read32(le + LE_PAGE_MAP);
    const Byte *fixup_pages = le + read32(le + LE_FIXUP_PAGES), *fixups = le + read32(le + LE_FIXUPS);
    if (count < 2 || read32(objects + OBJECT_ENTRY + 4) != DATA_ADDRESS) return false;
    const Byte *data = objects + OBJECT_ENTRY;
    unsigned first_page = read32(data + 12), object_pages = read32(data + 16);
    image.assign(read32(data) > object_pages * page_bytes ? read32(data) : object_pages * page_bytes, 0);
    for (unsigned page = 0; page < object_pages; page++) {
        const Byte *entry = map + (first_page + page - 1) * PAGE_ENTRY;
        unsigned number = entry[0] << 16 | entry[1] << 8 | entry[2];
        unsigned bytes = first_page + page == pages ? last : page_bytes;
        size_t from = data_pages + (size_t)(number - 1) * page_bytes;
        if (from + bytes > file.size()) return false;
        memcpy(&image[page * page_bytes], &file[from], bytes);
    }
    for (unsigned page = 0; page < object_pages; page++) {
        const Byte *p = fixups + read32(fixup_pages + (first_page + page - 1) * 4);
        const Byte *end = fixups + read32(fixup_pages + (first_page + page) * 4);
        while (p < end) {
            Byte source = p[0], flags = p[1];
            int sources[256], n = 1;
            p += 2;
            if (source & FIXUP_SOURCE_LIST) n = *p++;
            else { sources[0] = (short)read16(p); p += 2; }
            if (flags & FIXUP_NOT_INTERNAL) return false;
            unsigned object = *p++;
            if (flags & FIXUP_WIDE_OBJECT) object |= *p++ << 8;
            unsigned target = 0;
            if ((source & FIXUP_KIND) != FIXUP_SELECTOR) {
                if (flags & FIXUP_WIDE_TARGET) { target = read32(p); p += 4; }
                else { target = read16(p); p += 2; }
            }
            if (source & FIXUP_SOURCE_LIST) for (int i = 0; i < n; i++, p += 2) sources[i] = (short)read16(p);
            if ((source & FIXUP_KIND) != 7 || object < 1 || object > count) continue;
            unsigned value = read32(objects + (object - 1) * OBJECT_ENTRY + 4) + target;
            for (int i = 0; i < n; i++) {
                long at = (long)(page * page_bytes) + sources[i];
                for (int k = 0; k < 4; k++)
                    if (at + k >= 0 && (size_t)(at + k) < image.size()) image[at + k] = (Byte)(value >> 8 * k);
            }
        }
    }
    return true;
}

}  // namespace

const char *game_data_load(const char *program_file) {
    FILE *stream = fopen(program_file, "rb");
    if (!stream) { problem = std::string("cannot open ") + program_file; return problem.c_str(); }
    std::vector<Byte> file;
    Byte block[4096];
    for (size_t n; (n = fread(block, 1, sizeof block, stream)) > 0;) file.insert(file.end(), block, block + n);
    fclose(stream);
    if (!load_image(file)) { problem = std::string(program_file) + " is not the game's program"; return problem.c_str(); }
    /* a landmark: another version of the program has its tables elsewhere */
    static const char landmark[] = "*error*";
    const unsigned LANDMARK_ADDRESS = 0x165fa4;
    if (memcmp(&image[LANDMARK_ADDRESS - DATA_ADDRESS], landmark, sizeof landmark) != 0) {
        problem = std::string(program_file) + " is another version of the game";
        return problem.c_str();
    }
    Fill fill;
    for (int i = 0; i < game_variable_count; i++) {
        const GameVariable &variable = game_variables[i];
        if (!variable.filled) continue;
        unsigned address = variable.address;
        Byte *place = (Byte *)variable.storage;
        bool more = true;
        walk(variable.layout, address, place, more, fill);
    }
    return 0;
}
#endif
