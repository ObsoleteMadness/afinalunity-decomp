/** @file crash.cpp
 *  @brief Crash reports (crash.h).
 *
 *  A crashed thread cannot be trusted: its stack may be full and it may hold a lock.  On Windows it only wakes a thread that was made at the
 *  start and waits; that thread walks the stack, writes the report and shows it.  Elsewhere the signal handler, on a stack of its own, writes
 *  the report with the few calls that are allowed there and starts this program again to show it.
 *
 *  Addresses are given as "trek+OFFSET" too: `addr2line -Cfie trek.exe ADDRESS` names the source line. */
#if defined(PLATFORM_SDL) && !defined(__EMSCRIPTEN__)      /* a browser: web.cpp */
#include "sdl_platform.h"
#include "crash.h"
#include "object.h"
#undef long
#pragma pack(push, 16)          /* the system's structures have the system's layout (compat.h) */
#include <errno.h>
#include <signal.h>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dbghelp.h>
#else
#include <dlfcn.h>
#include <sys/wait.h>
#if defined(__has_include)
#if __has_include(<execinfo.h>)
#include <execinfo.h>
#define HAS_BACKTRACE 1
#endif
#endif
#endif
#pragma pack(pop)
#undef bool                     /* macOS's headers take the definition of compat.h away */
#define bool unsigned char
#if defined(__SANITIZE_ADDRESS__)
#define HAS_SANITIZER 1         /* it reports crashes itself, and better */
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define HAS_SANITIZER 1
#endif
#endif

extern int g_ui_mode;                       /**< the screen of the game (codes.h) */
extern int g_game_clock;

namespace {

enum { MAX_FRAMES = 48, MAX_WALK = 100000, REPORT_BYTES = 16000, PATH_BYTES = 1024 };

char report[REPORT_BYTES];
int report_length;
char report_directory[PATH_BYTES], report_file[PATH_BYTES], program_file[PATH_BYTES];
bool be_quiet;
/** What a C++ exception said; set before `abort`. */
char exception_text[400];
std::atomic<int> crashed(0);
std::atomic<const char *> requested(nullptr);

const char *const TEST_KINDS[] = {"read", "write", "call", "divide", "stack", "abort", "throw", "fatal"};

void add(const char *format, ...) __attribute__((format(printf, 1, 2)));
/** vsnprintf does not allocate for plain numbers and strings in any C library that the game runs on. */
void add(const char *format, ...) {
    va_list args;
    va_start(args, format);
    int length = vsnprintf(report + report_length, sizeof report - report_length, format, args);
    va_end(args);
    if (length > 0) report_length = std::min(report_length + length, (int)sizeof report - 1);
}

void add_head(const char *what) {
    add("Star Trek: The Next Generation - A Final Unity has crashed.\n\n%s\n", what);
    if (exception_text[0]) add("%s\n", exception_text);
}
/** What the game was doing.  Reads only variables; the world state may be the thing that is damaged, so it comes last. */
void add_state(void) {
    add("\nBuild: %s, %d bits, %s\n", SDL_GetPlatform(), (int)sizeof(void *) * 8, __DATE__ " " __TIME__);
    add("Game: screen mode %d, clock %d", (int)g_ui_mode, g_game_clock);
    if (g_vmstate) add(", world %x, screen %x", g_vmstate->world, g_vmstate->screen);
    add("\n");
}

/** The part of a report that the message box shows: without the registers. */
std::string box_text(const std::string &text) {
    enum { MOST_BYTES = 2600 };
    return text.substr(0, std::min<size_t>(text.find("\nRegisters:"), MOST_BYTES));
}

void make_file_name(void) {
    time_t now = time(0);
    struct tm *local = localtime(&now);
    char date[32] = "";
    if (local) strftime(date, sizeof date, "%Y%m%d-%H%M%S", local);
    snprintf(report_file, sizeof report_file, "%s/crash-%s.txt", report_directory, date);
}

/** Before `abort`: keeps what the exception said. */
void on_terminate(void) {
    const std::type_info *type = abi::__cxa_current_exception_type();
    if (type) {
        int status = 1;
        char *name = abi::__cxa_demangle(type->name(), 0, 0, &status);
        const char *what = "";
        try { throw; } catch (const std::exception &error) { what = error.what(); } catch (const char *text) { what = text; } catch (...) {}
        snprintf(exception_text, sizeof exception_text, "Uncaught C++ exception: %s %s", status == 0 ? name : type->name(), what);
    }
    abort();
}

#if defined(_WIN32)
/* ---- Windows ---- */

HANDLE wake, done;
EXCEPTION_POINTERS *exception;
DWORD crashed_thread;
EXCEPTION_RECORD abort_record;
CONTEXT abort_context;
EXCEPTION_POINTERS abort_pointers = {&abort_record, &abort_context};
enum { ABORT_CODE = (int)0xE0000001, HANDLER_STACK_BYTES = 0x10000, REPORT_MILLISECONDS = 20000 };

const char *exception_name(DWORD code) {
    switch (code) {
    case EXCEPTION_ACCESS_VIOLATION: return "Access violation";
    case EXCEPTION_IN_PAGE_ERROR: return "Error reading a page of memory";
    case EXCEPTION_STACK_OVERFLOW: return "Stack overflow";
    case EXCEPTION_INT_DIVIDE_BY_ZERO: return "Integer division by zero";
    case EXCEPTION_INT_OVERFLOW: return "Integer overflow";
    case EXCEPTION_FLT_DIVIDE_BY_ZERO: return "Floating-point division by zero";
    case EXCEPTION_FLT_INVALID_OPERATION: return "Invalid floating-point operation";
    case EXCEPTION_ILLEGAL_INSTRUCTION: return "Illegal instruction";
    case EXCEPTION_PRIV_INSTRUCTION: return "Privileged instruction";
    case EXCEPTION_DATATYPE_MISALIGNMENT: return "Misaligned access";
    case EXCEPTION_BREAKPOINT: return "Breakpoint";
    case 0xC0000374: return "Heap corruption";
    case 0x20474343: return "Uncaught C++ exception";       /* GCC's */
    case (DWORD)ABORT_CODE: return "The program aborted itself";
    }
    return "Unknown exception";
}

/** The functions of this program, from the symbol table that MinGW's linker leaves in the .exe (Windows' own tools do not read it). */
struct Symbol { DWORD address; const char *name; };
char *image;                    /**< the .exe file */
IMAGE_SYMBOL *symbols;
const char *strings;
DWORD symbol_count;
IMAGE_SECTION_HEADER *sections;

void load_symbols(void) {
    HANDLE file = CreateFileA(program_file, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    DWORD size = file == INVALID_HANDLE_VALUE ? 0 : GetFileSize(file, 0);
    HANDLE mapping = size ? CreateFileMappingA(file, 0, PAGE_READONLY, 0, 0, 0) : 0;
    image = mapping ? (char *)MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0) : 0;
    if (!image) return;
    IMAGE_NT_HEADERS *headers = (IMAGE_NT_HEADERS *)(image + ((IMAGE_DOS_HEADER *)image)->e_lfanew);
    DWORD at = headers->FileHeader.PointerToSymbolTable, count = headers->FileHeader.NumberOfSymbols;
    if (at == 0 || (uint64_t)at + (uint64_t)count * IMAGE_SIZEOF_SYMBOL >= size) return;
    sections = IMAGE_FIRST_SECTION(headers);
    symbols = (IMAGE_SYMBOL *)(image + at);
    strings = image + at + count * IMAGE_SIZEOF_SYMBOL;
    symbol_count = count;
}
/** Adds "function + distance" for an offset in this program. */
void add_function(DWORD offset) {
    DWORD best = 0;
    IMAGE_SYMBOL *found = 0;
    for (DWORD i = 0; i < symbol_count; i++) {
        IMAGE_SYMBOL *symbol = (IMAGE_SYMBOL *)((char *)symbols + i * IMAGE_SIZEOF_SYMBOL);
        SHORT section = symbol->SectionNumber;
        bool named = symbol->N.Name.Short ? symbol->N.ShortName[0] != '.' : strings[symbol->N.Name.Long] != '.';
        if (section > 0 && named && (sections[section - 1].Characteristics & IMAGE_SCN_CNT_CODE)) {
            DWORD start = sections[section - 1].VirtualAddress + symbol->Value;
            if (start <= offset && start >= best) { best = start; found = symbol; }
        }
        i += symbol->NumberOfAuxSymbols;
    }
    if (!found) return;
    char short_name[IMAGE_SIZEOF_SHORT_NAME + 1] = "";
    const char *name = short_name;
    if (found->N.Name.Short) memcpy(short_name, found->N.ShortName, IMAGE_SIZEOF_SHORT_NAME);
    else name = strings + found->N.Name.Long;
    if (sizeof(void *) == 4 && *name == '_') name++;
    int status = 1;
    char *readable = abi::__cxa_demangle(name, 0, 0, &status);
    add("  %s + 0x%lx", status == 0 ? readable : name, offset - best);
    free(readable);
}
void add_address(DWORD64 address) {
    HMODULE module = 0;
    char path[PATH_BYTES] = "?";
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (const char *)(uintptr_t)address, &module);
    if (!module) { add("%llx (no code there)", address); return; }
    GetModuleFileNameA(module, path, sizeof path);
    const char *name = strrchr(path, '\\');
    DWORD offset = (DWORD)(address - (uintptr_t)module);
    add("%s+0x%lx", name ? name + 1 : path, offset);
    if (module == GetModuleHandleA(0)) add_function(offset);
}
void add_stack(HANDLE thread) {
    CONTEXT context = *exception->ContextRecord;        /* StackWalk64 changes it */
    STACKFRAME64 frame = {};
    DWORD machine;
#if defined(__x86_64__)
    machine = IMAGE_FILE_MACHINE_AMD64;
    frame.AddrPC.Offset = context.Rip; frame.AddrFrame.Offset = context.Rbp; frame.AddrStack.Offset = context.Rsp;
#elif defined(__i386__)
    machine = IMAGE_FILE_MACHINE_I386;
    frame.AddrPC.Offset = context.Eip; frame.AddrFrame.Offset = context.Ebp; frame.AddrStack.Offset = context.Esp;
#else
    machine = IMAGE_FILE_MACHINE_ARM64;
    frame.AddrPC.Offset = context.Pc; frame.AddrFrame.Offset = context.Fp; frame.AddrStack.Offset = context.Sp;
#endif
    frame.AddrPC.Mode = frame.AddrFrame.Mode = frame.AddrStack.Mode = AddrModeFlat;
    /* dbghelp.dll is loaded only now: a missing one costs the calls, not the start of the game */
    HMODULE library = LoadLibraryA("dbghelp.dll");
    if (!library) return;
    auto walk = (decltype(&StackWalk64))(void *)GetProcAddress(library, "StackWalk64");
    auto table = (decltype(&SymFunctionTableAccess64))(void *)GetProcAddress(library, "SymFunctionTableAccess64");
    auto base = (decltype(&SymGetModuleBase64))(void *)GetProcAddress(library, "SymGetModuleBase64");
    auto initialize = (decltype(&SymInitialize))(void *)GetProcAddress(library, "SymInitialize");
    if (!walk || !table || !base || !initialize) return;
    initialize(GetCurrentProcess(), 0, TRUE);
    add("\nCalls (the last one first):\n");
    DWORD64 last = 0;
    int shown = 0, repeated = 0;
    for (int i = 0; i < MAX_WALK && shown < MAX_FRAMES && walk(machine, GetCurrentProcess(), thread, &frame, &context, 0, table, base, 0); i++) {
        DWORD64 address = frame.AddrPC.Offset;
        if (address == 0 && i > 0) break;
        if (i > 0 && address < 0x10000) continue;               /* not a call: a function without a description of its stack */
        if (address == last && i > 0) { repeated++; continue; }
        if (repeated) add("     (the same %d more times)\n", repeated);
        repeated = 0;
        shown++;
        last = address;
        add("  %2d ", i);
        add_address(address);
        add("\n");
        if (i == 0 && GetModuleHandleA(0) && address < 0x10000) {       /* a call to nowhere: go on at the caller */
#if defined(__x86_64__)
            context = *exception->ContextRecord;
            context.Rip = *(DWORD64 *)context.Rsp; context.Rsp += 8;
            frame.AddrPC.Offset = context.Rip; frame.AddrStack.Offset = context.Rsp;
#elif defined(__i386__)
            context = *exception->ContextRecord;
            context.Eip = *(DWORD *)context.Esp; context.Esp += 4;
            frame.AddrPC.Offset = context.Eip; frame.AddrStack.Offset = context.Esp;
#endif
        }
    }
}
void add_registers(const CONTEXT &c) {
#if defined(__x86_64__)
    add("\nRegisters:\n  rax %016llx rbx %016llx rcx %016llx rdx %016llx\n  rsi %016llx rdi %016llx rbp %016llx rsp %016llx\n"
        "  r8  %016llx r9  %016llx r10 %016llx r11 %016llx\n  r12 %016llx r13 %016llx r14 %016llx r15 %016llx\n",
        c.Rax, c.Rbx, c.Rcx, c.Rdx, c.Rsi, c.Rdi, c.Rbp, c.Rsp, c.R8, c.R9, c.R10, c.R11, c.R12, c.R13, c.R14, c.R15);
#elif defined(__i386__)
    add("\nRegisters:\n  eax %08lx ebx %08lx ecx %08lx edx %08lx\n  esi %08lx edi %08lx ebp %08lx esp %08lx\n",
        c.Eax, c.Ebx, c.Ecx, c.Edx, c.Esi, c.Edi, c.Ebp, c.Esp);
#else
    (void)c;
#endif
}

void write_report(void) {
    make_file_name();
    HANDLE file = CreateFileA(report_file, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, 0, 0);
    DWORD written;
    if (file != INVALID_HANDLE_VALUE) { WriteFile(file, report, report_length, &written, 0); CloseHandle(file); }
    else snprintf(report_file, sizeof report_file, "(the report could not be written to %s)", report_directory);
    WriteFile(GetStdHandle(STD_ERROR_HANDLE), report, report_length, &written, 0);
}

/** The thread that makes the report. */
DWORD WINAPI reporter(void *) {
    WaitForSingleObject(wake, INFINITE);
    const EXCEPTION_RECORD &record = *exception->ExceptionRecord;
    char what[300];
    int length = snprintf(what, sizeof what, "%s (code %08lX)", exception_name(record.ExceptionCode), record.ExceptionCode);
    if ((record.ExceptionCode == EXCEPTION_ACCESS_VIOLATION || record.ExceptionCode == EXCEPTION_IN_PAGE_ERROR) && record.NumberParameters >= 2)
        snprintf(what + length, sizeof what - length, ": %s address 0x%llx", record.ExceptionInformation[0] == 0 ? "reading" :
                 record.ExceptionInformation[0] == 1 ? "writing" : "running code at", (unsigned long long)record.ExceptionInformation[1]);
    add_head(what);
    add("at ");
    add_address((uintptr_t)record.ExceptionAddress);
    add("\n");
    HANDLE thread = OpenThread(THREAD_ALL_ACCESS, FALSE, crashed_thread);
    add_stack(thread);
    add_state();
    add_registers(*exception->ContextRecord);
    write_report();
    if (!be_quiet) {
        std::string text = box_text(report);
        text += "\nThe full report is in\n";
        text += report_file;
        MessageBoxA(0, text.c_str(), "A Final Unity has crashed", MB_OK | MB_ICONERROR | MB_TOPMOST | MB_SETFOREGROUND);
    }
    SetEvent(done);
    return 0;
}

LONG WINAPI on_exception(EXCEPTION_POINTERS *pointers) {
    if (crashed.exchange(1)) {          /* a second thread, or the reporter itself */
        if (WaitForSingleObject(done, REPORT_MILLISECONDS) == WAIT_TIMEOUT) TerminateProcess(GetCurrentProcess(), 3);
        Sleep(INFINITE);
    }
    exception = pointers;
    crashed_thread = GetCurrentThreadId();
    SetEvent(wake);
    /* the message box waits for the player as long as it is open */
    WaitForSingleObject(done, be_quiet ? REPORT_MILLISECONDS : INFINITE);
    TerminateProcess(GetCurrentProcess(), pointers->ExceptionRecord->ExceptionCode);
    return EXCEPTION_EXECUTE_HANDLER;
}
void on_abort(int) {
    RtlCaptureContext(&abort_context);
    abort_record.ExceptionCode = (DWORD)ABORT_CODE;
#if defined(__x86_64__)
    abort_record.ExceptionAddress = (void *)abort_context.Rip;
#elif defined(__i386__)
    abort_record.ExceptionAddress = (void *)(uintptr_t)abort_context.Eip;
#endif
    on_exception(&abort_pointers);
}

#else
/* ---- Linux, macOS and other Unix systems ---- */

enum { HANDLER_STACK_BYTES = 0x10000, OWN_FRAMES = 2 /* the handler and what the system calls it from */ };

const char *signal_name(int number) {
    switch (number) {
    case SIGSEGV: return "Access violation (SIGSEGV)";
    case SIGBUS: return "Access to memory that does not exist (SIGBUS)";
    case SIGFPE: return "Arithmetic error (SIGFPE)";
    case SIGILL: return "Illegal instruction (SIGILL)";
    case SIGABRT: return "The program aborted itself (SIGABRT)";
    }
    return "Unknown signal";
}

void add_stack(void) {
#if defined(HAS_BACKTRACE)
    void *frames[MAX_FRAMES];
    int count = backtrace(frames, MAX_FRAMES);
    add("\nCalls (the last one first):\n");
    for (int i = OWN_FRAMES; i < count; i++) {
        Dl_info info = {};
        if (i > 0 && frames[i] == frames[i - 1]) continue;       /* a function that calls itself without end shows once */
        if (!dladdr(frames[i], &info) || !info.dli_fname) { add("  %2d %p\n", i - OWN_FRAMES, frames[i]); continue; }
        const char *file = strrchr(info.dli_fname, '/');
        add("  %2d %s+0x%lx", i - OWN_FRAMES, file ? file + 1 : info.dli_fname, (unsigned long)((char *)frames[i] - (char *)info.dli_fbase));
        if (info.dli_sname) {
            int status = 1;
            char *readable = abi::__cxa_demangle(info.dli_sname, 0, 0, &status);
            add("  %s + 0x%lx", status == 0 ? readable : info.dli_sname, (unsigned long)((char *)frames[i] - (char *)info.dli_saddr));
        }
        add("\n");
    }
#endif
}

void write_report(void) {
    make_file_name();
    int file = open(report_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (file >= 0) { if (write(file, report, report_length) < 0) {} close(file); }
    if (write(STDERR_FILENO, report, report_length) < 0) {}
}

void on_signal(int number, siginfo_t *info, void *) {
    if (crashed.exchange(1)) {          /* another thread, or the report itself: end it, but let the first one finish */
        sleep(5);
        _exit(128 + number);
    }
    alarm(20);                          /* the report may hang on a lock of the crashed thread */
    signal(SIGALRM, SIG_DFL);
    char what[200];
    int length = snprintf(what, sizeof what, "%s", signal_name(number));
    if (number == SIGSEGV || number == SIGBUS) snprintf(what + length, sizeof what - length, " at address %p", info->si_addr);
    add_head(what);
    add_state();
    write_report();                     /* the calls may crash the report: this much is safe */
    int head = report_length;
    add_stack();
    if (report_length > head) {
        int file = open(report_file, O_WRONLY | O_APPEND);
        if (file >= 0) { if (write(file, report + head, report_length - head) < 0) {} close(file); }
        if (write(STDERR_FILENO, report + head, report_length - head) < 0) {}
    }
    alarm(0);
    if (!be_quiet) {
        pid_t child = fork();
        if (child == 0) {
            execl(program_file, program_file, "--crash-report", report_file, (char *)0);
            _exit(127);
        }
        if (child > 0) waitpid(child, 0, 0);
    }
    _exit(128 + number);
}
#endif

/** Uses up the stack. */
int __attribute__((noinline)) recurse(int depth) {
    volatile char room[4096];
    room[depth % sizeof room] = (char)depth;
    return recurse(depth + 1) + room[(depth + 1) % sizeof room];
}

}  // namespace

void crash_install(const char *program, const std::string &directory, bool quiet) {
    be_quiet = quiet;
    snprintf(report_directory, sizeof report_directory, "%s", directory.c_str());
    snprintf(program_file, sizeof program_file, "%s", program);
#if defined(HAS_SANITIZER)
    return;
#endif
#if defined(_WIN32)
    GetModuleFileNameA(0, program_file, sizeof program_file);
    load_symbols();
    wake = CreateEventA(0, FALSE, FALSE, 0);
    done = CreateEventA(0, TRUE, FALSE, 0);
    CloseHandle(CreateThread(0, 0, reporter, 0, 0, 0));
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(on_exception);
    signal(SIGABRT, on_abort);
#else
    if (ssize_t length = readlink("/proc/self/exe", program_file, sizeof program_file - 1); length > 0) program_file[length] = 0;
#if defined(HAS_BACKTRACE)
    void *frame;
    backtrace(&frame, 1);               /* loads what it needs now, not in the handler */
#endif
    struct sigaction action = {};
    action.sa_sigaction = on_signal;
    action.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_NODEFER;
    for (int number : {SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT}) sigaction(number, &action, 0);
#endif
    std::set_terminate(on_terminate);
    crash_enter_thread();
}

void crash_enter_thread(void) {
#if defined(_WIN32)
    ULONG bytes = HANDLER_STACK_BYTES;
    SetThreadStackGuarantee(&bytes);
#elif !defined(HAS_SANITIZER)
    stack_t stack = {};
    stack.ss_size = HANDLER_STACK_BYTES;
    stack.ss_sp = malloc(stack.ss_size);        /* kept as long as the thread runs: until the program ends */
    if (stack.ss_sp) sigaltstack(&stack, 0);
#endif
}

void crash_show_fatal_error(int code, const char *text) {
    char message[600];
    snprintf(message, sizeof message, "The game stopped with an error:\n\n%s\n(exit code %d; screen mode %d)", text && *text ? text : "(no message)",
             code, (int)g_ui_mode);
    fprintf(stderr, "%s\n", message);
    if (!be_quiet) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "A Final Unity", message, 0);
}

int crash_show_report(const char *file) {
    std::string text;
    if (FILE *stream = fopen(file, "r")) {
        char part[1000];
        while (size_t length = fread(part, 1, sizeof part, stream)) text.append(part, length);
        fclose(stream);
    }
    text = box_text(text);
    text += "\nThe full report is in\n";
    text += file;
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "A Final Unity has crashed", text.c_str(), 0);
    return 0;
}

bool crash_request(const char *kind) {
    std::string word = kind;
    size_t show = word.find(" show");
    if (show != std::string::npos) { word.resize(show); be_quiet = false; }
    for (const char *name : TEST_KINDS)
        if (word == name) { requested = name; return true; }
    return false;
}
extern void sttng_fatal_error(int code, char *message, int unused);

void crash_if_requested(void) {
    const char *kind = requested.exchange(nullptr);
    if (!kind) return;
    static volatile int zero = 0;
    volatile int *nowhere = (volatile int *)(uintptr_t)(zero + 0x10);
    std::string name = kind;
    if (name == "read") zero = *nowhere;
    else if (name == "write") *nowhere = 1;
    else if (name == "call") ((void (*)(void))(uintptr_t)zero)();
    else if (name == "divide") zero = 100 / zero;
    else if (name == "stack") zero = recurse(0);
    else if (name == "abort") abort();
    else if (name == "throw") throw std::runtime_error("a test");
    else if (name == "fatal") sttng_fatal_error(0, (char *)"a test of the game's own errors", 0);
}
#endif
