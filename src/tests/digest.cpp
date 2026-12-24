/** @file digest.cpp
 *  @brief Checksums and checks of the tests (digest.h). */
#include "../platform/sdl/sdl_platform.h"
#include "digest.h"

int failures, checks;
static const bool trace = getenv("TREK_TEST_TRACE") != 0;       /* to find the first difference between two computers */

void Digest::bytes(const void *data, size_t count) {
    static unsigned table[256];
    if (!table[1])
        for (unsigned i = 0; i < 256; i++) {
            unsigned value = i;
            for (int bit = 0; bit < 8; bit++) value = value & 1 ? value >> 1 ^ 0xedb88320 : value >> 1;
            table[i] = value;
        }
    for (const unsigned char *at = (const unsigned char *)data; count > 0; count--) crc = table[(crc ^ *at++) & 0xff] ^ crc >> 8;
}
void Digest::number(int64_t value) {
    if (trace && !in_block) fprintf(stderr, "= %.0f\n", (double)value);
    unsigned char little[8];
    for (int i = 0; i < 8; i++) little[i] = (unsigned char)((uint64_t)value >> i * 8);
    bytes(little, sizeof little);
}
void Digest::text(const char *text) {
    if (!text) { number(-1); return; }
    if (trace) fprintf(stderr, "= %s\n", text);
    bytes(text, strlen(text) + 1);
}

void Digest::pixels(const void *data, size_t count) {
    bytes(data, count);
    if (trace) fprintf(stderr, "= %d bytes: %08x\n", (int)count, value());
}

void Digest::fields(const void *memory, const char *fields, int count) {
    enum { TRACED_RECORDS = 64 };           /* more are traced as one line */
    const unsigned char *at = (const unsigned char *)memory;
    const int records = count;
    in_block = records > TRACED_RECORDS;
    while (count-- > 0)
        for (const char *p = fields; *p;) {
            if (*p == ' ') { p++; continue; }
            char kind = *p++;
            int times = 1;
            if (isdigit((unsigned char)*p)) times = (int)strtol(p, (char **)&p, 10);
            for (; times > 0; times--) {
                short half; int whole; void *pointer; double real; uint64_t bits;
                switch (kind) {
                case 'b': number(*at++); break;
                case 'h': memcpy(&half, at, sizeof half); at += sizeof half; number(half); break;
                case 'i': memcpy(&whole, at, sizeof whole); at += sizeof whole; number(whole); break;
                case 'd': memcpy(&real, at, sizeof real); at += sizeof real; memcpy(&bits, &real, sizeof bits); number((int64_t)bits); break;
                case 'p': memcpy(&pointer, at, sizeof pointer); at += sizeof pointer; number(pointer != 0); break;
                default: fprintf(stderr, "digest: unknown field %c\n", kind); abort();
                }
            }
        }
    if (in_block && trace) fprintf(stderr, "= %d records: %08x\n", records, value());
    in_block = false;
}

void report(const std::string &name, const Digest &digest) { printf("%s %08x\n", name.c_str(), digest.value()); }

bool check(bool passed, const char *condition, const char *file, int line) {
    checks++;
    if (!passed) { failures++; fprintf(stderr, "%s:%d: failed: %s\n", file, line, condition); }
    return passed;
}
bool check_equal(int64_t value, int64_t wanted, const char *name, const char *file, int line) {
    checks++;
    if (value != wanted) { failures++; fprintf(stderr, "%s:%d: %s is %.0f, not %.0f\n", file, line, name, (double)value, (double)wanted); }
    return value == wanted;
}
