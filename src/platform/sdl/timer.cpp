/** @file timer.cpp
 *  @brief The timer interrupt: a thread that advances the game's clock and calls the game's handler. */
#if defined(PLATFORM_SDL)
#include "sdl_platform.h"
#include "lowlevel.h"

extern int g_game_clock;                    /**< DOS 0x159554: 0x123 units are a second */

namespace {

enum { PIT_HERTZ = 1193182, PIT_DEFAULT_DIVISOR = 0x10000, CLOCK_UNITS_PER_TICK = 4 };

std::atomic<int> divisor(PIT_DEFAULT_DIVISOR);
std::atomic<void (*)(void)> callback(nullptr);
std::atomic<int> running(0);
SDL_Thread *thread;

int SDLCALL timer_main(void *) {
    uint64_t next = SDL_GetTicksNS();
    SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_HIGH);
    while (running) {
        next += (uint64_t)divisor * NANOSECONDS / PIT_HERTZ;
        uint64_t now = SDL_GetTicksNS();
        if (next > now) SDL_DelayNS(next - now);
        else if (now - next > NANOSECONDS) next = now;      /* the computer slept */
        g_game_clock += CLOCK_UNITS_PER_TICK;
        if (void (*tick)(void) = callback) tick();
    }
    return 0;
}

}  // namespace

void timer_stop_thread(void) {
    if (!running.exchange(0)) return;
    SDL_WaitThread(thread, 0);
}

extern "C" {
int timer_install(void) {
    if (running.exchange(1)) return 0;
    callback = nullptr;
    thread = SDL_CreateThread(timer_main, "game clock", 0);
    return thread ? 0 : -1;
}
void timer_remove(void) { timer_stop_thread(); }
void timer_set_callback(void (*tick)(void)) { callback = tick; }
/** 0: the PC's default rate, 18.2 ticks a second. */
void timer_set_rate(int rate_divisor) {
    g_game_clock = (g_game_clock + 15) & ~15;
    divisor = rate_divisor ? rate_divisor : PIT_DEFAULT_DIVISOR;
}
void delay(unsigned milliseconds) { SDL_Delay(milliseconds); }
}
#endif
