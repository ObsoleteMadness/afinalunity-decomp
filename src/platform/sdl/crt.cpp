/** @file crt.cpp
 *  @brief The C runtime under the names that the game calls it by (include/crt.h), with DOS paths for the files. */
#if defined(PLATFORM_SDL)
#include "sdl_platform.h"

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
SDL_ThreadID main_thread;

}  // namespace

std::string files_find_for_writing(const char *dos_path);

void crt_set_main_thread(void) { main_thread = SDL_GetCurrentThreadID(); }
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

FILE *crt_fopen(const char *path, const char *mode) {
    return fopen((writes(mode) ? files_find_for_writing(path) : files_find(path)).c_str(), mode);
}
int crt_open(const char *path, int flags, ...) { return open(files_find(path).c_str(), flags | O_BINARY, 0666); }
/** 0, or -1 when the file does not exist. */
int crt_stat(const char *path, void *) {
    bool exists;
    files_find(path, &exists);
    return exists ? 0 : -1;
}
int trek_stat(const char *path, struct stat *info) { return stat(files_find(path).c_str(), info); }

int crt_close(int handle) { return close(handle); }
int crt_fclose(FILE *file) { return fclose(file); }
unsigned crt_fgetc(FILE *file) { return (unsigned)fgetc(file); }
char *crt_fgets(char *line, int size, FILE *file) { return fgets(line, size, file); }
int crt_fread(void *data, int size, int count, FILE *file) { return (int)fread(data, size, count, file); }
int crt_fseek(FILE *file, int offset, int origin) { return fseek(file, offset, origin); }
int crt_fwrite(const void *data, int size, int count, FILE *file) { return (int)fwrite(data, size, count, file); }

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

int crt_abs(int value) { return abs(value); }
double crt_atof(const char *text) { return atof(text); }
int crt_atoi(const char *text) { return atoi(text); }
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

void *crt_malloc(size_t bytes) { return malloc(bytes); }
void crt_plib_free(void *ptr) { free(ptr); }
char *crt_getenv(const char *name) { return getenv(name); }
int crt_memcmp(const void *a, const void *b, int bytes) { return memcmp(a, b, bytes); }
char *crt_strchr(const char *text, int c) { return (char *)strchr(text, c); }
int crt_strcmp(const char *a, const char *b) { return strcmp(a, b); }
int crt_strcmpi(const char *a, const char *b) { return strcasecmp(a, b); }
int crt_stricmp(const char *a, const char *b) { return strcasecmp(a, b); }
int crt_strncmp(const char *a, const char *b, unsigned n) { return strncmp(a, b, n); }
char *crt_strncpy(char *to, const char *from, int count) { return strncpy(to, from, count); }
int crt_strnicmp(const char *a, const char *b, int count) { return strncasecmp(a, b, count); }
char *crt_strstr(const char *text, const char *part) { return (char *)strstr(text, part); }
void crt_sleep(int seconds) { SDL_Delay(seconds * 1000); }

/** The PC's ports: only the monochrome card may answer. */
int crt_inp(int port) { return mono_port_read(port); }
int crt_outp(int port, int value) { mono_port_write(port, value); return value; }

int trek_getch(void) { return bios_key_wait() & 0xff; }

/** Ends the program: the game's thread stops here for good, and the main thread closes the window. */
void crt_exit(int code) {
    if (SDL_GetCurrentThreadID() == main_thread) exit(code);
    exit_code = code;
    video_stop();
    for (;;) SDL_Delay(1000);
}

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
