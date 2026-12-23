/** @file game_variables.cpp
 *  @brief The game's globals for the builds other than MS-DOS, and where the original program keeps their first values.
 *  Written by tools/src/game_data.py from the declarations in trek/ and the map of the DOS build: do not edit.  See game_data.h. */
#if defined(PLATFORM_SDL)
#include "game_data.h"

/** Storage for `bytes` of plain data and `pointers`. */
#define STORAGE(name, bytes, pointers) alignas(16) char name[(bytes) + (pointers) * sizeof(void *)]

STORAGE(g_transporter_empty_title, 1, 0);
STORAGE(debris_inherited_speed, 4, 0);
STORAGE(g_fixed24_scale, 4, 0);
STORAGE(g_ctype_table, 476, 0);
STORAGE(g_lights_running, 4, 0);
STORAGE(g_save_sections, 36, 9);
STORAGE(g_ini_name, 0, 1);
STORAGE(g_sound_port, 4, 0);
STORAGE(g_sound_irq, 4, 0);
STORAGE(g_sound_dma, 4, 0);
STORAGE(g_video_mode, 4, 0);
STORAGE(g_speech_text_enabled, 1, 0);
STORAGE(g_music_volume, 4, 0);
STORAGE(g_sound_volume, 4, 0);
STORAGE(sound_driver_choices, 48, 12);
STORAGE(sound_rate_choices, 36, 9);
STORAGE(g_options, 72, 36);
STORAGE(g_credits_ramp_colours, 24, 0);
STORAGE(g_movie_palette_data, 1, 0);
STORAGE(g_movie_static_obj, 1, 0);
STORAGE(g_movie_inited, 4, 0);
STORAGE(g_choice_position, 4, 0);
STORAGE(g_bubble_position, 4, 0);
STORAGE(g_window_theme_default, 24, 0);
STORAGE(g_popup_theme, 24, 0);
STORAGE(g_scrolling_text_theme, 24, 0);
STORAGE(g_stand_in_sprite, 0, 1);
STORAGE(g_stand_in_speaker, 4, 0);
STORAGE(g_scroll_area, 8, 0);
STORAGE(g_scroll_buttons, 4, 0);
STORAGE(g_bg_handle, 4, 0);
STORAGE(g_bg_ticks_per_2k, 4, 0);
STORAGE(g_pan_enabled, 4, 0);
STORAGE(g_next_pan, 4, 0);
STORAGE(g_sound_cues, 240, 60);
STORAGE(g_text_moon_name_prefix, 0, 1);
STORAGE(g_text_moon_name_middle, 0, 1);
STORAGE(g_text_moon_name_suffix, 0, 1);
STORAGE(g_text_gravity_radiation_subspace, 0, 1);
STORAGE(g_text_distortion_danger_avoid, 0, 1);
STORAGE(g_text_reduced_sensor_range_hull_ero, 0, 1);
STORAGE(g_text_danger_use_caution_possibl, 0, 1);
STORAGE(g_text_damage_in_high_gradient_areas, 0, 1);
STORAGE(g_text_subspace_distortion_danger, 0, 1);
STORAGE(g_text_drive_with_care, 0, 1);
STORAGE(g_text_stress_possible_coil_failure, 0, 1);
STORAGE(g_text_extreme_radiation_subspace, 0, 1);
STORAGE(g_text_nebula_danger_avoid, 0, 1);
STORAGE(g_text_known_zone_of_influence, 0, 1);
STORAGE(g_text_light_year, 0, 1);
STORAGE(g_text_light_years, 0, 1);
STORAGE(g_text_this_is_a_class, 0, 1);
STORAGE(g_text_white_dwarf, 0, 1);
STORAGE(g_text_star, 0, 1);
STORAGE(g_text_with_an_absolute_magnitude_of, 0, 1);
STORAGE(g_text_it_belongs_to_a_binary_star_syst, 0, 1);
STORAGE(g_text_sister_star, 0, 1);
STORAGE(g_text_of_absolute_magnitude, 0, 1);
STORAGE(g_text_this_star_is_currently_unscanned, 0, 1);
STORAGE(g_text_it_possesses_no_planets, 0, 1);
STORAGE(g_text_it_possesses_1_planet, 0, 1);
STORAGE(g_text_planets, 0, 1);
STORAGE(g_text_which_is_known_to_be_uninhabited, 0, 1);
STORAGE(g_text_which_is_known_to_be_inhabited, 0, 1);
STORAGE(g_text_none, 0, 1);
STORAGE(g_text_both, 0, 1);
STORAGE(g_text_all, 0, 1);
STORAGE(g_text_of_which_is_known_to_be_inhabite, 0, 1);
STORAGE(g_text_of_which_are_known_to_be_inhabit, 0, 1);
STORAGE(g_text_orbits_this_system, 0, 1);
STORAGE(g_text_this_star_system_has_an_asteroid, 0, 1);
STORAGE(g_text_moon_is_a_class, 0, 1);
STORAGE(g_text_moon, 0, 1);
STORAGE(g_text_this_is_a_federation, 0, 1);
STORAGE(g_text_status_fully_operational, 0, 1);
STORAGE(g_text_current_status_of_this_unit_is, 0, 1);
STORAGE(g_text_fully_operational, 0, 1);
STORAGE(g_text_operational_awaiting_resupply, 0, 1);
STORAGE(g_text_partially_operational, 0, 1);
STORAGE(g_text_non_operational, 0, 1);
STORAGE(g_text_unknown_contact_lost, 0, 1);
STORAGE(g_text_stardate_46254_5, 0, 1);
STORAGE(g_text_it_possesses, 0, 1);
STORAGE(g_text_neither, 0, 1);
STORAGE(g_text_relay_destroyed_by_romulan_fleet, 0, 1);
STORAGE(g_text_outpost_destroyed_by_romulan_fle, 0, 1);
STORAGE(g_text_outpost_destroyed_by_aliens, 0, 1);
STORAGE(g_mono_saved_attr, 1, 0);
STORAGE(g_key_command, 4, 0);
STORAGE(g_keypad_codes, 76, 0);
STORAGE(g_cheat_word, 32, 0);
STORAGE(g_cheat_match_index, 4, 0);
STORAGE(g_cheat_list, 0, 15);
STORAGE(g_mono_mouse, 0, 1);
STORAGE(g_mono_attr, 1, 0);
STORAGE(g_double_frame, 18, 0);
STORAGE(g_single_frame, 18, 0);
STORAGE(g_type_sizes, 288, 0);
STORAGE(g_window_template, 36, 9);
STORAGE(g_field_template, 804, 201);
STORAGE(g_text_object_struct, 3024, 756);
STORAGE(g_current_font, 0, 1);
STORAGE(g_font_table, 0, 10);
STORAGE(g_screen_width, 4, 0);
STORAGE(g_screen_height, 4, 0);
STORAGE(g_frame_buffer, 0, 1);
STORAGE(g_screen_row_table, 4096, 0);
STORAGE(g_vesa_banks_per_window, 0, 1);
STORAGE(g_display_busy, 4, 0);
STORAGE(g_palette_fade, 4, 0);
STORAGE(g_mouse_x, 4, 0);
STORAGE(g_mouse_y, 4, 0);
STORAGE(g_mouse_buttons, 4, 0);
STORAGE(g_screen_double_flag, 4, 0);
STORAGE(g_cursor_width, 4, 0);
STORAGE(g_cursor_height, 4, 0);
STORAGE(g_cursor_hotspot_x, 4, 0);
STORAGE(g_cursor_hotspot_y, 4, 0);
STORAGE(g_cursor_shape, 0, 1);
STORAGE(g_cursor_default_image, 1, 0);
STORAGE(g_game_clock, 4, 0);
STORAGE(g_health_row_empty, 12, 0);
STORAGE(g_health_row_ok, 12, 0);
STORAGE(g_health_row_stunned, 12, 0);
STORAGE(g_away_contact_answers, 0, 3);
STORAGE(g_facing_steps, 64, 0);
STORAGE(g_away_locked_cursor, 4, 0);
STORAGE(g_away_hover_id, 4, 0);
STORAGE(g_away_verb_names, 0, 4);
STORAGE(g_arrival_music, 56, 7);
STORAGE(g_advice_speakers, 40, 10);
STORAGE(g_cursor_images, 96, 12);
STORAGE(g_tricord_static_obj, 1, 0);
STORAGE(g_tricord_beam_constructed, 4, 0);
STORAGE(g_phaser_muzzle_offsets, 1, 0);
STORAGE(g_phasanim_static_obj, 1, 0);
STORAGE(g_static_init_stage, 4, 0);
STORAGE(g_tab_on_images, 12, 0);
STORAGE(g_tab_off_images, 24, 0);
STORAGE(g_text_stars, 0, 1);
STORAGE(g_text_grid, 0, 1);
STORAGE(g_text_federation, 0, 1);
STORAGE(g_text_romulan, 0, 1);
STORAGE(g_text_neutral, 0, 1);
STORAGE(g_text_nebula, 0, 1);
STORAGE(g_text_nonaligned, 0, 1);
STORAGE(g_text_inhabited, 0, 1);
STORAGE(g_text_starbases, 0, 1);
STORAGE(g_text_accessing_astrogation_charts, 0, 1);
STORAGE(g_text_no_planets, 0, 1);
STORAGE(g_text_updating_records_per_sensor_log, 0, 1);
STORAGE(g_text_unscanned_star_system, 0, 1);
STORAGE(g_text_sector_aligned_with_federation, 0, 1);
STORAGE(g_text_sector_aligned_with_romulans, 0, 1);
STORAGE(g_text_this_sector_is_nonaligned, 0, 1);
STORAGE(g_text_sector_in_z_tarnis_nebula, 0, 1);
STORAGE(g_text_this_sector_is_in_the_neutral_zo, 0, 1);
STORAGE(g_voice_systems_shown, 0, 1);
STORAGE(g_voice_systems_hidden, 0, 1);
STORAGE(g_voice_grid_shown, 0, 1);
STORAGE(g_voice_grid_hidden, 0, 1);
STORAGE(g_voice_allegiance_filter_lines, 0, 1);
STORAGE(g_voice_inhabited_shown, 0, 1);
STORAGE(g_voice_inhabited_hidden, 0, 1);
STORAGE(g_voice_starbases_shown, 0, 1);
STORAGE(g_voice_starbases_hidden, 0, 1);
STORAGE(g_voice_quasaroid_selected, 0, 1);
STORAGE(g_voice_subspace_vortex_selected, 0, 1);
STORAGE(g_voice_ion_storm_selected, 0, 1);
STORAGE(g_voice_black_hole_selected, 0, 1);
STORAGE(g_voice_sector_alignment_lines, 0, 6);
STORAGE(g_voice_max_warp_selected, 0, 1);
STORAGE(g_voice_engaging, 0, 1);
STORAGE(g_voice_too_far_for_impulse, 0, 1);
STORAGE(g_voice_quasaroid, 0, 1);
STORAGE(g_voice_subspace_vortex, 0, 1);
STORAGE(g_voice_ion_storm, 0, 1);
STORAGE(g_voice_black_hole, 0, 1);
STORAGE(g_voice_too_far_warp_unavailable, 0, 1);
STORAGE(g_voice_max_warp_unavailable, 0, 1);
STORAGE(g_text_gas_supergiant_planet_within_its, 0, 16);
STORAGE(g_warp_movies, 0, 5);
STORAGE(g_departure_movie, 1, 0);
STORAGE(g_astro_map_clip, 16, 0);
STORAGE(g_allegiance_colours, 10, 0);
STORAGE(g_star_pictures, 28, 0);
STORAGE(g_planet_sizes, 64, 0);
STORAGE(g_known_places, 368, 0);
STORAGE(g_panel_rects, 80, 0);
STORAGE(g_speed_delay, 4, 0);
STORAGE(g_astro_cursor_cube_points, 12, 0);
STORAGE(g_astro_distance_line_points, 12, 0);
STORAGE(g_astro_course_line_points, 12, 0);
STORAGE(g_astro_space_map_points, 12, 0);
STORAGE(g_remark_allegiances, 32, 0);
STORAGE(g_remarks_neutral_zone, 10, 0);
STORAGE(g_remarks_romulan_space, 8, 0);
STORAGE(g_remarks_romulan_invasion, 8, 0);
STORAGE(g_remarks_nebula, 12, 0);
STORAGE(g_remarks_federation, 6, 0);
STORAGE(g_story_bodies, 20, 0);
STORAGE(astromap_star_radii, 28, 0);
STORAGE(astromap_body_radii, 64, 0);
STORAGE(g_computer_view_clip, 16, 0);
STORAGE(g_computer_entry_ids, 144, 0);
STORAGE(g_computer_reading_table, 420, 0);
STORAGE(g_voice_computer_damaged, 0, 1);
STORAGE(g_voice_computer_offline, 0, 1);
STORAGE(g_voice_computer_impaired, 0, 1);
STORAGE(g_voice_computer_ready, 0, 1);
STORAGE(encounter_required_radius, 140, 0);
STORAGE(g_fractal_random_range, 4, 0);
STORAGE(g_fractal_scale, 4, 0);
STORAGE(g_planet_palettes, 0, 8);
STORAGE(g_planet_classes, 5120, 0);
STORAGE(g_terrain_flat_height, 4, 0);
STORAGE(g_quarter_sine, 16388, 0);
STORAGE(g_planet_budget, 1, 0);
STORAGE(g_planet_numerals, 50, 0);
STORAGE(g_moon_letters, 10, 0);
STORAGE(g_orbit_distances, 34, 0);
STORAGE(g_body_encounters, 0, 5);
STORAGE(tbl_binary_star_mag, 140, 0);
STORAGE(g_damage_voice_files, 0, 14);
STORAGE(g_damage_chances, 56, 0);
STORAGE(g_sector_music, 1024, 0);
STORAGE(g_bridge_music_state, 4, 0);
STORAGE(g_bridge_music_cur, 4, 0);
STORAGE(g_bridge_hotspots, 308, 22);
STORAGE(g_bridge_crew_sprites, 80, 10);
STORAGE(g_bridge_door_menu, 12, 3);
STORAGE(g_bridge_view_animation, 4, 0);
STORAGE(g_energize_dissolve_masks, 112, 0);
STORAGE(beam_overlay_names, 0, 2);
STORAGE(beam_samples, 0, 4);
STORAGE(g_warp_fuel_table, 360, 0);
STORAGE(g_impulse_distance_table, 36, 0);
STORAGE(g_whole_warp_power_rates, 36, 0);
STORAGE(g_warp9_warp_power_rates, 16, 0);
STORAGE(g_whole_warp_impulse_power_rates, 36, 0);
STORAGE(g_warp9_impulse_power_rates, 20, 0);
STORAGE(g_impulse_speed_power_rates, 20, 0);
STORAGE(g_low_warp_delay_hours, 16, 0);
STORAGE(g_high_warp_delay_units, 20, 0);
STORAGE(g_transp_pads, 112, 4);
STORAGE(g_pad_enter_path, 96, 0);
STORAGE(g_pad_exit_path, 64, 0);
STORAGE(g_mission_parties, 160, 8);
STORAGE(g_transporter_crew_voice_ids, 36, 0);
STORAGE(g_transporter_row_y, 24, 0);
STORAGE(g_transporter_item_x, 20, 0);
STORAGE(g_transporter_hit_left, 4, 0);
STORAGE(g_transporter_hit_right, 16, 0);
STORAGE(g_transporter_slot_pos_table, 36, 0);
STORAGE(g_transp_sounds, 4, 2);
STORAGE(g_transporter_open_sfx, 0, 1);
STORAGE(g_transporter_close_sfx, 0, 1);
STORAGE(g_transporter_slider_sound, 0, 1);
STORAGE(g_transporter_anim_state, 4, 0);
STORAGE(g_transp_list_mode, 4, 0);
STORAGE(g_transporter_picked_row, 4, 0);
STORAGE(g_transporter_enabled, 4, 0);
STORAGE(g_text_picard_spt, 0, 9);
STORAGE(g_transporter_door_menu, 12, 3);
STORAGE(g_last_difficulty_mech, 4, 0);
STORAGE(g_unit_gauges, 2800, 140);
STORAGE(g_engineering_image_buttons, 168, 6);
STORAGE(g_engineering_mode_switches, 88, 4);
STORAGE(g_engineering_rect_controls, 944, 59);
STORAGE(g_engineering_labels, 312, 13);
STORAGE(g_engineering_panel_buttons, 280, 10);
STORAGE(g_engineering_hotspots, 304, 0);
STORAGE(g_scanner_channel, 4, 0);
STORAGE(enterprise_unit_defaults, 5460, 0);
STORAGE(other_ship_unit_defaults, 3120, 0);
STORAGE(g_shield_unit_order, 32, 0);
STORAGE(g_light_saved_index, 4, 0);
STORAGE(g_gl_drawn_power_used, 4, 0);
STORAGE(g_gl_drawn_power_available, 4, 0);
STORAGE(g_gl_drawn_repair_power, 4, 0);
STORAGE(g_life_support_last, 4, 0);
STORAGE(g_last_unit_audio_slot, 4, 0);
STORAGE(g_unit_audio_slots, 36, 6);
STORAGE(g_unit_speaker_volumes, 44, 0);
STORAGE(g_unit_cues, 1584, 264);
STORAGE(display_status_bands, 0, 11);
STORAGE(g_ai_reserve_units, 32, 0);
STORAGE(g_ai_secondary_units, 36, 0);
STORAGE(g_ai_tertiary_units, 24, 0);
STORAGE(g_ai_weapon_units, 24, 0);
STORAGE(g_ai_sensor_phaser_units, 20, 0);
STORAGE(g_ai_auxiliary_units, 16, 0);
STORAGE(g_ai_shield_units, 48, 0);
STORAGE(g_ai_side_impulse_units, 16, 0);
STORAGE(g_ai_computer_warp_units, 16, 0);
STORAGE(g_ai_all_units, 132, 0);
STORAGE(ship_debris_prefixes, 0, 13);
STORAGE(g_text_boom_spr, 0, 184);
STORAGE(tactic_keyword_names, 1104, 0);
STORAGE(tactic_relation_names, 168, 0);
STORAGE(tactic_op_names, 384, 0);
STORAGE(tactic_axis_names, 192, 0);
STORAGE(tactic_when_handlers, 0, 51);
STORAGE(g_tactic_actions, 0, 41);
STORAGE(g_last_difficulty, 4, 0);
STORAGE(g_space_target_id, 4, 0);
STORAGE(g_scanner_row_table, 336, 21);
STORAGE(g_space_unused_panel, 140, 0);
STORAGE(g_space_panel_scanner, 96, 28);
STORAGE(g_space_panel_cyclers, 416, 24);
STORAGE(g_space_panel_lights, 88, 4);
STORAGE(g_space_panel_gauges, 320, 16);
STORAGE(g_space_panel_tabs, 336, 12);
STORAGE(g_space_panel_tab_buttons, 504, 28);
STORAGE(g_space_panel_buttons, 1568, 56);
STORAGE(g_space_panel_pictures, 264, 11);
STORAGE(g_ui_mode, 4, 0);
STORAGE(g_star_field_half_x, 4, 0);
STORAGE(g_star_field_half_y, 4, 0);
STORAGE(g_camera_axis_x, 12, 0);
STORAGE(g_camera_axis_z, 12, 0);
STORAGE(g_axis_x, 12, 0);
STORAGE(g_axis_z, 12, 0);
STORAGE(g_phaser_bank_c_primary, 36, 0);
STORAGE(g_phaser_bank_c_secondary, 72, 0);
STORAGE(g_phaser_bank_b_primary, 36, 0);
STORAGE(g_phaser_bank_b_secondary, 72, 0);
STORAGE(g_phaser_bank_a_primary, 36, 0);
STORAGE(g_phaser_bank_a_secondary, 72, 0);
STORAGE(g_phaser_bank_f_primary, 36, 0);
STORAGE(g_phaser_bank_f_secondary, 72, 0);
STORAGE(g_phaser_bank_d_primary, 36, 0);
STORAGE(g_phaser_bank_d_secondary, 72, 0);
STORAGE(g_phaser_bank_e_primary, 36, 0);
STORAGE(g_phaser_bank_e_secondary, 72, 0);
STORAGE(g_phaser_bank_g_secondary, 72, 0);
STORAGE(g_phaser_bank_g_primary, 36, 0);
STORAGE(g_phaser_bank_h_secondary, 72, 0);
STORAGE(g_phaser_bank_h_primary, 36, 0);
STORAGE(g_tex_power_percent, 4, 0);
STORAGE(g_grid_static_on, 1, 0);
STORAGE(g_grid_ships_flash_on, 1, 0);
STORAGE(g_grid_view, 32, 0);
STORAGE(g_tex_ship_table, 52, 0);
STORAGE(ship_rotation_curve, 336, 0);
STORAGE(ship_throttle_curve, 156, 0);
STORAGE(ship_turn_speed_limit, 4, 0);
STORAGE(ship_turn_at_speed, 120, 0);
STORAGE(g_camera_mode_params, 84, 0);
STORAGE(g_camera_lifetimes, 160, 0);
STORAGE(g_camera_update_funcs, 0, 16);
STORAGE(g_camera_fly_by_func, 0, 1);
STORAGE(g_camera_zoom, 4, 0);
STORAGE(g_scanner_last_value, 4, 0);
STORAGE(g_scanner_dorsal_active, 4, 0);
STORAGE(g_text_chodak_warship, 0, 11);
STORAGE(g_scanner_grid_cells, 32, 0);
STORAGE(g_text_dorsal_fore, 0, 20);
STORAGE(g_viewscr_trigger_arg, 4, 0);
STORAGE(g_ship_explosion_active, 1, 0);
STORAGE(g_space_menu_enabled, 1, 0);
STORAGE(g_space_selection_active, 4, 0);
STORAGE(ship_model_ranges, 88, 0);
STORAGE(g_ship_names, 0, 11);
STORAGE(g_ship_type_effects, 88, 0);
STORAGE(g_text_shield_spr, 0, 1);
STORAGE(g_text_phaser_spr, 0, 1);
STORAGE(g_text_photon_spr, 0, 1);
STORAGE(g_text_phaser_mac, 0, 1);
STORAGE(g_text_photon_mac, 0, 1);
STORAGE(ship_default_speed, 44, 0);
STORAGE(g_tactics_files, 28, 7);
STORAGE(g_menu_selected, 4, 0);
STORAGE(g_help_bindings_default, 296, 0);
STORAGE(g_help_key_names, 0, 74);
STORAGE(g_text_pitch_down, 0, 16);
STORAGE(g_help_gouraud_on, 4, 0);
STORAGE(g_help_detail_level, 4, 0);
STORAGE(g_space_view, 28, 0);
STORAGE(g_3d_handle, 4, 0);
STORAGE(g_talk_animation, 4, 0);
STORAGE(g_idle_animation, 4, 0);
STORAGE(g_last_voices, 0, 3);
STORAGE(g_replay_recording, 4, 0);
STORAGE(g_loaded_screen, 4, 0);
STORAGE(g_step_directions, 3, 0);
STORAGE(g_loaded_world, 4, 0);
STORAGE(g_startup_actions, 80, 0);
STORAGE(g_trigger_tests, 0, 10);
STORAGE(g_crew_rank, 36, 0);
STORAGE(g_crew_hurt_voice, 18, 0);
STORAGE(g_stock_fail_table, 708, 59);
STORAGE(g_crt_stderr, 20, 3);
STORAGE(g_cos_table, 16388, 0);
STORAGE(g_matrix_depth, 4, 0);
STORAGE(g_render_scale, 4, 0);
STORAGE(g_texture_dir, 80, 0);
STORAGE(g_object_dir, 80, 0);
STORAGE(g_zbuf_limit, 4, 0);
STORAGE(g_zbuf_size, 4, 0);
STORAGE(g_zbuf, 0, 1);
STORAGE(g_lib3d_work, 0, 1);
STORAGE(g_zbuf_external, 4, 0);
STORAGE(g_left_switch_fns, 0, 12);
STORAGE(g_left_step_fns, 0, 12);
STORAGE(g_lbm_bitmask, 8, 0);
STORAGE(g_lbm_planebit, 8, 0);
STORAGE(g_lbm_bmhd, 0, 1);
STORAGE(g_lbm_body, 0, 1);
STORAGE(g_lbm_cmap, 0, 1);
STORAGE(g_gif_masks, 26, 0);
STORAGE(g_gif_step, 10, 0);
STORAGE(g_gif_start, 10, 0);
STORAGE(g_raster_unused_flag, 4, 0);
STORAGE(g_lights_next_tick, 4, 0);
STORAGE(g_lights_top, 11, 0);
STORAGE(g_lights_bottom, 14, 0);
STORAGE(g_savegame_index, 4, 0);
STORAGE(g_admin_slot, 4, 0);
STORAGE(g_admin_title, 0, 1);
STORAGE(g_admin_mode, 1, 0);
STORAGE(g_options_changed, 1, 0);
STORAGE(g_admin_sprite, 0, 1);
STORAGE(g_admin_buttons, 0, 3);
STORAGE(g_admin_images, 0, 1);
STORAGE(g_admin_panel, 0, 1);
STORAGE(g_admin_lights, 0, 1);
STORAGE(g_sound_driver_id, 4, 0);
STORAGE(g_sound_enabled, 1, 0);
STORAGE(g_ambient_enabled, 1, 0);
STORAGE(g_voices_on, 1, 0);
STORAGE(g_movies_enabled, 1, 0);
STORAGE(g_difficulty, 4, 0);
STORAGE(g_install_path, 144, 0);
STORAGE(g_cd_path, 144, 0);
STORAGE(g_vbe_enabled, 1, 0);
STORAGE(g_engineering_env, 0, 1);
STORAGE(g_space_env, 0, 1);
STORAGE(g_player_systems, 0, 1);
STORAGE(g_mono_enabled, 4, 0);
STORAGE(g_palette_busy, 4, 0);
STORAGE(g_clip_rect, 16, 0);
STORAGE(g_palette_dirty, 1, 0);
STORAGE(zipfd, 4, 0);
STORAGE(zipfn, 64, 0);
STORAGE(g_fvf_use_vbe, 4, 0);
STORAGE(g_teaser_prompted, 1, 0);
STORAGE(g_fvf_params, 36, 2);
STORAGE(g_movie_count, 4, 0);
STORAGE(g_movie_table, 0, 1);
STORAGE(g_window_last_key, 4, 0);
STORAGE(g_window_sprite_mode, 4, 0);
STORAGE(g_managed_window_count, 4, 0);
STORAGE(g_window_list, 0, 256);
STORAGE(g_main_window, 32, 6);
STORAGE(g_dialog_images, 0, 1);
STORAGE(g_icon_count, 4, 0);
STORAGE(g_icon_map, 0, 1);
STORAGE(g_window_events_busy, 4, 0);
STORAGE(g_talk_tick, 0, 1);
STORAGE(g_window_previous_mouse, 48, 0);
STORAGE(g_window_mouse, 48, 0);
STORAGE(g_window_item_count, 4, 0);
STORAGE(g_talk_x, 2, 0);
STORAGE(g_talk_y, 2, 0);
STORAGE(g_talk_hidden_sprite, 0, 1);
STORAGE(g_resource_zip, 0, 0);
STORAGE(g_bg_write_ptr, 0, 1);
STORAGE(g_bg_remaining, 4, 0);
STORAGE(g_bg_loaded, 4, 0);
STORAGE(g_mixer_busy, 4, 0);
STORAGE(g_playing_samples, 0, 1);
STORAGE(g_ambient_name, 11, 0);
STORAGE(g_ambient_loops, 1, 0);
STORAGE(g_ambient_loop_offset, 4, 0);
STORAGE(g_ambient_volume, 4, 0);
STORAGE(g_ambient_sample, 0, 1);
STORAGE(g_sprite_samples, 0, 2);
STORAGE(g_timer_lock_start, 1, 0);
STORAGE(g_sound_driver_up, 1, 0);
STORAGE(g_timer_lock_end, 1, 0);
STORAGE(g_streamer_lock_start, 1, 0);
STORAGE(g_sound_caps, 8, 0);
STORAGE(g_sound_driver, 4, 0);
STORAGE(g_slot_buffers, 524288, 0);
STORAGE(g_slot_handles, 16, 0);
STORAGE(g_free_slots, 4, 0);
STORAGE(g_free_slot_count, 4, 0);
STORAGE(g_driver_fill, 0, 1);
STORAGE(g_movie_sound_driver, 4, 0);
STORAGE(g_slot_requests, 320, 16);
STORAGE(g_silence, 256, 0);
STORAGE(g_streamer_lock_end, 1, 0);
STORAGE(g_volume_fade, 4, 0);
STORAGE(g_volume_level, 4, 0);
STORAGE(g_palette_level, 4, 0);
STORAGE(g_faded_palette, 768, 0);
STORAGE(g_palette, 768, 0);
STORAGE(g_sprite_path_buf, 20, 0);
STORAGE(g_sprite_update_busy, 4, 0);
STORAGE(g_sprite_update_depth, 4, 0);
STORAGE(g_sprite_lst, 0, 1);
STORAGE(g_sprite_name_count, 4, 0);
STORAGE(g_sprite_name_table, 0, 1);
STORAGE(g_sprite_table, 1, 0);
STORAGE(g_sprite_update_deferred, 4, 0);
STORAGE(g_sprite_head, 0, 1);
STORAGE(g_dpmi_memory, 48, 0);
STORAGE(g_mem_alloc_list, 0, 1);
STORAGE(g_mem_current, 4, 0);
STORAGE(g_mem_minimum, 4, 0);
STORAGE(g_mem_maximum, 4, 0);
STORAGE(g_mono_text, 256, 0);
STORAGE(g_mono_column, 1, 0);
STORAGE(g_mono_row, 1, 0);
STORAGE(g_cheat_pos, 4, 0);
STORAGE(g_cheat_active, 4, 0);
STORAGE(g_key_polling, 4, 0);
STORAGE(g_keypad_held, 0, 1);
STORAGE(g_cheat_enabled, 4, 0);
STORAGE(g_flight_cheat_menu_active, 4, 0);
STORAGE(g_flight_cheat_menu_deadline, 4, 0);
STORAGE(g_key, 12, 1);
STORAGE(g_field_text, 80, 0);
STORAGE(g_line_text, 80, 0);
STORAGE(g_mono_mouse_column, 4, 0);
STORAGE(g_mono_mouse_row, 4, 0);
STORAGE(g_mono_mouse_cell, 0, 1);
STORAGE(g_mono_last_cell, 0, 1);
STORAGE(g_mono_shown_attr, 1, 0);
STORAGE(g_mono_cell_attr, 1, 0);
STORAGE(g_mono_counter_text, 8, 0);
STORAGE(g_mono_counter_cell, 0, 1);
STORAGE(g_mono_status_cell, 0, 1);
STORAGE(g_mono_modal_flag, 1, 0);
STORAGE(g_mono_screen, 0, 1);
STORAGE(g_mono_print_window, 0, 1);
STORAGE(g_mono_stdio_buf, 0, 1);
STORAGE(g_mono_menus, 0, 1);
STORAGE(g_mono_menu_in, 4, 0);
STORAGE(g_mono_icon_x, 4, 0);
STORAGE(g_mono_icon_y, 4, 0);
STORAGE(g_away_click_lock, 4, 0);
STORAGE(g_away_phaser_frame, 4, 0);
STORAGE(g_away_in_world_tick, 4, 0);
STORAGE(g_away_in_tick, 4, 0);
STORAGE(g_away_phaser_redraw_time, 4, 0);
STORAGE(g_away_polys_on, 4, 0);
STORAGE(g_away_objs_on, 4, 0);
STORAGE(g_away_bitmaps_on, 4, 0);
STORAGE(g_away_debug_menu, 0, 1);
STORAGE(g_away_objs_label, 0, 1);
STORAGE(g_away_bitmaps_label, 0, 1);
STORAGE(g_away_polys_label, 0, 1);
STORAGE(g_away_verb_buttons, 0, 12);
STORAGE(g_away_item_windows, 0, 6);
STORAGE(g_away_screen_window, 0, 1);
STORAGE(g_away_status_window, 0, 1);
STORAGE(g_away_person_window, 0, 1);
STORAGE(g_away_hud_window, 0, 1);
STORAGE(g_away_status_text, 0, 1);
STORAGE(g_away_status_buffer, 52, 0);
STORAGE(g_away_phaser_slider, 0, 1);
STORAGE(g_away_phaser_panel, 0, 1);
STORAGE(g_away_small_window, 0, 1);
STORAGE(g_away_scroll_up, 0, 1);
STORAGE(g_away_scroll_down, 0, 1);
STORAGE(g_away_use_started, 1, 0);
STORAGE(g_ambience_arrival_playing, 1, 0);
STORAGE(g_ambience_room_loaded, 1, 0);
STORAGE(g_ambience_arrival_started, 1, 0);
STORAGE(g_away_combadge_sound, 0, 1);
STORAGE(g_away_tricorder_sound, 0, 1);
STORAGE(g_away_unused_sound, 0, 1);
STORAGE(g_away_images, 0, 1);
STORAGE(g_away_person_sprite, 0, 1);
STORAGE(g_away_drag_x, 2, 0);
STORAGE(g_away_drag_y, 2, 0);
STORAGE(g_away_dragging, 1, 0);
STORAGE(g_away_can_call_ship, 1, 0);
STORAGE(g_away_person, 4, 0);
STORAGE(g_away_verb, 1, 0);
STORAGE(g_away_selected_item, 0, 1);
STORAGE(g_away_items_size, 4, 0);
STORAGE(g_away_first_item, 4, 0);
STORAGE(g_away_items_used, 4, 0);
STORAGE(g_away_items, 0, 1);
STORAGE(g_away_phaser_row, 4, 0);
STORAGE(g_away_cursor_mode, 4, 0);
STORAGE(g_chatter_interval_sec, 4, 0);
STORAGE(g_next_chatter_tick, 4, 0);
STORAGE(g_cursor_idle_anim, 8, 1);
STORAGE(g_cursor_idle_frame, 4, 0);
STORAGE(g_cursor_idle_images, 120, 15);
STORAGE(g_cursor_bitmaps, 0, 1);
STORAGE(g_cursor_current_slot, 4, 0);
STORAGE(g_cursor_dpmi_arg, 4, 0);
STORAGE(g_cursor_hidden, 1, 0);
STORAGE(g_window_item_busy, 4, 0);
STORAGE(g_cursor_arrow, 8, 1);
STORAGE(g_cursor_cur, 8, 1);
STORAGE(g_cursor_saved, 8, 1);
STORAGE(g_cursor_depth, 4, 0);
STORAGE(g_cursor_stack, 160, 20);
STORAGE(g_cursor_stack_state, 80, 0);
STORAGE(g_walk_whole_length, 4, 0);
STORAGE(g_walk_whole_count, 4, 0);
STORAGE(g_walk_closest_length, 4, 0);
STORAGE(g_walk_closest_count, 4, 0);
STORAGE(g_walk_whole_path, 0, 1);
STORAGE(g_walk_work_path, 0, 1);
STORAGE(g_walk_closest_path, 0, 1);
STORAGE(g_tricord_resource, 0, 1);
STORAGE(g_tricord_cursor, 0, 1);
STORAGE(g_tricord_buttons, 0, 5);
STORAGE(g_tricord_numbers, 0, 4);
STORAGE(g_tricord_log_window, 0, 1);
STORAGE(g_tricord_active, 4, 0);
STORAGE(g_tricord_page_top, 4, 0);
STORAGE(g_tricord_page_item, 0, 1);
STORAGE(g_tricord_topics, 0, 1);
STORAGE(g_tricord_picture, 0, 1);
STORAGE(g_tricord_reading, 0, 1);
STORAGE(g_tricord_entry_count, 4, 0);
STORAGE(g_tricord_entries, 280, 0);
STORAGE(g_tricord_page_prev, 4, 0);
STORAGE(g_tricord_last_index, 4, 0);
STORAGE(g_tricord_scroll, 4, 0);
STORAGE(g_tricord_visible_rows, 4, 0);
STORAGE(g_phaser_beam, 97, 2);
STORAGE(g_astro_idle_counter, 4, 0);
STORAGE(g_astro_idle_enabled, 4, 0);
STORAGE(g_astro_rotate_clock, 4, 0);
STORAGE(g_astro_speed_limited, 1, 0);
STORAGE(g_astro_screen, 144, 2);
STORAGE(g_selected, 32, 0);
STORAGE(g_astro_skip_place, 32, 0);
STORAGE(g_sector_names, 0, 1);
STORAGE(g_bridge_pending_log_text, 0, 1);
STORAGE(g_static_coord_pair, 12, 0);
STORAGE(g_course_place, 10, 0);
STORAGE(g_course_pending, 4, 0);
STORAGE(g_course_warp, 4, 0);
STORAGE(g_astro_idle_arg, 1, 0);
STORAGE(g_globe_gen_params, 528, 63);
STORAGE(g_astro_images, 0, 1);
STORAGE(g_ending_requested, 1, 0);
STORAGE(g_astro_journey_flag, 1, 0);
STORAGE(g_astro_mrg, 0, 1);
STORAGE(g_engine_sprite, 0, 1);
STORAGE(g_astro_course_panel, 0, 1);
STORAGE(g_astro_display_panel, 0, 1);
STORAGE(g_astro_cursor_sound, 0, 1);
STORAGE(g_astro_button_sound, 0, 1);
STORAGE(g_astro_saved_select_sound, 0, 1);
STORAGE(g_astro_refusal_sound, 0, 1);
STORAGE(g_sectors, 0, 1);
STORAGE(g_universe_text_buf, 0, 1);
STORAGE(g_screen_tabs, 0, 3);
STORAGE(g_astro_map_window, 0, 1);
STORAGE(g_astro_warp_impulse_button, 0, 1);
STORAGE(g_astro_speed_button, 0, 1);
STORAGE(g_astro_course_window, 0, 1);
STORAGE(g_astro_engage_button, 0, 1);
STORAGE(g_astro_space_view_button, 0, 1);
STORAGE(g_astro_computer_button, 0, 1);
STORAGE(g_astro_engineering_button, 0, 1);
STORAGE(g_course_name, 64, 0);
STORAGE(g_place_name, 64, 0);
STORAGE(g_astro_drawn_planet_kind, 4, 0);
STORAGE(g_astro_drawn_planet_image, 4, 0);
STORAGE(g_current_voice, 0, 1);
STORAGE(g_box_count, 4, 0);
STORAGE(g_body_states, 0, 1);
STORAGE(g_sector_body_base, 0, 1);
STORAGE(g_ast_stat_script, 4, 0);
STORAGE(g_ast_stat, 0, 1);
STORAGE(g_speed_click, 4, 0);
STORAGE(g_ship_pos, 12, 0);
STORAGE(g_astgrid_view_matrix, 36, 0);
STORAGE(g_astgrid_origin, 12, 0);
STORAGE(g_astgrid_screen_center, 4, 0);
STORAGE(g_astgrid_view_distance, 4, 0);
STORAGE(g_computer_init_done, 4, 0);
STORAGE(g_computer_screen, 0, 1);
STORAGE(g_computer_hilite_entry, 0, 1);
STORAGE(g_computer_list_up_button, 0, 1);
STORAGE(g_computer_list_down_button, 0, 1);
STORAGE(g_computer_text_up_button, 0, 1);
STORAGE(g_computer_text_down_button, 0, 1);
STORAGE(encounter_local_position, 12, 0);
STORAGE(g_fractal_roughness, 4, 0);
STORAGE(g_fractal_level, 4, 0);
STORAGE(g_fractal_width, 2, 0);
STORAGE(g_fractal_height, 2, 0);
STORAGE(g_fractal_map, 0, 1);
STORAGE(g_universe_phrase, 2, 0);
STORAGE(g_gen_orbit, 1, 0);
STORAGE(g_moon_budget, 1, 0);
STORAGE(g_system_planet_count, 1, 0);
STORAGE(g_music_index, 2, 0);
STORAGE(g_universe_number_text, 104, 0);
STORAGE(g_bridge_tick_busy, 4, 0);
STORAGE(g_bridge_journey_started, 4, 0);
STORAGE(g_bridge_current_sector, 4, 0);
STORAGE(g_bridge_speed_shown, 2, 0);
STORAGE(g_bridge_course_blink, 2, 0);
STORAGE(g_bridge_journey_tick_deadline, 4, 0);
STORAGE(g_bridge_course_windows, 0, 4);
STORAGE(g_bridge_course_up_button, 0, 1);
STORAGE(g_bridge_course_down_button, 0, 1);
STORAGE(g_bridge_view_button, 0, 1);
STORAGE(g_bridge_sounds, 0, 7);
STORAGE(g_bridge_right_door, 0, 1);
STORAGE(g_bridge_left_door, 0, 1);
STORAGE(g_bridge_advice_sprite, 0, 1);
STORAGE(g_bridge_transporter_resources, 0, 1);
STORAGE(g_bridge_panel_resources, 0, 1);
STORAGE(g_bridge_viewscreen_frame, 0, 1);
STORAGE(g_bridge_viewscan_sprite, 0, 1);
STORAGE(g_bridge_viewscreen_image, 0, 1);
STORAGE(g_bridge_title_sprite, 0, 1);
STORAGE(g_bridge_music, 2, 0);
STORAGE(g_bridge_status_shown, 1, 0);
STORAGE(g_bridge_sector_cue, 0, 1);
STORAGE(g_bridge_window, 0, 1);
STORAGE(g_hail_target, 4, 0);
STORAGE(g_warp_state, 20, 1);
STORAGE(g_sensor_mrg, 0, 1);
STORAGE(g_travel_history, 0, 1);
STORAGE(g_travel_cursor, 4, 0);
STORAGE(g_bridge_music_requested, 4, 0);
STORAGE(g_transporter_selected_id, 4, 0);
STORAGE(g_transporter_name_buf, 64, 0);
STORAGE(g_transp_mrg, 0, 1);
STORAGE(g_transporter_map_sprite, 0, 1);
STORAGE(g_transporter_dst_sprite, 0, 1);
STORAGE(g_transporter_room_door, 0, 1);
STORAGE(g_transporter_sprite, 0, 1);
STORAGE(g_transporter_src_sprite, 0, 1);
STORAGE(g_transporter_blip_sprite, 0, 1);
STORAGE(g_transporter_preview_sprite, 0, 1);
STORAGE(g_transporter_selection_valid, 4, 0);
STORAGE(g_transporter_map_left_button, 0, 1);
STORAGE(g_transporter_map_right_button, 0, 1);
STORAGE(g_transporter_panel, 0, 1);
STORAGE(g_transporter_pad_window, 0, 1);
STORAGE(g_transporter_selection_up_button, 0, 1);
STORAGE(g_transporter_selection_down_button, 0, 1);
STORAGE(g_transporter_destinations_up_button, 0, 1);
STORAGE(g_transporter_destinations_down_button, 0, 1);
STORAGE(g_transporter_src_pos, 4, 0);
STORAGE(g_transporter_src_target, 4, 0);
STORAGE(g_transporter_dst_pos, 4, 0);
STORAGE(g_transporter_dst_target, 4, 0);
STORAGE(g_transporter_src_marker_arrived, 4, 0);
STORAGE(g_transporter_dst_marker_arrived, 4, 0);
STORAGE(g_transporter_click_handled, 4, 0);
STORAGE(g_transporter_crew_list, 0, 1);
STORAGE(g_transporter_crew_scroll, 4, 0);
STORAGE(g_transporter_crew_sel, 4, 0);
STORAGE(g_transporter_crew_count, 4, 0);
STORAGE(g_transporter_src_list, 0, 1);
STORAGE(g_transporter_src_count, 4, 0);
STORAGE(g_transporter_src_scroll, 4, 0);
STORAGE(g_transporter_src_sel, 4, 0);
STORAGE(g_transporter_dst_scroll, 4, 0);
STORAGE(g_transporter_dst_count, 4, 0);
STORAGE(g_transporter_dst_list, 0, 1);
STORAGE(g_transporter_crew_away, 0, 1);
STORAGE(g_transporter_click_pending, 1, 0);
STORAGE(g_transporter_click_x, 2, 0);
STORAGE(g_transporter_click_y, 2, 0);
STORAGE(g_transporter_medkit_taken, 4, 0);
STORAGE(g_transporter_medtricorder_taken, 4, 0);
STORAGE(g_transporter_equipment_click_time, 4, 0);
STORAGE(g_transporter_crew_click_time, 4, 0);
STORAGE(g_transporter_pad_click_time, 4, 0);
STORAGE(g_transporter_destination_click_time, 4, 0);
STORAGE(g_transporter_anim_deadline, 4, 0);
STORAGE(g_mech_drawn_unit_power, 4, 0);
STORAGE(g_mech_drawn_unit_damage, 4, 0);
STORAGE(g_mech_drawn_unit, 0, 1);
STORAGE(g_power_screen_active, 1, 0);
STORAGE(g_space_mode, 4, 0);
STORAGE(g_engineering_mrg, 0, 1);
STORAGE(shield_scanner_deadlines, 32, 0);
STORAGE(g_unit_damage_deadlines, 32, 0);
STORAGE(g_light_saved, 3, 0);
STORAGE(g_pal_queue, 512, 0);
STORAGE(g_pal_queue_count, 0, 1);
STORAGE(g_pal_queue_end, 0, 1);
STORAGE(g_life_support_timer, 4, 0);
STORAGE(g_power_update_started, 4, 0);
STORAGE(g_power_pause_deadline, 4, 0);
STORAGE(g_delayed_cues, 0, 1);
STORAGE(g_queued_cue_count, 4, 0);
STORAGE(g_space_resume_requested, 1, 0);
STORAGE(g_shields_raised_full, 1, 0);
STORAGE(g_alert_level, 4, 0);
STORAGE(g_weapons_armed, 1, 0);
STORAGE(g_shields_raised, 1, 0);
STORAGE(g_alert_level_powers, 0, 5);
STORAGE(g_explosion_anim_table, 0, 4);
STORAGE(g_ship_explosions, 0, 1);
STORAGE(g_countdown_deadline, 4, 0);
STORAGE(g_tactic_trace, 4, 0);
STORAGE(g_tactic_locked, 1, 0);
STORAGE(g_tactic_unlocked, 1, 0);
STORAGE(g_tactics_scripts, 0, 1);
STORAGE(g_tactic_ship, 0, 1);
STORAGE(g_tactic_target, 0, 1);
STORAGE(g_tactic_owner, 0, 1);
STORAGE(g_tactic_buttons, 0, 1);
STORAGE(g_ai_active, 4, 0);
STORAGE(g_space_mouse, 48, 0);
STORAGE(g_space_flags, 4, 0);
STORAGE(g_reactor_warning_active, 4, 0);
STORAGE(g_space_mrg, 0, 1);
STORAGE(g_frame_seconds, 4, 0);
STORAGE(g_space_redraw, 1, 0);
STORAGE(g_space_view_scale, 4, 0);
STORAGE(g_space_last_tick, 4, 0);
STORAGE(g_frame_ticks, 4, 0);
STORAGE(g_space_page, 4, 0);
STORAGE(g_camera_saved, 40, 1);
STORAGE(g_stars_disabled, 4, 0);
STORAGE(g_stars, 0, 1);
STORAGE(g_torpedo_gauge_level, 8, 0);
STORAGE(g_torpedo_gauge_text, 8, 0);
STORAGE(g_shield_gauge_unit_level, 24, 0);
STORAGE(g_shield_gauge_value, 24, 0);
STORAGE(g_torpedo_count, 4, 0);
STORAGE(g_torpedo_spread, 4, 0);
STORAGE(g_torpedoes, 0, 1);
STORAGE(g_grid_static_deadline, 4, 0);
STORAGE(g_grid_ships_flash_deadline, 4, 0);
STORAGE(g_grid_dots, 400, 0);
STORAGE(g_grid_previous_position, 12, 0);
STORAGE(g_grid_camera_delta, 12, 0);
STORAGE(g_tactical_grid, 432, 0);
STORAGE(g_grid_offset_x, 4, 0);
STORAGE(g_grid_offset_y, 4, 0);
STORAGE(g_grid_offset_depth, 4, 0);
STORAGE(g_grid_pixel_x, 4, 0);
STORAGE(g_grid_pixel_y, 4, 0);
STORAGE(g_grid_pixel_depth, 4, 0);
STORAGE(g_flight_phaser_key_deadline, 4, 0);
STORAGE(g_flight_torpedo_key_deadline, 4, 0);
STORAGE(g_flight_zoom_in_key_deadline, 4, 0);
STORAGE(g_flight_zoom_out_key_deadline, 4, 0);
STORAGE(g_flight_full_view_key_deadline, 4, 0);
STORAGE(g_flight_cheat_menu_drawn, 1, 0);
STORAGE(g_flight_yaw_release_time, 4, 0);
STORAGE(g_flight_pitch_release_time, 4, 0);
STORAGE(g_flight_roll_release_time, 4, 0);
STORAGE(g_flight_cheat_key_deadline, 4, 0);
STORAGE(g_camera_priorities, 32, 0);
STORAGE(g_camera_cooldowns, 32, 0);
STORAGE(g_camera_cut_deadline, 4, 0);
STORAGE(g_camera_tour_ship, 4, 0);
STORAGE(g_camera_tour_shot, 4, 0);
STORAGE(g_camera_held_ship, 4, 0);
STORAGE(g_camera_hold_deadline, 4, 0);
STORAGE(g_camera_distance, 4, 0);
STORAGE(g_camera_dist_valid, 4, 0);
STORAGE(g_camera_roll_orbit_angle, 4, 0);
STORAGE(g_camera_roll_orbit_steps, 4, 0);
STORAGE(g_camera_roll_orbit_radius, 4, 0);
STORAGE(g_camera_yaw_orbit_radius, 4, 0);
STORAGE(g_camera_yaw_orbit_angle, 4, 0);
STORAGE(g_camera_yaw_orbit_steps, 4, 0);
STORAGE(g_camera_time_accum, 4, 0);
STORAGE(g_camera_shots, 0, 1);
STORAGE(g_camera, 0, 1);
STORAGE(g_scanner_target, 0, 1);
STORAGE(g_scanner_line_cur, 33, 0);
STORAGE(g_scanner_msg_queue, 0, 1);
STORAGE(g_target_sensor_view, 0, 1);
STORAGE(g_player_sensor_view, 0, 1);
STORAGE(g_scanner_flags, 4, 0);
STORAGE(g_combat_state, 0, 1);
STORAGE(g_geoload_sprites, 0, 1);
STORAGE(g_combat_model_render_flags, 4, 0);
STORAGE(g_combat_ship_counts, 52, 0);
STORAGE(g_billboard_count, 4, 0);
STORAGE(g_menu_engage_pending, 4, 0);
STORAGE(g_combat_menu, 0, 1);
STORAGE(g_menu_items, 0, 1);
STORAGE(g_menu_list, 0, 1);
STORAGE(g_menu_scroll, 4, 0);
STORAGE(g_exit_mrg, 0, 1);
STORAGE(g_exit_art, 0, 1);
STORAGE(g_binding_slot_pending, 4, 0);
STORAGE(g_help_deadline, 4, 0);
STORAGE(g_help_deadlines, 24, 0);
STORAGE(g_cheat_ship_letter, 1, 0);
STORAGE(g_help_bindings, 64, 0);
STORAGE(g_help_bindings_backup, 64, 0);
STORAGE(g_help_saved_menu_enabled, 4, 0);
STORAGE(g_help_view_scale, 4, 0);
STORAGE(g_help_saved_render_flags, 4, 0);
STORAGE(g_help_ship_value, 4, 0);
STORAGE(g_help_ship_index, 4, 0);
STORAGE(g_warning_sample, 0, 1);
STORAGE(g_help_saved_button_sound, 0, 1);
STORAGE(g_help_saved_click_sound, 0, 1);
STORAGE(g_screen_pixels, 0, 1);
STORAGE(g_screen_aspect, 8, 0);
STORAGE(g_screen_bpp, 4, 0);
STORAGE(g_colour_mode, 4, 0);
STORAGE(g_screen_pitch, 4, 0);
STORAGE(g_canvas_width, 4, 0);
STORAGE(g_canvas_height, 4, 0);
STORAGE(g_3d_buffer, 0, 1);
STORAGE(g_3d_next, 0, 1);
STORAGE(g_3d_left, 4, 0);
STORAGE(g_converse_active, 4, 0);
STORAGE(g_turned_sprite, 0, 1);
STORAGE(g_turned_idle, 4, 0);
STORAGE(g_replay_capacity, 4, 0);
STORAGE(g_replay_used, 4, 0);
STORAGE(g_replay_record, 0, 1);
STORAGE(g_replay_list, 0, 1);
STORAGE(g_state_capacity, 4, 0);
STORAGE(g_state_count, 4, 0);
STORAGE(g_response_states, 0, 1);
STORAGE(g_situation_capacity, 4, 0);
STORAGE(g_situation_count, 4, 0);
STORAGE(g_situations, 0, 1);
STORAGE(g_conversation_capacity, 4, 0);
STORAGE(g_conversation_count, 4, 0);
STORAGE(g_conversations, 0, 1);
STORAGE(g_screen_objects, 0, 1);
STORAGE(g_world_screens, 0, 1);
STORAGE(g_world0_screens, 0, 1);
STORAGE(g_saved_unused_globals, 32, 0);
STORAGE(g_trigger_states, 0, 1);
STORAGE(g_trigger_state_count, 4, 0);
STORAGE(g_trigger_buffer, 0, 1);
STORAGE(g_trigger_buffer_end, 0, 1);
STORAGE(g_triggers_paused, 1, 0);
STORAGE(g_pause_time, 4, 0);
STORAGE(g_triggers, 0, 1);
STORAGE(g_trigger_data, 0, 1);
STORAGE(g_action_depth, 4, 0);
STORAGE(g_loaded_objects, 0, 1);
STORAGE(g_alerts, 0, 1);
STORAGE(g_vmstate, 0, 1);
STORAGE(g_action_who, 4, 0);
STORAGE(g_action_object, 0, 1);
STORAGE(g_action_queue, 0, 1);
STORAGE(g_delayed_actions, 0, 1);
STORAGE(g_galaxy_moves, 0, 1);
STORAGE(g_diff_chain, 0, 1);
STORAGE(g_diff_allocations, 0, 1);
STORAGE(g_vac_filename, 596, 0);
STORAGE(g_matrix_stack, 1536, 0);
STORAGE(g_matrix, 48, 0);
STORAGE(g_frustum_right, 8, 0);
STORAGE(g_frustum_left, 8, 0);
STORAGE(g_proj_y, 8, 0);
STORAGE(g_proj_x, 8, 0);
STORAGE(g_frustum_top, 8, 0);
STORAGE(g_frustum_bottom, 8, 0);
STORAGE(g_view_matrix, 36, 0);
STORAGE(g_rb_size2, 4, 0);
STORAGE(g_rb_cy, 4, 0);
STORAGE(g_rb_cx, 4, 0);
STORAGE(g_fov_scale, 4, 0);
STORAGE(g_rb_width2, 4, 0);
STORAGE(g_rb_offset, 4, 0);
STORAGE(g_rb_y1, 4, 0);
STORAGE(g_rb_x1, 4, 0);
STORAGE(g_view_cy, 4, 0);
STORAGE(g_rb_height, 4, 0);
STORAGE(g_rb_width, 4, 0);
STORAGE(g_rb_size, 4, 0);
STORAGE(g_fov, 4, 0);
STORAGE(g_view_y1, 4, 0);
STORAGE(g_rb_x0, 4, 0);
STORAGE(g_fov_scale2, 4, 0);
STORAGE(g_proj_x_fixed, 4, 0);
STORAGE(g_view_y0, 4, 0);
STORAGE(g_view_x1, 4, 0);
STORAGE(g_view_x0, 4, 0);
STORAGE(g_rb_pitch, 4, 0);
STORAGE(g_rb_y0, 4, 0);
STORAGE(g_camera_angle_x, 4, 0);
STORAGE(g_view_cx, 4, 0);
STORAGE(g_camera_angle_z, 4, 0);
STORAGE(g_camera_angle_y, 4, 0);
STORAGE(g_camera_pos, 12, 0);
STORAGE(g_vert_used, 5000, 0);
STORAGE(g_obj_matrix, 36, 0);
STORAGE(g_xverts, 140000, 0);
STORAGE(g_face_vis, 5000, 0);
STORAGE(g_cam_in_obj, 12, 0);
STORAGE(g_obj_dist, 4, 0);
STORAGE(g_obj_cam, 12, 0);
STORAGE(g_render_flags, 4, 0);
STORAGE(g_cur_object, 0, 1);
STORAGE(g_part_materials, 0, 1);
STORAGE(g_obj_rel, 12, 0);
STORAGE(g_shared_textures, 0, 1);
STORAGE(g_material_libs, 0, 1);
STORAGE(g_lib3d_blocks, 0, 1);
STORAGE(g_fade_near, 4, 0);
STORAGE(g_models, 0, 1);
STORAGE(g_fade_scale, 4, 0);
STORAGE(g_fade_far, 4, 0);
STORAGE(g_part_planes, 0, 1);
STORAGE(g_triangles_drawn, 4, 0);
STORAGE(g_clip_or, 4, 0);
STORAGE(g_clip_and, 4, 0);
STORAGE(g_faces_clipped, 4, 0);
STORAGE(g_faces_culled, 4, 0);
STORAGE(g_part_vertex_normals, 0, 1);
STORAGE(g_poly_fill, 4, 0);
STORAGE(g_part_normals, 0, 1);
STORAGE(g_part_colour_source, 0, 1);
STORAGE(g_part_flags, 4, 0);
STORAGE(g_part_vertex_light, 0, 1);
STORAGE(g_poly_colour, 4, 0);
STORAGE(g_part_bitmap, 0, 1);
STORAGE(g_part_texture_coords, 0, 1);
STORAGE(g_poly_kind, 4, 0);
STORAGE(g_textures, 0, 1);
STORAGE(g_dirty_y1, 4, 0);
STORAGE(g_dirty_x0, 4, 0);
STORAGE(g_dirty_x1, 4, 0);
STORAGE(g_dirty_y0, 4, 0);
STORAGE(g_dirty, 4, 0);
STORAGE(g_line_flags, 1024, 0);
STORAGE(g_fill, 212, 7);
STORAGE(g_shade_near2, 0, 1);
STORAGE(g_shade_far2, 0, 1);
STORAGE(g_zbuf_cur, 0, 1);
STORAGE(g_shade_far, 0, 1);
STORAGE(g_shade_near, 0, 1);
STORAGE(g_grad_dy, 4, 0);
STORAGE(g_tri_cross, 4, 0);
STORAGE(g_tri_left, 4, 0);
STORAGE(g_tri_bottom, 0, 1);
STORAGE(g_tri_middle, 0, 1);
STORAGE(g_tri_top, 0, 1);
STORAGE(g_dy_mb, 4, 0);
STORAGE(g_inv_cross, 4, 0);
STORAGE(g_dx_mb, 4, 0);
STORAGE(g_dy_tb, 4, 0);
STORAGE(g_dx_tb, 4, 0);
STORAGE(g_dy_tm, 4, 0);
STORAGE(g_dx_tm, 4, 0);
STORAGE(g_grad_dx, 4, 0);
STORAGE(g_fill_cur, 0, 1);
STORAGE(g_fill_dst, 0, 1);
STORAGE(g_fill_zbuf, 0, 1);
STORAGE(g_fill_lines, 0, 1);
STORAGE(g_lights, 280, 0);
STORAGE(g_light_count, 4, 0);
STORAGE(g_light_bmax, 4, 0);
STORAGE(g_light_gmax, 4, 0);
STORAGE(g_light_ambient, 4, 0);
STORAGE(g_light_rmax, 4, 0);
STORAGE(g_light_b, 4, 0);
STORAGE(g_light_g, 4, 0);
STORAGE(g_light_r, 4, 0);
STORAGE(g_left_step, 0, 1);
STORAGE(g_left_switch, 0, 1);
STORAGE(g_span_du, 4, 0);
STORAGE(g_edge_step, 0, 1);
STORAGE(g_span_tex_w, 4, 0);
STORAGE(g_span_dv, 4, 0);
STORAGE(g_span_dlight_hi, 4, 0);
STORAGE(g_span_dfade_hi, 4, 0);
STORAGE(g_span_dlight_lo, 4, 0);
STORAGE(g_span_dfade_lo, 4, 0);
STORAGE(g_span_dv_hi, 4, 0);
STORAGE(g_span_uv_kind, 4, 0);
STORAGE(g_span_rows, 4, 0);
STORAGE(g_pcx_header, 128, 0);
STORAGE(g_img_line, 4096, 0);
STORAGE(g_lbm_pbm, 2, 0);
STORAGE(g_pcx_row_bytes, 2, 0);
STORAGE(g_gif_prefix, 8192, 0);
STORAGE(g_gif_suffix, 4096, 0);
STORAGE(g_gif_stack, 4097, 0);
STORAGE(g_fade_r, 256, 0);
STORAGE(g_fade_g, 256, 0);
STORAGE(g_fade_b, 256, 0);
STORAGE(g_pal_g, 256, 0);
STORAGE(g_red_to_rgb15, 512, 0);
STORAGE(g_fade_tables, 4352, 0);
STORAGE(g_pal_b, 256, 0);
STORAGE(g_pal_hicolour, 512, 0);
STORAGE(g_inverse, 32768, 0);
STORAGE(g_blue_to_rgb15, 512, 0);
STORAGE(g_green_to_rgb15, 512, 0);
STORAGE(g_shade_tables, 32768, 0);
STORAGE(g_base_r, 256, 0);
STORAGE(g_base_g, 256, 0);
STORAGE(g_base_b, 256, 0);
STORAGE(g_pal_r, 256, 0);
STORAGE(g_light_tables, 8448, 0);
STORAGE(g_blend, 65536, 0);
STORAGE(g_fog_b, 4, 0);
STORAGE(g_fog_index4, 4, 0);
STORAGE(g_fog_r, 4, 0);
STORAGE(g_fog15, 4, 0);
STORAGE(g_fog_g, 4, 0);
STORAGE(g_poly_verts, 1400, 0);
STORAGE(g_clip_verts, 800, 0);

const GameVariable game_variables[] = {
    {0xf0873, g_transporter_empty_title, "b", 0},
    {0xf9a82, debris_inherited_speed, "i", 1},
    {0x101cac, g_fixed24_scale, "i", 1},
    {0x102880, g_ctype_table, "476b", 1},
    {0x102a5c, g_lights_running, "i", 1},
    {0x102a60, g_save_sections, "9(if)", 1},
    {0x102aa8, g_ini_name, "p", 1},
    {0x102aac, g_sound_port, "i", 1},
    {0x102ab0, g_sound_irq, "i", 1},
    {0x102ab4, g_sound_dma, "i", 1},
    {0x102ab8, g_video_mode, "i", 1},
    {0x102abc, g_speech_text_enabled, "b", 1},
    {0x102ac0, g_music_volume, "i", 1},
    {0x102ac4, g_sound_volume, "i", 1},
    {0x102ac8, sound_driver_choices, "pi11(pi)", 1},
    {0x102b28, sound_rate_choices, "pi8(pi)", 1},
    {0x102b70, g_options, "18(p4bp)", 1},
    {0x102c8c, g_credits_ramp_colours, "24b", 1},
    {0x102ed8, g_movie_palette_data, "b", 0},
    {0x102f08, g_movie_static_obj, "b", 0},
    {0x102f10, g_movie_inited, "i", 0},
    {0x102f14, g_choice_position, "2h", 1},
    {0x102f18, g_bubble_position, "2h", 1},
    {0x102f1c, g_window_theme_default, "24b", 1},
    {0x102f34, g_popup_theme, "24b", 1},
    {0x102f4c, g_scrolling_text_theme, "24b", 1},
    {0x102f64, g_stand_in_sprite, "p", 0},
    {0x102f68, g_stand_in_speaker, "i", 1},
    {0x102f6c, g_scroll_area, "4h", 1},
    {0x102f74, g_scroll_buttons, "2h", 1},
    {0x102f78, g_bg_handle, "i", 1},
    {0x102f7c, g_bg_ticks_per_2k, "i", 1},
    {0x102f80, g_pan_enabled, "i", 1},
    {0x102f84, g_next_pan, "i", 1},
    {0x102f88, g_sound_cues, "60(ip)", 1},
    {0x103168, g_text_moon_name_prefix, "p", 1},
    {0x10316c, g_text_moon_name_middle, "p", 1},
    {0x103170, g_text_moon_name_suffix, "p", 1},
    {0x103180, g_text_gravity_radiation_subspace, "p", 1},
    {0x103184, g_text_distortion_danger_avoid, "p", 1},
    {0x103188, g_text_reduced_sensor_range_hull_ero, "p", 1},
    {0x10318c, g_text_danger_use_caution_possibl, "p", 1},
    {0x103190, g_text_damage_in_high_gradient_areas, "p", 1},
    {0x103194, g_text_subspace_distortion_danger, "p", 1},
    {0x103198, g_text_drive_with_care, "p", 1},
    {0x10319c, g_text_stress_possible_coil_failure, "p", 1},
    {0x1031a8, g_text_extreme_radiation_subspace, "p", 1},
    {0x1031ac, g_text_nebula_danger_avoid, "p", 1},
    {0x1031b4, g_text_known_zone_of_influence, "p", 1},
    {0x1031b8, g_text_light_year, "p", 1},
    {0x1031bc, g_text_light_years, "p", 1},
    {0x1031c0, g_text_this_is_a_class, "p", 1},
    {0x1031c4, g_text_white_dwarf, "p", 1},
    {0x1031c8, g_text_star, "p", 1},
    {0x1031cc, g_text_with_an_absolute_magnitude_of, "p", 1},
    {0x1031d0, g_text_it_belongs_to_a_binary_star_syst, "p", 1},
    {0x1031d4, g_text_sister_star, "p", 1},
    {0x1031d8, g_text_of_absolute_magnitude, "p", 1},
    {0x1031dc, g_text_this_star_is_currently_unscanned, "p", 1},
    {0x1031e0, g_text_it_possesses_no_planets, "p", 1},
    {0x1031e4, g_text_it_possesses_1_planet, "p", 1},
    {0x1031e8, g_text_planets, "p", 1},
    {0x1031ec, g_text_which_is_known_to_be_uninhabited, "p", 1},
    {0x1031f0, g_text_which_is_known_to_be_inhabited, "p", 1},
    {0x1031f4, g_text_none, "p", 1},
    {0x1031f8, g_text_both, "p", 1},
    {0x1031fc, g_text_all, "p", 1},
    {0x103200, g_text_of_which_is_known_to_be_inhabite, "p", 1},
    {0x103204, g_text_of_which_are_known_to_be_inhabit, "p", 1},
    {0x103208, g_text_orbits_this_system, "p", 1},
    {0x10320c, g_text_this_star_system_has_an_asteroid, "p", 1},
    {0x10326c, g_text_moon_is_a_class, "p", 1},
    {0x103270, g_text_moon, "p", 1},
    {0x103274, g_text_this_is_a_federation, "p", 1},
    {0x103278, g_text_status_fully_operational, "p", 1},
    {0x10327c, g_text_current_status_of_this_unit_is, "p", 1},
    {0x103280, g_text_fully_operational, "p", 1},
    {0x103284, g_text_operational_awaiting_resupply, "p", 1},
    {0x103288, g_text_partially_operational, "p", 1},
    {0x10328c, g_text_non_operational, "p", 1},
    {0x103290, g_text_unknown_contact_lost, "p", 1},
    {0x103294, g_text_stardate_46254_5, "p", 1},
    {0x103298, g_text_it_possesses, "p", 1},
    {0x10329c, g_text_neither, "p", 1},
    {0x1032a0, g_text_relay_destroyed_by_romulan_fleet, "p", 1},
    {0x1032a4, g_text_outpost_destroyed_by_romulan_fle, "p", 1},
    {0x1032a8, g_text_outpost_destroyed_by_aliens, "p", 1},
    {0x1032b8, g_mono_saved_attr, "b", 1},
    {0x1032bc, g_key_command, "i", 1},
    {0x1032c0, g_keypad_codes, "19i", 1},
    {0x10330c, g_cheat_word, "32b", 1},
    {0x10332c, g_cheat_match_index, "i", 1},
    {0x103330, g_cheat_list, "15p", 1},
    {0x10336c, g_mono_mouse, "p", 1},
    {0x103370, g_mono_attr, "b", 1},
    {0x103374, g_double_frame, "18b", 1},
    {0x103388, g_single_frame, "18b", 1},
    {0x10339c, g_type_sizes, "72i", 1},
    {0x1034bc, g_window_template, "3(p2i2p4b)", 1},
    {0x103504, g_field_template, "67(p2i2p4b)", 1},
    {0x103b4c, g_text_object_struct, "252(p2i2p4b)", 1},
    {0x1052f8, g_current_font, "p", 0},
    {0x1052fc, g_font_table, "10p", 0},
    {0x105340, g_screen_width, "i", 0},
    {0x105344, g_screen_height, "i", 0},
    {0x10534c, g_frame_buffer, "p", 1},
    {0x150350, g_screen_row_table, "1024i", 0},
    {0x151350, g_vesa_banks_per_window, "p", 0},
    {0x151358, g_display_busy, "i", 0},
    {0x15135c, g_palette_fade, "i", 0},
    {0x158384, g_mouse_x, "i", 0},
    {0x158388, g_mouse_y, "i", 0},
    {0x158394, g_mouse_buttons, "i", 0},
    {0x158398, g_screen_double_flag, "i", 1},
    {0x1583a8, g_cursor_width, "i", 1},
    {0x1583ac, g_cursor_height, "i", 1},
    {0x1583b0, g_cursor_hotspot_x, "i", 0},
    {0x1583b4, g_cursor_hotspot_y, "i", 0},
    {0x1583b8, g_cursor_shape, "p", 1},
    {0x1583e8, g_cursor_default_image, "b", 0},
    {0x159554, g_game_clock, "i", 0},
    {0x15975c, g_health_row_empty, "12b", 1},
    {0x159768, g_health_row_ok, "12b", 1},
    {0x159774, g_health_row_stunned, "12b", 1},
    {0x159780, g_away_contact_answers, "3p", 1},
    {0x15978c, g_facing_steps, "16i", 1},
    {0x1597cc, g_away_locked_cursor, "i", 1},
    {0x1597d0, g_away_hover_id, "i", 1},
    {0x1597d4, g_away_verb_names, "4p", 1},
    {0x1597e4, g_arrival_music, "7(p2i)", 1},
    {0x159838, g_advice_speakers, "10(pi)", 1},
    {0x159888, g_cursor_images, "12(4hp)", 1},
    {0x159918, g_tricord_static_obj, "b", 0},
    {0x159920, g_tricord_beam_constructed, "i", 0},
    {0x159924, g_phaser_muzzle_offsets, "b", 1},
    {0x159d5c, g_phasanim_static_obj, "b", 0},
    {0x159d64, g_static_init_stage, "i", 0},
    {0x159d68, g_tab_on_images, "3i", 1},
    {0x159d74, g_tab_off_images, "6i", 1},
    {0x159d8c, g_text_stars, "p", 1},
    {0x159d90, g_text_grid, "p", 1},
    {0x159d94, g_text_federation, "p", 1},
    {0x159d98, g_text_romulan, "p", 1},
    {0x159d9c, g_text_neutral, "p", 1},
    {0x159da0, g_text_nebula, "p", 1},
    {0x159da4, g_text_nonaligned, "p", 1},
    {0x159da8, g_text_inhabited, "p", 1},
    {0x159dac, g_text_starbases, "p", 1},
    {0x159db0, g_text_accessing_astrogation_charts, "p", 1},
    {0x159db4, g_text_no_planets, "p", 1},
    {0x159db8, g_text_updating_records_per_sensor_log, "p", 1},
    {0x159dbc, g_text_unscanned_star_system, "p", 1},
    {0x159dc0, g_text_sector_aligned_with_federation, "p", 1},
    {0x159dc4, g_text_sector_aligned_with_romulans, "p", 1},
    {0x159dc8, g_text_this_sector_is_nonaligned, "p", 1},
    {0x159dcc, g_text_sector_in_z_tarnis_nebula, "p", 1},
    {0x159dd0, g_text_this_sector_is_in_the_neutral_zo, "p", 1},
    {0x159dd4, g_voice_systems_shown, "p", 1},
    {0x159dd8, g_voice_systems_hidden, "p", 1},
    {0x159ddc, g_voice_grid_shown, "p", 1},
    {0x159de0, g_voice_grid_hidden, "p", 1},
    {0x159de4, g_voice_allegiance_filter_lines, "p", 1},
    {0x159e0c, g_voice_inhabited_shown, "p", 1},
    {0x159e10, g_voice_inhabited_hidden, "p", 1},
    {0x159e14, g_voice_starbases_shown, "p", 1},
    {0x159e18, g_voice_starbases_hidden, "p", 1},
    {0x159e1c, g_voice_quasaroid_selected, "p", 1},
    {0x159e20, g_voice_subspace_vortex_selected, "p", 1},
    {0x159e24, g_voice_ion_storm_selected, "p", 1},
    {0x159e28, g_voice_black_hole_selected, "p", 1},
    {0x159e2c, g_voice_sector_alignment_lines, "6p", 1},
    {0x159e44, g_voice_max_warp_selected, "p", 1},
    {0x159e48, g_voice_engaging, "p", 1},
    {0x159e4c, g_voice_too_far_for_impulse, "p", 1},
    {0x159e50, g_voice_quasaroid, "p", 1},
    {0x159e54, g_voice_subspace_vortex, "p", 1},
    {0x159e58, g_voice_ion_storm, "p", 1},
    {0x159e5c, g_voice_black_hole, "p", 1},
    {0x159e60, g_voice_too_far_warp_unavailable, "p", 1},
    {0x159e64, g_voice_max_warp_unavailable, "p", 1},
    {0x159e68, g_text_gas_supergiant_planet_within_its, "16p", 1},
    {0x159ea8, g_warp_movies, "5p", 1},
    {0x159ebc, g_departure_movie, "b", 1},
    {0x159ec0, g_astro_map_clip, "4i", 1},
    {0x159ed0, g_allegiance_colours, "5h", 1},
    {0x159eda, g_star_pictures, "14h", 1},
    {0x159ef6, g_planet_sizes, "32h", 1},
    {0x159f38, g_known_places, "23(i6h)", 1},
    {0x15a0a8, g_panel_rects, "20i", 1},
    {0x15a0f8, g_speed_delay, "i", 1},
    {0x15a0fc, g_astro_cursor_cube_points, "3i", 1},
    {0x15a108, g_astro_distance_line_points, "3i", 1},
    {0x15a114, g_astro_course_line_points, "3i", 1},
    {0x15a120, g_astro_space_map_points, "3i", 1},
    {0x15a12c, g_remark_allegiances, "16h", 1},
    {0x15a14c, g_remarks_neutral_zone, "5h", 1},
    {0x15a156, g_remarks_romulan_space, "4h", 1},
    {0x15a15e, g_remarks_romulan_invasion, "4h", 1},
    {0x15a166, g_remarks_nebula, "6h", 1},
    {0x15a172, g_remarks_federation, "3h", 1},
    {0x15a178, g_story_bodies, "5i", 1},
    {0x15a18c, astromap_star_radii, "7i", 1},
    {0x15a1a8, astromap_body_radii, "16i", 1},
    {0x15a1e8, g_computer_view_clip, "4i", 1},
    {0x15a1f8, g_computer_entry_ids, "72h", 1},
    {0x15a288, g_computer_reading_table, "105i", 1},
    {0x15a42c, g_voice_computer_damaged, "p", 1},
    {0x15a430, g_voice_computer_offline, "p", 1},
    {0x15a434, g_voice_computer_impaired, "p", 1},
    {0x15a438, g_voice_computer_ready, "p", 1},
    {0x15a43c, encounter_required_radius, "70h", 1},
    {0x15a4c8, g_fractal_random_range, "i", 1},
    {0x15a4cc, g_fractal_scale, "i", 1},
    {0x15b0d0, g_planet_palettes, "8p", 1},
    {0x15b0f0, g_planet_classes, "256(h2bqh2bh2b)", 1},
    {0x15c4f0, g_terrain_flat_height, "i", 1},
    {0x15c4f4, g_quarter_sine, "4097i", 1},
    {0x1604f8, g_planet_budget, "b", 1},
    {0x1604fc, g_planet_numerals, "50b", 1},
    {0x160530, g_moon_letters, "10b", 1},
    {0x16053a, g_orbit_distances, "17h", 1},
    {0x16055c, g_body_encounters, "5f", 1},
    {0x160574, tbl_binary_star_mag, "70h", 1},
    {0x160600, g_damage_voice_files, "14p", 1},
    {0x160638, g_damage_chances, "28h", 1},
    {0x16068c, g_sector_music, "512h", 1},
    {0x160a8c, g_bridge_music_state, "i", 1},
    {0x160a90, g_bridge_music_cur, "i", 1},
    {0x160a94, g_bridge_hotspots, "11(p6ipi)", 1},
    {0x160c20, g_bridge_crew_sprites, "5(ip3ip)", 1},
    {0x160c98, g_bridge_door_menu, "3(pi)", 1},
    {0x160cb0, g_bridge_view_animation, "i", 1},
    {0x160cb4, g_energize_dissolve_masks, "28i", 1},
    {0x160d24, beam_overlay_names, "2p", 1},
    {0x160d2c, beam_samples, "4p", 1},
    {0x160d3c, g_warp_fuel_table, "90i", 1},
    {0x160ea4, g_impulse_distance_table, "9i", 1},
    {0x160ec8, g_whole_warp_power_rates, "9i", 1},
    {0x160eec, g_warp9_warp_power_rates, "8h", 1},
    {0x160efc, g_whole_warp_impulse_power_rates, "9i", 1},
    {0x160f20, g_warp9_impulse_power_rates, "10h", 1},
    {0x160f34, g_impulse_speed_power_rates, "10h", 1},
    {0x160f48, g_low_warp_delay_hours, "8h", 1},
    {0x160f58, g_high_warp_delay_units, "10h", 1},
    {0x160f6c, g_transp_pads, "4(7ip)", 1},
    {0x160fec, g_pad_enter_path, "6(2i4h)", 1},
    {0x16104c, g_pad_exit_path, "4(2i4h)", 1},
    {0x16119c, g_mission_parties, "8(5ip)", 1},
    {0x16125c, g_transporter_crew_voice_ids, "9i", 1},
    {0x161280, g_transporter_row_y, "6i", 1},
    {0x161298, g_transporter_item_x, "5i", 1},
    {0x1612ac, g_transporter_hit_left, "i", 1},
    {0x1612b0, g_transporter_hit_right, "4i", 1},
    {0x1612c0, g_transporter_slot_pos_table, "18h", 1},
    {0x1612e4, g_transp_sounds, "p4bp", 1},
    {0x1612f8, g_transporter_open_sfx, "p", 0},
    {0x161304, g_transporter_close_sfx, "p", 0},
    {0x161310, g_transporter_slider_sound, "p", 0},
    {0x161314, g_transporter_anim_state, "i", 1},
    {0x161318, g_transp_list_mode, "i", 1},
    {0x16131c, g_transporter_picked_row, "i", 1},
    {0x161320, g_transporter_enabled, "i", 1},
    {0x161324, g_text_picard_spt, "9p", 1},
    {0x161348, g_transporter_door_menu, "3(pi)", 1},
    {0x161360, g_last_difficulty_mech, "i", 1},
    {0x161364, g_unit_gauges, "70(10i2p)", 1},
    {0x162084, g_engineering_image_buttons, "3(4b13i2p)", 1},
    {0x162144, g_engineering_mode_switches, "4b17i2p4i2p", 1},
    {0x1621ac, g_engineering_rect_controls, "59(4ip)", 1},
    {0x162648, g_engineering_labels, "13(6ip)", 1},
    {0x1627b4, g_engineering_panel_buttons, "5(4b2p13i)", 1},
    {0x1628f4, g_engineering_hotspots, "152h", 1},
    {0x162a24, g_scanner_channel, "i", 1},
    {0x162a28, enterprise_unit_defaults, "5460b", 1},
    {0x163f7c, other_ship_unit_defaults, "3120b", 1},
    {0x164bac, g_shield_unit_order, "8i", 1},
    {0x164bcc, g_light_saved_index, "i", 1},
    {0x164bd0, g_gl_drawn_power_used, "i", 1},
    {0x164bd4, g_gl_drawn_power_available, "i", 1},
    {0x164bd8, g_gl_drawn_repair_power, "i", 1},
    {0x164bdc, g_life_support_last, "i", 1},
    {0x164be0, g_last_unit_audio_slot, "i", 1},
    {0x164be4, g_unit_audio_slots, "3(p3ip)", 1},
    {0x164c20, g_unit_speaker_volumes, "11i", 1},
    {0x164c4c, g_unit_cues, "132(i2p2i)", 1},
    {0x1656a8, display_status_bands, "11f", 1},
    {0x1656d4, g_ai_reserve_units, "8i", 1},
    {0x1656f4, g_ai_secondary_units, "9i", 1},
    {0x165718, g_ai_tertiary_units, "6i", 1},
    {0x165730, g_ai_weapon_units, "6i", 1},
    {0x165748, g_ai_sensor_phaser_units, "5i", 1},
    {0x16575c, g_ai_auxiliary_units, "4i", 1},
    {0x16576c, g_ai_shield_units, "12i", 1},
    {0x16579c, g_ai_side_impulse_units, "4i", 1},
    {0x1657ac, g_ai_computer_warp_units, "4i", 1},
    {0x1657bc, g_ai_all_units, "33i", 1},
    {0x165840, ship_debris_prefixes, "13p", 1},
    {0x165874, g_text_boom_spr, "184p", 1},
    {0x165b54, tactic_keyword_names, "1104b", 1},
    {0x165fa4, tactic_relation_names, "168b", 1},
    {0x16604c, tactic_op_names, "384b", 1},
    {0x1661e4, tactic_axis_names, "192b", 1},
    {0x1662bc, tactic_when_handlers, "51f", 1},
    {0x166388, g_tactic_actions, "41f", 1},
    {0x16642c, g_last_difficulty, "i", 1},
    {0x166430, g_space_target_id, "i", 1},
    {0x166434, g_scanner_row_table, "21(4ip)", 1},
    {0x1665d8, g_space_unused_panel, "5(4b6i)", 1},
    {0x166664, g_space_panel_scanner, "2(12i14p)", 1},
    {0x166734, g_space_panel_cyclers, "8(12i3pi)", 1},
    {0x166934, g_space_panel_lights, "4b17i2p4i2p", 1},
    {0x16699c, g_space_panel_gauges, "8(10i2p)", 1},
    {0x166b1c, g_space_panel_tabs, "6(4b2p13i)", 1},
    {0x166c9c, g_space_panel_tab_buttons, "7(4b13i3p2ip2i)", 1},
    {0x166f04, g_space_panel_buttons, "28(4b13i2p)", 1},
    {0x167604, g_space_panel_pictures, "11(6ip)", 1},
    {0x167744, g_ui_mode, "i", 1},
    {0x167748, g_star_field_half_x, "i", 1},
    {0x16774c, g_star_field_half_y, "i", 1},
    {0x167750, g_camera_axis_x, "3i", 1},
    {0x16775c, g_camera_axis_z, "3i", 1},
    {0x167768, g_axis_x, "3i", 1},
    {0x167774, g_axis_z, "3i", 1},
    {0x167780, g_phaser_bank_c_primary, "9i", 1},
    {0x1677a4, g_phaser_bank_c_secondary, "18i", 1},
    {0x1677ec, g_phaser_bank_b_primary, "9i", 1},
    {0x167810, g_phaser_bank_b_secondary, "18i", 1},
    {0x167858, g_phaser_bank_a_primary, "9i", 1},
    {0x16787c, g_phaser_bank_a_secondary, "18i", 1},
    {0x1678c4, g_phaser_bank_f_primary, "9i", 1},
    {0x1678e8, g_phaser_bank_f_secondary, "18i", 1},
    {0x167930, g_phaser_bank_d_primary, "9i", 1},
    {0x167954, g_phaser_bank_d_secondary, "18i", 1},
    {0x16799c, g_phaser_bank_e_primary, "9i", 1},
    {0x1679c0, g_phaser_bank_e_secondary, "18i", 1},
    {0x167a08, g_phaser_bank_g_secondary, "18i", 1},
    {0x167a50, g_phaser_bank_g_primary, "9i", 1},
    {0x167a74, g_phaser_bank_h_secondary, "18i", 1},
    {0x167abc, g_phaser_bank_h_primary, "9i", 1},
    {0x167ae0, g_tex_power_percent, "i", 1},
    {0x167ae4, g_grid_static_on, "b", 1},
    {0x167ae5, g_grid_ships_flash_on, "b", 1},
    {0x167ae8, g_grid_view, "8i", 1},
    {0x167b08, g_tex_ship_table, "13i", 1},
    {0x167b3c, ship_rotation_curve, "84i", 1},
    {0x167c8c, ship_throttle_curve, "39i", 1},
    {0x167d28, ship_turn_speed_limit, "i", 1},
    {0x167d2c, ship_turn_at_speed, "30i", 1},
    {0x167da4, g_camera_mode_params, "21i", 1},
    {0x167df8, g_camera_lifetimes, "40i", 1},
    {0x167e98, g_camera_update_funcs, "16f", 1},
    {0x167ed8, g_camera_fly_by_func, "f", 1},
    {0x167ee4, g_camera_zoom, "i", 1},
    {0x167ee8, g_scanner_last_value, "i", 1},
    {0x167eec, g_scanner_dorsal_active, "i", 1},
    {0x167ef0, g_text_chodak_warship, "11p", 1},
    {0x167f1c, g_scanner_grid_cells, "8i", 1},
    {0x167f3c, g_text_dorsal_fore, "20p", 1},
    {0x167f8c, g_viewscr_trigger_arg, "i", 1},
    {0x167f90, g_ship_explosion_active, "b", 1},
    {0x167f91, g_space_menu_enabled, "b", 1},
    {0x167f94, g_space_selection_active, "i", 1},
    {0x167f98, ship_model_ranges, "22i", 1},
    {0x167ff0, g_ship_names, "11p", 1},
    {0x16801c, g_ship_type_effects, "11(4bi)", 1},
    {0x168074, g_text_shield_spr, "p", 1},
    {0x168078, g_text_phaser_spr, "p", 1},
    {0x16807c, g_text_photon_spr, "p", 1},
    {0x168080, g_text_phaser_mac, "p", 1},
    {0x168084, g_text_photon_mac, "p", 1},
    {0x16808c, ship_default_speed, "11i", 1},
    {0x1680b8, g_tactics_files, "7(ip)", 1},
    {0x1680f0, g_menu_selected, "i", 1},
    {0x1680f4, g_help_bindings_default, "74i", 1},
    {0x16821c, g_help_key_names, "74p", 1},
    {0x168344, g_text_pitch_down, "16p", 1},
    {0x168384, g_help_gouraud_on, "i", 1},
    {0x168388, g_help_detail_level, "i", 1},
    {0x16838c, g_space_view, "7i", 1},
    {0x1683a8, g_3d_handle, "i", 1},
    {0x1683ac, g_talk_animation, "i", 1},
    {0x1683b0, g_idle_animation, "i", 1},
    {0x1683b4, g_last_voices, "3p", 1},
    {0x1683c0, g_replay_recording, "i", 1},
    {0x1683c4, g_loaded_screen, "i", 1},
    {0x1683c8, g_step_directions, "3b", 1},
    {0x1683cc, g_loaded_world, "i", 1},
    {0x1683d0, g_startup_actions, "20i", 1},
    {0x168420, g_trigger_tests, "10f", 1},
    {0x168448, g_crew_rank, "9i", 1},
    {0x16846c, g_crew_hurt_voice, "9h", 1},
    {0x168484, g_stock_fail_table, "59(3ip)", 1},
    {0x168838, g_crt_stderr, "pip4ip", 1},
    {0x168ac8, g_cos_table, "4097i", 1},
    {0x16cacc, g_matrix_depth, "i", 0},
    {0x16cad0, g_render_scale, "i", 0},
    {0x16cad4, g_texture_dir, "80b", 1},
    {0x16cb24, g_object_dir, "80b", 1},
    {0x16cb74, g_zbuf_limit, "i", 0},
    {0x16cb78, g_zbuf_size, "i", 0},
    {0x16cb7c, g_zbuf, "p", 0},
    {0x16cb80, g_lib3d_work, "p", 0},
    {0x16cb84, g_zbuf_external, "i", 0},
    {0x16cb88, g_left_switch_fns, "12f", 1},
    {0x16cbb8, g_left_step_fns, "12f", 1},
    {0x16cbe8, g_lbm_bitmask, "8b", 1},
    {0x16cbf0, g_lbm_planebit, "8b", 1},
    {0x16cbf8, g_lbm_bmhd, "p", 0},
    {0x16cbfc, g_lbm_body, "p", 0},
    {0x16cc00, g_lbm_cmap, "p", 0},
    {0x16cc04, g_gif_masks, "13h", 1},
    {0x16cc24, g_gif_step, "5h", 1},
    {0x16cc2e, g_gif_start, "5h", 1},
    {0x1888a8, g_raster_unused_flag, "i", 0},
    {0x1894e8, g_lights_next_tick, "i", 0},
    {0x1894ec, g_lights_top, "11b", 0},
    {0x1894f8, g_lights_bottom, "14b", 0},
    {0x189508, g_savegame_index, "i", 0},
    {0x18952c, g_admin_slot, "i", 0},
    {0x189530, g_admin_title, "p", 0},
    {0x189534, g_admin_mode, "b", 0},
    {0x189535, g_options_changed, "b", 0},
    {0x189538, g_admin_sprite, "p", 0},
    {0x18953c, g_admin_buttons, "3p", 0},
    {0x189548, g_admin_images, "p", 0},
    {0x18954c, g_admin_panel, "p", 0},
    {0x189550, g_admin_lights, "p", 0},
    {0x189554, g_sound_driver_id, "i", 0},
    {0x189558, g_sound_enabled, "b", 0},
    {0x189559, g_ambient_enabled, "b", 0},
    {0x18955a, g_voices_on, "b", 0},
    {0x18955b, g_movies_enabled, "b", 0},
    {0x18955c, g_difficulty, "i", 0},
    {0x189560, g_install_path, "144b", 0},
    {0x1895f0, g_cd_path, "144b", 0},
    {0x189680, g_vbe_enabled, "b", 0},
    {0x1896a0, g_engineering_env, "p", 0},
    {0x1896a4, g_space_env, "p", 0},
    {0x1896a8, g_player_systems, "p", 0},
    {0x1896ac, g_mono_enabled, "i", 0},
    {0x1896b0, g_palette_busy, "i", 0},
    {0x1896b4, g_clip_rect, "4i", 0},
    {0x1896c4, g_palette_dirty, "b", 0},
    {0x1896e0, zipfd, "i", 0},
    {0x1896e4, zipfn, "64b", 0},
    {0x189748, g_fvf_use_vbe, "i", 0},
    {0x18a5fc, g_teaser_prompted, "b", 0},
    {0x18a600, g_fvf_params, "10hp2hp6h", 0},
    {0x18a62c, g_movie_count, "i", 0},
    {0x18a630, g_movie_table, "p", 0},
    {0x18a634, g_window_last_key, "i", 0},
    {0x18a63c, g_window_sprite_mode, "i", 0},
    {0x18a640, g_managed_window_count, "i", 0},
    {0x18a644, g_window_list, "256p", 0},
    {0x18aa44, g_main_window, "4p2i8h2i2p", 0},
    {0x18aa7c, g_dialog_images, "p", 0},
    {0x18aa80, g_icon_count, "i", 0},
    {0x18aa84, g_icon_map, "p", 0},
    {0x18aa88, g_window_events_busy, "i", 0},
    {0x18aa8c, g_talk_tick, "f", 0},
    {0x18aa90, g_window_previous_mouse, "6bh10i", 0},
    {0x18aac0, g_window_mouse, "6bh10i", 0},
    {0x18aaf0, g_window_item_count, "i", 0},
    {0x18aaf4, g_talk_x, "h", 0},
    {0x18aaf6, g_talk_y, "h", 0},
    {0x18aaf8, g_talk_hidden_sprite, "p", 0},
    {0x18aafc, g_resource_zip, "", 0},
    {0x18ee68, g_bg_write_ptr, "p", 0},
    {0x18ee6c, g_bg_remaining, "i", 0},
    {0x18ee70, g_bg_loaded, "i", 0},
    {0x18ee74, g_mixer_busy, "i", 0},
    {0x18ee78, g_playing_samples, "p", 0},
    {0x18ee7c, g_ambient_name, "11b", 0},
    {0x18ee8a, g_ambient_loops, "b", 0},
    {0x18ee8c, g_ambient_loop_offset, "i", 0},
    {0x18ee90, g_ambient_volume, "i", 0},
    {0x18ee94, g_ambient_sample, "p", 0},
    {0x18ee98, g_sprite_samples, "2p", 0},
    {0x18eea0, g_timer_lock_start, "b", 0},
    {0x18eea1, g_sound_driver_up, "b", 0},
    {0x18eea2, g_timer_lock_end, "b", 0},
    {0x18eea3, g_streamer_lock_start, "b", 0},
    {0x18eea4, g_sound_caps, "2i", 0},
    {0x18ef10, g_sound_driver, "i", 0},
    {0x18ef14, g_slot_buffers, "524288b", 0},
    {0x20ef14, g_slot_handles, "4i", 0},
    {0x20ef24, g_free_slots, "4b", 0},
    {0x20ef28, g_free_slot_count, "i", 0},
    {0x20ef2c, g_driver_fill, "f", 0},
    {0x20ef34, g_movie_sound_driver, "i", 0},
    {0x20ef38, g_slot_requests, "8(p5if5i)", 0},
    {0x20f2d8, g_silence, "256b", 0},
    {0x20f3d8, g_streamer_lock_end, "b", 0},
    {0x20f3dc, g_volume_fade, "i", 0},
    {0x20f3e0, g_volume_level, "i", 0},
    {0x20f3e4, g_palette_level, "i", 0},
    {0x20f3e8, g_faded_palette, "768b", 0},
    {0x20f6e8, g_palette, "768b", 0},
    {0x20f9e8, g_sprite_path_buf, "20b", 0},
    {0x20f9fc, g_sprite_update_busy, "i", 0},
    {0x20fa00, g_sprite_update_depth, "i", 0},
    {0x20fa04, g_sprite_lst, "p", 0},
    {0x20fa08, g_sprite_name_count, "i", 0},
    {0x20fa0c, g_sprite_name_table, "p", 0},
    {0x20fa10, g_sprite_table, "b", 0},
    {0x20fa14, g_sprite_update_deferred, "i", 0},
    {0x20fa18, g_sprite_head, "p", 0},
    {0x20fa1c, g_dpmi_memory, "12i", 0},
    {0x20fa4c, g_mem_alloc_list, "p", 0},
    {0x20fa50, g_mem_current, "i", 0},
    {0x20fa54, g_mem_minimum, "i", 0},
    {0x20fa58, g_mem_maximum, "i", 0},
    {0x20fa5c, g_mono_text, "256b", 0},
    {0x20fb5c, g_mono_column, "b", 0},
    {0x20fb5d, g_mono_row, "b", 0},
    {0x20fb60, g_cheat_pos, "i", 0},
    {0x20fb64, g_cheat_active, "i", 0},
    {0x20fb68, g_key_polling, "i", 0},
    {0x20fb6c, g_keypad_held, "p", 0},
    {0x20fb70, g_cheat_enabled, "i", 0},
    {0x20fb74, g_flight_cheat_menu_active, "i", 0},
    {0x20fb78, g_flight_cheat_menu_deadline, "i", 0},
    {0x20fb7c, g_key, "3ip", 0},
    {0x20fb90, g_field_text, "80b", 0},
    {0x20fbe0, g_line_text, "80b", 0},
    {0x20fc30, g_mono_mouse_column, "i", 0},
    {0x20fc34, g_mono_mouse_row, "i", 0},
    {0x20fc38, g_mono_mouse_cell, "p", 0},
    {0x20fc3c, g_mono_last_cell, "p", 0},
    {0x20fc40, g_mono_shown_attr, "b", 0},
    {0x20fc41, g_mono_cell_attr, "b", 0},
    {0x20fc44, g_mono_counter_text, "8b", 0},
    {0x20fc4c, g_mono_counter_cell, "p", 0},
    {0x20fc50, g_mono_status_cell, "p", 0},
    {0x20fc54, g_mono_modal_flag, "b", 0},
    {0x20fc58, g_mono_screen, "p", 0},
    {0x20fc5c, g_mono_print_window, "p", 0},
    {0x20fc60, g_mono_stdio_buf, "p", 0},
    {0x20fc64, g_mono_menus, "p", 0},
    {0x20fc6c, g_mono_menu_in, "i", 0},
    {0x20fca0, g_mono_icon_x, "i", 0},
    {0x20fca4, g_mono_icon_y, "i", 0},
    {0x20fca8, g_away_click_lock, "i", 0},
    {0x20fcac, g_away_phaser_frame, "i", 0},
    {0x20fcb0, g_away_in_world_tick, "i", 0},
    {0x20fcb4, g_away_in_tick, "i", 0},
    {0x20fcb8, g_away_phaser_redraw_time, "i", 0},
    {0x20fcc4, g_away_polys_on, "i", 0},
    {0x20fcc8, g_away_objs_on, "i", 0},
    {0x20fccc, g_away_bitmaps_on, "i", 0},
    {0x20fcd0, g_away_debug_menu, "p", 0},
    {0x20fcd4, g_away_objs_label, "p", 0},
    {0x20fcd8, g_away_bitmaps_label, "p", 0},
    {0x20fcdc, g_away_polys_label, "p", 0},
    {0x20fce0, g_away_verb_buttons, "12p", 0},
    {0x20fd10, g_away_item_windows, "6p", 0},
    {0x20fd28, g_away_screen_window, "p", 0},
    {0x20fd2c, g_away_status_window, "p", 0},
    {0x20fd30, g_away_person_window, "p", 0},
    {0x20fd34, g_away_hud_window, "p", 0},
    {0x20fd38, g_away_status_text, "p", 0},
    {0x20fd3c, g_away_status_buffer, "52b", 0},
    {0x20fd70, g_away_phaser_slider, "p", 0},
    {0x20fd74, g_away_phaser_panel, "p", 0},
    {0x20fd78, g_away_small_window, "p", 0},
    {0x20fd7c, g_away_scroll_up, "p", 0},
    {0x20fd80, g_away_scroll_down, "p", 0},
    {0x20fd84, g_away_use_started, "b", 0},
    {0x20fd85, g_ambience_arrival_playing, "b", 0},
    {0x20fd86, g_ambience_room_loaded, "b", 0},
    {0x20fd87, g_ambience_arrival_started, "b", 0},
    {0x20fd88, g_away_combadge_sound, "p", 0},
    {0x20fd8c, g_away_tricorder_sound, "p", 0},
    {0x20fd90, g_away_unused_sound, "p", 0},
    {0x20fd94, g_away_images, "p", 0},
    {0x20fd98, g_away_person_sprite, "p", 0},
    {0x20fd9c, g_away_drag_x, "h", 0},
    {0x20fd9e, g_away_drag_y, "h", 0},
    {0x20fda0, g_away_dragging, "b", 0},
    {0x20fda1, g_away_can_call_ship, "b", 0},
    {0x20fda4, g_away_person, "i", 0},
    {0x20fda8, g_away_verb, "b", 0},
    {0x20fdac, g_away_selected_item, "p", 0},
    {0x20fdb0, g_away_items_size, "i", 0},
    {0x20fdb4, g_away_first_item, "i", 0},
    {0x20fdb8, g_away_items_used, "i", 0},
    {0x20fdbc, g_away_items, "p", 0},
    {0x20fdc8, g_away_phaser_row, "i", 0},
    {0x20fdcc, g_away_cursor_mode, "i", 0},
    {0x20fdd0, g_chatter_interval_sec, "i", 0},
    {0x20fdd4, g_next_chatter_tick, "i", 0},
    {0x20fdd8, g_cursor_idle_anim, "4hp", 0},
    {0x20fde4, g_cursor_idle_frame, "i", 0},
    {0x20fde8, g_cursor_idle_images, "15(4hp)", 0},
    {0x20fe9c, g_cursor_bitmaps, "p", 0},
    {0x20fea0, g_cursor_current_slot, "i", 0},
    {0x20fea4, g_cursor_dpmi_arg, "i", 0},
    {0x20fea8, g_cursor_hidden, "b", 0},
    {0x20feac, g_window_item_busy, "i", 0},
    {0x20feb0, g_cursor_arrow, "4hp", 0},
    {0x20febc, g_cursor_cur, "4hp", 0},
    {0x20fec8, g_cursor_saved, "4hp", 0},
    {0x20fed4, g_cursor_depth, "i", 0},
    {0x20fed8, g_cursor_stack, "20(4hp)", 0},
    {0x20ffc8, g_cursor_stack_state, "20i", 0},
    {0x210018, g_walk_whole_length, "i", 0},
    {0x21001c, g_walk_whole_count, "i", 0},
    {0x210020, g_walk_closest_length, "i", 0},
    {0x210024, g_walk_closest_count, "i", 0},
    {0x210028, g_walk_whole_path, "p", 0},
    {0x21002c, g_walk_work_path, "p", 0},
    {0x210030, g_walk_closest_path, "p", 0},
    {0x21004c, g_tricord_resource, "p", 0},
    {0x210050, g_tricord_cursor, "p", 0},
    {0x210054, g_tricord_buttons, "5p", 0},
    {0x210068, g_tricord_numbers, "4p", 0},
    {0x210078, g_tricord_log_window, "p", 0},
    {0x21007c, g_tricord_active, "i", 0},
    {0x210080, g_tricord_page_top, "i", 0},
    {0x210084, g_tricord_page_item, "p", 0},
    {0x210088, g_tricord_topics, "p", 0},
    {0x21008c, g_tricord_picture, "p", 0},
    {0x210090, g_tricord_reading, "p", 0},
    {0x210094, g_tricord_entry_count, "i", 0},
    {0x210098, g_tricord_entries, "70i", 0},
    {0x2101b0, g_tricord_page_prev, "i", 0},
    {0x2101b4, g_tricord_last_index, "i", 0},
    {0x2101b8, g_tricord_scroll, "i", 0},
    {0x2101bc, g_tricord_visible_rows, "i", 0},
    {0x2101c0, g_phaser_beam, "8h4bph2b4hp10i8b4ib", 0},
    {0x21022c, g_astro_idle_counter, "i", 0},
    {0x210230, g_astro_idle_enabled, "i", 0},
    {0x210234, g_astro_rotate_clock, "i", 0},
    {0x210238, g_astro_speed_limited, "b", 0},
    {0x210258, g_astro_screen, "4b9i2q11i3h10b3h6bipi4hp", 0},
    {0x2102f0, g_selected, "6hi8h", 0},
    {0x210310, g_astro_skip_place, "6hi8h", 0},
    {0x210330, g_sector_names, "p", 0},
    {0x210334, g_bridge_pending_log_text, "p", 0},
    {0x210338, g_static_coord_pair, "6h", 0},
    {0x210344, g_course_place, "5h", 0},
    {0x210350, g_course_pending, "i", 0},
    {0x210354, g_course_warp, "i", 0},
    {0x210358, g_astro_idle_arg, "b", 0},
    {0x21035c, g_globe_gen_params, "4b6hip62h60p384b2p", 0},
    {0x210668, g_astro_images, "p", 0},
    {0x21066c, g_ending_requested, "b", 0},
    {0x21066d, g_astro_journey_flag, "b", 0},
    {0x210670, g_astro_mrg, "p", 0},
    {0x210674, g_engine_sprite, "p", 0},
    {0x210678, g_astro_course_panel, "p", 0},
    {0x21067c, g_astro_display_panel, "p", 0},
    {0x210684, g_astro_cursor_sound, "p", 0},
    {0x210688, g_astro_button_sound, "p", 0},
    {0x21068c, g_astro_saved_select_sound, "p", 0},
    {0x210690, g_astro_refusal_sound, "p", 0},
    {0x210694, g_sectors, "p", 0},
    {0x210698, g_universe_text_buf, "p", 0},
    {0x21069c, g_screen_tabs, "3p", 0},
    {0x2106a8, g_astro_map_window, "p", 0},
    {0x2106ac, g_astro_warp_impulse_button, "p", 0},
    {0x2106b0, g_astro_speed_button, "p", 0},
    {0x2106b4, g_astro_course_window, "p", 0},
    {0x2106b8, g_astro_engage_button, "p", 0},
    {0x2106bc, g_astro_space_view_button, "p", 0},
    {0x2106c0, g_astro_computer_button, "p", 0},
    {0x2106c4, g_astro_engineering_button, "p", 0},
    {0x2106c8, g_course_name, "64b", 0},
    {0x210708, g_place_name, "64b", 0},
    {0x210748, g_astro_drawn_planet_kind, "i", 0},
    {0x21074c, g_astro_drawn_planet_image, "i", 0},
    {0x210750, g_current_voice, "p", 0},
    {0x210754, g_box_count, "i", 0},
    {0x210758, g_body_states, "p", 0},
    {0x21075c, g_sector_body_base, "p", 0},
    {0x210760, g_ast_stat_script, "i", 0},
    {0x210764, g_ast_stat, "p", 0},
    {0x210768, g_speed_click, "i", 0},
    {0x21076c, g_ship_pos, "3i", 0},
    {0x210780, g_astgrid_view_matrix, "9i", 0},
    {0x2107a4, g_astgrid_origin, "3i", 0},
    {0x2107b0, g_astgrid_screen_center, "2h", 0},
    {0x2107b4, g_astgrid_view_distance, "i", 0},
    {0x2107b8, g_computer_init_done, "i", 0},
    {0x2107d8, g_computer_screen, "p", 0},
    {0x2107dc, g_computer_hilite_entry, "p", 0},
    {0x2107e0, g_computer_list_up_button, "p", 0},
    {0x2107e4, g_computer_list_down_button, "p", 0},
    {0x2107e8, g_computer_text_up_button, "p", 0},
    {0x2107ec, g_computer_text_down_button, "p", 0},
    {0x2107f0, encounter_local_position, "3i", 0},
    {0x2107fc, g_fractal_roughness, "i", 0},
    {0x210800, g_fractal_level, "i", 0},
    {0x210804, g_fractal_width, "h", 0},
    {0x210806, g_fractal_height, "h", 0},
    {0x210808, g_fractal_map, "p", 0},
    {0x21084c, g_universe_phrase, "h", 0},
    {0x21084e, g_gen_orbit, "b", 0},
    {0x21084f, g_moon_budget, "b", 0},
    {0x210850, g_system_planet_count, "b", 0},
    {0x21086c, g_music_index, "h", 0},
    {0x210870, g_universe_number_text, "104b", 0},
    {0x2108d8, g_bridge_tick_busy, "i", 0},
    {0x2108dc, g_bridge_journey_started, "i", 0},
    {0x2108fc, g_bridge_current_sector, "i", 0},
    {0x210900, g_bridge_speed_shown, "h", 0},
    {0x210902, g_bridge_course_blink, "h", 0},
    {0x210904, g_bridge_journey_tick_deadline, "i", 0},
    {0x210908, g_bridge_course_windows, "4p", 0},
    {0x210918, g_bridge_course_up_button, "p", 0},
    {0x21091c, g_bridge_course_down_button, "p", 0},
    {0x210920, g_bridge_view_button, "p", 0},
    {0x210924, g_bridge_sounds, "7p", 0},
    {0x210940, g_bridge_right_door, "p", 0},
    {0x210944, g_bridge_left_door, "p", 0},
    {0x210948, g_bridge_advice_sprite, "p", 0},
    {0x21094c, g_bridge_transporter_resources, "p", 0},
    {0x210950, g_bridge_panel_resources, "p", 0},
    {0x210954, g_bridge_viewscreen_frame, "p", 0},
    {0x210958, g_bridge_viewscan_sprite, "p", 0},
    {0x21095c, g_bridge_viewscreen_image, "p", 0},
    {0x210960, g_bridge_title_sprite, "p", 0},
    {0x210968, g_bridge_music, "h", 0},
    {0x21096a, g_bridge_status_shown, "b", 0},
    {0x21096c, g_bridge_sector_cue, "p", 0},
    {0x210970, g_bridge_window, "p", 0},
    {0x210974, g_hail_target, "i", 0},
    {0x210980, g_warp_state, "4i2hp", 0},
    {0x21099c, g_sensor_mrg, "p", 0},
    {0x2109b8, g_travel_history, "p", 0},
    {0x2109bc, g_travel_cursor, "i", 0},
    {0x2109c0, g_bridge_music_requested, "i", 0},
    {0x2109dc, g_transporter_selected_id, "2h", 0},
    {0x2109e0, g_transporter_name_buf, "64b", 0},
    {0x210a20, g_transp_mrg, "p", 0},
    {0x210a24, g_transporter_map_sprite, "p", 0},
    {0x210a28, g_transporter_dst_sprite, "p", 0},
    {0x210a2c, g_transporter_room_door, "p", 0},
    {0x210a30, g_transporter_sprite, "p", 0},
    {0x210a34, g_transporter_src_sprite, "p", 0},
    {0x210a38, g_transporter_blip_sprite, "p", 0},
    {0x210a3c, g_transporter_preview_sprite, "p", 0},
    {0x210a40, g_transporter_selection_valid, "i", 0},
    {0x210a44, g_transporter_map_left_button, "p", 0},
    {0x210a48, g_transporter_map_right_button, "p", 0},
    {0x210a4c, g_transporter_panel, "p", 0},
    {0x210a50, g_transporter_pad_window, "p", 0},
    {0x210a54, g_transporter_selection_up_button, "p", 0},
    {0x210a58, g_transporter_selection_down_button, "p", 0},
    {0x210a5c, g_transporter_destinations_up_button, "p", 0},
    {0x210a60, g_transporter_destinations_down_button, "p", 0},
    {0x210a64, g_transporter_src_pos, "i", 0},
    {0x210a68, g_transporter_src_target, "i", 0},
    {0x210a6c, g_transporter_dst_pos, "i", 0},
    {0x210a70, g_transporter_dst_target, "i", 0},
    {0x210a74, g_transporter_src_marker_arrived, "i", 0},
    {0x210a78, g_transporter_dst_marker_arrived, "i", 0},
    {0x210a7c, g_transporter_click_handled, "i", 0},
    {0x210a80, g_transporter_crew_list, "p", 0},
    {0x210a84, g_transporter_crew_scroll, "i", 0},
    {0x210a88, g_transporter_crew_sel, "i", 0},
    {0x210a8c, g_transporter_crew_count, "i", 0},
    {0x210a90, g_transporter_src_list, "p", 0},
    {0x210a94, g_transporter_src_count, "i", 0},
    {0x210a98, g_transporter_src_scroll, "i", 0},
    {0x210a9c, g_transporter_src_sel, "i", 0},
    {0x210aa0, g_transporter_dst_scroll, "i", 0},
    {0x210aa4, g_transporter_dst_count, "i", 0},
    {0x210aa8, g_transporter_dst_list, "p", 0},
    {0x210aac, g_transporter_crew_away, "p", 0},
    {0x210ab0, g_transporter_click_pending, "b", 0},
    {0x210ab2, g_transporter_click_x, "h", 0},
    {0x210ab4, g_transporter_click_y, "h", 0},
    {0x210ab8, g_transporter_medkit_taken, "i", 0},
    {0x210abc, g_transporter_medtricorder_taken, "i", 0},
    {0x210ac0, g_transporter_equipment_click_time, "i", 0},
    {0x210ac4, g_transporter_crew_click_time, "i", 0},
    {0x210ac8, g_transporter_pad_click_time, "i", 0},
    {0x210acc, g_transporter_destination_click_time, "i", 0},
    {0x210ad0, g_transporter_anim_deadline, "i", 0},
    {0x210ad4, g_mech_drawn_unit_power, "i", 0},
    {0x210ad8, g_mech_drawn_unit_damage, "i", 0},
    {0x210adc, g_mech_drawn_unit, "p", 0},
    {0x210ae4, g_power_screen_active, "b", 0},
    {0x210ae8, g_space_mode, "i", 0},
    {0x210af0, g_engineering_mrg, "p", 0},
    {0x210af4, shield_scanner_deadlines, "8i", 0},
    {0x210b14, g_unit_damage_deadlines, "8i", 0},
    {0x210b34, g_light_saved, "3b", 0},
    {0x210b38, g_pal_queue, "512b", 0},
    {0x210d38, g_pal_queue_count, "p", 0},
    {0x210d3c, g_pal_queue_end, "p", 0},
    {0x210d40, g_life_support_timer, "i", 0},
    {0x210d44, g_power_update_started, "i", 0},
    {0x210d48, g_power_pause_deadline, "i", 0},
    {0x210d4c, g_delayed_cues, "p", 0},
    {0x210d50, g_queued_cue_count, "i", 0},
    {0x210d54, g_space_resume_requested, "b", 0},
    {0x210d58, g_shields_raised_full, "b", 0},
    {0x210d5c, g_alert_level, "i", 0},
    {0x210d60, g_weapons_armed, "b", 0},
    {0x210d61, g_shields_raised, "b", 0},
    {0x210d64, g_alert_level_powers, "5p", 0},
    {0x210d78, g_explosion_anim_table, "4p", 0},
    {0x210d88, g_ship_explosions, "p", 0},
    {0x210d8c, g_countdown_deadline, "i", 0},
    {0x210d90, g_tactic_trace, "i", 0},
    {0x210d94, g_tactic_locked, "b", 0},
    {0x210d95, g_tactic_unlocked, "b", 0},
    {0x210d98, g_tactics_scripts, "p", 0},
    {0x210d9c, g_tactic_ship, "p", 0},
    {0x210da0, g_tactic_target, "p", 0},
    {0x210da4, g_tactic_owner, "p", 0},
    {0x210dac, g_tactic_buttons, "p", 0},
    {0x210dc0, g_ai_active, "i", 0},
    {0x210dc4, g_space_mouse, "6bh10i", 0},
    {0x210df4, g_space_flags, "i", 0},
    {0x210df8, g_reactor_warning_active, "i", 0},
    {0x210dfc, g_space_mrg, "p", 0},
    {0x210e00, g_frame_seconds, "i", 0},
    {0x210e04, g_space_redraw, "b", 0},
    {0x210e08, g_space_view_scale, "i", 0},
    {0x210e0c, g_space_last_tick, "i", 0},
    {0x210e10, g_frame_ticks, "i", 0},
    {0x210e18, g_space_page, "i", 0},
    {0x210e1c, g_camera_saved, "10ip", 0},
    {0x210e48, g_stars_disabled, "i", 0},
    {0x210e4c, g_stars, "p", 0},
    {0x210e50, g_torpedo_gauge_level, "2i", 0},
    {0x210e58, g_torpedo_gauge_text, "8b", 0},
    {0x210e60, g_shield_gauge_unit_level, "6i", 0},
    {0x210e78, g_shield_gauge_value, "6i", 0},
    {0x210e90, g_torpedo_count, "i", 0},
    {0x210e94, g_torpedo_spread, "i", 0},
    {0x210e98, g_torpedoes, "p", 0},
    {0x210f20, g_grid_static_deadline, "i", 0},
    {0x210f24, g_grid_ships_flash_deadline, "i", 0},
    {0x210f28, g_grid_dots, "100i", 0},
    {0x2110b8, g_grid_previous_position, "3i", 0},
    {0x2110c4, g_grid_camera_delta, "3i", 0},
    {0x2110d0, g_tactical_grid, "108i", 0},
    {0x211280, g_grid_offset_x, "i", 0},
    {0x211284, g_grid_offset_y, "i", 0},
    {0x211288, g_grid_offset_depth, "i", 0},
    {0x21128c, g_grid_pixel_x, "i", 0},
    {0x211290, g_grid_pixel_y, "i", 0},
    {0x211294, g_grid_pixel_depth, "i", 0},
    {0x211298, g_flight_phaser_key_deadline, "i", 0},
    {0x21129c, g_flight_torpedo_key_deadline, "i", 0},
    {0x2112a0, g_flight_zoom_in_key_deadline, "i", 0},
    {0x2112a4, g_flight_zoom_out_key_deadline, "i", 0},
    {0x2112a8, g_flight_full_view_key_deadline, "i", 0},
    {0x2112b4, g_flight_cheat_menu_drawn, "b", 0},
    {0x2112b8, g_flight_yaw_release_time, "i", 0},
    {0x2112bc, g_flight_pitch_release_time, "i", 0},
    {0x2112c0, g_flight_roll_release_time, "i", 0},
    {0x2112c4, g_flight_cheat_key_deadline, "i", 0},
    {0x2112c8, g_camera_priorities, "8i", 0},
    {0x2112e8, g_camera_cooldowns, "8i", 0},
    {0x211308, g_camera_cut_deadline, "i", 0},
    {0x21130c, g_camera_tour_ship, "i", 0},
    {0x211310, g_camera_tour_shot, "i", 0},
    {0x211314, g_camera_held_ship, "i", 0},
    {0x211318, g_camera_hold_deadline, "i", 0},
    {0x21131c, g_camera_distance, "i", 0},
    {0x211320, g_camera_dist_valid, "i", 0},
    {0x211324, g_camera_roll_orbit_angle, "i", 0},
    {0x211328, g_camera_roll_orbit_steps, "i", 0},
    {0x21132c, g_camera_roll_orbit_radius, "i", 0},
    {0x211330, g_camera_yaw_orbit_radius, "i", 0},
    {0x211334, g_camera_yaw_orbit_angle, "i", 0},
    {0x211338, g_camera_yaw_orbit_steps, "i", 0},
    {0x21133c, g_camera_time_accum, "i", 0},
    {0x211340, g_camera_shots, "p", 0},
    {0x211344, g_camera, "p", 0},
    {0x211348, g_scanner_target, "p", 0},
    {0x21134c, g_scanner_line_cur, "33b", 0},
    {0x211370, g_scanner_msg_queue, "p", 0},
    {0x211374, g_target_sensor_view, "p", 0},
    {0x211378, g_player_sensor_view, "p", 0},
    {0x21137c, g_scanner_flags, "i", 0},
    {0x211380, g_combat_state, "p", 0},
    {0x211384, g_geoload_sprites, "p", 0},
    {0x211388, g_combat_model_render_flags, "i", 0},
    {0x21138c, g_combat_ship_counts, "13i", 0},
    {0x2113c0, g_billboard_count, "i", 0},
    {0x2113c4, g_menu_engage_pending, "i", 0},
    {0x2113c8, g_combat_menu, "p", 0},
    {0x2113cc, g_menu_items, "p", 0},
    {0x2113d0, g_menu_list, "p", 0},
    {0x2113d4, g_menu_scroll, "i", 0},
    {0x2113d8, g_exit_mrg, "p", 0},
    {0x2113dc, g_exit_art, "p", 0},
    {0x2113e0, g_binding_slot_pending, "i", 0},
    {0x2113e4, g_help_deadline, "i", 0},
    {0x2113e8, g_help_deadlines, "6i", 0},
    {0x211400, g_cheat_ship_letter, "b", 0},
    {0x211404, g_help_bindings, "16i", 0},
    {0x211444, g_help_bindings_backup, "16i", 0},
    {0x211484, g_help_saved_menu_enabled, "i", 0},
    {0x211488, g_help_view_scale, "i", 0},
    {0x21148c, g_help_saved_render_flags, "i", 0},
    {0x211490, g_help_ship_value, "i", 0},
    {0x211494, g_help_ship_index, "i", 0},
    {0x211498, g_warning_sample, "p", 0},
    {0x21149c, g_help_saved_button_sound, "p", 0},
    {0x2114a0, g_help_saved_click_sound, "p", 0},
    {0x2114ac, g_screen_pixels, "p", 0},
    {0x2114b0, g_screen_aspect, "q", 0},
    {0x2114b8, g_screen_bpp, "i", 0},
    {0x2114bc, g_colour_mode, "i", 0},
    {0x2114c0, g_screen_pitch, "i", 0},
    {0x2114c4, g_canvas_width, "i", 0},
    {0x2114c8, g_canvas_height, "i", 0},
    {0x2114cc, g_3d_buffer, "p", 0},
    {0x2114d0, g_3d_next, "p", 0},
    {0x2114d4, g_3d_left, "i", 0},
    {0x2114d8, g_converse_active, "i", 0},
    {0x2114dc, g_turned_sprite, "p", 0},
    {0x2114e0, g_turned_idle, "i", 0},
    {0x2114e4, g_replay_capacity, "i", 0},
    {0x2114e8, g_replay_used, "i", 0},
    {0x2114ec, g_replay_record, "p", 0},
    {0x2114f0, g_replay_list, "p", 0},
    {0x211520, g_state_capacity, "i", 0},
    {0x211524, g_state_count, "i", 0},
    {0x211528, g_response_states, "p", 0},
    {0x21152c, g_situation_capacity, "i", 0},
    {0x211530, g_situation_count, "i", 0},
    {0x211534, g_situations, "p", 0},
    {0x211538, g_conversation_capacity, "i", 0},
    {0x21153c, g_conversation_count, "i", 0},
    {0x211540, g_conversations, "p", 0},
    {0x211544, g_screen_objects, "p", 0},
    {0x21154c, g_world_screens, "p", 0},
    {0x211550, g_world0_screens, "p", 0},
    {0x211568, g_saved_unused_globals, "32b", 0},
    {0x211588, g_trigger_states, "p", 0},
    {0x21158c, g_trigger_state_count, "i", 0},
    {0x211590, g_trigger_buffer, "p", 0},
    {0x211594, g_trigger_buffer_end, "p", 0},
    {0x211598, g_triggers_paused, "b", 0},
    {0x21159c, g_pause_time, "i", 0},
    {0x2115a4, g_triggers, "p", 0},
    {0x2115a8, g_trigger_data, "p", 0},
    {0x2115ac, g_action_depth, "i", 0},
    {0x2115b0, g_loaded_objects, "p", 0},
    {0x2115b4, g_alerts, "p", 0},
    {0x2115b8, g_vmstate, "p", 0},
    {0x2115bc, g_action_who, "i", 0},
    {0x2115c0, g_action_object, "p", 0},
    {0x2115c4, g_action_queue, "p", 0},
    {0x2115c8, g_delayed_actions, "p", 0},
    {0x2115cc, g_galaxy_moves, "p", 0},
    {0x2115d8, g_diff_chain, "p", 0},
    {0x2115dc, g_diff_allocations, "p", 0},
    {0x2115e0, g_vac_filename, "596b", 0},
    {0x211834, g_matrix_stack, "384i", 0},
    {0x211e34, g_matrix, "12i", 0},
    {0x211e64, g_frustum_right, "q", 0},
    {0x211e6c, g_frustum_left, "q", 0},
    {0x211e74, g_proj_y, "q", 0},
    {0x211e7c, g_proj_x, "q", 0},
    {0x211e84, g_frustum_top, "q", 0},
    {0x211e8c, g_frustum_bottom, "q", 0},
    {0x211e94, g_view_matrix, "9i", 0},
    {0x211ec4, g_rb_size2, "i", 0},
    {0x211ec8, g_rb_cy, "i", 0},
    {0x211ecc, g_rb_cx, "i", 0},
    {0x211ed0, g_fov_scale, "i", 0},
    {0x211ed4, g_rb_width2, "i", 0},
    {0x211ed8, g_rb_offset, "i", 0},
    {0x211edc, g_rb_y1, "i", 0},
    {0x211ee0, g_rb_x1, "i", 0},
    {0x211ee4, g_view_cy, "i", 0},
    {0x211ee8, g_rb_height, "i", 0},
    {0x211eec, g_rb_width, "i", 0},
    {0x211ef0, g_rb_size, "i", 0},
    {0x211ef4, g_fov, "i", 0},
    {0x211ef8, g_view_y1, "i", 0},
    {0x211efc, g_rb_x0, "i", 0},
    {0x211f00, g_fov_scale2, "i", 0},
    {0x211f04, g_proj_x_fixed, "i", 0},
    {0x211f08, g_view_y0, "i", 0},
    {0x211f0c, g_view_x1, "i", 0},
    {0x211f10, g_view_x0, "i", 0},
    {0x211f14, g_rb_pitch, "i", 0},
    {0x211f18, g_rb_y0, "i", 0},
    {0x211f1c, g_camera_angle_x, "i", 0},
    {0x211f20, g_view_cx, "i", 0},
    {0x211f24, g_camera_angle_z, "i", 0},
    {0x211f28, g_camera_angle_y, "i", 0},
    {0x211f2c, g_camera_pos, "3i", 0},
    {0x211f44, g_vert_used, "5000b", 0},
    {0x2132cc, g_obj_matrix, "9i", 0},
    {0x2132fc, g_xverts, "35000i", 0},
    {0x2355dc, g_face_vis, "5000b", 0},
    {0x236964, g_cam_in_obj, "3i", 0},
    {0x236970, g_obj_dist, "i", 0},
    {0x236974, g_obj_cam, "3i", 0},
    {0x236980, g_render_flags, "i", 0},
    {0x236984, g_cur_object, "p", 0},
    {0x236988, g_part_materials, "p", 0},
    {0x23698c, g_obj_rel, "3i", 0},
    {0x236998, g_shared_textures, "p", 0},
    {0x23699c, g_material_libs, "p", 0},
    {0x2369a0, g_lib3d_blocks, "p", 0},
    {0x2369a4, g_fade_near, "i", 0},
    {0x2369a8, g_models, "p", 0},
    {0x2369ac, g_fade_scale, "i", 0},
    {0x2369b0, g_fade_far, "i", 0},
    {0x2369b4, g_part_planes, "p", 0},
    {0x2369b8, g_triangles_drawn, "i", 0},
    {0x2369bc, g_clip_or, "i", 0},
    {0x2369c0, g_clip_and, "i", 0},
    {0x2369c4, g_faces_clipped, "i", 0},
    {0x2369c8, g_faces_culled, "i", 0},
    {0x2369cc, g_part_vertex_normals, "p", 0},
    {0x2369d0, g_poly_fill, "i", 0},
    {0x2369d4, g_part_normals, "p", 0},
    {0x2369d8, g_part_colour_source, "p", 0},
    {0x2369dc, g_part_flags, "i", 0},
    {0x2369e0, g_part_vertex_light, "p", 0},
    {0x2369e4, g_poly_colour, "i", 0},
    {0x2369e8, g_part_bitmap, "p", 0},
    {0x2369ec, g_part_texture_coords, "p", 0},
    {0x2369f0, g_poly_kind, "i", 0},
    {0x2369f4, g_textures, "p", 0},
    {0x2369f8, g_dirty_y1, "i", 0},
    {0x2369fc, g_dirty_x0, "i", 0},
    {0x236a00, g_dirty_x1, "i", 0},
    {0x236a04, g_dirty_y0, "i", 0},
    {0x236a08, g_dirty, "i", 0},
    {0x236a14, g_line_flags, "1024b", 0},
    {0x236e14, g_fill, "ip22i2p8i2p22i2p", 0},
    {0x236f04, g_shade_near2, "p", 0},
    {0x236f08, g_shade_far2, "p", 0},
    {0x236f0c, g_zbuf_cur, "p", 0},
    {0x236f10, g_shade_far, "p", 0},
    {0x236f14, g_shade_near, "p", 0},
    {0x236f18, g_grad_dy, "i", 0},
    {0x236f1c, g_tri_cross, "i", 0},
    {0x236f20, g_tri_left, "i", 0},
    {0x236f24, g_tri_bottom, "p", 0},
    {0x236f28, g_tri_middle, "p", 0},
    {0x236f2c, g_tri_top, "p", 0},
    {0x236f30, g_dy_mb, "i", 0},
    {0x236f34, g_inv_cross, "i", 0},
    {0x236f38, g_dx_mb, "i", 0},
    {0x236f3c, g_dy_tb, "i", 0},
    {0x236f40, g_dx_tb, "i", 0},
    {0x236f44, g_dy_tm, "i", 0},
    {0x236f48, g_dx_tm, "i", 0},
    {0x236f4c, g_grad_dx, "i", 0},
    {0x236f50, g_fill_cur, "p", 0},
    {0x236f54, g_fill_dst, "p", 0},
    {0x236f58, g_fill_zbuf, "p", 0},
    {0x236f5c, g_fill_lines, "p", 0},
    {0x236f64, g_lights, "70i", 0},
    {0x23707c, g_light_count, "i", 0},
    {0x237080, g_light_bmax, "i", 0},
    {0x237084, g_light_gmax, "i", 0},
    {0x237088, g_light_ambient, "i", 0},
    {0x23708c, g_light_rmax, "i", 0},
    {0x237090, g_light_b, "i", 0},
    {0x237094, g_light_g, "i", 0},
    {0x237098, g_light_r, "i", 0},
    {0x2370a4, g_left_step, "f", 0},
    {0x2370a8, g_left_switch, "f", 0},
    {0x2370ac, g_span_du, "i", 0},
    {0x2370b0, g_edge_step, "f", 0},
    {0x2370b4, g_span_tex_w, "i", 0},
    {0x2370b8, g_span_dv, "i", 0},
    {0x2370c4, g_span_dlight_hi, "i", 0},
    {0x2370c8, g_span_dfade_hi, "i", 0},
    {0x2370cc, g_span_dlight_lo, "i", 0},
    {0x2370d0, g_span_dfade_lo, "i", 0},
    {0x2370d8, g_span_dv_hi, "i", 0},
    {0x2370dc, g_span_uv_kind, "i", 0},
    {0x2370e4, g_span_rows, "i", 0},
    {0x2370f4, g_pcx_header, "4b6h50b2h58b", 0},
    {0x237174, g_img_line, "4096b", 0},
    {0x238174, g_lbm_pbm, "h", 0},
    {0x238176, g_pcx_row_bytes, "h", 0},
    {0x238178, g_gif_prefix, "4096h", 0},
    {0x23a178, g_gif_suffix, "4096b", 0},
    {0x23b178, g_gif_stack, "4097b", 0},
    {0x23c184, g_fade_r, "256b", 0},
    {0x23c284, g_fade_g, "256b", 0},
    {0x23c384, g_fade_b, "256b", 0},
    {0x23c484, g_pal_g, "256b", 0},
    {0x23c584, g_red_to_rgb15, "256h", 0},
    {0x23c784, g_fade_tables, "4352b", 0},
    {0x23d884, g_pal_b, "256b", 0},
    {0x23d984, g_pal_hicolour, "256h", 0},
    {0x23db84, g_inverse, "32768b", 0},
    {0x245b84, g_blue_to_rgb15, "256h", 0},
    {0x245d84, g_green_to_rgb15, "256h", 0},
    {0x245f84, g_shade_tables, "16384h", 0},
    {0x24df84, g_base_r, "256b", 0},
    {0x24e084, g_base_g, "256b", 0},
    {0x24e184, g_base_b, "256b", 0},
    {0x24e284, g_pal_r, "256b", 0},
    {0x24e384, g_light_tables, "8448b", 0},
    {0x250484, g_blend, "65536b", 0},
    {0x260484, g_fog_b, "i", 0},
    {0x260488, g_fog_index4, "i", 0},
    {0x26048c, g_fog_r, "i", 0},
    {0x260490, g_fog15, "i", 0},
    {0x260494, g_fog_g, "i", 0},
    {0x26184c, g_poly_verts, "350i", 0},
    {0x261dc4, g_clip_verts, "200i", 0},
};
const int game_variable_count = sizeof game_variables / sizeof game_variables[0];
#endif
