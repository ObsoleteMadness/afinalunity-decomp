/** @file config.cpp
 *  @brief main\config.cpp: reading and writing STTNG.INI (the option table), and the return from an away mission to the ship.
 *
 *  DOS STTNG.OVL 0x12517-0x13199.  The option table (18 entries of {name, type, target}) maps INI keys such as `Audio` to game variables.
 *  Types: 0 = on/off flag (or a number), 1 = number (hex accepted), 2 = choice from a name/value list, 3 = path string.  A missing INI file
 *  is created with the current values.  Logic identical on DOS and Mac; no platform code here (file I/O is stdio). */

#include "fatal.h"
#include "codes.h"
#include "platform.h"
#include "lists.h"
#include "types.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "trace.h"
#include "object.h"
#include "sprite.h"
#include "object_codes.h"
#define OPTION_COUNT 18                 /**< the options that a configuration file can set */

/** Screen-doubling option flag; the target pointer of g_options[13] in the INI table. [dec] (DOS 0x158398) */

extern "C" {
char *fgets(char *s, int n, FILE *f);
}
int   crt_stat(const char *path, void *info);              /* stat-like: <0 if the file does not exist */
char *crt_getenv(const char *name);                          /* getenv */
int   crt_sprintf(char *dst, const char *fmt, ...);           /* sprintf */
FILE *crt_fopen(const char *path, const char *mode);        /* fopen */
int   crt_strnicmp(const char *a, const char *b, unsigned n);  /* strnicmp */
int   crt_strncmp(const char *a, const char *b, unsigned n);  /* strnicmp, second spelling */
int   crt_strtol(const char *s, char **end, int radix);      /* strtol */
int   crt_fprintf(FILE *f, const char *fmt, ...);             /* fprintf */
void  crt_fclose(FILE *f);                                   /* fclose */
void newwins_set_resource_path(char *path);
void  sttng_fatal_error(int code, char *message, int unused);
void  config_write_defaults(void);
int config_error_exit_code(void);

/** One INI option.  [data] table at 0x102b70, 12 bytes each. */
struct ChoiceEntry { char *name; int value; };
/** Choice option target: the variable, the entry count and the entries.  [data] */
struct Choice { int *var; int count; ChoiceEntry entries[1]; };
struct ConfigOption {
  char *name;
  unsigned char type;   /**< 0 flag, 1 number, 2 choice, 3 path */
  char  pad[3];
  union {               /**< by type */
    void *target;
    signed char *flag;
    int *number;
    Choice *choice;
    char *path;
  };
};
extern char *g_ini_name;                 /**< 0x102aa8: "sttng.ini" */
extern ConfigOption g_options[OPTION_COUNT];       /**< 0x102b70 */
extern char g_install_path[];                 /**< 0x189560 */
extern "C" int g_screen_double_flag;  /**< DOS 0x158398 */

/** @brief Initialize option entry 13 target pointer to the screen-doubling flag.
 *  @note [asm] DOS VA 0x124fc, 27 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
void adminmnu_bind_doubling_option(void)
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
  if (crt_stat(g_ini_name, info) < 0) {
    char *stexe = crt_getenv("STEXE");
    if (stexe != 0) {
      path = alt;
      crt_sprintf(alt, "%s\\%s", stexe, g_ini_name);
    }
  }
  f = crt_fopen(path, "r");
  if (f == 0) {
    config_write_defaults();
    f = crt_fopen(g_ini_name, "r");
    if (f == 0) {
      FATAL_ERROR("Can't open config file", "..\\main\\config.cpp", 0xaf);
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
    for (opt = 0; opt < OPTION_COUNT; ++opt) {
      len = strlen(g_options[opt].name);
      if (crt_strnicmp(buf, g_options[opt].name, len) == 0) {
        if (buf[len] != '=') {
          trace("Bad option \"%s\"", g_options[opt].name);
          FATAL_ERROR("Can't open config file", "..\\main\\config.cpp", 0xc5);
        }
        p = buf + len + 1;
        while ((bool)isspace(*p)) {
          ++p;
        }
        switch (g_options[opt].type) {
        case CONFIG_FLAG:
          if (crt_strnicmp(p, "OFF", 3) == 0) {
            *g_options[opt].flag = 0;
          } else if (crt_strncmp(p, "ON", 2) == 0) {
            *g_options[opt].flag = 1;
          } else if ((bool)isdigit(*p)) {
            *g_options[opt].flag = crt_strtol(p, 0, 0);
          } else {
            trace("Bad value \"%s\"", p);
            FATAL_ERROR("Can't option value", "..\\main\\config.cpp", 0xdc);
          }
          break;
        case CONFIG_NUMBER:
          *g_options[opt].number = crt_strtol(p, 0, 0);
          break;
        case CONFIG_CHOICE:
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
              if (crt_strnicmp(p, e[j].name, clen) == 0) {
                *var = e[j].value;
                break;
              }
            }
            if (j == count) {
              trace("Bad value \"%s\"", p);
              FATAL_ERROR("Bad option value", "..\\main\\config.cpp", 0xf7);
            }
          }
          break;
        case CONFIG_PATH:
          {
            int copied;
            char *dstp;

            dstp = g_options[opt].path;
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
    if (opt >= OPTION_COUNT) {
    }
  }
  newwins_set_resource_path(g_install_path);
}

/** @brief Writes a default option file with the current values.
 *  @note [asm] DOS VA 0x12ad7, 893 bytes. */
void config_write_defaults(void)
{
  char text[144];
  unsigned opt;
  char *value;
  FILE *f;

  f = crt_fopen(g_ini_name, "w");
  if (f == 0) {
    FATAL_ERROR("Can't open config file", "..\\main\\config.cpp", 0x129);
  }
  if (fputs("; Star Trek: The Next Generation, IBM Version.\n", f) == -1) {
    FATAL_ERROR("STDIO failure", "..\\main\\config.cpp", 0x12d);
  }
  for (opt = 0; opt < OPTION_COUNT; ++opt) {
    if (crt_fprintf(f, "%s=", g_options[opt].name) < 0) {
      FATAL_ERROR("Can't write config file", "..\\main\\config.cpp", 0x135);
    }
    switch (g_options[opt].type) {
    case CONFIG_FLAG:
      if (*g_options[opt].flag == 1) {
        value = "ON";
      } else if (*g_options[opt].flag == 0) {
        value = "OFF";
      } else {
        crt_sprintf(text, "0x%x", (int)*g_options[opt].flag);
        value = text;
      }
      break;
    case CONFIG_NUMBER:
      crt_sprintf(text, "0x%x", *g_options[opt].number);
      value = text;
      break;
    case CONFIG_CHOICE:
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
          crt_sprintf(text, "0x%x", *var);
          value = text;
        }
      }
      break;
    case CONFIG_PATH:
      value = g_options[opt].path;
      if (*(signed char *)value == 0) {
        value = "";
      }
      break;
    }
    if (crt_fprintf(f, "%s\n", value) < 0) {
      FATAL_ERROR("Can't write config file", "..\\main\\config.cpp", 0x163);
    }
  }
  crt_fclose(f);
}

/** @brief Exit code passed to sttng_fatal_error for internal errors (-1).
 *  @note [asm] DOS VA 0x12e60, 29 bytes. */
int config_error_exit_code(void)
{
  return -1;
}

char  load_world(int world, char reload);
void  sounds_enable_ambient(unsigned char a);

/** @brief Returns to the ship after an away mission (or after game over): restores stunned crew and away team,
 *  unloads temporary sprites/stunned objects, transfers inventory to the ship, and reloads world 0.
 *  @note [asm] DOS VA 0x12e8c, 782 bytes. */
void config_return_to_ship(int world)
{
  ListNode *n;
  Object *o;

  g_vmstate->world = world;
  g_vmstate->flag0 = 0;
  for (n = g_vmstate->stunnedCrew; n != 0; ) {
    o = (Object *)n->data;
    n = n->next;
    o->move_with_result(0);
  }
  g_vmstate->crewAboard = lists_concat(g_vmstate->crewAboard, g_vmstate->awayTeam);
  g_vmstate->awayTeam = 0;
  for (n = g_vmstate->crewAboard; n != 0; n = n->next) {
    o = (Object *)n->data;
    n->extra = 0;
    o->screen = NO_SCREEN;
    if (o->sprite != 0) {
      delete o->sprite;
      o->sprite = 0;
    }
    if (o->phaser != 0) {
      o->phaser->health = o->phaser->max_health;
      o->diff_record_phaser();
    }
  }
  for (n = g_vmstate->lists[L_ORIGINAL_TEAM]; n != 0; n = n->next) {
    o = (Object *)n->data;
    if (o->sprite != 0) {
      delete o->sprite;
      o->sprite = 0;
    }
    if (o->phaser != 0) {
      o->phaser->health = o->phaser->max_health;
    }
  }
  lists_free(g_vmstate->lists[L_ORIGINAL_TEAM], 0);
  g_vmstate->lists[L_ORIGINAL_TEAM] = 0;
  while (g_vmstate->lists[L_STUNNED] != 0) {
    o = (Object *)g_vmstate->lists[L_STUNNED]->data;
    g_vmstate->lists[L_STUNNED] = lists_remove(g_vmstate->lists[L_STUNNED], o);
    o->unload();
  }
  g_vmstate->lists[L_STUNNED] = 0;
  for (n = g_vmstate->lists[L_INVENTORY]; n != 0; n = n->next) {
    o = (Object *)n->data;
    n->extra = 0;
    if (o->id >> 0x10 != 0) {
      o->diff_record_screen_move(0xff);
      o->screen = NO_SCREEN;
      o->flags.packed &= ~OBJ_CARRIED;
    }
  }
  g_vmstate->lists[L_SHIP_INVENTORY] = lists_concat(g_vmstate->lists[L_SHIP_INVENTORY], g_vmstate->lists[L_INVENTORY]);
  g_vmstate->lists[L_INVENTORY] = 0;
  g_vmstate->world = 0;
  load_world(0, 0);
  sounds_enable_ambient(0);
}
