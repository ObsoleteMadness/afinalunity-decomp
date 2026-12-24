/** @file layout_test.cpp
 *  @brief Records between file and memory (include/file_layout.h), checked against bytes written out by hand. */
#include "../platform/sdl/sdl_platform.h"
#include "file_layout.h"
#include "digest.h"
#include "layout_test.h"
#include "astro.h"
#include "astro_course.h"
#include "classes.h"
#include "combat.h"
#include "converse_data.h"
#include "hail.h"
#include "newwins.h"

namespace {
#pragma pack(push, 1)
struct Sample { unsigned char byte; short half; int whole; void *pointer; double real; char text[3]; };
#pragma pack(pop)
const char SAMPLE_FIELDS[] = "b h i p d b3";
const unsigned char SAMPLE_FILE[] = {0x7f, 0x34, 0x12, 0x78, 0x56, 0x34, 0x12, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xf8, 0x3f, 'a', 'b', 'c'};

/** Sets the pointers to 1, which is what every address becomes in a file. */
void mark_pointers(unsigned char *file, const char *fields, int count) {
    while (count-- > 0)
        for (const char *p = fields; *p;) {
            if (*p == ' ') { p++; continue; }
            char kind = *p++;
            int times = isdigit((unsigned char)*p) ? (int)strtol(p, (char **)&p, 10) : 1;
            for (; times > 0; times--) {
                if (kind == 'p') file[0] = 1, file[1] = file[2] = file[3] = 0;
                const char field[] = {kind, 0};
                file += layout_file_bytes(field);
            }
        }
}

/** Every byte of a record of the game goes to a file and comes back; the file is as long as on MS-DOS. */
template <class T> void round_trip(const char *name, int file_bytes) {
    const char *fields = record_fields((const T *)0);
    CHECK_EQUAL(layout_memory_bytes(fields), sizeof(T));
    CHECK_EQUAL(layout_file_bytes(fields), file_bytes);
    std::vector<unsigned char> file(file_bytes * 2), again(file_bytes * 2);
    for (size_t i = 0; i < file.size(); i++) file[i] = (unsigned char)(i * 37 + 11 & 0x7f);
    mark_pointers(file.data(), fields, 2);
    std::vector<unsigned char> records(2 * sizeof(T));
    CHECK(layout_load(records.data(), file.data(), fields, 2) == file.data() + file.size());
    CHECK(layout_store(again.data(), records.data(), fields, 2) == again.data() + again.size());
    if (!CHECK(file == again)) fprintf(stderr, "  record %s\n", name);
}
#define ROUND_TRIP(type, bytes) round_trip<type>(#type, bytes)
}  // namespace

void layout_test(void) {
    Sample sample;
    CHECK_EQUAL(layout_file_bytes(SAMPLE_FIELDS), sizeof SAMPLE_FILE);
    CHECK_EQUAL(layout_memory_bytes(SAMPLE_FIELDS), sizeof(Sample));
    layout_load(&sample, SAMPLE_FILE, SAMPLE_FIELDS, 1);
    CHECK_EQUAL(sample.byte, 0x7f);
    CHECK_EQUAL(sample.half, 0x1234);
    CHECK_EQUAL(sample.whole, 0x12345678);
    CHECK_EQUAL((intptr_t)sample.pointer, 1);
    CHECK(sample.real == 1.5);
    CHECK(memcmp(sample.text, "abc", 3) == 0);
    unsigned char stored[sizeof SAMPLE_FILE];
    layout_store(stored, &sample, SAMPLE_FIELDS, 1);
    CHECK(memcmp(stored, SAMPLE_FILE, sizeof stored) == 0);

    /* an address must not get into a file: it would differ from run to run */
    sample.pointer = &sample;
    layout_store(stored, &sample, SAMPLE_FIELDS, 1);
    const unsigned char marker[] = {1, 0, 0, 0};
    CHECK(memcmp(stored + 7, marker, sizeof marker) == 0);

    /* numbers in place in a file's image */
    unsigned char image[] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0xff, 0xfe};
    int whole;
    short half;
    memcpy(&whole, image, 4);
    memcpy(&half, image + 4, 2);
    CHECK_EQUAL(FILE_32(whole), 0x04030201);
    CHECK_EQUAL(FILE_16(half), 0x0605);
    FILE_NUMBERS(image, sizeof image, "i h b*");
    memcpy(&whole, image, 4);
    memcpy(&half, image + 4, 2);
    CHECK_EQUAL(whole, 0x04030201);
    CHECK_EQUAL(half, 0x0605);
    CHECK_EQUAL(image[6], 0xff);

    /* the last field is smaller than the one before it */
    unsigned char voice[] = {1, 0, 0, 0, 2, 0, 0, 0, 3, 0};
    ConvVoice native;
    memcpy(&native, voice, sizeof native);
    FILE_NUMBERS(&native, sizeof native, CONV_VOICE_FIELDS);
    CHECK_EQUAL(native.id, 1);
    CHECK_EQUAL(native.group, 2);
    CHECK_EQUAL(native.subgroup, 3);

    /* parts of a number */
    int number = 0x11223344;
    CHECK_EQUAL(BYTE_OF(number, 0), 0x44);
    CHECK_EQUAL(BYTE_OF(number, 3), 0x11);
    CHECK_EQUAL(*LOW_HALF(number), 0x3344);
    union { unsigned char all; struct { BITS_4(unsigned char, a : 1, b : 1, c : 1, d : 1, : 4) } bits; } flags;
    flags.all = 0x05;
    CHECK(flags.bits.a && !flags.bits.b && flags.bits.c && !flags.bits.d);

    /* a file written and read record by record */
    const char *path = "layout_test.tmp";
    if (FILE *file = fopen(path, "wb")) {
        Point16 points[2] = {{0x102, 0x304}, {-2, 5}};
        CHECK_EQUAL(record_write(points, sizeof(Point16), 2, file), 2);
        CHECK_EQUAL(record_write(&number, sizeof number, 1, file), 1);
        fclose(file);
        const unsigned char wanted[] = {2, 1, 4, 3, 0xfe, 0xff, 5, 0, 0x44, 0x33, 0x22, 0x11};
        unsigned char bytes[sizeof wanted + 1];
        file = fopen(path, "rb");
        CHECK_EQUAL(fread(bytes, 1, sizeof bytes, file), sizeof wanted);
        CHECK(memcmp(bytes, wanted, sizeof wanted) == 0);
        rewind(file);
        Point16 read[2];
        CHECK_EQUAL(record_read(read, sizeof(Point16), 2, file), 2);
        CHECK(memcmp(read, points, sizeof read) == 0);
        fclose(file);
        remove(path);
    }

    /* a record with an open end keeps every byte */
    CHECK(layout_is_open("i3 b*"));
    CHECK(!layout_is_open("i3 b4"));
    for (int bytes = 12; bytes < 40; bytes++) CHECK_EQUAL(record_file_bytes("i3 b*", bytes), bytes);

    ROUND_TRIP(Point16, 4);
    ROUND_TRIP(TravelEntry, 0x28);
    ROUND_TRIP(AstroCourse, 0x30);
    ROUND_TRIP(AstroSystem, 0x44);
    ROUND_TRIP(AstroBody, 0x28);
    ROUND_TRIP(AstroSector, 0x24);
    ROUND_TRIP(EngineeringUnit, 0x9c);
    ROUND_TRIP(ShipPower, 0x68);
    ROUND_TRIP(ShipReport, 0x38);
    ROUND_TRIP(ConvSituation, 0xc);
    ROUND_TRIP(Conversation, 0xc);
    ROUND_TRIP(SavedHail, 32);
}
