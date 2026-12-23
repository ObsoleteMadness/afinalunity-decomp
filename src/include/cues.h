/** @file cues.h
 *  @brief The audio cues of combat and engineering: the index into g_unit_cues (DOS 0x164c4c).
 *
 *  Each cue is one voice line or sound effect. The quoted words are a speech recogniser's transcript of the
 *  recording the table names, with the proper names corrected; a cue without quotes has no recording on the CD
 *  copy we have, so its name comes from the code that plays it. */
#ifndef TREK_CUES_H
#define TREK_CUES_H

/** One audio cue. */
enum AudioCueId {
    CUE_GREEN_ALERT = 0x00,   /**< "Alert canceled. Condition green." */
    CUE_ALERT_LEVEL_2 = 0x01,   /**< "Alert level 2." */
    CUE_YELLOW_ALERT = 0x02,   /**< "Yellow alert." */
    CUE_ALERT_LEVEL_4 = 0x03,   /**< "Alert Level 4." */
    CUE_GO_TO_RED_ALERT = 0x04,   /**< "Go to Red Alert!" */
    CUE_WORF_HAS_TACTICAL = 0x05,   /**< "Mr. Worf, you have tactical." */
    CUE_LAFORGE_HAS_ENGINEERING = 0x06,   /**< "Mr. La Forge, you have engineering." */
    CUE_WORF_HONORED = 0x07,   /**< "Captain, I am honored." */
    CUE_WORF_YES_SIR = 0x08,   /**< "Yes, sir." */
    CUE_LAFORGE_YES_SIR = 0x09,   /**< "Yes, sir." */
    CUE_FULL_STOP = 0x0a,   /**< "Full stop." */
    CUE_MANUAL_CONTROL = 0x0b,   /**< "Switching to manual control." */
    CUE_STARS_ON = 0x0c,   /**< "Stars displayed." */
    CUE_STARS_OFF = 0x0d,   /**< "Stars not displayed." */
    CUE_ENGAGE_MANEUVER = 0x0e,   /**< "Engage tactical maneuver." */
    CUE_DISENGAGE_MANEUVER = 0x0f,   /**< "Disengage tactical maneuver." */
    CUE_INTERCEPTING = 0x10,   /**< "intercepting the target." */
    CUE_UNDER_ATTACK = 0x11,   /**< "We are under attack." */
    CUE_WE_ARE_HIT_WORF = 0x12,   /**< "We have been hit." */
    CUE_WE_ARE_HIT_LAFORGE = 0x13,   /**< played in turn with CUE_WE_ARE_HIT_WORF; FE0602D1.VAC is not on the CD */
    CUE_UNUSED_14 = 0x14,   /**< empty entry */
    CUE_ENEMY_RAISING_SHIELDS = 0x15,   /**< "They are raising their shields." */
    CUE_OUT_OF_RANGE = 0x16,   /**< "The target is out of range." */
    CUE_ENEMY_SELF_DESTRUCT = 0x17,   /**< "The enemy has engaged its self-destruct sequence." */
    CUE_RAISING_SHIELDS = 0x18,   /**< "Raising shields." */
    CUE_LOWERING_SHIELDS = 0x19,   /**< "Lowering shields." */
    CUE_ENEMY_FIRING = 0x1a,   /**< "Enemy ship is firing." */
    CUE_LOCKING_WEAPONS = 0x1b,   /**< "Locking weapons." */
    CUE_PHASERS_MISSED = 0x1c,   /**< "Our phaser fire missed." */
    CUE_TUBES_EMPTY_LAFORGE = 0x1d,   /**< "Photon tubes empty." */
    CUE_FIRE = 0x1e,   /**< "Fire." */
    CUE_TORPEDO_MISSED = 0x1f,   /**< "Torpedo Fire missed the target." */
    CUE_TUBES_EMPTY = 0x20,   /**< "Photon tubes are empty." */
    CUE_DIRECT_HIT = 0x21,   /**< "Direct Hit." */
    CUE_TORPEDO_AWAY = 0x22,   /**< "Torpedo away." */
    CUE_SPREAD_MAXIMUM = 0x23,   /**< "Torpedo spread maximum." */
    CUE_SPREAD_MINIMUM = 0x24,   /**< "Torpedo spread minimum." */
    CUE_TORPEDO_LOCKED = 0x25,   /**< "Torpedo Locked." */
    CUE_TORPEDO_REACQUIRED = 0x26,   /**< "Torpedo has reacquired the target." */
    CUE_BLAST_RADIUS = 0x27,   /**< "Captain, if we fire now, we will be caught in the blast radius." */
    CUE_OUT_OF_RANGE_2 = 0x28,   /**< "The target is out of range." */
    CUE_PHASER_BANKS_DESTROYED = 0x29,   /**< "All phaser banks are destroyed." */
    CUE_DAMAGE_POWER_GRID = 0x2a,   /**< "Damage to electro-plasma system." */
    CUE_DAMAGE_IMPULSE = 0x2b,   /**< "Damage to main impulse engine." */
    CUE_DAMAGE_WARP_CORE = 0x2c,   /**< "Damage to matter-antimatter reactor." */
    CUE_DAMAGE_LONG_RANGE_SENSORS = 0x2d,   /**< "Damage to the long-range sensor array." */
    CUE_DAMAGE_SENSORS = 0x2e,   /**< "Damage to the sensor array." */
    CUE_DAMAGE_TORPEDO_BAY = 0x2f,   /**< "Damage to Torpedo Bay." */
    CUE_DAMAGE_WARP_ENGINES = 0x30,   /**< "Damage to warp engines." */
    CUE_NO_DAMAGE = 0x31,   /**< "No damage." */
    CUE_SHIELDS_FAILED = 0x32,   /**< "Our shields have failed." */
    CUE_DAMAGE_ALL_DECKS = 0x33,   /**< "Damage reports coming in from all decks." */
    CUE_WE_HAVE_EMERGENCY = 0x34,   /**< "Captain, we've got an emergency here." */
    CUE_WE_HAVE_PROBLEM = 0x35,   /**< "Captain, we've got a problem here." */
    CUE_ENEMY_MAJOR_DAMAGE = 0x36,   /**< "The enemy's ship has sustained major damage." */
    CUE_ENEMY_SHIELDS_FAILING = 0x37,   /**< "Their shields are failing." */
    CUE_SENSED_CHODAK_PROBE = 0x38,   /**< "A Chodak probe is on sensors." */
    CUE_SENSED_CHODAK = 0x39,   /**< "A Chodak ship is on sensors." */
    CUE_SENSED_FERENGI = 0x3a,   /**< "A Ferengi ship is on sensors." */
    CUE_SENSED_GARIDIAN = 0x3b,   /**< "A Garidian ship is on sensors." */
    CUE_SENSED_KLINGON = 0x3c,   /**< "A Klingon bird of prey is on sensors." */
    CUE_SENSED_ROMULAN = 0x3d,   /**< "A Romulan warbird is on sensors." */
    CUE_SHIP_CLOAKING = 0x3e,   /**< "The ship is cloaking." */
    CUE_SHIP_DECLOAKING = 0x3f,   /**< "The ship is decloaking." */
    CUE_TARGETING_CHODAK_DRONE = 0x40,   /**< "Targeting Chodak drone." */
    CUE_TARGETING_CHODAK = 0x41,   /**< "Targeting Chodak ship." */
    CUE_TARGETING_FERENGI = 0x42,   /**< "Targeting Ferengi marauder." */
    CUE_TARGETING_GARIDIAN = 0x43,   /**< "Targeting Garidian Warbird." */
    CUE_TARGETING_KLINGON = 0x44,   /**< "Targeting Klingon bird of prey." */
    CUE_TARGETING_ROMULAN = 0x45,   /**< "Targeting Romulan warbird." */
    CUE_TARGETING_AREA = 0x46,   /**< "Targeting area." */
    CUE_WARNING = 0x47,   /**< "Warning." */
    CUE_REACTORS_CRITICAL = 0x48,   /**< "Reactors Critical." */
    CUE_REACTORS_FAILING = 0x49,   /**< "Reactors failing." */
    CUE_CORE_BREACH_IMMINENT = 0x4a,   /**< "Warp core breach imminent." */
    CUE_CORE_EJECT_30_SECONDS = 0x4b,   /**< "Core ejection in 30 seconds." */
    CUE_CORE_EJECT_STARTING = 0x4c,   /**< "Initiating core ejection sequence." */
    CUE_SAFETY_INTERLOCKS = 0x4d,   /**< "Safety interlocks enabled." */
    CUE_CORE_EJECT_UNDERWAY = 0x4e,   /**< "Core ejection underway." */
    CUE_DESTROYED_CHODAK_PROBE = 0x4f,   /**< "The Chodak probe has been destroyed." */
    CUE_DESTROYED_CHODAK = 0x50,   /**< "The Chodak ship has been destroyed." */
    CUE_DESTROYED_FERENGI = 0x51,   /**< "The Ferengi ship has been destroyed." */
    CUE_DESTROYED_GARIDIAN = 0x52,   /**< "The Garidian ship has been destroyed." */
    CUE_DESTROYED_KLINGON = 0x53,   /**< the table has no recording */
    CUE_DESTROYED_ROMULAN = 0x54,   /**< "The Romulan Warbird has been destroyed." */
    CUE_SELF_DESTRUCT_STARTED = 0x55,   /**< "Auto-destruct sequence initiated." */
    CUE_SELF_DESTRUCT_CANCELLED = 0x56,   /**< "Auto-destruct sequence disengaged." */
    CUE_SELF_DESTRUCT_10 = 0x57,   /**< "10 seconds to auto-destruct." */
    CUE_SELF_DESTRUCT_15 = 0x58,   /**< "15 seconds to auto-destruct." */
    CUE_SELF_DESTRUCT_5 = 0x59,   /**< "Five seconds to auto-destruct." */
    CUE_BEING_HAILED = 0x5a,   /**< "We are being hailed." */
    CUE_NO_RESPONSE = 0x5b,   /**< "There is no response to our hail." */
    CUE_LIFE_SUPPORT_50 = 0x5c,   /**< "Warning, life support system at 50%." */
    CUE_LIFE_SUPPORT_25 = 0x5d,   /**< "Warning, life support system at 25%." */
    CUE_LIFE_SUPPORT_FAILING = 0x5e,   /**< "Warning, life support system failure imminent." */
    CUE_LIFE_SUPPORT_DOWN = 0x5f,   /**< "Life Support System down. Switching to Emergency Life Support System." */
    CUE_SOUND_SHIELDS_UP = 0x60,   /**< sound effect shields.MAC */
    CUE_SOUND_SHIELDS_DOWN = 0x61,   /**< sound effect shieldd.MAC */
    CUE_SOUND_RED_ALERT = 0x62,   /**< sound effect redalert.MAC */
    CUE_FUSION_50 = 0x63,   /**< "Warning, fusion reactor at 50%." */
    CUE_FUSION_25 = 0x64,   /**< "Warning, fusion reactor at 25%." */
    CUE_FUSION_FAILING = 0x65,   /**< "Warning, fusion reactor failure imminent." */
    CUE_FUSION_DOWN = 0x66,   /**< "Fusion reactor down." */
    CUE_WARP_CORE_50 = 0x67,   /**< "Warning, matter-antimatter reactor at 50%." */
    CUE_WARP_CORE_25 = 0x68,   /**< "Warning, MATTER-antimatter reactor at 25%." */
    CUE_WARP_CORE_FAILING = 0x69,   /**< "Warning, matter-antimatter reactor failure imminent." */
    CUE_WARP_CORE_DOWN = 0x6a,   /**< "Matter-antimatter reactor down." */
    CUE_SOUND_BREACH = 0x6b,   /**< sound effect breach.MAC */
    CUE_SOUND_EXPLOSION_0 = 0x6c,   /**< sound effect 0_EXPLO.MAC */
    CUE_SOUND_EXPLOSION_1 = 0x6d,   /**< sound effect 1_EXPLO.MAC */
    CUE_SOUND_EXPLOSION_2 = 0x6e,   /**< sound effect 2_EXPLO.MAC */
    CUE_SOUND_EXPLOSION_3 = 0x6f,   /**< sound effect 3_EXPLO.MAC */
    CUE_SOUND_EXPLOSION_4 = 0x70,   /**< sound effect 4_EXPLO.MAC */
    CUE_GET_US_OUT = 0x71,   /**< "Get us out of here." */
    CUE_CLASS_ROMULAN = 0x72,   /**< spoken for a Romulan target (stars_class_cue); FE040288.VAC is not on the CD */
    CUE_CLASS_FERENGI = 0x73,   /**< for a Ferengi target (stars_class_cue); FE040289.VAC is not on the CD */
    CUE_CLASS_KLINGON = 0x74,   /**< for a Klingon target or the mother ship (stars_class_cue); FE04028A.VAC is not on the CD */
    CUE_CLASS_GARIDIAN = 0x75,   /**< for a Garidian target (stars_class_cue); FE04028B.VAC is not on the CD */
    CUE_CLASS_CHODAK = 0x76,   /**< for a Chodak target (stars_class_cue); FE04028C.VAC is not on the CD */
    CUE_UNHEARD_77 = 0x77,   /**< FE0202c1.VAC is not on the CD; never played by number */
    CUE_UNHEARD_78 = 0x78,   /**< FE04029f.VAC is not on the CD; never played by number */
    CUE_ENEMY_LOWERING_SHIELDS = 0x79,   /**< "Target lowering shield." */
    CUE_ENEMY_SHIELDS_FAILING_2 = 0x7a,   /**< "Their shields are failing." */
    CUE_UNHEARD_7B = 0x7b,   /**< FE040266.VAC is not on the CD; never played by number */
    CUE_UNHEARD_7C = 0x7c,   /**< FE0602DD.VAC is not on the CD; never played by number */
    CUE_UNHEARD_7D = 0x7d,   /**< FE0602DF.VAC is not on the CD; never played by number */
    CUE_SHIELDS_HOLDING = 0x7e,   /**< "the shields are holding." */
    CUE_VESSEL_SENSED = 0x7f,   /**< "Sensors are picking up a vessel." */
    CUE_ENEMY_SELF_DESTRUCT_2 = 0x80,   /**< "The enemy has engaged its self-destruct sequence." */
    CUE_SOUND_WARNING_C = 0x81,   /**< sound effect WARNINGC.MAC */
    CUE_NOT_ENOUGH_POWER = 0x82,   /**< "We don't have enough power." */
    CUE_LAST = 0x83   /**< empty entry */
};

#endif
