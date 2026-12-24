/** @file digest.h
 *  @brief Checksums of what the game's readers have in memory.  Numbers count by their value, so that computers of every byte order and
 *  pointer size get the same checksum. */
#ifndef TREK_TESTS_DIGEST_H
#define TREK_TESTS_DIGEST_H
#include <stdint.h>
#include <string>

class Digest {
public:
    Digest() : crc(~(unsigned)0), in_block(false) {}
    void bytes(const void *data, size_t count);
    /** The same for a picture or a text without an end: seen as one line in a trace (TREK_TEST_TRACE=1). */
    void pixels(const void *data, size_t count);
    void number(int64_t value);
    /** The text up to its end; what is behind it in its buffer does not count. */
    void text(const char *text);
    /** Records in memory, described as in file_layout.h: "h2 i p b8".  Of a pointer only counts whether it is 0. */
    void fields(const void *memory, const char *fields, int count = 1);
    unsigned value() const { return ~crc; }
private:
    unsigned crc;
    bool in_block;
};

/** Prints one line "NAME CHECKSUM"; the results of two computers are compared line by line. */
void report(const std::string &name, const Digest &digest);
/** A test that knows its answer.  Counts the failures and says where. */
#define CHECK(condition) check(condition, #condition, __FILE__, __LINE__)
#define CHECK_EQUAL(value, wanted) check_equal((int64_t)(value), (int64_t)(wanted), #value, __FILE__, __LINE__)
bool check(bool passed, const char *condition, const char *file, int line);
bool check_equal(int64_t value, int64_t wanted, const char *name, const char *file, int line);
extern int failures, checks;

#endif
