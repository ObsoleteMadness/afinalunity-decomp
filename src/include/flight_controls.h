#ifndef TREK_FLIGHT_CONTROLS_H
#define TREK_FLIGHT_CONTROLS_H

/** Steering, throttle and keyboard repeat state stored in the player ship. */
struct FlightControlState {
  unsigned reserved_00;
  float axes[3];                 /**< Yaw, pitch and roll input. */
  float throttle;
  unsigned brake_requested;
  unsigned reserved_18;
  unsigned previous_command;
  unsigned last_command_tick;
  unsigned last_pitch_tick;
  unsigned last_yaw_tick;
  unsigned last_roll_tick;
};

void space_flight_keys(FlightControlState *controls);

#endif
