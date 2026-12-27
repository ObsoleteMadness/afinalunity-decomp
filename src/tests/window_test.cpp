/** @file window_test.cpp
 *  @brief What the text windows look like: speeches, choices, questions and menus, with short and long texts, at the edges of the screen too. */
#include "../platform/sdl/sdl_platform.h"
#include "test_platform.h"
#include "window_test.h"
#include "classes.h"
#include "globals.h"
#include "newwins.h"

extern void *g_frame_buffer;
extern int g_screen_width, g_screen_height;
extern NewwinsWindow g_main_window;
extern int g_managed_window_count;
extern NewwinsWindow *g_window_list[];
extern char g_speech_text_enabled;
extern Point16 g_bubble_position, g_choice_position;

namespace {
enum { SPEAKERS = 3, PLACES = 3 };
char SHORT_TEXT[] = "Aye, sir.";
char MIDDLE_TEXT[] = "Captain, the Garidian ship is hailing us. They say that they have come for one of their own.";
char LONG_TEXT[] = "The scroll tells of five who were chosen. Each of them was given a part of the law, and each of them hid it where only the "
                   "faithful would look for it. Whoever brings the parts together again will know what the Lawgiver knew, and will have to decide "
                   "what is to become of the people of the two worlds that were once a single one.";
char *const TEXTS[] = {SHORT_TEXT, MIDDLE_TEXT, LONG_TEXT};
const int SPEAKER_IDS[SPEAKERS] = {0, 2, 0x20103};
const int PLACE[PLACES][2] = {{100, 300}, {320, 200}, {600, 460}};
char YES[] = "Yes", NO[] = "No", LONG_ANSWER[] = "Tell them that we need more time to decide";

void paint(Digest &digest) {
    newwins_run_window_events(&g_main_window, RUN_ONCE_NO_UPDATE);      /* places the windows */
    memset(g_frame_buffer, 0, (size_t)(g_screen_width * g_screen_height));
    for (int i = 0; i < g_managed_window_count; i++) g_window_list[i]->flags |= WIN_REDRAW;
    newwins_run_window_events(&g_main_window, RUN_ONCE_NO_UPDATE);
    digest.pixels(g_frame_buffer, (size_t)(g_screen_width * g_screen_height));
    if (const char *directory = getenv("TREK_TEST_PICTURES")) {
        static int number;
        char name[300];
        snprintf(name, sizeof name, "%s/window%03d.raw", directory, number++);
        if (FILE *file = fopen(name, "wb")) { fwrite(g_frame_buffer, 1, (size_t)(g_screen_width * g_screen_height), file); fclose(file); }
    }
}
}  // namespace

void window_test(void) {
    Digest talk, choice, question, plain, menu;
    g_speech_text_enabled = 1;
    for (const int *place : PLACE) {
        for (char *text : TEXTS) {
            for (int speaker : SPEAKER_IDS) {
                g_bubble_position.x = (short)place[0];
                g_bubble_position.y = (short)place[1];
                TalkWindow *window = new ("window_test", 0) TalkWindow(320, 240, text, speaker, 0, -1, -1);
                paint(talk);
                delete window;
            }
            for (int answers = 1; answers < 4; answers++) {
                char *const all[] = {YES, NO, LONG_ANSWER, 0};
                char *some[4] = {all[0], answers > 1 ? all[1] : 0, answers > 2 ? all[2] : 0, 0};
                QuestionWindow *asked = new ("window_test", 0) QuestionWindow(place[0], place[1], text, some, 1, 0);
                paint(question);
                delete asked;
                QuestionFrame *frame = new ("window_test", 0) QuestionFrame(place[0], place[1], text, some);
                paint(plain);
                delete frame;
            }
        }
        for (int count = 1; count < 4; count++) {
            g_choice_position.x = (short)place[0];
            g_choice_position.y = (short)place[1];
            char *lines[3];
            for (int i = 0; i < count; i++) lines[i] = TEXTS[count == 3 ? 2 - i : i];
            ScrollTextWindow *window = new ("window_test", 0) ScrollTextWindow(320, 200, lines, count);
            paint(choice);
            for (int i = 0; i < 4; i++) newwins_scroll_down(window->down_button);
            paint(choice);
            newwins_scroll_up(window->up_button);
            paint(choice);
            delete window;
        }
        PopupMenuRow rows[] = {{YES, 0}, {LONG_ANSWER, 1}, {NO, 2}};
        for (int count = 1; count < 4; count++) {
            PopupMenuWindow *window = new ("window_test", 0) PopupMenuWindow(place[0], place[1], rows, count);
            paint(menu);
            delete window;
        }
    }
    report("windows_speech", talk);
    report("windows_choice", choice);
    report("windows_question", question);
    report("windows_question_without_portrait", plain);
    report("windows_menu", menu);
}
