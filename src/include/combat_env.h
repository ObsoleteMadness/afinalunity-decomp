/** @file combat_env.h  The battle's shared record (g_combat, DOS 0x211380): which ships take part.  Seen through the generic
 *  class Combat's pointer.  Layout from geoload_load_combat_screen (0x95753). [asm] */
#ifndef COMBAT_ENV_H
#define COMBAT_ENV_H
#pragma pack(1)
struct CombatState {
    unsigned ship_count;
    char *newest_ship;         /**< +0x04 the ship created last */
    int unknown_08;
    char *enterprise;          /**< +0x0c the player's ship, also ships[0] */
    char *ships[8];            /**< +0x10 */
    Object *marker_40000;      /**< +0x30 screen object with load flag 0x40000 */
    Object *lead_marker;       /**< +0x34 load flag 0x10000; becomes the team lead */
    Object *marker_20000;      /**< +0x38 load flag 0x20000 */
};
#pragma pack()
#define g_combat (*(CombatState **)&g_Combat_211380)
#endif
