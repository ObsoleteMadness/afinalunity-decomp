/** @file aststruc.cpp
 *  @brief astro\aststruc.cpp: small structures of the starmap code (two-short points, zero defaults) and their static initialisation.
 *
 *  DOS STTNG.OVL 0x522e0-0x52454.  The Mac build has no separate copy of these: the compiler folded the zero stubs into their callers
 *  and the static initialiser into its start-up code.  [dec] read in the DOS decompile and disassembly (the stubs are 29-byte
 *  `xor eax,eax` frames, bytes 53 56 57 55 89 e5 81 ec 04 00 00 00 c7 45 fc 00 00 00 00 8b 45 fc ...). */

#include "platform.h"
#include "types.h"
#include "classes.h"

bool mem_free(void *ptr, char *file, int line);   /**< 0x27714 */

/** @brief A two-short point; astro uses it for map coordinates (get x / get y are 0x42e30 / 0x42e10). */

#include "screen_point.h"
ScreenPoint *screen_point_init(ScreenPoint *point);   /**< DOS 0x42e6c: the constructor ScreenPoint::ScreenPoint(), called by address */

/** The centre of the star map grid on the screen, constructed at start-up; astgrid.cpp uses it. */
extern ScreenPoint g_astgrid_screen_center;  /**< DOS 0x2107b0 */

/** @brief Frees the buffer a starmap structure owns, and returns the structure.
 *  @param s  first word is the pointer to free; may be 0.
 *  @note DOS VA 0x522e0, 60 bytes. The second argument is the destructor's "delete this" flag; it is unused. */
void **aststruc_free_buffer(void **s, int /*delete_flag*/)
{
    if (*s != 0)
        mem_free(*s, "..\\astro\\aststruc.cpp", 0x177);
    return s;
}

/** @brief Identity helper returning its pointer argument unchanged.
 *  @param ptr  pointer to return.
 *  @note [asm] DOS VA 0x52338, 28 bytes. Referenced by astromap_near.cpp. */
void *aststruc_return_first_pointer(void *ptr) { return ptr; }

/** @brief Second identity helper returning its pointer argument unchanged.
 *  @param ptr  pointer to return.
 *  @note [asm] DOS VA 0x52354, 28 bytes. Referenced by astromap_near.cpp. */
void *aststruc_return_second_pointer(void *ptr) { return ptr; }

/** @name Zero defaults
 *  Six functions that return 0.  51ad4 calls them as the default (x, y, z) of two triples: 0x523d0/0x523f0/0x52410 for the first and
 *  0x52370/0x52390/0x523b0 for the second.  In the original source these were inline default-value accessors of a vector type.
 *  @{ */
/** @brief Zero default, second triple, component 0. @note DOS VA 0x52370, 29 bytes. */
int aststruc_second_default_x(void) { return 0; }
/** @brief Zero default, second triple, component 1. @note DOS VA 0x52390, 29 bytes. */
int aststruc_second_default_y(void) { return 0; }
/** @brief Zero default, second triple, component 2. @note DOS VA 0x523b0, 29 bytes. */
int aststruc_second_default_z(void) { return 0; }
/** @brief Zero default, first triple, component 0. @note DOS VA 0x523d0, 29 bytes. */
int aststruc_first_default_x(void) { return 0; }
/** @brief Zero default, first triple, component 1. @note DOS VA 0x523f0, 29 bytes. */
int aststruc_first_default_y(void) { return 0; }
/** @brief Zero default, first triple, component 2. @note DOS VA 0x52410, 29 bytes. */
int aststruc_first_default_z(void) { return 0; }
/** @} */

/** @brief Static initialiser: constructs the global point (both coordinates 0).
 *  @note DOS VA 0x52430, 36 bytes. Called once from the start-up table (data fixup at 0x189486). */
void aststruc_static_init(void)
{
    ScreenPoint *self = screen_point_init(&g_astgrid_screen_center);   /* the original keeps the returned pointer in a local */
    self;
}
