/** @file file_layout.c
 *  @brief Converts the records of the game's files to and from the computer's own layout (include/file_layout.h). */
#include "file_layout.h"
#include <stdlib.h>
#include <string.h>

#define FILE_POINTER_BYTES 4

/** One run of equal fields. */
typedef struct Run {
    char kind;              /* b, h, i, d or p; 0 at the end */
    int count;              /* -1: until the end */
} Run;

static const char *next_run(const char *fields, Run *run)
{
    while (*fields == ' ')
        fields++;
    run->kind = *fields;
    run->count = 1;
    if (*fields == 0)
        return fields;
    fields++;
    if (*fields == '*') {
        run->count = -1;
        fields++;
    } else if (*fields >= '0' && *fields <= '9') {
        run->count = 0;
        while (*fields >= '0' && *fields <= '9')
            run->count = run->count * 10 + (*fields++ - '0');
    }
    return fields;
}

static int bytes_of(char kind, int in_file)
{
    switch (kind) {
    case 'b': return 1;
    case 'h': return 2;
    case 'i': return 4;
    case 'd': return 8;
    case 'p': return in_file ? FILE_POINTER_BYTES : (int)sizeof(void *);
    }
    fprintf(stderr, "file_layout: unknown field '%c'\n", kind);
    abort();
}

int layout_is_open(const char *fields) { return strchr(fields, '*') != 0; }

static int record_bytes(const char *fields, int in_file)
{
    Run run;
    int bytes = 0;

    if (layout_is_open(fields)) {
        fprintf(stderr, "file_layout: a record of \"%s\" has no size\n", fields);
        abort();
    }
    for (fields = next_run(fields, &run); run.kind != 0; fields = next_run(fields, &run))
        bytes += run.count * bytes_of(run.kind, in_file);
    return bytes;
}

int layout_file_bytes(const char *fields) { return record_bytes(fields, 1); }
int layout_memory_bytes(const char *fields) { return record_bytes(fields, 0); }

/** Copies a number of @p bytes bytes between the file's order and the computer's; the two may be the same place. */
static void copy_number(void *to, const void *from, int bytes)
{
    unsigned char number[8];

    memcpy(number, from, bytes);
#if defined(TREK_BIG_ENDIAN)
    {
        int i;
        for (i = 0; i < bytes; i++)
            ((unsigned char *)to)[i] = number[bytes - 1 - i];
    }
#else
    memcpy(to, number, bytes);
#endif
}

static void load_field(void *memory, const unsigned char *file, char kind)
{
    if (kind == 'p') {
        int offset;
        intptr value;

        copy_number(&offset, file, 4);
        value = offset;
        memcpy(memory, &value, sizeof(value));
    } else
        copy_number(memory, file, bytes_of(kind, 1));
}

static void store_field(unsigned char *file, const void *memory, char kind)
{
    if (kind == 'p') {
        intptr value;
        int low;

        /* The address itself means nothing to the reader, which only looks whether there is one, and it differs from run to run: 1 stands
         * for all of them, so that every computer writes the same file. */
        memcpy(&value, memory, sizeof(value));
        low = value != 0;
        copy_number(file, &low, 4);
    } else
        copy_number(file, memory, bytes_of(kind, 1));
}

const void *layout_load(void *memory, const void *file, const char *fields, int count)
{
    unsigned char *to = memory;
    const unsigned char *from = file;

    while (count-- > 0) {
        Run run;
        const char *rest;

        for (rest = next_run(fields, &run); run.kind != 0; rest = next_run(rest, &run)) {
            while (run.count-- > 0) {
                load_field(to, from, run.kind);
                to += bytes_of(run.kind, 0);
                from += bytes_of(run.kind, 1);
            }
        }
    }
    return from;
}

void *layout_store(void *file, const void *memory, const char *fields, int count)
{
    unsigned char *to = file;
    const unsigned char *from = memory;

    while (count-- > 0) {
        Run run;
        const char *rest;

        for (rest = next_run(fields, &run); run.kind != 0; rest = next_run(rest, &run)) {
            while (run.count-- > 0) {
                store_field(to, from, run.kind);
                from += bytes_of(run.kind, 0);
                to += bytes_of(run.kind, 1);
            }
        }
    }
    return to;
}

void layout_swap(void *data, int bytes, const char *fields)
{
    unsigned char *at = data;
    unsigned char *end = at + bytes;

    while (at < end) {
        Run run;
        const char *rest;

        for (rest = next_run(fields, &run); run.kind != 0; rest = next_run(rest, &run)) {
            int size = bytes_of(run.kind, 1);

            while (run.count-- != 0 && at + size <= end) {
                copy_number(at, at, size);
                at += size;
            }
            if (run.count != -1)            /* the data ended before the run did */
                return;
        }
    }
}

/** Writes or reads the records in memory that take @p bytes bytes in the file. */
static int transfer(unsigned char *memory, int bytes, const char *fields, FILE *file, int writing)
{
    while (bytes > 0) {
        Run run;
        const char *rest;

        for (rest = next_run(fields, &run); run.kind != 0 && bytes > 0; rest = next_run(rest, &run)) {
            int size = bytes_of(run.kind, 1);
            int count = bytes / size;

            if (run.count >= 0 && run.count < count)
                count = run.count;
            if (count == 0) {
                fprintf(stderr, "file_layout: the last %d bytes are not a field of \"%s\"\n", bytes, fields);
                abort();
            }
            bytes -= count * size;
            if (run.kind == 'b') {          /* texts and tables of bytes in one go */
                if ((writing ? fwrite(memory, count, 1, file) : fread(memory, count, 1, file)) != 1)
                    return 0;
                memory += count;
                continue;
            }
            while (count-- > 0) {
                unsigned char number[8];

                if (writing) {
                    store_field(number, memory, run.kind);
                    if (fwrite(number, size, 1, file) != 1)
                        return 0;
                } else {
                    if (fread(number, size, 1, file) != 1)
                        return 0;
                    load_field(memory, number, run.kind);
                }
                memory += bytes_of(run.kind, 0);
            }
        }
    }
    return 1;
}

int layout_write(const void *memory, int bytes, const char *fields, FILE *file)
{
    return transfer((unsigned char *)memory, bytes, fields, file, 1);
}

int layout_read(void *memory, int bytes, const char *fields, FILE *file)
{
    return transfer(memory, bytes, fields, file, 0);
}
