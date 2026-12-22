/** @file movie.cpp
 *  @brief Unified module lib/movie.cpp (merged from movie_exact.cpp, movie_near.cpp in DOS address order).
 */


#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "fvf_video.h"
#define NOPROTO_movie_table_free
#define NOPROTO_movie_static_init
#define NOPROTO_movie_table_load
#define NOPROTO_mouse_set_range_x
#define NOPROTO_mouse_set_range_y
#include "protos_loose.h"
#include "draft_compat.h"
void movie_table_free(void);

struct MovieEntry {
  int id;
  char *filename;
  char *title;
  signed char seen;
  char pad[3];
};

struct MovieMenuItem {
  char *title;
  int id;
};

/** Number of movies in the seen-movie table. [inf] Was Ghidra DAT_0018a62c (DOS 0x18a62c). */
#define g_movie_count   (*(int *)&DAT_0018a62c)
#define g_movie_entries (*(MovieEntry **)&g_movie_table)
/** Non-zero once the movie system has been initialised. [inf] Was Ghidra DAT_00102f10 (DOS 0x102f10). */
#define g_movie_inited  (*(int *)&DAT_00102f10)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] Was Ghidra DAT_0018aa44 (DOS 0x18aa44). */
#define g_main_window (DAT_0018aa44)

/** Argument passed to movie_double_init when setting up the movie blit. [inf] Was Ghidra DAT_00151350 (DOS 0x151350). */
#define g_movie_blit_arg (DAT_00151350)

/** Palette data block referenced by the FVF parameters. [inf] Was Ghidra DAT_00102ed8 (DOS 0x102ed8). */
#define g_movie_palette_data (DAT_00102ed8)

/** DMA= of STTNG.INI, passed to the FVF audio. [data] INI table 0x102b6c; DOS 0x102ab4. */
#define g_audio_dma (DAT_00102ab4)

/** IRQ= of STTNG.INI, passed to the FVF audio. [data] INI table 0x102b6c; DOS 0x102ab0. */
#define g_audio_irq (DAT_00102ab0)

/** Sound card base port from the INI, passed to the FVF audio. [inf] Was Ghidra DAT_00102aac (DOS 0x102aac). */
#define g_audio_port (DAT_00102aac)

/** Global object initialised by movie_static_init (crt_wcpp_2_mod_register). [inf] Was Ghidra DAT_00102f08 (DOS 0x102f08). */
#define g_movie_static_obj (DAT_00102f08)

extern "C" {
int fvf_lock_memory(...);
int fvf_unlock_memory(...);
int crt_wcpp_2_mod_register(...);
}
void movie_table_load(void);
void movie_static_init(void);

/** Movie playback mode byte (0 = normal; other values select teaser/silent variants). [inf] Was Ghidra DAT_0018955b (DOS 0x18955b). */
#define g_movie_mode    (*(signed char *)&DAT_0018955b)

/** @brief Load and parse movie.map into the global movie table.
 *  @note [asm] DOS VA 0x19998, 821 bytes. */
void movie_table_load(void)
{
  int file_size;
  int total_size;
  char *buf;
  char *line;
  char *end;
  int i;
  char *str_ptr;

  total_size = 0;
  buf = (char *)resmgr_load("movie.map", (SCRIPT *)&file_size);
  end = buf + file_size;
  line = buf;
  g_movie_count = 0;
  do {
    if (*line != '#') {
      total_size += sizeof(MovieEntry);
      char *p = line;
      for (; (bool)isspace(*p); ++p);
      for (; !(bool)isspace(*p); ++p);
      for (; (bool)isspace(*p); ++p);
      for (; !(bool)isspace(*p); p++)
        total_size++;
      total_size++;
      for (; (bool)isspace(*p); ++p);
      for (; *p != '\r' && *p != '\n'; p++)
        total_size++;
      total_size++;
      g_movie_count++;
    }
    line = strchr(line, '\n');
    if (line == 0) break;
    line++;
    if (*(signed char *)line == 0x1a) break;
  } while (line < end);

  g_movie_entries = (MovieEntry *)mem_alloc(total_size, "readmovie", "..\\lib\\movie.cpp", 0x77);
  if (g_movie_entries == 0) {
    sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
  }
  str_ptr = (char *)(g_movie_entries + g_movie_count);
  line = buf;
  i = 0;
  while (i < g_movie_count) {
    if (*line != '#') {
      g_movie_entries[i].seen = (g_movie_mode == '~') ? 1 : 0;
      char *p = line;
      for (; (bool)isspace(*p); ++p);
      g_movie_entries[i].id = atoi(p);
      for (; !(bool)isspace(*p); ++p);
      for (; (bool)isspace(*p); ++p);
      g_movie_entries[i].filename = str_ptr;
      while (!(bool)isspace(*p)) {
        *str_ptr++ = *p++;
      }
      *str_ptr++ = '\0';
      for (; (bool)isspace(*p); ++p);
      g_movie_entries[i].title = str_ptr;
      while (*p != '\r' && *p != '\n') {
        *str_ptr++ = *p++;
      }
      *str_ptr++ = '\0';
      i++;
    }
    line = strchr(line, '\n') + 1;
  }
  resmgr_free(buf);
}

/** @brief Free the loaded movie table.
 *  @note [asm] DOS VA 0x19ccd, 61 bytes. */
void movie_table_free(void)
{
  if (g_movie_entries != 0) {
    mem_free(g_movie_entries,"..\\lib\\movie.cpp",0x9e);
    g_movie_entries = 0;
  }
}

/** @brief Save or load the per-movie seen flags in a savegame stream.
 *  @note [asm] DOS VA 0x19d0a, 183 bytes. */
undefined4 saveio_videos(FILE *fp, int count)
{
  int i;

  if (count != 0) {
    if (count != g_movie_count) {
      sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
    }
    for (i = 0; i < g_movie_count; ++i) {
      g_movie_entries[i].seen = fgetc(fp);
    }
  }
  else {
    for (i = 0; i < g_movie_count; ++i) {
      fputc(g_movie_entries[i].seen, fp);
    }
  }
  return 0;
}

/** @brief Look up a movie filename by numeric ID (falling back to entry 0).
 *  @note [asm] DOS VA 0x19dc1, 115 bytes. */
void movie_filename_by_id(int movie_id, char *out_filename)
{
  int i;

  for (i = 0; i < g_movie_count; ++i) {
    if (g_movie_entries[i].id == movie_id) {
      strcpy(out_filename, g_movie_entries[i].filename);
      return;
    }
  }
  strcpy(out_filename, g_movie_entries[0].filename);
}

/** @brief Collect titles and IDs of all movies marked as seen.
 *  @note [asm] DOS VA 0x19e34, 141 bytes. */
void movie_list_seen(int *out_count, undefined4 *out_items, int max_count)
{
  int i;

  *out_count = 0;
  for (i = 0; i < g_movie_count && max_count > *out_count; ++i) {
    if (g_movie_entries[i].seen) {
      out_items[1] = g_movie_entries[i].id;
      out_items[0] = (undefined4)g_movie_entries[i].title;
      ((MovieMenuItem *&)out_items)++;
      (*out_count)++;
    }
  }
}

/** @brief Play a movie by its numeric ID if found in the movie table.
 *  @note [asm] DOS VA 0x19ec1, 92 bytes. */
void movie_play_by_id(int movie_id)
{
  int i;

  for (i = 0; i < g_movie_count; ++i) {
    if (g_movie_entries[i].id == movie_id) {
      movie_play((undefined4)g_movie_entries[i].filename);
      return;
    }
  }
}

/** @brief Mark a movie as seen by case-insensitive filename match.
 *  @note [asm] DOS VA 0x19f1d, 97 bytes. */
void movie_mark_seen(undefined4 filename)
{
  int i;

  for (i = 0; i < g_movie_count; ++i) {
    if (stricmp(g_movie_entries[i].filename, (const char *)filename) == 0) {
      g_movie_entries[i].seen = 1;
      return;
    }
  }
}

/** Ambient/background audio enabled flag checked in units_control_audio. [inf] Was Ghidra DAT_00189559 (DOS 0x189559). */
#define g_saved_audio_flag (*(signed char *)&DAT_00189559)
/** Set once the teaser has been offered/shown. [inf] Was Ghidra DAT_0018a5fc (DOS 0x18a5fc). */
#define g_teaser_prompted  (*(signed char *)&DAT_0018a5fc)
#define g_clock            (*(int *)&g_game_clock)

class MoviePromptWindow {
public:
  MoviePromptWindow(int x, int y, char *msg, char **buttons);  /**< DOS 0x206df */
  ~MoviePromptWindow();                                     /**< DOS 0x20c2d */
  void *operator new(size_t size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
  void operator delete(void *p) { util_free(p); }
  byte data[0x88];
};

/** @brief Ensure the CD-ROM containing a cinematic file is inserted, prompting the user if needed.
 *  @note [asm] DOS VA 0x19f7e, 584 bytes. */
undefined1 movie_play_cinematic_sequence(undefined4 filename)
{
  char *buttons[3];
  int handle;
  int saved_flag;
  int choice;
  char *prompt;
  int size;
  MoviePromptWindow *win;

  handle = resmgr_stream_open(filename, &size);
  if (handle >= 0) {
    resmgr_stream_close(handle);
    return 1;
  }
  if (stricmp("teaser.fvf", (const char *)filename) == 0 && !g_teaser_prompted) {
    g_teaser_prompted = 1;
    return 0;
  }
  prompt = "To play the cinematic sequence, please insert the other CD-ROM and then press OK.";
  buttons[0] = "OK";
  buttons[1] = "Skip cinematic sequence";
  buttons[2] = 0;
  saved_flag = g_saved_audio_flag;
  g_saved_audio_flag = 0;
  cpputils_show_palette();
  while (1) {
    win = new("..\\lib\\movie.cpp", 0x11f) MoviePromptWindow(320, 200, prompt, buttons);
    cpputils_close_data_file();
    choice = (short)newwins_run_window_events(win, 6);
    delete win;
    if (choice == 1) {
      handle = resmgr_stream_open(filename, &size);
      if (handle >= 0) {
        resmgr_stream_close(handle);
      }
      cpputils_open_data_file();
      g_saved_audio_flag = saved_flag;
      return 0;
    }
    handle = resmgr_stream_open(filename, &size);
    if (handle < 0) {
      int wait_until = g_clock + 140;
      while (wait_until > g_clock) {
        newwins_run_window_events(&g_main_window, 0);
        screen_update_frame();
      }
    }
    else {
      resmgr_stream_close(handle);
      cpputils_open_data_file();
      handle = resmgr_stream_open(filename, &size);
      if (handle >= 0) {
        resmgr_stream_close(handle);
        g_saved_audio_flag = saved_flag;
        return 1;
      }
      int wait_until = g_clock + 140;
      while (wait_until > g_clock) {
        newwins_run_window_events(&g_main_window, 0);
        screen_update_frame();
      }
    }
  }
}

/** FvfVideoParams record handed to the FVF player (palette, audio IRQ/DMA/port, buffers). [dec] Was Ghidra DAT_0018a600 (DOS 0x18a600). */
#define g_fvf_params      (*(FvfVideoParams *)&DAT_0018a600)
/** Selected video mode setting from the INI. [inf] Was Ghidra DAT_00102ab8 (DOS 0x102ab8). */
#define g_video_mode      (*(int *)&DAT_00102ab8)
/** Non-zero to blit through the VBE path. [inf] Was Ghidra DAT_00189748 (DOS 0x189748). */
#define g_use_vbe_blit    (*(int *)&DAT_00189748)
/** Non-zero when a VESA mode is in use. [inf] Was Ghidra DAT_00189680 (DOS 0x189680). */
#define g_vbe_enabled     (*(signed char *)&DAT_00189680)
/** Master flag: non-zero when the sound driver is up and cues may be scheduled (g_unit_audio_enabled in globals.txt). [asm] Was Ghidra DAT_00189558 (DOS 0x189558). */
#define g_audio_volume    (*(signed char *)&DAT_00189558)
/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] Was Ghidra DAT_00105340 (DOS 0x105340). */
#define g_screen_width    (*(unsigned short *)&DAT_00105340)
/** Framebuffer height in pixels. [asm] Was Ghidra DAT_00105344 (DOS 0x105344). */
#define g_screen_height   (*(unsigned short *)&DAT_00105344)

void mouse_set_range_x(unsigned short min_x, unsigned short max_x);
void mouse_set_range_y(unsigned short min_y, unsigned short max_y);

struct MovieMouseState {
  byte visible;
  byte pad[47];
};

/** @brief Play an FVF cinematic movie file with VESA/VGA mode setup and audio.
 *  @note [asm] DOS VA 0x1a1c6, 1590 bytes. */
void movie_play(undefined4 filename)
{
  int buf_size;
  byte mouse_state[48];
  int bpp_arg;
  int pitch;
  void *blit_buf;
  int y_offset;
  short status;

  movie_mark_seen(filename);
  sounds_set_master_volume(0x7fff);
  g_use_vbe_blit = 0;
  if (!g_movie_mode) {
    return;
  }
  if (key_read() == 0x1b) {
    return;
  }
  sounds_enable_ambient(0);
  mouse_poll(mouse_state);
  mouse_hide();
  switch (g_video_mode) {
    case 0:
    case 6:
    case 7:
      g_fvf_params.mode = 2;
      g_fvf_params.x = 0;
      g_fvf_params.y = 0;
      g_fvf_params.width = 320;
      g_fvf_params.height = 200;
      g_fvf_params.bpp = 8;
      break;
    case 1:
      g_fvf_params.mode = 4;
      if (g_vbe_enabled) {
        g_use_vbe_blit = 1;
        g_fvf_params.x = 0;
        g_fvf_params.y = 0;
        g_fvf_params.stride = 320;
        y_offset = 40;
      }
      else {
        g_fvf_params.x = 160;
        g_fvf_params.y = 140;
      }
      g_fvf_params.width = 640;
      g_fvf_params.height = 480;
      g_fvf_params.bpp = 8;
      break;
    case 2:
      g_fvf_params.mode = 10;
      g_fvf_params.x = 0;
      g_fvf_params.y = 0;
      g_fvf_params.width = 320;
      g_fvf_params.height = 200;
      g_fvf_params.bpp = 15;
      break;
    case 3:
      g_fvf_params.mode = 12;
      if (g_vbe_enabled) {
        g_use_vbe_blit = 1;
        g_fvf_params.x = 0;
        g_fvf_params.y = 0;
        g_fvf_params.stride = 640;
        y_offset = 40;
      }
      else {
        g_fvf_params.x = 160;
        g_fvf_params.y = 140;
      }
      g_fvf_params.width = 640;
      g_fvf_params.height = 480;
      g_fvf_params.bpp = 15;
      break;
    case 4:
      g_fvf_params.mode = 16;
      g_fvf_params.x = 0;
      g_fvf_params.y = 0;
      g_fvf_params.width = 320;
      g_fvf_params.height = 200;
      g_fvf_params.bpp = 16;
      break;
    case 5:
      g_fvf_params.mode = 18;
      if (g_vbe_enabled) {
        g_use_vbe_blit = 1;
        g_fvf_params.x = 0;
        g_fvf_params.y = 0;
        g_fvf_params.stride = 640;
        y_offset = 40;
      }
      else {
        g_fvf_params.x = 160;
        g_fvf_params.y = 140;
      }
      g_fvf_params.width = 640;
      g_fvf_params.height = 480;
      g_fvf_params.bpp = 16;
      break;
  }
  g_fvf_params.option_flags = 0;
  g_fvf_params.frame_delay_override = 0;
  g_fvf_params.field_0e = 7;
  pitch = display_set_movie_mode(g_video_mode);
  if (pitch == 0) {
    g_use_vbe_blit = 0;
    g_fvf_params.mode = 2;
    g_fvf_params.x = 0;
    g_fvf_params.y = 0;
    g_fvf_params.width = 320;
    g_fvf_params.height = 200;
    g_fvf_params.stride = 320;
    g_fvf_params.bpp = 8;
    pitch = 320;
  }
  if (g_use_vbe_blit == 0) {
    g_fvf_params.blit_callback = 0;
    g_fvf_params.stride = pitch;
  }
  else {
    g_fvf_params.blit_callback = (void *)movie_double_page_address;
    bpp_arg = g_fvf_params.bpp;
    int line_bytes = g_fvf_params.width;
    if (g_fvf_params.bpp > 8) {
      line_bytes <<= 1;
    }
    if (pitch != line_bytes) {
      bpp_arg = -bpp_arg;
    }
    if (g_fvf_params.bpp > 8) {
      buf_size = 0x20a00;
    }
    else {
      buf_size = 0x10500;
    }
    blit_buf = mem_alloc(buf_size, "video", "..\\lib\\movie.cpp", 0x201);
    if (blit_buf == 0) {
      buf_size = 0;
      if (PTR_DAT_0010534c != 0) {
        blit_buf = PTR_DAT_0010534c;
      }
      else {
        g_use_vbe_blit = 0;
      }
    }
    else {
      lock_data_region(blit_buf, buf_size);
    }
    if (g_use_vbe_blit != 0) {
      if (movie_double_init(bpp_arg, y_offset, g_movie_blit_arg, blit_buf) != 0) {
        goto done_blit_setup;
      }
      g_use_vbe_blit = 0;
    }
    g_fvf_params.blit_callback = 0;
    g_fvf_params.x = (g_fvf_params.width - 320) >> 1;
    g_fvf_params.y = (g_fvf_params.height - 200) >> 1;
    g_fvf_params.stride = pitch;
    if (buf_size != 0) {
      unlock_data_region(blit_buf, buf_size);
      mem_free(blit_buf, "..\\lib\\movie.cpp", 0x221);
    }
  }
done_blit_setup:
  g_fvf_params.buffer_chunks = 8;
  g_fvf_params.palette_entries = 15;
  g_fvf_params.palette_data = &g_movie_palette_data;
  g_fvf_params.audio_dma = g_audio_dma;
  g_fvf_params.audio_irq = g_audio_irq;
  g_fvf_params.audio_port = g_audio_port;
  g_fvf_params.field_26 = 2;
  g_fvf_params.audio_vol = g_audio_volume;
  fvf_lock_memory();
  status = fvf_set_video_mode(&g_fvf_params);
  if (status) {
    sttng_fatal_error(5, "FVF_Video_Params", status);
  }
  status = fvf_open((char *)filename, &g_fvf_params);
  if (status && status != -1) {
    sttng_fatal_error(5, "INIT_FVF_PLAY", status);
  }
  if (!status) {
    fvf_start();
  }
  while (!status) {
    if (key_read() == 0x1b) {
      break;
    }
    status = fvf_pump_frame();
  }
  fvf_stop();
  fvf_unlock_memory();
  display_restore_mode();
  if (g_use_vbe_blit != 0) {
    movie_double_close();
    if (buf_size != 0) {
      unlock_data_region(blit_buf, buf_size);
      mem_free(blit_buf, "..\\lib\\movie.cpp", 0x2fe);
    }
  }
  mouse_set_range_x(0, g_screen_width - 1);
  mouse_set_range_y(0, g_screen_height - 1);
  mouse_state[0] = 1;
  mouse_restore_state(mouse_state);
  mouse_poll(mouse_state);
  sounds_enable_ambient(1);
}

/** @brief Static initializer for the full-screen movie window and exit handler.
 *  @note [asm] DOS VA 0x1a808, 84 bytes. */
void movie_static_init(void)
{
  void *tmp;
  void *win;

  crt_wcpp_2_mod_register(&g_movie_static_obj);
  tmp = (void *)newwins_window_init(&g_main_window,0,0,0,0x27f,0x1df,0);
  win = tmp;
  g_movie_inited = 1;
}
