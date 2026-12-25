/** @file crt.cpp
 *  @brief What the C runtime does differently on DOS: compat.h gives the names of these functions to the game's files. */
#if defined(PLATFORM_SDL) || defined(PLATFORM_SCUMMVM)
#include "sdl_platform.h"
#include "platform/cd.h"

#if !defined(O_BINARY)
#define O_BINARY 0
#endif

extern "C" int bios_key_wait(void);

namespace {

/** The game's `long` has 32 bits (compat.h), so "%ld" means "%d". */
std::string narrow(const char *format) {
    std::string out;
    while (*format) {
        if (*format != '%') { out += *format++; continue; }
        out += *format++;
        while (*format && strchr("-+ #0123456789.*", *format)) out += *format++;
        if (*format == 'l' && format[1] != 'f') format++;
        if (*format) out += *format++;
    }
    return out;
}

/** The caller's va_list, which reaches crt_vsprintf as a pointer. */
template <class List> int print_list(char *text, const char *format, void *args) {
    if constexpr (std::is_array<List>::value) return vsprintf(text, format, *(List *)args);
    else if constexpr (std::is_pointer<List>::value) return vsprintf(text, format, (List)args);
    else return vsprintf(text, format, *(List *)args);
}

bool writes(const char *mode) { return strchr(mode, 'w') || strchr(mode, 'a') || strchr(mode, '+'); }

std::atomic<int> exit_code(0);
std::mutex error_lock;
std::string error_text;             /**< what the game printed about its errors, the last ERROR_TEXT_BYTES */
std::atomic<bool> error_is_fatal(false);
enum { ERROR_TEXT_BYTES = 600 };
#if defined(PLATFORM_SDL)
SDL_ThreadID main_thread;
#endif

}  // namespace

std::string files_find_for_writing(const char *dos_path);
#if defined(PLATFORM_SCUMMVM)
void trek_leave(void);
#endif

#if defined(PLATFORM_SDL)
void crt_set_main_thread(void) { main_thread = SDL_GetCurrentThreadID(); }
#endif
int crt_exit_code(void) { return exit_code; }
/** What to tell the player when the game has ended; empty when it ended without an error. */
std::string crt_error_text(void) {
    std::lock_guard<std::mutex> lock(error_lock);
    if (!error_is_fatal && exit_code == 0) return "";
    return error_text.empty() ? "(no message)" : error_text;
}

extern "C" {

void platform_error_text(const char *text) {
    std::lock_guard<std::mutex> lock(error_lock);
    error_text += text;
    if (error_text.size() > ERROR_TEXT_BYTES) error_text.erase(0, error_text.size() - ERROR_TEXT_BYTES);
}
void platform_error_place(const char *file, int line) {
    char text[200];
    snprintf(text, sizeof text, "\n%s, line %d: ", file, line);
    platform_error_text(text);
}
void platform_fatal_error(const char *message) {
    platform_error_text(message);
    error_is_fatal = true;
}

/** A file of the CD as a copy without a name: the C library cannot read an image.  Only small files are opened this way. */
static FILE *copy_from_cd(const std::string &name) {
    int from = cd_open(name.c_str());
    FILE *copy = from < 0 ? 0 : tmpfile();
    char part[4096];
    for (int length; copy && (length = cd_read(from, part, sizeof part)) > 0;) fwrite(part, 1, length, copy);
    if (from >= 0) cd_close(from);
    if (copy) rewind(copy);
    return copy;
}
int crt_open(const char *path, int flags, ...) {
    std::string name = files_find_on_cd(path);
    if (name.empty()) return open(files_find(path).c_str(), flags | O_BINARY, 0666);
    int file = cd_open(name.c_str());
    return file < 0 ? -1 : CD_FILE + file;
}
int crt_read(int file, void *to, unsigned bytes) { return file >= CD_FILE ? cd_read(file - CD_FILE, to, bytes) : (int)read(file, to, bytes); }
int crt_lseek(int file, int offset, int from) { return file >= CD_FILE ? cd_seek(file - CD_FILE, offset, from) : (int)lseek(file, offset, from); }
int crt_close(int file) {
    if (file < CD_FILE) return close(file);
    cd_close(file - CD_FILE);
    return 0;
}
FILE *crt_fopen(const char *path, const char *mode) {
    std::string name = writes(mode) ? "" : files_find_on_cd(path);
    if (!name.empty()) return copy_from_cd(name);
    return fopen((writes(mode) ? files_find_for_writing(path) : files_find(path)).c_str(), mode);
}
/** 0, or -1 when the file does not exist. */
int crt_stat(const char *path, void *) {
    bool exists;
    files_find(path, &exists);
    return exists || !files_find_on_cd(path).empty() ? 0 : -1;
}
int trek_stat(const char *path, struct stat *info) {
    std::string name = files_find_on_cd(path);
    if (!name.empty()) {
        memset(info, 0, sizeof *info);
        info->st_mode = S_IFREG;
        info->st_size = cd_size(name.c_str());
        return 0;
    }
    return stat(files_find(path).c_str(), info);
}


int crt_fprintf(FILE *file, const char *format, ...) {
    va_list args;
    va_start(args, format);
    int length = vfprintf(file, narrow(format).c_str(), args);
    va_end(args);
    return length;
}
int crt_sprintf(char *text, const char *format, ...) {
    va_list args;
    va_start(args, format);
    int length = vsprintf(text, narrow(format).c_str(), args);
    va_end(args);
    return length;
}
int crt_vsprintf(char *text, const char *format, void *args) { return print_list<va_list>(text, narrow(format).c_str(), args); }
int crt_sscanf(const char *text, const char *format, ...) {
    va_list args;
    va_start(args, format);
    int count = vsscanf(text, narrow(format).c_str(), args);
    va_end(args);
    return count;
}

int crt_strtol(const char *text, char **end, int radix) { return (int)strtoul(text, end, radix); }
char *crt_itoa(int value, char *text, int radix) {
    unsigned rest = radix == 10 && value < 0 ? 0u - (unsigned)value : (unsigned)value;
    char digits[34], *to = text;
    int count = 0;
    do { digits[count++] = "0123456789abcdefghijklmnopqrstuvwxyz"[rest % radix]; rest /= radix; } while (rest);
    if (radix == 10 && value < 0) *to++ = '-';
    while (count) *to++ = digits[--count];
    *to = 0;
    return text;
}
/** Watcom's rand and srand, so that random events are those of the MS-DOS build. */
static unsigned random_state = 1;
int crt_rand(void) {
    random_state = random_state * 1103515245 + 12345;
    return random_state >> 16 & 0x7fff;
}
void crt_srand(unsigned seed) { random_state = seed; }

#if defined(PLATFORM_SDL)
int trek_getch(void) { return bios_key_wait() & 0xff; }

void crt_sleep(int seconds) { clock_delay((uint64_t)seconds * NANOSECONDS); }

/** The PC's ports: only the monochrome card may answer. */
int crt_inp(int port) { return mono_port_read(port); }
int crt_outp(int port, int value) { mono_port_write(port, value); return value; }

/** Ends the program: the game's thread stops here for good, and the main thread closes the window. */
void crt_exit(int code) {
    if (SDL_GetCurrentThreadID() == main_thread) exit(code);
    exit_code = code;
    video_stop();
    for (;;) SDL_Delay(1000);
}
#else
/** Ends the game: platform/scummvm/run.cpp goes back to the engine. */
void crt_exit(int code) {
    exit_code = code;
    trek_leave();
}
#endif

/* ---- what only a PC needs ---- */
int lock_code_region(void *, int) { return 0; }
int lock_data_region(void *, int) { return 0; }
int unlock_code_region(void *, int) { return 0; }
int unlock_data_region(void *, int) { return 0; }
void critical_error_install(void) {}
void critical_error_remove(void) {}

}  // extern "C"

/* ---- what Watcom's compiler calls ---- */
extern void *util_alloc_zeroed_array(size_t bytes, char *file, int line);
void *operator new[](size_t bytes, const char *file, int line) { return util_alloc_zeroed_array(bytes, (char *)file, line); }
/** The arrays of the operator above come from malloc, and so do the library's own. */
void operator delete[](void *memory) noexcept { free(memory); }
void operator delete[](void *memory, size_t) noexcept { free(memory); }
/** Destroys an array on the stack: the points that use it have nothing to destroy. */
int crt_wcpp_2_dtor_array(void *, int, void *) { return 0; }
char ScreenPoint_typesig;
#endif
