/** @file clock.cpp
 *  @brief The clock of a platform with one thread, and all that happens beside the game (platform/sdl/timer.cpp has threads for it).
 *
 *  At `--speed N` the time runs N times as fast, but no further than FRAME_LEAD ahead of the game's last look at the screen, the mouse or
 *  the keyboard; a wait of the game moves the time itself. */
#include "platform/shared/one_thread/host.h"
#include "lowlevel.h"

static int game_clock;                      /**< DOS 0x159554: 0x123 units are a second */

enum { PIT_DEFAULT_DIVISOR = 0x10000, CLOCK_UNITS_PER_TICK = 4, MESSAGES_EVERY = 5 };
static const double PIT_COUNTS = 1193.182;          /* in a millisecond */
static const double FRAME = 1000.0 / 60, FRAME_LEAD = 2000.0 / 60, SILENCE = 5, MOST_ARREARS = 250;

static void (*callback)(void);
static int running, inside, divisor = PIT_DEFAULT_DIVISOR, speed = 1;
static double now, next_tick, beat_time;
static unsigned real_last, beat_real, messages_last;
static int started;

static double tick_period(void) { return divisor / PIT_COUNTS; }

/** Moves the time on, with the timer's interrupts on the way. */
static void run_until(double end)
{
    while (now < end) {
        double next = next_tick < now ? now : next_tick;
        if (next > end) next = end;
        if (audio_is_silent() || speed > 1) mixer_play_unheard(next - now);
        now = next;
        if (now < next_tick) break;
        next_tick = now + tick_period();
        if (running) {
            game_clock += CLOCK_UNITS_PER_TICK;
            if (callback) callback();
        }
    }
}

void clock_poll(void)
{
    unsigned real = host_milliseconds();
    if (inside) return;                     /* the timer's callback looks at the clock too */
    if (!started) { started = 1; real_last = beat_real = messages_last = real; next_tick = tick_period(); }
    if (real == real_last) return;
    inside = 1;
    double passed = (double)(real - real_last) * speed, most;
    if (passed > MOST_ARREARS * speed) passed = MOST_ARREARS * speed;       /* the computer slept, or a file took long */
    real_last = real;
    double end = now + passed;
    if (speed > 1) {
        unsigned silent = real - beat_real;
        most = beat_time + FRAME_LEAD;
        if (silent > SILENCE) most += (silent - SILENCE) * (speed < 10 ? speed : 10);
        if (end > most) end = most;
    }
    run_until(end);
    if (speed == 1) audio_poll();
    if (real - messages_last >= MESSAGES_EVERY) { messages_last = real; host_read_messages(); }
    video_poll();
    inside = 0;
}

void clock_beat(void)
{
    clock_poll();
    beat_time = now;
    beat_real = real_last;
    static double next_beat;
    if (now < next_beat || inside) return;
    next_beat = now + FRAME;
    host_beat();
}
void clock_look(void) { clock_beat(); }
double clock_time(void) { clock_poll(); return now; }

void clock_wait_until(double time)
{
    clock_beat();
    while (now < time) {
        if (speed > 1 && !inside) {
            inside = 1;
            run_until(time < now + speed ? time : now + speed);
            inside = 0;
            beat_time = now;
        } else host_rest();
        clock_poll();
        if (inside) return;                 /* called by the timer's callback: the time stands still */
    }
}

void clock_set_speed(int times) { speed = times < 1 ? 1 : times > CLOCK_MOST_SPEED ? CLOCK_MOST_SPEED : times; }

void clock_wait(unsigned milliseconds) { clock_wait_until(clock_time() + milliseconds); }
void clock_wait_retrace(void)
{
    double time = clock_time();
    clock_wait_until(((int)(time / FRAME) + 1) * FRAME);
}
void clock_wait_picture(void)
{
    static double last;
    clock_wait_until(last + FRAME);
    last = clock_time();
}

extern "C" {

int *clock_now(void) { clock_poll(); return &game_clock; }

int timer_install(void) { running = 1; callback = 0; return 0; }
void timer_remove(void) { running = 0; callback = 0; }
void timer_set_callback(void (*tick)(void)) { callback = tick; }
/** 0: the PC's default rate, 18.2 ticks a second. */
void timer_set_rate(int rate_divisor)
{
    game_clock = (game_clock + 15) & ~15;
    divisor = rate_divisor ? rate_divisor : PIT_DEFAULT_DIVISOR;
}

}
