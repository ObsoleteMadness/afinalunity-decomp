/** @file text.h
 *  @brief A text and a list for the script's player, in the C++ of 1994: Watcom 10.0 has no C++ library.  They have the names that the
 *  library's string and vector use, as far as the player needs them. */
#ifndef TREK_SCRIPT_TEXT_H
#define TREK_SCRIPT_TEXT_H
#include <stdlib.h>
#include <string.h>

#if defined(__WATCOMC__)
#define for if (0) {} else for          /* a variable of a loop lives as long as the loop, as in today's C++ */
#if !defined(true)
#define true 1
#define false 0
#endif
#endif

class Text {
    char *letters;
    int length;
    void set(const char *from, int count) {
        char *copy = (char *)malloc(count + 1);
        if (!copy) abort();
        memcpy(copy, from, count);
        copy[count] = 0;
        letters = copy;
        length = count;
    }
public:
    Text() { set("", 0); }
    Text(const char *from) { set(from, (int)strlen(from)); }
    Text(const char *from, int count) { set(from, count); }
    Text(const Text &from) { set(from.letters, from.length); }
    ~Text() { free(letters); }
    Text &operator=(const Text &from) {
        char *old = letters;
        set(from.letters, from.length);
        free(old);
        return *this;
    }
    const char *c_str() const { return letters; }
    int size() const { return length; }
    int empty() const { return length == 0; }
    char at(int i) const { return letters[i]; }
    void clear() { *this = Text(); }
    void add(const char *more, int count) {
        char *longer = (char *)realloc(letters, length + count + 1);
        if (!longer) abort();
        memcpy(longer + length, more, count);
        letters = longer;
        length += count;
        letters[length] = 0;
    }
    void add(const char *more) { add(more, (int)strlen(more)); }
    void add(char letter) { add(&letter, 1); }
    int is(const char *other) const { return strcmp(letters, other) == 0; }
    /** The place of a part, or -1. */
    int find(const char *part) const {
        const char *found = strstr(letters, part);
        return found ? (int)(found - letters) : -1;
    }
    Text part(int from, int count) const { return Text(letters + from, count); }
    Text from(int first) const { return Text(letters + first, length - first); }
};

template <class T> class List {
    T *items;
    int count, room;
    void copy(const List &from) {
        items = 0;
        count = room = 0;
        for (int i = 0; i < from.count; i++) push_back(from.items[i]);
    }
public:
    List() { items = 0; count = room = 0; }
    List(const List &from) { copy(from); }
    ~List() { delete[] items; }
    List &operator=(const List &from) {
        if (&from == this) return *this;
        delete[] items;
        copy(from);
        return *this;
    }
    int size() const { return count; }
    int empty() const { return count == 0; }
    T &operator[](int i) { return items[i]; }
    const T &operator[](int i) const { return items[i]; }
    T &back() { return items[count - 1]; }
    void push_back(const T &item) {
        if (count == room) {
            int more = room ? room * 2 : 8;
            T *larger = new T[more];
            for (int i = 0; i < count; i++) larger[i] = items[i];
            T *old = items;
            items = larger;
            room = more;
            items[count++] = item;              /* the item may be one of the old ones */
            delete[] old;
            return;
        }
        items[count++] = item;
    }
    /** Drops all items behind the first `most`. */
    void cut(int most) { while (count > most) items[--count] = T(); }
    void clear() { cut(0); }
    void erase(int first, int how_many) {
        for (int i = first; i + how_many < count; i++) items[i] = items[i + how_many];
        cut(count - how_many);
    }
};

#endif
