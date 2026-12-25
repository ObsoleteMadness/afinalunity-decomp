#ifndef TREK_FLIGHT_CONTROLS_H
#define TREK_FLIGHT_CONTROLS_H
#include "vec3f.h"

/** The keys that fly the ship, as key_to_binding_slot numbers them. */
enum FlightKey {
    FLIGHT_PITCH_DOWN = 0, FLIGHT_PITCH_UP = 1, FLIGHT_ROLL_LEFT = 2, FLIGHT_ROLL_RIGHT = 3, FLIGHT_YAW_LEFT = 4, FLIGHT_YAW_RIGHT = 5,
    FLIGHT_FASTER = 6, FLIGHT_SLOWER = 7, FLIGHT_STOP = 8, FLIGHT_PHASERS = 9, FLIGHT_TORPEDO = 10,
    FLIGHT_FULL_VIEW = 11, FLIGHT_NEXT_CAMERA = 12, FLIGHT_NEXT_TARGET = 13, FLIGHT_GRID_ZOOM_IN = 14, FLIGHT_GRID_ZOOM_OUT = 15
};

/** ShipSteering::decay_mode. */
enum { THROTTLE_DECAY_SLOW = 1, THROTTLE_DECAY_FAST = 2 };

/** Steering, throttle and keyboard repeat state stored in the player ship. */
struct FlightControlState {
  unsigned untouched_at_start;   /**< +0x00 */
  TurnRates axes;                /**< Yaw, pitch and roll input. */
  float throttle;
  unsigned brake_requested;
  unsigned unused_zero;
  unsigned previous_command;
  unsigned last_command_tick;
  unsigned last_pitch_tick;
  unsigned last_yaw_tick;
  unsigned last_roll_tick;
};

void space_flight_keys(FlightControlState *controls);

#endif
