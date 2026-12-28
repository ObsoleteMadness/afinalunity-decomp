/** @file timer.cpp
 *  @brief The clock: the timer interrupt that counts the game's clock, and the one time that everything else follows (`--speed`).
 *
 *  At normal speed the time is the computer's, a thread stands in for the timer interrupt and the sound card asks for its samples.
 *
 *  Faster, the time is counted here.  It runs `speed` times as fast as the computer's, but no further than FRAME_LEAD ahead of the last
 *  sign of life of the game (`clock_beat`: a picture, a look at the mouse or the keyboard), so that a computer which cannot keep up plays
 *  slower instead of skipping what happens between two pictures.  Whoever moves the time on also calls the timer interrupt and plays the
 *  sound of that time, unheard: movies and speech, which wait for the sound, stay in step.  A wait of the game moves the time itself:
 *  no computer sleeps for less than about half a millisecond, which at 100 times the speed is three pictures. */
#include "sdl_platform.h"
#include "platform/shared/script/script.h"
#include "lowlevel.h"

static int game_clock;                      /**< DOS 0x159554: 0x123 units are a second */
extern "C" int *clock_now(void) { return &game_clock; }

namespace {

enum { PIT_HERTZ = 1193182, PIT_DEFAULT_DIVISOR = 0x10000, CLOCK_UNITS_PER_TICK = 4, SILENT_SPEED = 10 };
const uint64_t MILLISECOND = 1000000, FRAME = NANOSECONDS / WINDOW_FRAMES_PER_SECOND;
const uint64_t FRAME_LEAD = 2 * FRAME, SILENCE = 5 * MILLISECOND, MOST_ARREARS = 20 * MILLISECOND, THREAD_PAUSE = MILLISECOND / 2;

std::atomic<int> divisor(PIT_DEFAULT_DIVISOR);
std::atomic<void (*)(void)> callback(nullptr);
std::atomic<int> running(0);
SDL_Thread *thread;

std::atomic<int> speed(1);
std::atomic<int64_t> offset(0);             /**< at normal speed: the time less the computer's */
std::atomic<uint64_t> fast_now(0);          /**< at a higher speed: the time */
std::recursive_mutex moving;                /**< whoever moves the time on */
uint64_t next_tick;                         /**< of the timer interrupt */
uint64_t base_time, base_real;              /**< since then the time has run at `speed` */
std::atomic<uint64_t> beat_time(0), beat_real(0);
uint64_t next_script;
std::atomic<int> held(0);
uint64_t held_since;

void tick_once(void) {
    g_game_clock += CLOCK_UNITS_PER_TICK;
    if (void (*tick)(void) = callback) tick();
}
uint64_t tick_period(void) { return (uint64_t)divisor * NANOSECONDS / PIT_HERTZ; }

/** Where the time should be by now.  What the computer could not do in time is forgotten. */
uint64_t due(void) {
    uint64_t real = SDL_GetTicksNS(), at = base_time + (real - base_real) * speed, most = fast_now + MOST_ARREARS * speed;
    if (at <= most) return at;
    base_time = most;
    base_real = real;
    return most;
}

/** Moves the time on, with the interrupts and the sound on the way. */
void run_until(uint64_t end) {
    while (fast_now < end) {
        uint64_t next = std::min(end, std::max(next_tick, (uint64_t)fast_now));
        mixer_play_unheard((double)(next - fast_now) / MILLISECOND);
        fast_now = next;
        if (next < next_tick) break;
        next_tick = next + tick_period();
        if (running) tick_once();
    }
}

int SDLCALL timer_main(void *) {
    uint64_t next = SDL_GetTicksNS();
    SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_HIGH);
    while (running) {
        if (held) {
            SDL_DelayNS(THREAD_PAUSE);
            next = SDL_GetTicksNS();
            continue;
        }
        if (speed > 1) {
            SDL_DelayNS(THREAD_PAUSE);
            std::lock_guard<std::recursive_mutex> lock(moving);
            if (speed == 1 || held) continue;
            /* without a sign of life the game is reading files, or waits for the clock in an empty loop */
            uint64_t silent = SDL_GetTicksNS() - beat_real, lead = FRAME_LEAD;
            if (silent > SILENCE) lead += (silent - SILENCE) * std::min((int)speed, (int)SILENT_SPEED);
            run_until(std::min(due(), beat_time + lead));
            next = SDL_GetTicksNS();
            continue;
        }
        next += tick_period();
        uint64_t now = SDL_GetTicksNS();
        if (next > now) SDL_DelayNS(next - now);
        else if (now - next > NANOSECONDS) next = now;      /* the computer slept */
        tick_once();
    }
    return 0;
}

}  // namespace

int clock_speed(void) { return speed; }
void clock_set_speed(int times) {
    std::lock_guard<std::recursive_mutex> lock(moving);
    uint64_t now = clock_ns(), real = SDL_GetTicksNS();
    times = std::max(1, std::min(times, (int)CLOCK_MOST_SPEED));
    fast_now = base_time = beat_time = now;
    base_real = beat_real = real;
    next_tick = now + tick_period();
    offset = (int64_t)(now - real);
    speed = times;
}
uint64_t clock_ns(void) { return speed > 1 ? (uint64_t)fast_now : SDL_GetTicksNS() + offset; }

void clock_hold(void) {
    std::lock_guard<std::recursive_mutex> lock(moving);
    held = 1;
    held_since = SDL_GetTicksNS();
}
void clock_release(void) {
    std::lock_guard<std::recursive_mutex> lock(moving);
    uint64_t real = SDL_GetTicksNS();
    offset -= (int64_t)(real - held_since);
    base_time = fast_now;
    base_real = beat_real = real;
    held = 0;
}

void clock_beat(void) {
    uint64_t now = clock_ns();
    beat_time = now;
    beat_real = SDL_GetTicksNS();
    if (now < next_script) return;
    next_script = now + FRAME;
    video_take_cursor();
    watch_step();
    script_step();
}

void clock_wait_until(uint64_t time) {
    clock_beat();
    while (clock_ns() < time) {
        if (speed == 1) {
            SDL_DelayPrecise(time - clock_ns());
            continue;
        }
        {
            std::lock_guard<std::recursive_mutex> lock(moving);
            run_until(std::min(due(), time));
            beat_time = (uint64_t)fast_now;
        }
        if (clock_ns() < time) SDL_DelayNS(std::min((time - clock_ns()) / speed, THREAD_PAUSE));
    }
}
void clock_delay(uint64_t nanoseconds) { clock_wait_until(clock_ns() + nanoseconds); }

void clock_look(void) {}
void clock_poll(void) {}
void clock_wait(unsigned milliseconds) { clock_delay(milliseconds * MILLISECOND); }
void clock_wait_retrace(void) {
    uint64_t now = clock_ns();
    clock_wait_until(now + FRAME - now % FRAME);
}
void clock_wait_picture(void) {
    static uint64_t shown;
    clock_wait_until(shown + FRAME);
    shown = clock_ns();
}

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
void delay(unsigned milliseconds) { clock_wait(milliseconds); }
}
