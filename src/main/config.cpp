/** @file config.cpp
 *  @brief main\config.cpp: reading and writing STTNG.INI (the option table), and the return from an away mission to the ship.
 *
 *  DOS STTNG.OVL 0x12517-0x13199.  The option table (18 entries of {name, type, target}) maps INI keys such as `Audio` to game variables.
 *  Types: 0 = on/off flag (or a number), 1 = number (hex accepted), 2 = choice from a name/value list, 3 = path string.  A missing INI file
 *  is created with the current values.  Logic identical on DOS and Mac; no platform code here (file I/O is stdio). */

#include "platform.h"
#include "lists.h"
#include "types.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "trace.h"
#include "object.h"
#include "sprite.h"

/** Screen-doubling option flag; the target pointer of g_options[13] in the INI table. [dec] Was Ghidra DAT_00158398 (DOS 0x158398). */
#define g_screen_double_flag (DAT_00158398)

extern "C" {
char *fgets(char *s, int n, FILE *f);
}
int   runtime_b1595(const char *path, void *info);              /* stat-like: <0 if the file does not exist */
char *runtime_b1739(const char *name);                          /* getenv */
int   runtime_b0b03(char *dst, const char *fmt, ...);           /* sprintf */
FILE *runtime_b0d1e(const char *path, const char *mode);        /* fopen */
int   runtime_b1809(const char *a, const char *b, unsigned n);  /* strnicmp */
int   runtime_b186c(const char *a, const char *b, unsigned n);  /* strnicmp, second spelling */
int   runtime_b1a03(const char *s, char **end, int radix);      /* strtol */
int   runtime_b1af5(FILE *f, const char *fmt, ...);             /* fprintf */
void  runtime_b0f7e(FILE *f);                                   /* fclose */
void  newwins_set_resource_path(...);
void  sttng_fatal_error(undefined4 code, char *message, undefined4 unused);
void  config_write_defaults(void);
undefined4 config_error_exit_code(void);

/** One INI option.  [data] table at 0x102b70, 12 bytes each. */
struct ChoiceEntry { char *name; int value; };
/** Choice option target: the variable, the entry count and the entries.  [data] */
struct Choice { int *var; int count; ChoiceEntry entries[1]; };
struct ConfigOption {
  char *name;
  unsigned char type;   /**< 0 flag, 1 number, 2 choice, 3 path */
  char  pad[3];
  void *target;         /**< variable, choice table or buffer, by type */
};
extern char *g_ini_name;                 /**< 0x102aa8: "sttng.ini" */
extern ConfigOption g_options[18];       /**< 0x102b70 */
extern char g_ini_state;                 /**< 0x189560 */
extern "C" int DAT_00158398;

/** @brief Initialize option entry 13 target pointer to the screen-doubling flag.
 *  @note [asm] DOS VA 0x124fc, 27 bytes. */
void adminmnu_set_dat_102c14(void)
{
  g_options[13].target = &g_screen_double_flag;
}

/** @brief Reads the STTNG.INI option file (creating defaults if missing).
 *  @note [asm] DOS VA 0x12517, 1472 bytes. */
void config_read(void)
{
  char buf[1024];
  char alt[512];
  char info[72];
  FILE *f;
  char *path;

  path = g_ini_name;
  if (runtime_b1595(g_ini_name, info) < 0) {
    char *stexe = runtime_b1739("STEXE");
    if (stexe != 0) {
      path = alt;
      runtime_b0b03(alt, "%s\\%s", stexe, g_ini_name);
    }
  }
  f = runtime_b0d1e(path, "r");
  if (f == 0) {
    config_write_defaults();
    f = runtime_b0d1e(g_ini_name, "r");
    if (f == 0) {
      trace("%s\n", "Can't open config file");
      trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\main\\config.cpp", 0xaf);
      sttng_fatal_error(0, "Can't open config file", config_error_exit_code());
    }
  }
  while (fgets(buf, 0x400, f) != 0) {
    char *p;
    unsigned opt;
    size_t len;

    p = buf;
    while ((bool)isspace(*p)) {
      p++;
    }
    if (*p == ';') continue;
    for (opt = 0; opt < 0x12; ++opt) {
      len = strlen(g_options[opt].name);
      if (runtime_b1809(buf, g_options[opt].name, len) == 0) {
        if (buf[len] != '=') {
          trace("Bad option \"%s\"", g_options[opt].name);
          trace("%s\n", "Can't open config file");
          trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\main\\config.cpp", 0xc5);
          sttng_fatal_error(0, "Can't open config file", config_error_exit_code());
        }
        p = buf + len + 1;
        while ((bool)isspace(*p)) {
          ++p;
        }
        switch (g_options[opt].type) {
        case 0:
          if (runtime_b1809(p, "OFF", 3) == 0) {
            *(char *)g_options[opt].target = 0;
          } else if (runtime_b186c(p, "ON", 2) == 0) {
            *(char *)g_options[opt].target = 1;
          } else if ((bool)isdigit(*p)) {
            *(char *)g_options[opt].target = (char)runtime_b1a03(p, 0, 0);
          } else {
            trace("Bad value \"%s\"", p);
            trace("%s\n", "Can't option value");
            trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\main\\config.cpp", 0xdc);
            sttng_fatal_error(0, "Can't option value", config_error_exit_code());
          }
          break;
        case 1:
          *(int *)g_options[opt].target = runtime_b1a03(p, 0, 0);
          break;
        case 2:
          {
            size_t clen;
            int j;
            int *var;
            int count;
            ChoiceEntry *e;

            e = (ChoiceEntry *)g_options[opt].target;
            count = ((Choice *)e)->count;
            var = ((Choice *)e)->var;
            e++;
            for (j = 0; j < count; ++j) {
              clen = strlen(e[j].name);
              if (runtime_b1809(p, e[j].name, clen) == 0) {
                *var = e[j].value;
                break;
              }
            }
            if (j == count) {
              trace("Bad value \"%s\"", p);
              trace("%s\n", "Bad option value");
              trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\main\\config.cpp", 0xf7);
              sttng_fatal_error(0, "Bad option value", config_error_exit_code());
            }
          }
          break;
        case 3:
          {
            int copied;
            char *dstp;

            dstp = (char *)g_options[opt].target;
            for (copied = 0; copied < 0x8f; ++copied) {
              if ((bool)isspace(*p)) break;
              *dstp++ = *p++;
            }
            if (dstp[-1] != ':' && dstp[-1] != '\\') {
              *dstp++ = '\\';
              *dstp = '\0';
            }
          }
          break;
        }
        break;
      }
    }
    if (opt >= 0x12) {
    }
  }
  newwins_set_resource_path(&g_ini_state);
}

/** @brief Writes a default option file with the current values.
 *  @note [asm] DOS VA 0x12ad7, 893 bytes. */
void config_write_defaults(void)
{
  char text[144];
  unsigned opt;
  char *value;
  FILE *f;

  f = runtime_b0d1e(g_ini_name, "w");
  if (f == 0) {
    trace("%s\n", "Can't open config file");
    trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\main\\config.cpp", 0x129);
    sttng_fatal_error(0, "Can't open config file", config_error_exit_code());
  }
  if (fputs("; Star Trek: The Next Generation, IBM Version.\n", f) == -1) {
    trace("%s\n", "STDIO failure");
    trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\main\\config.cpp", 0x12d);
    sttng_fatal_error(0, "STDIO failure", config_error_exit_code());
  }
  for (opt = 0; opt < 0x12; ++opt) {
    if (runtime_b1af5(f, "%s=", g_options[opt].name) < 0) {
      trace("%s\n", "Can't write config file");
      trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\main\\config.cpp", 0x135);
      sttng_fatal_error(0, "Can't write config file", config_error_exit_code());
    }
    switch (g_options[opt].type) {
    case 0:
      if (*(signed char *)g_options[opt].target == 1) {
        value = "ON";
      } else if (*(signed char *)g_options[opt].target == 0) {
        value = "OFF";
      } else {
        runtime_b0b03(text, "0x%x", (int)*(signed char *)g_options[opt].target);
        value = text;
      }
      break;
    case 1:
      runtime_b0b03(text, "0x%x", *(int *)g_options[opt].target);
      value = text;
      break;
    case 2:
      {
        int j;
        int *var;
        int count;
        ChoiceEntry *e;

        e = (ChoiceEntry *)g_options[opt].target;
        count = ((Choice *)e)->count;
        var = ((Choice *)e)->var;
        e++;
        for (j = 0; j < count; ++j) {
          if (*var == e[j].value) {
            value = e[j].name;
            break;
          }
        }
        if (j == count) {
          runtime_b0b03(text, "0x%x", *var);
          value = text;
        }
      }
      break;
    case 3:
      value = (char *)g_options[opt].target;
      if (*(signed char *)value == 0) {
        value = "";
      }
      break;
    }
    if (runtime_b1af5(f, "%s\n", value) < 0) {
      trace("%s\n", "Can't write config file");
      trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\main\\config.cpp", 0x163);
      sttng_fatal_error(0, "Can't write config file", config_error_exit_code());
    }
  }
  runtime_b0f7e(f);
}

/** @brief Exit code passed to sttng_fatal_error for internal errors (-1).
 *  @note [asm] DOS VA 0x12e60, 29 bytes. */
undefined4 config_error_exit_code(void)
{
  return 0xffffffff;
}

void  result_move_object(int id, int where);
void  diff_record_screen_move(Object *o, int screen);
char  load_world(int world, char reload);
void  sounds_enable_ambient(unsigned char a);

/** @brief Returns to the ship after an away mission (or after game over): restores stunned crew and away team,
 *  unloads temporary sprites/stunned objects, transfers inventory to the ship, and reloads world 0.
 *  @note [asm] DOS VA 0x12e8c, 782 bytes. */
void config_return_to_ship(int world)
{
  int *n;
  Object *o;

  g_vmstate->world = world;
  g_vmstate->flag0 = 0;
  for (n = (int *)g_vmstate->stunnedCrew; n != 0; ) {
    o = (Object *)*n;
    n = (int *)n[2];
    result_move_object((int)o, 0);
  }
  g_vmstate->crewAboard = lists_concat(g_vmstate->crewAboard, g_vmstate->awayTeam);
  g_vmstate->awayTeam = 0;
  for (n = (int *)g_vmstate->crewAboard; n != 0; n = (int *)n[2]) {
    o = (Object *)*n;
    n[1] = 0;
    o->screen = 0xff;
    if (o->sprite != 0) {
      delete (Sprite *)o->sprite;
      o->sprite = 0;
    }
    if (o->phaser != 0) {
      *((char *)o->phaser + 7) = *((char *)o->phaser + 6);
      o->diff_record_phaser();
    }
  }
  for (n = (int *)g_vmstate->lists[L_ORIGINAL_TEAM]; n != 0; n = (int *)n[2]) {
    o = (Object *)*n;
    if (o->sprite != 0) {
      delete (Sprite *)o->sprite;
      o->sprite = 0;
    }
    if (o->phaser != 0) {
      *((char *)o->phaser + 7) = *((char *)o->phaser + 6);
    }
  }
  lists_free(g_vmstate->lists[L_ORIGINAL_TEAM], 0);
  g_vmstate->lists[L_ORIGINAL_TEAM] = 0;
  while (g_vmstate->lists[L_STUNNED] != 0) {
    o = *(Object **)g_vmstate->lists[L_STUNNED];
    g_vmstate->lists[L_STUNNED] = lists_remove(g_vmstate->lists[L_STUNNED], o);
    o->unload();
  }
  g_vmstate->lists[L_STUNNED] = 0;
  for (n = (int *)g_vmstate->lists[L_INVENTORY]; n != 0; n = (int *)n[2]) {
    o = (Object *)*n;
    n[1] = 0;
    if (*(int *)o >> 0x10 != 0) {
      diff_record_screen_move(o, 0xff);
      o->screen = 0xff;
      *(byte *)&o->flags.packed &= 0xbf;
    }
  }
  g_vmstate->lists[L_SHIP_INVENTORY] = lists_concat(g_vmstate->lists[L_SHIP_INVENTORY], g_vmstate->lists[L_INVENTORY]);
  g_vmstate->lists[L_INVENTORY] = 0;
  g_vmstate->world = 0;
  load_world(0, 0);
  sounds_enable_ambient(0);
}
