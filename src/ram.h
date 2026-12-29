/**
 *    Name:        ram.h
 *    Description: the game's variables, data tables and structures
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    26-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#ifndef SONIC_RAM_H
#define SONIC_RAM_H


/* the tables of the game's data (table.c) */
extern const uint8_t *attract_sequence;
/* starting priorities and mixing of the screen's layers and sprite groups */
extern const struct video_mixing_table *mixer_defaults;
extern const struct stage_event *const *stage_events;    /* by stage: the scroll positions that change the game mode */
/* by stage: the two floor blocks that join it to the next one */
extern const struct stage_link_point *const *stage_link_points;
extern const uint16_t *stage_order;    /* stage to play, by count of stages cleared */
/* by stage: the cleared count that makes stage_order give it back, for stage select */
extern const uint16_t *stage_select_cleared_values;
extern const uint8_t *stage_start_sounds;    /* by stage: the sound played when it starts */
/* by stage: the see-through effects of its layers */
extern const struct layer_blend_list *const *stage_layer_blending;
/* by stage: where its name banner shows and its animation */
extern const struct stage_name_banner *const *stage_name_banners;
extern const uint16_t *cleared_banner_x;    /* screen x of the CLEARED banner */
extern const uint16_t *cleared_banner_y;    /* screen y of the CLEARED banner */
extern const uint8_t *slow_floor_run_steps;    /* by animation frame: the run animation's steps on a slowing floor */
/* by player: where its name is on screen, to erase it, with 3 players */
extern const uint16_t *hud_name_positions_3p;
/* by player: where its name is on screen, to erase it, with 2 players */
extern const uint16_t *hud_name_positions_2p;
extern const int16_t *sink_depth_limits;    /* by floor attribute: how deep a quicksand floor lets a player sink */
/* by the panel's step: its frame, from flat up to raised and back */
extern const uint8_t *spike_panel_frame_sequence;
extern const uint16_t *spike_panel_step_durations;    /* by the panel's step: frames it lasts */
extern const uint16_t *spike_panel_head_sprites;    /* by frame: the spike panel's main sprite */
extern const uint16_t *spike_panel_part_1_sprite_flags;    /* by frame: sprite_flags of the panel's first part */
extern const uint16_t *spike_panel_part_1_sprites;    /* by frame: sprite of the panel's first part */
extern const uint16_t *spike_panel_part_2_sprites;    /* by frame: sprite of the panel's second part */
/* by step: which of electric_pole_sprites shows as the pole opens */
extern const uint8_t *electric_pole_rise_frames;
extern const uint16_t *electric_pole_sprites;    /* sprites of the electric pole, from closed to open */
extern const uint16_t *electric_pole_front_spark_sprites;    /* animation of the spark in front of the electric pole */
extern const uint16_t *electric_pole_side_spark_sprites;    /* animation of the sparks beside the electric pole */
extern const int16_t *electric_pole_side_spark_offsets_x;    /* x offset of the spark on each side of the pole */
extern const struct metal_wall_parts *metal_wall_parts;    /* the sprites and offsets of the metal wall's added parts */
extern const uint16_t *metal_wall_sprites;    /* by frame: the metal wall rising, hit and broken */
extern const uint16_t *metal_wall_dust_sprites;    /* dust of the metal wall, one set of 8 for each side */
extern const uint8_t *metal_wall_damage_frames;    /* by hits left, 0 to 3: the frame that shows the wall's damage */
extern const uint16_t *flame_machine_capsule_sprites;    /* animation of the flame machine's energy capsule */
extern const uint16_t *flame_machine_hit_palettes;    /* palettes of the flame machine's box as it flashes when hit */
extern const uint16_t *flame_machine_rod_sprites;    /* by back wall frame: the rod's sprite */
/* frame sequence of the back wall's movement, there and back */
extern const uint8_t *flame_machine_back_wall_frames;
extern const uint16_t *flame_machine_arm_sprites;    /* by arm frame: the arm's sprite */
extern const uint16_t *flame_machine_arm_part_sprites;    /* by arm frame: sprite of the arm's other part */
extern const uint8_t *flame_machine_arm_frames;    /* frame sequence of the arm's movement */
extern const uint16_t *flame_machine_cannon_hit_palettes;    /* palettes of the cannon as it flashes when hit */
extern const uint8_t *flame_machine_flame_frames;    /* frame sequence of a flame: flicker, burn and fade out */
extern const uint16_t *flame_machine_flame_sprites;    /* by flame frame: its sprite */
extern const uint16_t *flame_machine_flame_shadow_sprites;    /* shadow under a flame, for the burning frames 2 to 4 */
extern const uint16_t *flame_machine_flame_directions;    /* by cannon: the direction its flame goes */
extern const uint16_t *spiked_disc_sprites;    /* spinning animation of the spiked disc */
extern const uint16_t *treadmill_belt_sprites;    /* animation of the treadmill's belt */
/* by speed level: upward speed the treadmill gives, around gravity's strength */
extern const uint32_t *treadmill_lift_forces;
extern const uint16_t *treadmill_roller_sprites;    /* animation of the treadmill's roller */
extern const uint16_t *treadmill_roller_part_sprites;    /* animation of the roller's other part */
extern const uint16_t *flame_jet_nozzle_sprites;    /* the flame jet's nozzle, by its variant */
extern const uint16_t *flame_jet_flame_sprites;    /* animation of the flame jet's fire */
extern const uint16_t *push_crate_break_sprites;    /* sprites of the pushed crate breaking */
extern const uint32_t *push_crate_push_angles;    /* by side pushed, 4: the direction the crate moves */
extern const uint16_t *ice_launcher_sprites;    /* sprites of the ice cube launcher */
extern const uint16_t *ice_launcher_frame_durations;    /* by step: frames the launcher's step lasts */
extern const uint16_t *ice_cube_speeds;    /* speeds an ice cube can be thrown at */
extern const uint8_t *ice_launcher_frames;    /* by step: the launcher's frame */
extern const uint8_t *wall_pad_frames;    /* by step: the wall pad's frame as it moves */
extern const uint16_t *wall_pad_sprites;    /* by frame: the wall pad's sprite */
extern const uint16_t *wall_pad_frame_durations;    /* by step: frames the wall pad's step lasts */
extern const uint16_t *whirlwind_sprites;    /* animation of the whirlwind */
extern const uint16_t *whirlwind_vanish_sprites;    /* animation of the whirlwind fading away */
extern const uint16_t *centipede_head_frames;    /* the centipede's head in 8 directions */
extern const uint16_t *sand_puff_frames;    /* animation of the puff of sand */
extern const uint16_t *centipede_tail_frames;    /* the centipede's spiked tail in 8 directions */
extern const uint16_t *crawler_head_frames;    /* by kind of crawler: its head's sprite */
extern const uint16_t *crawler_tail_frames;    /* by kind of crawler: its tail's sprite */
extern const uint16_t *crawler_segment_frames;    /* walking animation of a crawler's body segment */
extern const uint16_t *eggman_booth_frames;    /* sprites of Eggman in the booth */
extern const uint8_t *eggman_booth_frame_durations;    /* by frame: how long it stays */
extern const uint8_t *eggman_booth_steps;    /* frame sequence of Eggman in the booth */
extern const uint16_t *wall_piece_frames;    /* the wall pieces' sprites, by variant */
extern const uint16_t (*shaking_block_frames)[3];
extern const uint16_t *sand_rock_crumble_frames;    /* animation of the sand rock crumbling */
extern const uint16_t *snow_mound_burst_frames;    /* animation of the snow mound bursting */
extern const uint16_t *rock_wall_break_frames;    /* animation of the rock wall breaking */
extern const uint16_t *rock_wall_sparkle_frames;    /* animation of the rock wall's sparkles */
extern const uint8_t *rock_wall_glint_steps;    /* frame sequence of the glint: indexes into rock_wall_glint_frames */
extern const uint16_t *rock_wall_glint_frames;    /* sprites of the glint on the rock wall */
extern const uint8_t *eggman_teleport_steps;    /* frame sequence of Eggman teleporting, 0xFF ends it */
extern const uint16_t *eggman_teleport_frames;    /* by frame index: sprite of Eggman teleporting */
extern const uint16_t *eggman_teleport_durations;    /* by frame index: frames it lasts */
extern const uint16_t *sand_arch_spray_frames;    /* sand thrown up where a ball crosses the surface */
extern const uint16_t *fence_arc_flags;    /* by direction: flips of the electric arc */
extern const uint16_t *fence_arc_frames;    /* by direction: the electric arc's sprite */
extern const uint16_t *mine_bubble_frames;    /* bubbles rising from the sinking mine */
extern const uint16_t *mine_bubble_frames_middle;    /* bubbles rising from the mine's middle part */
extern const uint8_t *mine_sink_steps;    /* frame sequence of the mine as it sinks: indexes into mine_frames */
extern const uint16_t *mine_frames;    /* the 5 sprites of the mine */
extern const uint16_t *underwater_explosion_frames;    /* white cloud of an underwater explosion breaking up */
extern const uint8_t *underwater_explosion_durations;    /* by step: frames of the underwater explosion */
extern const uint8_t *mine_flash_steps;    /* sequence of the mine's flash: indexes into mine_flash_palettes */
extern const uint16_t *mine_flash_palettes;    /* palettes the mine flashes through */
extern const uint16_t *mine_splash_frames;    /* animation of the splash of a mine */
extern const uint16_t *mine_splash_spray_frames;    /* animation of the spray of a mine's splash */
extern const uint8_t *eggman_talk_steps;    /* frame sequence of Eggman talking: indexes into eggman_talk_frames */
extern const uint16_t *eggman_press_durations;    /* by step: frames of Eggman pressing the button */
extern const uint16_t *eggman_talk_frames;    /* sprites of Eggman talking */
extern const uint16_t *eggman_press_frames;    /* by step: sprite of Eggman pressing the button */
extern const uint16_t *eggman_run_frames;    /* by step: sprite of Eggman running */
extern const uint8_t *eggman_scene_texts;    /* by line said: the message Eggman says */
extern const uint16_t *eggman_scene_text_durations;    /* by line said: frames the message stays */
extern const uint16_t *eggman_scene_sounds;    /* by line said: the voice that goes with the message */
extern const uint8_t *button_box_steps;    /* frame sequence of the button box: indexes into button_box_frames */
extern const uint16_t *button_box_durations;    /* by step: frames of the button box, long on the pressed one */
extern const uint16_t *button_box_frames;    /* sprites of the button box */
extern const uint8_t *lid_trap_close_steps;    /* frame sequence of the lid closing: indexes into lid_trap_lid_frames */
extern const uint16_t *lid_trap_lid_frames;    /* sprites of the trap's lid */
extern const uint16_t *turtle_swim_frames;    /* by stroke step: sprite of the swimming turtle */
extern const uint8_t *turtle_head_steps;    /* frame sequence of the turtle's head: indexes into turtle_head_frames */
extern const uint16_t *turtle_head_frames;    /* sprites of the turtle's head */
extern const uint16_t *turtle_swim_speeds;    /* by stroke step: the turtle's speed */
extern const uint16_t *eel_head_frames;    /* the eel's head facing one way */
extern const uint16_t *eel_head_retract_frames;    /* the eel's head facing the other way, going back in */
extern const uint16_t *eel_head_extend_frames;    /* the eel's head facing the other way, coming out */
extern const uint16_t *eel_part_frames;    /* by frame: sprite of a part of the eel */
/* frame sequence of the eel's inner part: indexes into eel_inner_part_frames */
extern const uint8_t *eel_part_steps;
extern const uint16_t *eel_inner_part_frames;    /* sprites of the eel's inner part */
extern const uint16_t *breakable_panel_break_frames;    /* animation of the panel breaking */
/* sequence of the panel's glow: indexes into breakable_panel_glow_palettes */
extern const uint8_t *breakable_panel_glow_steps;
extern const uint16_t *breakable_panel_glow_palettes;    /* palettes the panel glows through */
extern const uint16_t *white_puff_frames;    /* animation of the white puff */
extern const uint16_t *checker_pad_frames;    /* animation of the checkered pad */
extern const uint16_t *static_triangle_frames;    /* sprites of the still triangle */
extern const uint16_t *eel_den_collapse_frames;    /* animation of the eel's den collapsing */
extern const uint8_t *stage_block_map_widths;    /* by stage: width of its map of blocks */
extern const uint8_t *const *stage_block_maps;    /* by stage: which tile set each block of the map uses */
/* by stage and section: which way the camera scrolls along x */
extern const int16_t *const *stage_section_directions_x;
/* by stage and section: which way the camera scrolls along y */
extern const int16_t *const *stage_section_directions_y;
extern const int16_t *const *stage_section_limits_x;    /* by stage and section: camera limit along x */
extern const int16_t *const *stage_section_limits_y;    /* by stage and section: camera limit along y */
extern const uint16_t *const *stage_section_ends;    /* by stage and section: scroll position where it ends */
extern const uint16_t *stage_scroll_ends;    /* by stage: the last scroll position */
extern const uint32_t *const *stage_initial_tile_sets;    /* by stage: the tile sets loaded when it starts */
extern const int16_t *stage_camera_origins_x;    /* by stage: x the camera starts at and its places are measured from */
extern const int16_t *stage_camera_origins_y;    /* by stage: y the camera starts at and its places are measured from */
extern const uint16_t *stage_view_offsets_x;    /* by stage: x taken from the camera to get the view */
extern const uint16_t *stage_view_offsets_y;    /* by stage: y taken from the camera to get the view */
/* by stage and section: how it scrolls and for how long */
extern const struct scroll_mode_step *const *stage_scroll_modes;
/* by stage: scroll positions where the background scrolls fast, 0xFFFF ends */
extern const uint16_t *const *stage_fast_scroll_ranges;
extern const uint8_t *const *stage_section_speeds;    /* by stage and section: scroll speed */
/* by stage and section: base speed at which the camera follows */
extern const uint8_t *const *stage_section_follow_speeds;
/* by stage and tile set: what to copy to the video memory */
extern const struct stage_tile_set *const *stage_tile_sets;
/* what the unused scroll skip panel shows: x, y and total scroll */
extern const struct scroll_skip_values *const *scroll_skip_value_lists;
extern const uint16_t *scroll_skip_last_points;    /* by stage: the highest point the unused scroll skip panel offers */
extern const struct palette_load_list *const *stage_palette_sets;    /* by palette set: the palettes to load */
extern const uint8_t *stage_tile_bank_bits;    /* by palette set: which tile bank it uses */
extern const uint8_t (*stage_layer_priorities)[4];
extern const uint8_t *stage_layer_disables;    /* by stage: the background planes hidden */
extern const uint16_t *stage_rowscroll_settings;    /* by stage: the per line effects of its planes */
extern const uint8_t *stage_far_layer_widths;    /* by stage: width of the far background's map */
extern const uint8_t *const *stage_far_layer_block_maps;    /* by stage: the far background's map of blocks */
extern const uint16_t *ending_road_frames;    /* animation of the road in the ending */
extern const struct ring_row *const *stage_template_spawns;    /* by stage: the rows of rings and where each appears */
extern const struct stage_object_template *stage_object_templates;    /* shapes a row of rings is made from */
/* by stage: objects that appear at a scroll position with their own handler */
extern const struct handler_spawn_record *const *stage_spawns_by_handler;
/* by kind of spiked roller: its parts, first state and chase script */
extern const struct spiked_roller_kind *const *spiked_roller_kinds;
/* starting frame of each part of the roller, so they don't turn in step */
extern const uint8_t *spiked_roller_part_frames;
extern const uint16_t *catapult_launch_delays;    /* by variant of catapult: wait before it launches */
extern const uint16_t *spiked_roller_frames;    /* turning animation of the spiked roller */
/* by speed level: frames per animation step, fewer when faster */
extern const uint8_t *spiked_roller_animation_speeds;
/* by kind of roller: where it changes state along the stage */
extern const struct spiked_roller_event *const *spiked_roller_events;
extern const uint16_t *roller_wall_fragment_count;    /* pieces the wall breaks into when the roller bursts out */
extern const uint8_t *spiked_roller_rumble_delays;    /* by speed level: frames between rumble sounds */
/* by variant: where a fireball emitter is and when it fires */
extern const struct fireball_emitter_list *const *fireball_emitter_lists;
extern const struct door_fragment *door_fragments;    /* pieces the door wall bursts into */
/* objects spawned at the back of the screen in the roller chase, and its limits */
extern const struct back_zone_record *chaser_back_zones;
extern const uint16_t *floor_sign_sprites;    /* by variant: sprite of a floor sign */
extern const uint16_t *bubble_heights;    /* by variant: height a bubble appears at */
extern const uint16_t *pacer_end_positions;    /* by variant: scroll position where the player pacer stops */
extern const struct machine_fireball_list *machine_fireballs;    /* the fireballs the machine throws, and how many */
extern const uint16_t *fire_vent_blast_palettes;    /* by frame of the blast: its palette */
/* by kind of scenery: its sprite and what it runs */
extern const struct scenery_kind_record *const *scenery_sprite_kinds;
/* by variant: the steps of an Eggman speech scene */
extern const struct eggman_speech_step *const *eggman_speech_scripts;
extern const uint16_t *ram_target_debris_count;    /* pieces a ram target bursts into */
/* by variant: where a group leader waits and until when */
extern const struct group_leader_hold_record *const *group_leader_hold_records;
extern const uint8_t *burning_boulder_roll_rates;    /* by rolling speed: the boulder's animation speed */
/* by variant: start, speeds and end of a scene carrier */
extern const struct scene_carrier_record *const *scene_carrier_records;
extern const uint16_t *fire_trench_flame_heights;    /* by frame: how high the trench's flame hurts */
extern const uint16_t *ember_emitter_end_positions;    /* by variant: scroll position where the embers stop */
extern const uint16_t *lava_steam_puff_count;    /* puffs of steam the lava throws */
/* by variant: where an icicle dropper is and what it does */
extern const struct icicle_dropper_record *const *icicle_dropper_records;
extern const struct ice_floor *ice_floors;    /* by variant: the floor block an ice cube slides on */
extern const uint16_t *sand_stream_frames;    /* by the face's animation frame: sprite of the sand streams */
extern const uint16_t *tornado_column_top_frames;    /* by the column's frame: sprite of the tornado's top */
/* by variant: where a tornado starts, its hazards and its chase path */
extern const struct tornado_start_record *const *tornado_records;
/* by variant: where the advancing fire starts and how it moves */
extern const struct fire_front_path_start *const *fire_front_paths;
/* by variant: where a biting head starts and how it moves */
extern const struct biting_head_path_start *const *biting_head_paths;
extern const uint16_t *biting_head_frames;    /* last frame index, then the biting head's frames */
extern const uint16_t *biting_head_move_frames;    /* by animation frame: sprite of the biting head while it moves */
/* last step, then for each step of the bite a jaw frame and how long it holds */
extern const uint16_t *biting_head_bite_steps;
extern const int8_t *biting_head_bounce;    /* vertical bounce of the head after a bite, 0x7F ends */
/* the bricks a wall breaks into: count, then place, speed and animation of each */
extern const uint16_t *brick_wall_bricks;
extern const uint16_t *brick_wall_dust;    /* the dust puffs of a breaking wall: count, then place and delay of each */
/* by variant: where a rising saw starts and how it moves */
extern const struct rising_saw_path_start *const *rising_saw_paths;
/* the pieces a grate step breaks into: place, speed and animation of each */
extern const struct grate_step_debris_list *grate_step_debris;
extern const uint8_t *const *geyser_row_patterns;    /* by variant of geyser front: which delay pattern each row uses */
/* by variant: heights, geysers and advance of a row of geysers */
extern const struct geyser_front_record *const *geyser_fronts;
/* by variant: where river rafts appear and at what spacing */
extern const struct river_raft_spawner_record *const *river_raft_spawners;
extern const uint16_t *river_raft_fall_palettes;    /* by animation frame: the raft's palette while it falls */
extern const uint16_t *direction_to_player_offsets;    /* by player: added to the direction toward the nearest player */
extern const uint16_t *explosion_frames;    /* by frame: sprite of an explosion */
extern const uint16_t *debris_frames;    /* by step: sprite of flying debris */
extern const uint16_t *text_frames;    /* by character code: its sprite, 0 for a blank */
/* by letter code: letters and digits used in the ranking and countdown */
extern const uint16_t *ranking_letter_sprites;
extern const uint16_t *ranking_entry_x;    /* by player: screen x of the name entry, for 3 players then for 2 */
extern const uint8_t *ranking_entry_buttons;    /* by player: its button's input bit */
/* the 15 records the ranking is reset to, lowest first */
extern const struct default_ranking_record *default_ranking;
extern const uint16_t *const *ranking_portrait_frames;    /* by character: its portrait's animation in the ranking */
extern const uint16_t *ranking_portrait_palettes;    /* by character: palette of its ranking portrait */
extern const uint16_t *ranking_name_sprites;    /* by character: sprite of its name */
extern const uint16_t *ranking_stage_sprites;    /* by stage reached: its label, from stage 1 to all clear */
extern const uint8_t *chooser_idle_steps;    /* sequence of poses of an idle character portrait */
/* by character and pose: the selection portrait, the 4th pose is chosen */
extern const uint16_t *chooser_portrait_frames;
extern const uint16_t *chooser_portrait_palettes;    /* by character: palette of its selection portrait */
/* by player: screen x of its character chooser, for 3 players then for 2 */
extern const uint16_t *chooser_x_by_player;
extern const uint8_t *chooser_button_bits;    /* by player: input bit of its button */
extern const uint16_t *chooser_player_labels;    /* by player: its Player 1, 2 or 3 label */
extern const uint16_t *character_name_sprites;    /* by character: sprite of its name */
extern const uint16_t *join_chooser_portraits;    /* by character: small head portrait when joining mid game */
extern const uint16_t *join_chooser_palettes;    /* by character: palette of that small portrait */
extern const uint16_t *player_select_title_palettes;    /* palettes the PLAYER SELECT heading flashes through */
/* by stage: the walls and where in the scroll they appear and go */
extern const struct wall_spawn *const *wall_spawns;
/* by stage: groups of objects and where in the scroll they appear */
extern const struct group_spawn_record *const *object_group_spawns;
/* by stage: bridges and where in the scroll they appear */
extern const struct group_spawn_record *const *bridge_spawns;
/* shapes of the bridge's planks, by the row's plank number */
extern const struct bridge_plank_record *bridge_plank_records;
/* screen offsets of the two ropes of a plank */
extern const struct rope_bridge_rope_offset *rope_bridge_rope_offsets;
/* screen offsets of the two ropes of a wide plank */
extern const struct rope_bridge_rope_offset *wide_rope_bridge_rope_offsets;
extern const uint16_t *stage_05_rock_count;    /* how many rock pieces the stone platform bursts into */
extern const uint16_t *stage_05_geyser_column_sprites;    /* by the top's frame: sprite of the geyser's column */
extern const uint16_t *falling_rock_count;    /* how many rocks fall at once */
extern const uint16_t *stage_08_script_first_scroll_mode;    /* scroll mode at the start of stage 8's script */
extern const uint16_t *stage_08_script_first_scroll_speed;    /* scroll speed at the start of stage 8's script */
extern const uint16_t *escape_countdown_digits;    /* sprites of the digits 0 to 9 of the escape countdown */
extern const int8_t *stage_map_markers;    /* by stage: its marker on the map, negative: none */
extern const struct map_trail *const *stage_map_trails;    /* by stage: the trail drawn on the map, or none */
extern const int8_t *map_eggman_gesture_frames;    /* sequence of Eggman's gestures on the map, 0xFF ends it */
extern const uint16_t *stage_map_icons;    /* by stage: its icon on the map */
extern const uint16_t *next_stage_map_icons;    /* by stage: the next stage's icon on the map */
extern const uint8_t *stage_map_sounds_1;    /* by stage: sound as Eggman appears on the map */
extern const uint8_t *stage_map_sounds_2;    /* by stage: sound as Eggman holds his pose on the map */
extern const uint8_t *stage_map_sounds_3;    /* by stage: sound after Eggman's pose on the map */
extern const uint8_t *title_sonic_rise_heights;    /* by step: how far Sonic has risen out of the emblem on the title */
extern const uint16_t *title_ray_frames;    /* animation of Ray on the title, 0xFFFF ends */
extern const uint16_t *title_mighty_frames;    /* animation of Mighty on the title, 0xFFFF ends */
extern const uint8_t *stage_ring_bonus_percents;    /* by stage: percentage of rings needed for the bonus */
extern const uint8_t *stage_ring_counts;    /* by stage: how many rings it has */
extern const uint16_t *ring_tally_blink_palettes;    /* palettes the ring percentage blinks through */
extern const uint16_t *percent_digit_sprites;    /* sprites of the digits 0 to 9 of the ring percentage */
extern const uint8_t *ring_tally_character_sounds;    /* by character: its voice in the ring tally */
extern const uint16_t *ring_tally_backdrop_palettes;    /* palettes the ring tally's backdrop cycles through */
extern const uint16_t *ring_tally_digits;    /* sprites of the digits 0 to 9 of the ring tally */
/* by character: palette and sprites of its tally portrait */
extern const struct ring_tally_portrait *const *ring_tally_portraits;
extern const uint16_t *angle_octants;    /* by octant: its base angle, inverted where it is mirrored */
extern const struct video_registers_table *video_setting_defaults;    /* starting values of the screen's settings */
extern const uint32_t *attract_sound_mask;    /* one bit per sound: whether the attract mode may play it */
extern const uint16_t *eeprom_defaults;    /* default settings written when none are saved */
extern const uint16_t *rom_checksums;    /* expected checksums of the game's data, for the self test */
extern const uint16_t *rom_checksum_ic8;    /* second entry of rom_checksums, read on its own */
extern const uint8_t *const *common_start_prompt_texts;    /* start and insert coin messages, with shared coin slots */
extern const uint8_t *const *start_prompt_texts;    /* start and insert coin messages of each player */
extern const uint16_t *common_start_prompt_position;    /* where the start message goes with shared coin slots */
extern const uint16_t *start_prompt_positions_3p;    /* by player: where its start message goes, with 3 players */
extern const uint16_t *start_prompt_position_p2;    /* where player 2's start message goes */
extern const uint16_t *start_prompt_position_p3;    /* where player 3's start message goes */
extern const uint16_t *start_prompt_positions_2p;    /* by player: where its start message goes, with 2 players */
extern const uint16_t *common_credit_position;    /* where the credit count goes with shared coin slots */
extern const uint16_t *credit_positions_3p;    /* by player: where its credit count goes, with 3 players */
extern const uint16_t *credit_position_p2;    /* where player 2's credit count goes */
extern const uint16_t *credit_position_p3;    /* where player 3's credit count goes */
extern const uint16_t *credit_positions_2p;    /* by player: where its credit count goes, with 2 players */
/* by stage: objects of a type and where in the scroll they appear */
extern const struct type_spawn_record *const *stage_spawns_by_type;
extern const int16_t *sine_table;    /* sine by angle, 1024 a turn, 0x4000 is 1.0 */
extern const int16_t *cosine_table;    /* sine_table a quarter turn ahead */
extern const int16_t *sine_of_300;    /* sine of angle 300, along which the handle rods go */
extern const int16_t *cosine_of_300;    /* cosine of angle 300 */
extern const uint8_t *angle_ratios;    /* angle inside an octant, by the smaller side * 256 / the bigger */
/* pixels of the fraction's slash laid over the upper half of the denominator digit */
extern const uint32_t *fraction_slash_top_rows;
/* pixels of the fraction's slash laid over the lower half of the denominator digit */
extern const uint32_t *fraction_slash_bottom_rows;
extern const struct floor_block_list *const *stage_floor_blocks;    /* by stage: its floor blocks */
extern const struct floor_outline_list *const *stage_floor_block_bounds;    /* by stage: the outlines of its floors */
/* by bounce direction: Sonic's direction, flip and animation */
extern const struct player_bounce_record *sonic_bounce_records;
/* by bounce direction: Ray's direction, flip and animation */
extern const struct player_bounce_record *ray_bounce_records;
/* by bounce direction: Mighty's direction, flip and animation */
extern const struct player_bounce_record *mighty_bounce_records;
/* Sonic shaking while stuck, stronger with more progress */
extern const struct frame_animation *const *sonic_stuck_struggle_animations;
/* Ray shaking while stuck, stronger with more progress */
extern const struct frame_animation *const *ray_stuck_struggle_animations;
/* Mighty shaking while stuck, stronger with more progress */
extern const struct frame_animation *const *mighty_stuck_struggle_animations;
extern const uint16_t *ledge_recover_headings;    /* by ledge side: heading after pulling back from the edge */
extern const int8_t (*screen_edge_scroll_carry_flags)[4];
extern const struct player_palette_list *const (*player_palette_lists)[3];
/* by which limits of a floor block the point is past: the side it went off */
extern const uint8_t *floor_block_side_codes;
extern const uint16_t *heading_speed_factors;    /* by heading in 16 steps: scales ground speed, 0x100 is unscaled */
extern const struct health_setting *max_health_by_setting;    /* by health setting: a player's maximum health */
extern const uint16_t *hud_stage_rings_positions;    /* by player: where the unused stage ring count is drawn */
/* by floor attribute: first facing that uses the other run animation on a platform */
extern const uint8_t *platform_run_facings;
extern const int8_t (*fall_sprite_priorities)[4];
extern const int16_t *hop_speeds_by_speed;    /* by speed: upward speed of the hop on a spring floor */
/* by player: where Insert Coins or Push Start blinks, with 3 players */
extern const uint16_t *hud_prompt_positions_3p;
/* by player: where Insert Coins or Push Start blinks, with 2 players */
extern const uint16_t *hud_prompt_positions_2p;
extern const uint16_t *hud_text_positions_3p;    /* by player: place of its hud message lines, with 3 players */
extern const uint16_t *hud_text_positions_2p;    /* by player: place of its hud message lines, with 2 players */
extern const uint8_t *player_state_stops_move;    /* by player state: set when the rest of the movement is skipped */
extern const uint16_t *stage_player_entries;    /* by stage: path the players walk in along, 0: none */
/* by player: where CONTINUE ? and its seconds go, with 3 players */
extern const uint16_t *hud_continue_positions_3p;
/* by player: where CONTINUE ? and its seconds go, with 2 players */
extern const uint16_t *hud_continue_positions_2p;
extern const uint16_t *hud_game_over_positions_3p;    /* by player: where GAME OVER goes, with 3 players */
extern const uint16_t *hud_game_over_positions_2p;    /* by player: where GAME OVER goes, with 2 players */
extern const uint16_t *hud_ring_count_positions_3p;    /* by player: where its ring count goes, with 3 players */
extern const uint16_t *hud_ring_count_positions_2p;    /* by player: where its ring count goes, with 2 players */
/* by stage: where its goal is and the path out, 0xFFFF: no goal */
extern const struct stage_goal *const *stage_goals;
extern const uint16_t *tumble_effect_y_offsets;    /* by the player's animation frame: y offset of the tumble effect */
/* by facing: draws the tumble effect before or behind the player */
extern const int16_t *tumble_effect_depth_offsets;
/* by escape progress: Sonic struggling in a trap */
extern const struct frame_animation *const *sonic_trap_struggle_animations;
/* by escape progress: Ray struggling in a trap */
extern const struct frame_animation *const *ray_trap_struggle_animations;
/* by escape progress: Mighty struggling in a trap */
extern const struct frame_animation *const *mighty_trap_struggle_animations;
/* by stage: where players come back, by scroll position */
extern const struct stage_restart_list *const *stage_restart_points;
extern const struct player_path_step *const *player_paths;    /* scripted paths the players follow, by path number */
/* by sound id: which group of the sound program and number in it */
extern const struct sound_command_bytes *sound_commands;
extern const uint16_t *bookkeeping_defaults;    /* cleared bookkeeping counters */
extern const uint8_t *starting_health_by_vitality;    /* by vitality setting: health a player starts with */
/* cursor places of the test menu items, 0xFF ends */
extern const struct text_cell_position *test_menu_cursor_positions;
/* cursor places of the game settings page, 0xFF ends */
extern const struct text_cell_position *game_assignments_cursor_positions;
/* cursor places of the coin settings page, 0xFF ends */
extern const struct text_cell_position *coin_assignments_cursor_positions;
/* cursor places of the manual coin setting page, 0xFF ends */
extern const struct text_cell_position *coin_manual_cursor_positions;
extern const struct text_cell_position *bookkeeping_cursor_positions;    /* empty cursor list of the bookkeeping page */
/* cursor places of YES and NO on the backup clear page */
extern const struct text_cell_position *backup_clear_cursor_positions;
extern const uint8_t *test_cursor_arrow;    /* the cursor's character while it blinks on */
extern const uint8_t *test_cursor_space;    /* the character that erases the cursor */
extern const struct crt_test_line *crt_test_border_lines;    /* the 4 lines around the screen in the monitor test */
extern const uint8_t *const *cabinet_type_texts;    /* by cabinet setting: 2P or 3P */
extern const uint16_t *vitality_setting_numbers;    /* by vitality setting: the number shown, 1 to 4 */
extern const uint8_t *const *credits_to_start_texts;    /* by credits to start setting: its text */
extern const uint8_t *const *coins_per_credit_texts;    /* by coins per credit setting: its text */
extern const uint8_t *const *bonus_adder_texts;    /* by bonus adder setting: its text */
extern const uint8_t *const *coin_setting_texts;    /* by coin setting: its lines, with shared coin slots */
extern const uint8_t *const *coin_setting_texts_individual;    /* by coin setting: its lines, with a coin slot each */
extern const uint8_t *individual_coin_setting_numbers;    /* the coin settings allowed with a coin slot each */
/* where coin slot 1 draws its credit cells in the manual setting */
extern const struct text_cell_position *chute_1_credit_cell_positions;
/* where coin slot 2 draws its credit cells in the manual setting */
extern const struct text_cell_position *chute_2_credit_cell_positions;
extern const uint8_t *input_test_bits_3p;    /* input bit of each line of the input test, with 3 players */
extern const uint8_t *input_test_bits_2p;    /* input bit of each line of the input test, with 2 players */
/* input bits of the input test without start buttons, with 3 players */
extern const uint8_t *input_test_bits_no_start_3p;
/* input bits of the input test without start buttons, with 2 players */
extern const uint8_t *input_test_bits_no_start_2p;
extern const uint8_t *const *input_test_on_texts_3p;    /* by line: the ON text of the input test, with 3 players */
extern const uint8_t *const *input_test_on_texts_2p;    /* by line: the ON text of the input test, with 2 players */
/* by line: the ON text without start buttons, with 3 players */
extern const uint8_t *const *input_test_on_texts_no_start_3p;
/* by line: the ON text without start buttons, with 2 players */
extern const uint8_t *const *input_test_on_texts_no_start_2p;
extern const uint8_t *const *input_test_off_texts_3p;    /* by line: the OFF text of the input test, with 3 players */
extern const uint8_t *const *input_test_off_texts_2p;    /* by line: the OFF text of the input test, with 2 players */
/* by line: the OFF text without start buttons, with 3 players */
extern const uint8_t *const *input_test_off_texts_no_start_3p;
/* by line: the OFF text without start buttons, with 2 players */
extern const uint8_t *const *input_test_off_texts_no_start_2p;
extern const int16_t *input_test_cursor_top_limits;    /* by cursor: highest each trackball test cursor can go */
extern const int16_t *input_test_cursor_bottom_limits;    /* by cursor: lowest each trackball test cursor can go */
extern const uint8_t *const *memory_test_good_texts;    /* by memory test: its GOOD line */
extern const uint8_t *const *small_large_texts;    /* by setting: SMALL or LARGE */

/* more of them */
extern const struct palette_row *ground_layer_picture_palette;
extern const uint8_t *title_copyright_text;    /* the copyright line of the title screen */
/* by map marker: where it is and what blinks on it */
extern const struct map_marker_blink *map_marker_blink_sprites;
extern const uint16_t *geyser_row_delays;    /* delays of a row of geysers, rising along the row or falling */
extern const uint8_t *wall_editor_far_label;    /* the unused wall editor's text for far */
extern const uint8_t *wall_editor_near_label;    /* the unused wall editor's text for near */
extern const struct palette_row *title_sky_cycle_palettes;    /* colour frames of the title's sky wave */
extern const struct palette_row *stage_04_cycle_palettes;    /* colour cycle frames of stage 4 */
extern const struct palette_row *stage_09_cycle_palettes;    /* colour cycle frames of stage 9 */
extern const struct palette_row *stage_06_cycle_palettes_0;    /* first colour cycle of stage 6's background */
extern const struct palette_row *stage_06_cycle_palettes_1;    /* second colour cycle of stage 6's background */
extern const struct palette_row *stage_0a_cycle_palettes_1;    /* second colour cycle of stage 0x0A */
extern const struct palette_row *stage_0a_cycle_palettes_0;    /* first colour cycle of stage 0x0A */
extern const struct palette_row *stage_0c_cycle_palettes;    /* colour cycle frames of stage 0x0C */
extern const struct palette_row *stage_0d_0e_cycle_palettes;    /* colour cycle frames of stages 0x0D and 0x0E */
extern const struct palette_row *stage_0f_cycle_palettes_0;    /* first colour cycle of stage 0x0F */
extern const struct palette_row *stage_0f_cycle_palettes_1;    /* second colour cycle of stage 0x0F */
extern const struct palette_row *stage_10_cycle_palettes_0;    /* first colour cycle of stage 0x10 */
extern const struct palette_row *stage_10_cycle_palettes_1;    /* second colour cycle of stage 0x10 */
extern const struct palette_row *ending_eggman_cycle_palettes;    /* colour cycle of Eggman flying away in the ending */
extern const struct object_type_record *object_types;    /* by object type: its first values and what it runs */
extern const uint8_t *bookkeeping_chute_3_erase_text;    /* blanks that hide coin slot 3 when there is none */
extern const uint8_t *bookkeeping_text;    /* the labels of the bookkeeping page */
extern const uint8_t *chute_1_coin_text;    /* the word COIN after coin slot 1's multiplier */
extern const uint8_t *chute_1_coins_text;    /* the word COINS after coin slot 1's multiplier */
extern const uint8_t *chute_2_coin_text;    /* the word COIN after coin slot 2's multiplier */
extern const uint8_t *chute_2_coins_text;    /* the word COINS after coin slot 2's multiplier */
extern const uint8_t *coin_assignments_common_text;    /* the coin settings page with shared coin slots */
extern const uint8_t *coin_assignments_text;    /* the labels of the coin settings page */
extern const uint8_t *coin_chute_2_label_erase_text;    /* blanks that hide the coin slot 2 label */
extern const uint8_t *coin_chute_labels_text;    /* the labels of both coin slots */
extern const uint8_t *coin_chute_type_common_text;    /* the coin slot type line, common */
extern const uint8_t *coin_chute_type_individual_text;    /* the coin slot type line, individual */
extern const uint8_t *coin_credit_rows_erase_text;    /* blanks over the credit rows before drawing them again */
extern const uint8_t *coin_manual_page_common_text;    /* the manual coin setting page with shared coin slots */
extern const uint8_t *coin_manual_page_text;    /* the labels of the manual coin setting page */
extern const uint8_t *coin_setting_erase_text;    /* blanks over the coin setting lines and their number */
extern const uint8_t *coin_setting_number_erase_text;    /* blanks over the coin setting number */
extern const uint8_t *coin_setting_number_manual_text;    /* MANUAL in place of the coin setting number */
extern const uint8_t *coin_setting_text_1;    /* the first coin setting's line, with shared coin slots */
extern const uint8_t *coin_setting_text_1_individual;    /* the first coin setting's line, with a coin slot each */
/* MANUAL SETTING in place of the setting lines, with shared coin slots */
extern const uint8_t *coin_setting_text_manual;
/* MANUAL SETTING in place of the setting line, with a coin slot each */
extern const uint8_t *coin_setting_text_manual_individual;
extern const uint8_t *credits_label_text;    /* the word credit by the credit count */
extern const uint8_t *fraction_digit_font;    /* small digit shapes used to build fraction characters */
extern const uint8_t *free_play_text;    /* the free play message */
extern const uint8_t *two_credits_one_play_text;    /* the message that a game takes 2 credits */
/* by sprite frame: its size and where its pixels are */
extern const struct sprite_frame_record *sprite_frame_records;

/* numbers the code uses, by name */
#define FRAMES_PER_SECOND 0x3Cu
#define FRAMES_PER_MINUTE 0xDFBu
#define STAGE_05_SWITCHED_TILE_SETS 0x32A03u
#define FRAMES_PER_HOUR 0x346A7u
#define INITIALS_TAK 0xA0013u
#define INITIALS_SEX 0x170412u
#define INITIALS_XXX 0x171717u
#define INITIALS_X_X 0x172B17u
#define INITIALS_XX_ 0x2B1717u
#define FRAMES_PER_DAY 0x4E9FA0u

/* the game's structures */
struct sprite_part
{
	uint16_t frame;    /* which picture the part shows, from the sprite frames */
	uint16_t flags;    /* the part's own sprite flags; the object's flips and palette flags are xored over them */
	int8_t dx;    /* pixels from the object's position across the screen, scaled with the object */
	int8_t dy;    /* pixels from the object's position down the screen, scaled with the object */
	uint16_t palette;    /* colours the part is drawn with */
};
/* the parts of one sprite of several parts; some lists are fixed, others are changed while animating */
struct sprite_part_list
{
	uint16_t count;    /* how many of parts are used, up to 16 */
	struct sprite_part parts[16];    /* the parts, drawn one after the other */
};
#include "state_objects.h"
/* what one type of object is made with, in object_types, for the spawns listed by type */
struct object_type_record
{
	uint32_t part_count;    /* objects the spawn needs: the object and its pieces */
	handler_function handler;    /* what the new object runs each frame */
};

/* one object a stage brings in by its type as the scroll gets there, in stage_spawns_by_type */
struct type_spawn_record
{
	uint16_t position;    /* it appears once scroll_position has passed this; 65535 ends the list */
	uint16_t projected_x;    /* where it appears across the isometric view, before the camera is taken off */
	int16_t projected_y;    /* where it appears down the isometric view, on the ground, in whole pixels */
	int16_t z;    /* height it appears at, in whole units */
	uint16_t object_type;    /* which record of object_types says what it is */
	uint16_t spawn_arg_1;    /* first value handed to the new object; its handler says what it means */
	uint16_t spawn_arg_2;    /* second value handed to the new object; its handler says what it means */
};

/* one object made when a scene or a stage starts, by the handler it runs */
struct object_start
{
	handler_function handler;    /* what that object runs each frame */
};

/* one object a stage brings in by its handler as the scroll gets there, in stage_spawns_by_handler */
struct handler_spawn_record
{
	uint16_t position;    /* it appears when scroll_position reaches this; skipped once 256 or more behind */
	uint16_t x;    /* where it appears along the floor's x, in whole units */
	uint16_t y;    /* where it appears along the floor's y, in whole units */
	/* left in the new object's sprite_frame for its handler to read, such as which kind it is */
	uint16_t handler_arg;
	handler_function handler;    /* what the new object runs each frame */
};

/* the objects to start, usually the players first */
struct object_start_list
{
	uint16_t count;    /* how many objects are in starts; the first is made even with 0 */
	const struct object_start *starts;    /* the objects, in the order they are made */
};

/* one fireball of those the flame machine throws at once */
struct machine_fireball_spawn
{
	int16_t x;    /* where the fireball starts along the floor's x, in whole units */
	int16_t y;    /* where the fireball starts along the floor's y, in whole units */
	int16_t target_x;    /* point along x the fireball flies to */
	int16_t target_y;    /* point along y the fireball flies to */
	int16_t z;    /* height it starts at, in whole units */
	handler_function next_handler;    /* what the fireball runs once its flight ends */
};

/* the fireballs the flame machine throws together */
struct machine_fireball_list
{
	uint16_t count;    /* how many fireballs; they are thrown only if that many objects are free */
	const struct machine_fireball_spawn *spawns;    /* one record for each fireball */
};

/* a straight row of rings a stage brings in as the scroll gets there, in stage_template_spawns */
struct ring_row
{
	uint16_t position;    /* the row appears when scroll_position reaches this; skipped once 256 or more behind */
	uint16_t ring_template;    /* its number in stage_object_templates */
	int16_t ring_count;    /* rings in the row; it waits until that many objects are free */
	uint16_t x;    /* where the first ring goes along the floor's x */
	uint16_t y;    /* where the first ring goes along the floor's y */
	int8_t dx;    /* units along x from one ring to the next */
	int8_t dy;    /* units along y from one ring to the next */
};

/* An object's sprite: a frame and its palette or, for flags of a sprite of several parts, its part list */
struct record_sprite
{
	uint16_t flags;    /* the object's sprite flags; they say whether it is one frame or several parts */
	uint16_t frame;    /* which picture it shows, when it is not made of parts */
	uint16_t palette;    /* colours it is drawn with, when it is not made of parts */
	const struct sprite_part_list *part_list;    /* the parts it is made of, when the flags say it has several */
};

/* what each member of a group of stage objects is made with */
struct stage_object_record
{
	struct record_sprite sprite;    /* the picture the member starts with */
	handler_function handler;    /* what the member runs each frame */
	const struct frame_animation *animation;    /* the frames the member steps through */
	uint16_t hitbox_size_x;    /* length of its hitbox along x, in units; its radius if the hitbox is round */
	uint16_t hitbox_size_y;    /* length of its hitbox along y, in units */
	int8_t sprite_offset_x;    /* pixels added across the screen to where it is drawn */
	int8_t sprite_offset_y;    /* pixels added down the screen to where it is drawn */
	int16_t depth_offset;    /* shifts its drawing order against other sprites */
};

/* what one kind of bridge plank is made with, in bridge_plank_records */
struct bridge_plank_record
{
	struct record_sprite sprite;    /* the picture the plank starts with */
	handler_function handler;    /* what the plank runs each frame */
	const struct frame_animation *animation;    /* frames of the planks with an even member number */
	const struct frame_animation *odd_member_animation;    /* frames of the planks with an odd member number */
	uint16_t hitbox_size_x;    /* length of the plank's hitbox along x, in units */
	uint16_t hitbox_size_y;    /* length of the plank's hitbox along y, in units */
	int16_t depth_offset;    /* shifts its drawing order against other sprites */
};

/* A row of a group's members, or of a bridge's planks */
struct group_row_spawn
{
	uint8_t leader;    /* which of the four group leaders the members follow */
	uint8_t takes_slot;    /* not 0: the group takes one of the 64 trigger slots */
	uint32_t floor_block;    /* number of the floor block the members stand on */
	uint16_t member_count;    /* members to make; the row waits until that many objects are free */
	uint16_t step_x;    /* units along x from one member to the next */
	uint16_t step_y;    /* units along y from one member to the next */
	uint16_t direction;    /* direction every member is given */
	uint16_t member_x;    /* where the first member goes along the floor's x */
	uint16_t member_y;    /* where the first member goes along the floor's y */
	const struct stage_object_record *member;    /* a group's */
	uint16_t plank;                              /* a bridge's: a number in bridge_plank_records */
};

/* an unseen leader that paces a group, brought in as the scroll gets there */
struct leader_spawn
{
	uint8_t leader;    /* which of the four group leader places it takes */
	int16_t x;    /* where the leader starts along the floor's x */
	int16_t y;    /* where the leader starts along the floor's y */
	int16_t z;    /* height it starts at, also its floor height */
	uint16_t direction;    /* direction the leader starts in */
	const struct chase_step_at_scroll *path;    /* the steps of speed and waits it moves by */
	const struct group_slot_trigger_record *triggers;    /* GROUP_SPAWN_SLOT_TRIGGER's, in place of a path */
};

/* the unseen leader of a group of ice platforms (stage 9) */
struct ice_leader_spawn
{
	uint8_t leader;    /* which of the four group leader places it takes */
	uint16_t end_position;    /* scroll_position at which the leader is removed */
	int16_t reference_x;    /* its travel starts as x minus this */
	int16_t x;    /* where the leader starts along the floor's x */
	int16_t y;    /* where the leader starts along the floor's y */
	int16_t z;    /* height it starts at, also its floor height */
};

enum group_spawn_kind
{
	GROUP_SPAWN_ROW = 0,
	GROUP_SPAWN_LEADER = 1,
	GROUP_SPAWN_ROW_STEPPED = 2,
	GROUP_SPAWN_SLOT_TRIGGER = 3,
	GROUP_SPAWN_ICE_LEADER = 4,
	GROUP_SPAWN_SAND_LEADER = 5,
	GROUP_SPAWN_ROW_SILENT = 6,
	GROUP_SPAWN_WATERFALL = 7,
	GROUP_SPAWN_LEADER_TOO = 8
};

/* bridge_spawns' (any other: a group leader) */
enum bridge_spawn_kind
{
	BRIDGE_SPAWN_FREE_BRIDGE = 0,
	BRIDGE_SPAWN_BRIDGE_0 = 2,
	BRIDGE_SPAWN_BRIDGE_1 = 3
};

/* one group of objects, or its leader, that a stage brings in as the scroll gets there */
struct group_spawn_record
{
	uint16_t position;    /* it appears when scroll_position reaches this; a row 256 or more behind is skipped */
	uint8_t kind;    /* enum group_spawn_kind or bridge_spawn_kind: which of these it is */
	union
	{
		struct group_row_spawn row;    /* for a row of members or of bridge planks */
		struct leader_spawn leader;    /* for a group leader, slot trigger, sand block leader or waterfall */
		struct ice_leader_spawn ice_leader;    /* for the leader of the ice platforms */
	};
};

/* what changes when the two sprite buffers trade places */
struct sprite_buffer_swap
{
	uint16_t back_buffer_offset;    /* which buffer the game fills next */
	uint16_t list_jump;    /* where the sprite list goes on: the list just built, to be shown */
};


/* one floor that is climbed as a wall, in climb_walls */
struct climb_wall
{
	uint16_t axis;             /* 0: the wall goes along y */
	int16_t x_per_rise;    /* shift across the screen for each unit climbed, in 1/65536 */
	int16_t height;    /* height to climb from its foot, in whole units */
	int16_t top_z;    /* z of its top edge: a player at this z or higher up takes hold from above */
	uint16_t along_min;    /* where the wall's span starts, along the axis it goes */
	uint16_t along_length;    /* length of the wall's span, in units */
	uint16_t rise;    /* height gained for each unit in from the block's edge, in 1/256 */
};

/* how much a floor pushes a player standing on it, added to the trackball */
struct floor_push
{
	int16_t x;    /* push along the floor's x */
	int16_t y;    /* push along the floor's y */
};

/* one slippery floor, in slippery_floors */
struct slippery_floor
{
	struct floor_push push;    /* which way and how hard it pushes */
	uint16_t ride;    /* 1: it carries the player */
};

/* what the ground of a floor block is, in floor_types */
struct floor_block_type
{
	uint16_t floor_type;    /* kind of ground, the object's floor_type while on it */
	uint16_t floor_attribute;    /* a climb wall, a pushing, slippery or liquid floor: its number in their table */
};

/* the corners of a floor block on the map, by the side each is furthest to */
enum
{
	OUTLINE_LEFT,
	OUTLINE_RIGHT,
	OUTLINE_TOP,
	OUTLINE_BOTTOM,
};

/* one corner of a floor block's outline on the map */
struct floor_outline_corner
{
	int16_t x;    /* its x on the map, in pixels */
	int16_t y;    /* its y on the map, in pixels */
};

/* a floor block's outline, used to find the blocks near the view */
struct floor_outline
{
	struct floor_outline_corner corners[4];    /* OUTLINE_LEFT and on */
};

/* the outlines of a stage's floor blocks, one for each block */
struct floor_outline_list
{
	uint16_t count;    /* how many outlines there are */
	const struct floor_outline *outlines;    /* one outline for each floor block, in the blocks' order */
};

/* one change of game mode that a stage starts when the scroll gets there */
struct stage_event
{
	uint16_t position;    /* scroll_position that starts it; 65535 ends the list */
	uint8_t next_game_mode;    /* game mode it changes to */
};

/* the two floor blocks where the course of one stage joins the next */
struct stage_link_point
{
	uint16_t from_block;    /* number of the block of this stage the link leaves from */
	uint16_t to_block;    /* number of the block of the next stage it reaches */
};


/* how a stage blends one of its layers */
struct layer_blend_record
{
	uint8_t blend_mask;    /* which layers it blends with, added to the layer's blending setting */
	uint8_t layer_bit;    /* bit turned on in that setting, to blend with the sprites */
	uint16_t layer;    /* from the text plane's */
	uint16_t blend_factor;    /* strength of the blend, added to mixer_blend */
};

/* the layers a stage blends */
struct layer_blend_list
{
	uint8_t count;    /* how many records there are */
	const struct layer_blend_record *records;    /* one for each layer it blends */
};

/* the colours a stage loads, one record for each stage */
struct stage_palette
{
	const uint16_t *colours;    /* the colours to load */
	uint32_t colour_count;    /* how many colours */
};

/* one layer script of those that draw a tile set */
struct layer_script_list_entry
{
	const uint8_t *script;    /* the layer script to run; none ends the list */
};

/* one set of tiles a stage can switch to, in stage_tile_sets */
struct stage_tile_set
{
	const struct layer_script_list_entry *scripts;    /* up to one with none */
};

/* the banner with a stage's name, shown when it is cleared */
struct stage_name_banner
{
	uint16_t screen_x;    /* where it goes across the screen */
	uint16_t screen_y;    /* where it goes down the screen */
	const struct frame_animation *animation;    /* its letters, as the frames the banner is made of */
};

/* what the camera does in one part of a stage, in stage_scroll_modes */
struct scroll_mode_step
{
	uint16_t mode;    /* the scroll_mode it sets */
	uint16_t duration;    /* frames the mode lasts, for the modes that end by time */
};

/* what a stage takes for each of its sections when the scroll skips ahead */
struct scroll_skip_values
{
	const uint16_t *values;    /* a value for each section of the stage */
};

/* one message box of a scene that shows boxes one after another */
struct messages_mode_entry
{
	int16_t show_time;    /* scene_timer frame at which the box appears */
	uint16_t screen_x;    /* where the box goes across the screen */
	uint16_t screen_y;    /* where the box goes down the screen */
	uint16_t kind;    /* which record of message_box_kinds it is */
	uint16_t frames;    /* frames the box stays */
};

/* one kind of message box, in message_box_kinds */
struct message_box_kind
{
	uint16_t sprite_frame;    /* picture of the box */
	uint16_t palette;    /* colours of the box */
	uint16_t width;    /* width in pixels the box grows to as it opens */
	uint16_t height;    /* height of the box in pixels */
};

/* one bolt of lightning of stage 6 */
struct stage_06_lightning_strike
{
	int16_t strike_time;    /* scene_timer frame at which it strikes; 32767 ends the list */
	uint16_t screen_x;    /* where the bolt goes across the screen */
	uint16_t screen_y;    /* where the bolt goes down the screen */
	const struct frame_animation *animation;    /* frames of the bolt */
};

/* one step of the scroll script of GAME_MODE_STAGE_08_SCRIPT */
struct stage_08_scroll_step
{
	uint16_t position;    /* scroll_position that starts it; 65535: the seesaw's launch and scene_timer do */
	uint16_t mode;    /* scroll mode from this step on */
	uint16_t speed;    /* scroll speed from this step on */
};

/* one kind of the stage 3 floor blocks that fall */
struct stage_03_floor_block_kind
{
	const struct stage_03_floor_block_shape *shape;    /* how a block of this kind looks */
	uint16_t fall_mark;    /* which of the two fall signals it waits for, 0 or 1 */
};

/* the picture of a stage 3 floor block and where it is drawn */
struct stage_03_floor_block_shape
{
	int8_t sprite_offset_x;    /* pixels added across the screen to where it is drawn */
	int8_t sprite_offset_y;    /* pixels added down the screen to where it is drawn */
	uint16_t depth_offset;    /* taken from screen_y to give its drawing order */
	const struct frame_animation *animation;    /* its frames; the block shows the first one while it waits */
};


/* one piece of rock that flies off when something breaks */
struct rock_debris_piece
{
	uint16_t sprite_flags;    /* sprite flags of the piece */
	uint16_t offset_x;    /* added across the screen to the point the pieces start from */
	uint16_t offset_y;    /* added down the screen to the point the pieces start from */
	uint16_t speed_x;    /* starting speed across the screen, in sixteenths of a pixel a frame */
	uint16_t speed_y;    /* starting speed down the screen, in sixteenths of a pixel a frame */
	const struct frame_animation *animation;    /* how the piece tumbles */
};

/* what every part of a spiked roller is made with */
struct spiked_roller_part
{
	uint16_t sprite_flags;    /* sprite flags of the part */
	uint16_t hitbox_size_x;    /* length of the part's hitbox along x */
	uint16_t hitbox_size_y;    /* length of the part's hitbox along y */
	uint16_t path_direction;    /* which way the roller goes (enum quarter) */
	uint32_t flags;    /* object flags the part starts with */
	int8_t hitbox_offset_x;    /* units from the part's x to where its hitbox starts */
	int8_t hitbox_offset_y;    /* units from the part's y to where its hitbox starts */
};

/* how the parts of a spiked roller are laid out */
struct spiked_roller_layout
{
	int8_t step_x;    /* units along x from one part to the next */
	int8_t step_y;    /* units along y from one part to the next */
	struct spiked_roller_part part;    /* every part's */
};

/* one kind of spiked roller, in spiked_roller_kinds */
struct spiked_roller_kind
{
	uint8_t part_count;    /* how many parts make the roller */
	const struct spiked_roller_layout *layout;    /* how its parts are laid out */
	uint16_t first_state;    /* state the roller starts in */
	uint16_t back_zone;    /* number of the back zone made behind it */
	const struct spiked_roller_chase_step *path;    /* its script of speeds, taken as the scroll gets on */
};

/* one step of a spiked roller's script of speeds */
struct spiked_roller_chase_step
{
	uint16_t position;    /* scroll_position the step waits for */
	int16_t screen_threshold;    /* screen x it has to be past to keep just its base speed */
	/* share of the camera's speed it takes when behind, 256: all; negative ends the script */
	int16_t catch_up_factor;
	int16_t base_speed;    /* its least speed, 16 is one unit a frame */
	uint16_t wait;    /* frames before it goes on; 0: it can hurt at once and the players are freed */
};

/* a change of state a spiked roller makes on reaching a point */
struct spiked_roller_event
{
	uint16_t position;    /* scroll_position from which the point is looked for */
	/* side to pass it from (enum quarter): 0, 4: y at most; 1: x at least; 2: y at least; 3: x at most */
	uint16_t test;
	int16_t coordinate;    /* the x or y the roller has to reach */
	uint16_t state;    /* state the roller changes to there */
};

/* one of the rollers the stage 4 door brings in */
struct door_roller_spawn
{
	int16_t x;    /* where the roller goes along the floor's x */
	int16_t y;    /* where the roller goes along the floor's y */
	uint8_t first_frame;    /* animation frame it starts on, so the rollers do not turn in step */
};

/* one piece that flies off the door wall when it bursts */
struct door_fragment
{
	const struct frame_animation *animation;    /* how the piece tumbles */
};

/* a fireball thrower: where it stands and what it throws */
struct fireball_emitter_list
{
	int16_t x;    /* where the thrower is along the floor's x */
	int16_t y;    /* where the thrower is along the floor's y */
	int16_t floor_z;    /* height of the floor under it, in whole units */
	const struct fireball_shot *shots;    /* the shots it throws, one after another */
};

/* one kind of fireball the throwers shoot */
struct fireball_type
{
	uint16_t sprite_flags;    /* sprite flags of the fireball */
	uint16_t sprite_palette;    /* colours of the fireball */
	int16_t sprite_scale;    /* size it is drawn at, 256 is full size */
	uint16_t hitbox_height;    /* how tall its hitbox is, in units */
	uint16_t hitbox_size_x;    /* length of its hitbox along x, or its radius */
	int8_t sprite_offset_x;    /* pixels added across the screen to where it is drawn */
	int8_t sprite_offset_y;    /* pixels added down the screen to where it is drawn */
	int8_t hitbox_centre_x;    /* moves the centre of its round hitbox along x */
	int8_t hitbox_centre_y;    /* moves the centre of its round hitbox along y */
	const struct frame_animation *animation;    /* frames of the fireball */
};

/* one step of the script of the fire that climbs after the players */
struct machine_fire_script_step
{
	int16_t height;    /* z the top of the fire has to climb to before the step is taken */
	int16_t screen_threshold;    /* screen x it has to be past to keep just its base speed */
	/* share of the camera's speed it takes when behind, 256: all; negative ends the climb */
	int16_t catch_up_factor;
	int16_t base_speed;    /* its least speed from this step on */
	uint16_t wait;    /* frames before it moves on */
};


/* one fire vent the stage brings in as the scroll gets there */
struct fire_vent_spawn
{
	uint16_t position;    /* scroll_position it waits for; 65535 ends the list */
	int16_t x;    /* where the vent goes along the floor's x */
	int16_t y;    /* where the vent goes along the floor's y */
	int16_t z;    /* height the vent goes at, in whole units */
	int16_t blast_delay;    /* frames the vent is seen before it blasts, 0: at once; negative removes the spawner */
};

/* one of the things that move over the floor dropping icicles */
struct icicle_dropper_record
{
	int16_t x;    /* where it starts along the floor's x */
	int16_t y;    /* where it starts along the floor's y */
	int16_t z;    /* height it starts at, also its floor height */
	uint16_t direction;    /* direction it moves in, 256 for each quarter turn */
	uint16_t flags;    /* two marks in two bytes: it rides an ice platform, and it is the last dropper */
	const struct icicle_dropper_step *path;    /* its script of steps */
};

/* one step of an icicle dropper's script */
struct icicle_dropper_step
{
	uint16_t position;    /* scroll_position that loads the step; 65535 never */
	int16_t screen_threshold;    /* screen x it has to be past to keep just its base speed */
	/* share of the camera's speed it takes when behind, 256: all; negative ends the script */
	int16_t catch_up_factor;
	int16_t base_speed;    /* its least speed during the step */
	uint16_t wait;    /* frames before it moves on */
	int16_t end_coordinate;    /* x or y, by its direction, where the step ends and the next loads */
};

/* one of the two swirls made where something sinks */
struct sink_swirl_effect
{
	int16_t depth_offset;    /* shifts its drawing order against other sprites */
	const struct frame_animation *streak_animation;    /* frames of the swirling streak */
	const struct frame_animation *puff_animation;    /* frames of the sand puff that goes with it */
};

/* where an object starts and the scroll position at which it goes away */
struct object_start_place
{
	int16_t x;    /* where it starts along the floor's x */
	int16_t y;    /* where it starts along the floor's y */
	int16_t floor_z;    /* height of the floor under it, in whole units */
	uint16_t end_position;    /* scroll_position at which it is removed */
};

/* one raft of those a spawner sends down the river */
struct river_raft_entry
{
	/* units along -y from the spawner where it starts; negative ends the list, -32768 restarts it */
	int16_t distance;
	uint16_t speed;    /* how fast the raft goes */
	uint32_t floor_block;    /* number of the floor block the raft starts on */
};

/* the floor an ice cube slides on, one for each kind of launcher */
struct ice_floor
{
	uint32_t floor_block;    /* number of that floor block */
};

/* where rafts are sent down the river from */
struct river_raft_spawner_record
{
	int16_t x;    /* where the spawner is along the floor's x */
	int16_t y;    /* where the spawner is along the floor's y */
	int16_t floor_z;    /* height of the water there, in whole units */
	uint16_t end_position;    /* scroll_position at which the spawner is removed */
	const struct river_raft_entry *rafts;    /* the rafts it sends, one after another */
};

/* a front of geysers that advances along the stage */
struct geyser_front_record
{
	int16_t start_z;    /* height the front starts at */
	int16_t top_height;    /* z it rises to, where it gives way to the line of geysers */
	const struct listed_geyser *geysers;    /* the geysers it sets off along the way */
	const struct chase_step_with_limit *path;    /* its script of speeds */
};

/* one step of the script a chasing thing moves by, taken as the scroll gets there */
struct chase_step_at_scroll
{
	uint16_t position;    /* scroll_position the step waits for */
	int16_t screen_threshold;    /* screen x it has to be past to keep just its base speed */
	/* share of the camera's speed it takes when behind, 256: all; negative ends the script */
	int16_t catch_up_factor;
	int16_t base_speed;    /* its least speed from this step on */
	uint16_t wait;    /* frames before it moves on */
};

/* one geyser of those a front sets off */
struct listed_geyser
{
	uint16_t position;    /* scroll_position at which it is made; 65535 ends the list */
	uint16_t x;    /* where it is along the floor's x */
	uint16_t y;    /* where it is along the floor's y */
	uint16_t z;    /* height it comes out of */
	uint16_t erupt_position;    /* scroll_position at which it erupts */
};

/* where one stone block goes, chosen by its sprite_frame */
struct stone_block_position
{
	int16_t x;    /* where the block is along the floor's x */
	int16_t y;    /* where the block is along the floor's y */
	int16_t z;    /* height of the block */
	int16_t depth_offset;    /* shifts its drawing order against other sprites */
};

/* where a line of geysers starts and how it moves */
struct geyser_line_start
{
	int16_t x;    /* where the line starts along the floor's x */
	int16_t y;    /* where the line starts along the floor's y */
	int16_t z;    /* height of the line */
	const struct geyser_line_step *path;    /* its script of steps */
};

/* one step of the script of a line of geysers */
struct geyser_line_step
{
	uint16_t position;    /* scroll_position that loads the step */
	int16_t y_limit;    /* the step also loads once the line's y is at or below this */
	int16_t speed;    /* how fast the line moves along -y */
	int16_t wait;    /* frames the line waits; negative ends the script */
};

/* one frame of the propeller machine's animation */
struct propeller_machine_animation_step
{
	uint16_t parts_6_9_frame;    /* picture of its parts 6 and 9 */
	uint16_t part_4_frame;    /* picture of its part 4 */
};

/* the frames of the propeller machine's moving parts */
struct propeller_machine_animation
{
	int16_t last_frame;    /* number of the last step */
	struct propeller_machine_animation_step steps[];    /* the steps, played in order */
};

/* where a piece of rope hangs from its bridge plank */
struct rope_bridge_rope_offset
{
	int16_t dx;    /* across the isometric view from the plank */
	int16_t dy;    /* down the isometric view from the plank */
};

/* where a piece of the spike panel is drawn, one for each frame */
struct spike_panel_screen_offset
{
	int16_t dx;    /* pixels added across the screen */
	int16_t dy;    /* pixels added down the screen */
};

/* where part 1 of the spike panel is from its head, one for each frame */
struct spike_panel_part_offset
{
	int16_t dx;    /* added across the isometric view */
	int16_t dy;    /* added down the isometric view */
	int16_t dz;    /* added to its height */
};

/* where a piece of the flame machine is from the one that holds it */
struct flame_machine_offset
{
	int16_t dx;    /* added across the isometric view */
	int16_t dy;    /* added down the isometric view */
};

/* one step of the sway of the flame machine's arms */
struct flame_machine_arm_sway
{
	int8_t dx;    /* added across the isometric view, times the arm's side */
	int8_t dy;    /* added down the isometric view, times the arm's side */
};

/* where the spiked disc is from its arm, one for each frame of the arm */
struct spiked_disc_hold_offset
{
	int16_t dx;    /* added across the isometric view */
	int16_t dz;    /* added to its height */
};

/* the size of a hitbox, one for each frame or kind */
struct hitbox_size_pair
{
	uint16_t size_x;    /* length along x, in units */
	uint16_t size_y;    /* length along y, in units */
};

/* where a hitbox starts from the object, one for each frame */
struct hitbox_offset_pair
{
	int8_t x;    /* units from the object's x */
	int8_t y;    /* units from the object's y */
};

/* the walk of one kind of crawler, in crawler_walk_steps */
struct crawler_walk_row
{
	uint8_t steps[0x6];    /* its six walking frames, as numbers into crawler_segment_frames */
};

/* the whole hitbox of one kind of object */
struct hitbox_size_and_offset
{
	uint16_t size_x;    /* length along x, in units */
	uint16_t size_y;    /* length along y, in units */
	int8_t offset_x;    /* units from the object's x to where it starts */
	int8_t offset_y;    /* units from the object's y to where it starts */
};

/* how far a piece of a crawler is from the one before it */
struct crawler_piece_offset
{
	int16_t dx;    /* added across the isometric view */
	int16_t dy;    /* added down the isometric view */
};

/* a step from an electric fence's post, one for each way the row goes */
struct fence_offset
{
	uint16_t dx;    /* across: to the next post, or to where the arc is drawn */
	int16_t dy;    /* down: to the next post, or to where the arc is drawn */
};

/* the size of a fence post's hitbox, one for each way the row goes */
struct fence_post_box
{
	uint16_t size_x;    /* length along x, in units */
	uint16_t size_y;    /* length along y, in units */
};

/* where a fence post's hitbox starts, one for each way the row goes */
struct fence_post_box_offset
{
	int8_t x;    /* units from the post's x */
	int8_t y;    /* units from the post's y */
};

/* the colours a sprite cycles through */
struct sprite_palette_cycle
{
	uint16_t last_index;    /* number of the last entry; the cycle starts over after it */
	uint16_t palettes[];    /* the palettes, shown one after another */
};

/* what one animated piece of the player's panel steps through */
struct hud_step_list
{
	uint16_t last_index;    /* number of the last step */
	uint16_t steps[];    /* the palettes or pictures, one for each step */
};

/* a speech script step's command */
enum
{
	SPEECH_END = 0,
	SPEECH_BOOTH = 1,
	SPEECH_MESSAGE = 2,
	SPEECH_SOUND = 3,
	SPEECH_END_TOO = 4,
	SPEECH_WAIT = 7
};

/* one step of a script of Eggman talking, in eggman_speech_scripts */
struct eggman_speech_step
{
	int16_t delay;    /* frame of the speech at which the step runs */
	uint16_t command;    /* what it does: SPEECH_WAIT, SPEECH_SOUND... */
	uint16_t arguments[4];    /* as many as the command takes */
};

/* one press of the button by the hand on the how to play screen */
struct how_to_play_button_press
{
	uint16_t press_time;    /* game_mode_timer value at which it presses */
	uint16_t frame;    /* step of the hand's animation shown from then */
};

/* what one COIN/CREDIT setting of the test menu means */
struct coin_setting_value
{
	uint8_t coins_per_credit;    /* coins it takes for one credit */
	uint8_t bonus_coins;    /* 0: no bonus; 1: free play; 2 to 5: that many coins give one more */
	uint8_t chute_1_coin_value;    /* coins that one coin in the first chute counts as */
	uint8_t chute_2_coin_value;    /* coins that one coin in the second chute counts as */
};

/* one picture of the tower in the ending and until when it shows */
struct ending_tower_frame
{
	int16_t end_time;    /* it shows while the tower's timer is below this; -1 ends the list */
	uint16_t sprite_frame;    /* picture of the tower */
	uint16_t sprite_palette;    /* colours of the tower; 65535 in the end record removes it */
};

/* one frame of the big explosions of the ending */
struct ending_explosion_frame
{
	uint16_t sprite_frame;    /* picture of the explosion; 65535 ends the list */
	uint16_t sprite_flags;    /* sprite flags it is drawn with */
};

/* a sound the ending plays at a set time */
struct ending_music_cue
{
	int16_t time;    /* frame of the scene at which it plays; -1 ends the list */
	uint16_t sound_id;    /* number of the sound */
};

/* one picture of an ending animation and until when it shows */
struct ending_timed_frame
{
	int16_t end_time;    /* last frame of the object's timer it shows at; -1 ends the list */
	uint16_t sprite_frame;    /* picture it shows */
};

/* one set of colours of an ending animation and until when it shows */
struct ending_timed_palette
{
	int16_t end_time;    /* last frame of the object's timer it shows at; -1 ends the list */
	uint16_t sprite_palette;    /* colours it is drawn with */
};

/* one kind of scenery object, in scenery_sprite_kinds */
struct scenery_kind_record
{
	struct record_sprite sprite;    /* picture it starts with */
	int16_t depth_offset;    /* added to screen_y to give its drawing order */
	handler_function handler;    /* what the scenery runs each frame */
};

/* a place where group leaders are held until a leader gets to a point */
struct group_leader_hold_record
{
	uint8_t leader;    /* which group leader is watched */
	uint8_t direction;    /* which way that leader goes to the point (enum quarter) */
	int16_t coordinate;    /* the x or y the watched leader has to reach to release them */
	uint16_t end_position;    /* scroll_position at which the hold ends and the leaders are released */
	uint16_t which_flag;    /* 0: holds leader 0; else: holds leaders 1 to 3 */
};

/* where a tornado starts and what it does on its way */
struct tornado_start_record
{
	uint16_t x;    /* where it starts along the floor's x */
	uint16_t y;    /* where it starts along the floor's y */
	const struct tornado_hazard *hazards;    /* the hazards it leaves behind, one after another */
	const uint16_t *whirlwinds;    /* scroll positions at which it throws a whirlwind */
	const struct tornado_path_step *path;    /* its script of steps */
};

/* one step of the script a tornado moves by */
struct tornado_path_step
{
	uint16_t position;    /* the step loads once scroll_position reaches this */
	int16_t coordinate;    /* or once the tornado reaches this x or y, the way it goes */
	int16_t screen_threshold;    /* screen x it has to be past to keep just its base speed */
	/* share of the camera's speed it takes when behind, 256: all; negative ends the script */
	int16_t catch_up_factor;
	int16_t base_speed;    /* its least speed; negative at the script's end: the goal opens */
	uint16_t wait;    /* frames before it moves on */
	uint16_t direction;    /* direction it goes from this step, 256 for each quarter turn */
};

/* one place of the ranking as it is after a reset */
struct default_ranking_record
{
	uint16_t rings;    /* rings of that place */
	uint16_t character_and_stages;    /* low byte: the character, 0 to 2; high byte: stages reached */
	uint8_t first_letter;    /* first letter of the name, in ASCII */
	uint8_t second_letter;    /* second letter of the name, in ASCII */
	uint8_t third_letter;    /* third letter of the name, in ASCII */
	uint8_t letters_end;    /* the byte after the three letters, kept with them */
};

/* one kind of wall made of parts, in wall_kinds */
struct wall_kind
{
	int8_t hitbox_offset_x;    /* units from the wall's x to where its hitbox starts */
	int8_t hitbox_offset_y;    /* units from the wall's y to where its hitbox starts */
	int8_t sprite_offset_x;    /* pixels added across the screen to where it is drawn */
	int8_t sprite_offset_y;    /* pixels added down the screen to where it is drawn */
	uint8_t direction;    /* direction the wall is given */
	uint16_t size_x;    /* length along x; top bit set: the rest is a length for each part */
	uint16_t size_y;    /* length along y; top bit set: the rest is a length for each part */
	uint16_t palette;    /* colours of the wall and its parts */
	uint8_t part_step_x;    /* pixels across the screen from one part to the next */
	uint8_t part_step_y;    /* pixels down the screen from one part to the next */
	int16_t part_sprite;    /* picture of the repeated part; negative: the wall is not seen */
	uint8_t second_offset_x;    /* pixels across the screen from each part to its second sprite */
	uint8_t second_offset_y;    /* pixels down the screen from each part to its second sprite */
	int16_t second_sprite;    /* sprite of the wall's second added part; negative: it has none */
};

/* one object a scene brings in at a set frame; a list in each of the three timed_spawns tables */
struct timed_spawn
{
	int16_t time;    /* frame of the scene, counted in the spawner's timer, at which the object appears */
	/* 65535 ends the list; its value is not otherwise used, the handler comes from a table */
	uint16_t end_mark;
};

/* one row of colour bars in the test menu's screen test */
struct crt_test_color_bar_row
{
	uint16_t x;    /* left of the row's first bar, in screen pixels */
	uint16_t y;    /* top of the row, in screen pixels */
	uint8_t first_color;    /* colour of the first bar; each bar after it takes the next one */
};

/* the order one sound id sends to the sound side; sound_commands has one for each id */
struct sound_command_bytes
{
	uint8_t group;    /* which kind of sound it is: 128 control, 129 music, 130 effects, 131 a third set */
	uint8_t number;    /* which sound of its group */
};

/* the voices of one character on the character chooser */
struct chooser_voice_row
{
	uint8_t sounds[0x4];    /* sound ids; one of the four is picked at random */
};

/* a point on the map screen where the player's icon flies to for a stage */
struct map_icon_position
{
	uint16_t x;    /* screen x the icon approaches */
	uint16_t y;    /* screen y the icon approaches; each player's icon goes 32 lower than the one before */
};

/* one of the four border lines of the test menu's screen test */
struct crt_test_line
{
	uint16_t start_x;    /* x of the line's first end, in screen pixels */
	uint16_t start_y;    /* y of the line's first end */
	uint16_t end_x;    /* x of the line's other end */
	uint16_t end_y;    /* y of the line's other end */
};

/* one kind of sign placed on the screen: its picture, how long it stays and its colours */
struct screen_sign_kind
{
	uint16_t sprite_frame;    /* picture of the sign */
	uint16_t duration;    /* frames the sign stays */
	const struct sprite_palette_cycle *palette_list;    /* colours the sign cycles through */
};

/* one stage of the damage shown by the target that is rammed; a list ends at 127 hits */
struct ram_target_damage_step
{
	int8_t hits;    /* hits taken from which the target shows this animation; 127 is never reached */
	const struct frame_animation *animation;    /* how the target looks from that many hits on */
};

/* one of the rocks a stage event drops */
struct falling_rock
{
	uint16_t x;    /* where the rock starts, along the floor's x */
	uint16_t y;    /* where the rock starts, along the floor's y */
	uint16_t z;    /* height the rock starts at */
	int16_t speed_x;    /* speed along x, in sixteenths of a unit a frame */
	int16_t speed_y;    /* speed along y, in sixteenths of a unit a frame */
	const struct frame_animation *animation;    /* how the rock tumbles */
};

/* how a line drawn on the bitmap advances in one of the four diagonal directions */
struct line_direction_step
{
	int16_t row_step;    /* bitmap bytes to the line's next row: 512 going down, -512 going up */
	int16_t column_step;    /* bitmap bytes to the line's next column: 1 going right, -1 going left */
};

/* a row span waiting to be filled; nothing in the game calls the flood fill */
struct flood_fill_record
{
	uint16_t direction_and_y;    /* low byte: the way the fill goes from the span; high byte: its row */
	uint16_t right_x;    /* x of the span's right end */
	uint32_t right_address;    /* bitmap position of the span's right end */
	uint16_t left_x;    /* x of the span's left end */
	uint32_t left_address;    /* bitmap position of the span's left end */
	uint16_t parent_right_x;    /* x of the right end of the span it was reached from */
	uint32_t parent_right_address;    /* bitmap position of the right end of the span it was reached from */
	uint16_t parent_left_x;    /* x of the left end of the span it was reached from */
};

/* a rectangle of a stage's floor, with its height, slope and kind of ground */
struct floor_block
{
	int32_t x_min;    /* low x edge of the rectangle, 16.16 like an object's x */
	int32_t x_max;    /* high x edge of the rectangle, inside it */
	int32_t y_min;    /* low y edge of the rectangle; a slope along y rises from it */
	int32_t y_max;    /* high y edge of the rectangle, inside it */
	int16_t height;    /* floor height of the block, where its slope starts */
	uint8_t type_index;    /* which floor_types entry gives the ground's type and attribute */
	uint8_t slope;    /* 0: flat; else which floor_slopes entry tilts it */
	uint8_t fall_priorities;    /* which drawing priorities a falling player takes around this block */
	uint8_t travel_direction;    /* way the course runs over it: 0 or 4 toward low y, 1 high x, 2 high y, 3 low x */
};

/* the floor blocks of one stage */
struct floor_block_list
{
	uint16_t count;    /* how many blocks */
	const struct floor_block *blocks;    /* the rectangles themselves, count of them */
};

/* who is loading a rope bridge now, used to work out its sag */
struct bridge_load
{
	uint8_t count;    /* entries in use; with 2, only the two ends, the bridge carries nothing */
	uint8_t entries[0x4F];    /* the planks of its loads */
};

/* the starting values copied into an object placed by the stage, rings among them */
struct stage_object_template
{
	uint16_t sprite_flags;    /* sprite flags the object starts with */
	uint16_t sprite_frame;    /* picture it starts with */
	uint16_t sprite_palette;    /* its colours */
	uint16_t hitbox_size_x;    /* width of its contact box */
	uint16_t hover_height;    /* how high a ring of a row floats over its platform */
	int8_t animation_speed;    /* speed of its animation */
	int8_t animation_timer;    /* starting count of its animation timer */
	uint8_t animation_frame;    /* step of the animation it starts on */
	uint8_t kind;    /* contact kind; 3 is a ring */
	const struct frame_animation *animation;    /* animation it plays */
	handler_function handler;    /* what it runs each frame */
	int8_t sprite_offset_x;    /* sprite's shift from the object along x */
	int8_t sprite_offset_y;    /* sprite's shift from the object along y */
	uint16_t hitbox_height;    /* height of its contact box */
};

/* an animation that only changes the sprite's picture, one step after another */
struct frame_animation
{
	int16_t last_frame;    /* number of the last step, counting from 0 */
	uint16_t frames[];    /* the picture of each step */
};

/* one step of an animation of a sprite made of several parts */
struct part_list_step
{
	const struct sprite_part_list *list;    /* the parts drawn in this step */
};

/* an animation of a sprite made of several parts */
struct part_list_animation
{
	int16_t last_frame;    /* number of the last step, counting from 0 */
	const struct part_list_step *steps;    /* a list of parts each */
};

/* one step of an animation that also moves the sprite */
struct animation_step
{
	uint16_t frame;    /* picture of the step */
	int8_t dx;    /* how far the step moves the sprite along x; mirrored when the sprite is flipped */
	int8_t dy;    /* how far the step moves the sprite along y; mirrored when the sprite is flipped */
};

/* one kind of sign object: its picture, how long it stays, its colours and what it runs */
struct sign_kind
{
	int16_t z;    /* height the sign is placed at */
	uint16_t sprite_frame;    /* picture of the sign */
	uint16_t duration;    /* frames the sign stays */
	const struct sprite_palette_cycle *palette_list;    /* colours the sign cycles through */
	handler_function handler;    /* what the sign runs each frame */
};

/* the zone that follows behind a chaser or roller, one for each kind */
struct back_zone_record
{
	uint16_t limit;    /* scroll position or coordinate at which the zone is removed */
	handler_function handler;    /* what the zone runs each frame */
};

/* where one part of the metal wall is drawn from the wall, in one frame */
struct metal_wall_part_offset
{
	int8_t dx;    /* screen pixels along x from the wall */
	int8_t dy;    /* screen pixels along y from the wall */
};

/* the pictures and places of the metal wall's three added parts */
struct metal_wall_parts
{
	const uint16_t *sprites[3];    /* for each part, its picture in each frame */
	const struct metal_wall_part_offset *offsets[3];    /* eight frames', then the eight of the wall flipped */
};

/* one wall a stage builds when the scroll reaches it */
struct wall_spawn
{
	uint16_t position;    /* scroll position at which it is built */
	uint16_t end_position;    /* scroll position at which it is removed; 0: when it leaves the screen on the left */
	uint16_t x;    /* where it stands, along the floor's x */
	uint16_t y;    /* where it stands, along the floor's y */
	uint16_t z;    /* its height */
	uint16_t kind;    /* which wall it is: its number in wall_kinds */
	uint8_t part_count;    /* how many parts the wall is made of */
	uint8_t depth_from_next;    /* nonzero: the wall takes its drawing depth from the next part */
};

/* the starting values of the catapult's two objects, the thrower and its base */
struct object_pair_template
{
	handler_function handler;    /* what the catapult runs each frame */
	const struct frame_animation *animation;    /* the catapult's animation */
	int8_t sprite_offset_x;    /* catapult sprite's shift along x */
	int8_t sprite_offset_y;    /* catapult sprite's shift along y */
	uint8_t launch_kind;    /* way it throws: 6 toward high x, 7 toward high y */
	uint16_t base_hitbox_size_x;    /* width along x of the base's contact box */
	uint16_t base_hitbox_size_y;    /* width along y of the base's contact box */
	int8_t base_hitbox_offset_x;    /* base box's shift along x */
	int8_t base_hitbox_offset_y;    /* base box's shift along y */
	handler_function base_handler;    /* what the base runs each frame */
	const struct frame_animation *base_animation;    /* what the base looks like as it plays */
};

/* one fireball of an emitter's list, shot when the scroll reaches it */
struct fireball_shot
{
	uint16_t position;    /* scroll position at which it is shot */
	int16_t x;    /* x the fireball starts at */
	int16_t dy;    /* added to the emitter's y to place the fireball */
	int16_t speed_y;    /* its speed along y, in 256ths of a unit a frame */
	int16_t speed_z;    /* its upward speed, in 256ths of a unit a frame */
	const struct fireball_type *type;    /* none ends the list */
};

/* a place where the tornado of stage 10 leaves a hazard behind */
struct tornado_hazard
{
	uint16_t position;    /* scroll position from which it can be left */
	int16_t coordinate;    /* coordinate along its way that the tornado has to reach to leave it */
};

/* a recorded demo played while nobody plays */
struct attract_demo
{
	uint16_t stage_number;    /* stage the demo plays */
	uint16_t start_section;    /* section of the stage it starts at */
	const int8_t *inputs;    /* 7 a frame: the buttons, then the trackballs' movements */
};

/* how one kind of sinkhole opens */
struct sinkhole_growth
{
	uint16_t zoom_step;    /* added to the hole's size each frame while it opens */
	uint16_t open_delay;    /* scroll distance from its creation until it opens */
};

/* a point the centipede's head went through, for its segments to follow */
struct centipede_path_point
{
	int16_t projected_x;    /* projected x the head had there */
	int16_t projected_y;    /* projected y the head had there, whole part */
};


/* one piece of debris thrown when a grate breaks */
struct grate_debris_piece
{
	int16_t dx;    /* added to the debris' projected x where it starts */
	int16_t dy;    /* added to the debris' projected y where it starts */
	int16_t speed_x;    /* speed along x, in 256ths of a unit a frame */
	int16_t speed_z;    /* upward speed, in 256ths of a unit a frame */
	const struct frame_animation *animation;    /* how the piece looks as it flies */
};

/* the debris one step of a breaking grate throws */
struct grate_step_debris_list
{
	int16_t count;    /* how many pieces */
	const struct grate_debris_piece *pieces;    /* where each of them starts and how it flies */
};

/* the health a player gets under one value of the game's health setting */
struct health_setting
{
	int16_t max_health;    /* health a player can hold */
	int16_t unused;    /* 0 in all */
};

/* where a player stands in the opening scene, by number of players */
struct opening_scene_position
{
	int16_t screen_x;    /* screen x of the player */
	int16_t projected_y;    /* projected y of the player */
	uint16_t zoom;    /* the player's size in the scene; 256 is the larger of the two used */
};

/* the coins and credits counted for one coin chute */
struct credit_block
{
	uint8_t coins;    /* coins put in toward the next credit */
	uint8_t credits;    /* credits ready to be played */
	uint8_t bonus_coins;    /* coins put in toward a bonus coin */
	uint8_t changed;    /* 1: the credits changed and have to be taken notice of */
};

/* how far one player's trackball moved since the last frame */
struct trackball_motion
{
	int16_t x;    /* movement along x; a reading beyond 96 either way is ignored */
	int16_t y;    /* movement along y; a reading beyond 96 either way is ignored */
};

/* one animation step that also says how the sprite is flipped */
struct flagged_step
{
	uint16_t flags;    /* sprite flip bits put on the object for this step: 64 flips x, 128 flips y */
	uint16_t frame;    /* picture of the step */
};

/* a character's animation of the jump used as an attack */
struct attack_jump_animation
{
	struct flagged_step first;    /* shown once, before the others */
	const struct frame_animation *rest;    /* the animation that plays after the first step */
};

/* a character's own colours */
struct player_palette_list
{
	uint16_t last_index;    /* 1 for every character; nothing reads it */
	uint16_t normal_palette;    /* the colours the character is normally drawn with */
};

/* the stretch of a stage where the edge voice can be heard */
struct edge_voice_scroll_range
{
	uint16_t start;    /* scroll position where the stretch begins */
	uint16_t length;    /* how far the scroll goes before the stretch ends */
};

/* how one edge of the screen pushes a player back in */
struct screen_edge_push
{
	uint16_t limit_direction;    /* a player heading outward, measured from this, is first put back where it was */
	uint16_t push_direction;    /* direction the player is pushed in, 1024 steps a turn */
};

/* what one type of floor makes a player do */
struct floor_type_player_state
{
	uint8_t state;    /* player state the floor forces; 0: none */
};

/* a character teetering on an edge, seen facing one way */
struct teeter_record
{
	uint16_t first_frame;    /* picture shown as it starts */
	const struct frame_animation *teeter;    /* animation while it teeters */
	const struct frame_animation *fall;    /* animation as it goes over */
};

/* a character's two ways of teetering */
struct teeter_sides
{
	const struct teeter_record *sides[2];    /* facing the edge, and away from it */
};


/* the colours a character flashes through when shocked */
struct shocked_palette_row
{
	uint16_t palettes[0x8];    /* the colours for each of the 8 steps of the shocked animation */
};

/* a character's animations for hanging from an edge, near or far side */
struct edge_hang_animations
{
	const struct frame_animation *hang;    /* while it hangs */
	const struct frame_animation *climb_back;    /* climbing back up */
	const struct frame_animation *slip_effect;    /* the effect shown as its hands slip */
	uint16_t hold_frame;    /* picture held for a moment before letting go */
	uint16_t let_go_frame;    /* picture as it lets go */
	uint16_t slip_piece_frame;                  /* Mighty's */
	const struct frame_animation *slip_pieces;    /* Ray's */
};

/* how a player bounces off a wall it hits from one direction */
struct player_bounce_record
{
	uint16_t direction;    /* direction it goes off in, 1024 steps a turn */
	uint16_t sprite_flags;    /* sprite flip taken for the bounce: 64 flips x */
	const struct frame_animation *animation;    /* animation of the bounce */
};

/* how a knocked out character lies, for one way it faces */
struct knocked_out_entry
{
	uint16_t sprite_flags;    /* sprite flip taken for it: 64 flips x */
	const struct frame_animation *animation;    /* animation it lies with */
};

/* where the players come back after the continue, for one stretch of a stage */
struct restart_point
{
	uint16_t until;    /* scroll position where the stretch ends; 65535: to the end of the stage */
	uint8_t kind;    /* 0 or 2: the place is given on the floor; 1: it is given on the screen */
	uint8_t screen_y;    /* screen y of the place, for kind 1 */
	uint16_t x;    /* floor x of the place, or its screen x for kind 1 */
	uint16_t y_or_height;    /* floor y of the place, or for kind 1 the floor height under the screen point */
};

/* where the players stand when a stage starts */
struct stage_start_point
{
	uint16_t spacing_shift;    /* each player is put 1 shifted left by this many along x from the one before */
	uint16_t x;    /* floor x of the first player */
	uint16_t y;    /* floor y of the first player */
};

/* the places a stage puts the players at */
struct stage_restart_list
{
	struct stage_start_point start;    /* where a game starts the stage */
	const struct restart_point *points;    /* the places to come back to, in scroll order */
};

/* the line that ends a stage when a player crosses it */
struct stage_goal
{
	uint16_t position;    /* scroll position of the goal */
	uint16_t direction;    /* way the line is crossed: 0 toward low y, 1 high x, 2 high y, 3 low x */
	uint16_t line;    /* floor y or x of the line, as the direction says */
	uint8_t exit_path;    /* which way out of the stage a player takes after the goal */
	uint16_t line_min;    /* lower end of the line along its other coordinate; 0: the line has no ends */
	uint16_t line_max;    /* upper end of the line along its other coordinate */
};


/* one point of the path a player is walked along with no control of it */
struct player_path_step
{
	int16_t speed;    /* speed toward the point; 0: wait; negative ends the path */
	uint16_t x_or_wait;    /* floor x of the point, or the frames to wait when the speed is 0 */
	uint16_t y;    /* floor y of the point */
	uint16_t flags;    /* bit 0: the player jumps; bit 1: the point is passed at once */
};

/* a character's portrait in the score display */
struct hud_portrait_sprite
{
	uint16_t frame;    /* picture of the portrait */
	uint16_t palette;    /* its colours */
};

/* what a slope does to a player moving one of the 16 directions */
struct slope_speed_pair
{
	uint16_t speed_factor;    /* what the ground speed is multiplied by; 4096 leaves it as it is */
	uint16_t direction;    /* direction the player actually moves in, 1024 steps a turn */
};

/* one kind of slope a floor block can have */
struct floor_slope
{
	uint16_t flags;    /* bit 1: it rises along x, else along y */
	int32_t factor;                                 /* how much it rises a unit */
	const struct slope_speed_pair *directions;    /* a pair for each of the 16 directions */
};


/* one stretch of the path of a piece of debris in the ending */
struct debris_path_step
{
	int16_t end_time;    /* frame at which the stretch ends; -1 ends the path */
	int16_t screen_x;    /* screen x during the stretch */
	int16_t screen_y;    /* screen y during the stretch */
	uint16_t sprite_frame;    /* picture during the stretch */
};

/* one step of the dust cloud rising in the ending */
struct dust_cloud_frame
{
	int16_t screen_y;    /* screen y of the cloud; -1 ends the rise */
	uint16_t sprite_frame;    /* picture of the cloud */
};

/* one of the pictures a block of the credits is made of */
struct credit_part
{
	uint16_t sprite_frame;    /* the picture; 65535 ends the block's list */
	int16_t screen_y;    /* screen y the part starts at */
	uint16_t sprite_palette;    /* its colours */
	uint16_t slot;    /* which of the block's places for parts keeps this one */
};

/* a point on the screen, used in paths and tables of positions */
struct screen_point
{
	int16_t x;    /* screen x, in pixels; negative ends a map trail */
	int16_t y;    /* screen y, in pixels */
};

/* the trail drawn across the map for one stage */
struct map_trail
{
	uint16_t segment_frames;    /* frames taken to draw each stretch of the trail */
	const struct screen_point *points;    /* up to a negative x */
};

/* where and how one stage marker is drawn on the map */
struct map_marker_layout
{
	uint16_t sprite_layer;    /* layer it is drawn on */
	int16_t screen_x;    /* screen x of the marker */
	int16_t screen_y;    /* screen y of the marker */
	uint16_t sprite_frame;    /* picture of the marker */
	uint16_t sprite_palette;    /* its colours */
	uint16_t cleared_palette;    /* its colours once the stage has been played */
};

/* the name that blinks over the current stage's marker on the map */
struct map_marker_blink
{
	uint16_t sprite_layer;    /* layer it is drawn on */
	int16_t screen_x;    /* screen x of the name */
	int16_t screen_y;    /* screen y of the name */
	uint16_t sprite_frame;    /* picture of the name */
	uint16_t sprite_palette;    /* its colours */
};

/* the rectangle a map screen wipe opens from or closes to, for one stage */
struct wipe_window
{
	int16_t left;    /* left edge; 0 or less: the default one */
	int16_t top;    /* top edge; 0 or less: the default one */
	uint16_t frames;    /* how many frames the wipe lasts */
};

/* one of the 15 entries of the ranking table, kept lowest first */
struct ranking_record
{
	int16_t rings;    /* rings of the game, what the table is ordered by */
	uint8_t character;    /* 0 Sonic, 1 Ray, 2 Mighty */
	uint8_t stages_reached;    /* how far the game got; 8: all clear */
	uint8_t first_initial;    /* first letter of the name: 0 to 25 A to Z, 32 to 41 digits, 43 blank */
	uint8_t second_initial;    /* second letter, coded like the first */
	uint8_t third_initial;    /* third letter, coded like the first */
	uint8_t initials_end;    /* byte after the initials, copied along from the entry or the default table */
};

/* the place number shown beside one row of the ranking */
struct ranking_row_number
{
	uint8_t tens_code;    /* letter code of the tens digit; 43: blank, for places under 10 */
	uint8_t units_code;    /* letter code of the units digit */
};


/* the faces a character's portrait shows once its rings are counted */
struct ring_tally_result_faces
{
	uint16_t no_bonus_frame;    /* frowning face, with no bonus */
	uint16_t bonus_frame;    /* laughing face, with a bonus */
};

/* one character's portrait in the ring count screen */
struct ring_tally_portrait
{
	uint16_t sprite_palette;    /* colours of the panel */
	uint16_t sprite_frame;    /* normal face, shown while the rings are counted */
	struct ring_tally_result_faces result;    /* the faces shown after the count */
};

/* one stretch of a geyser's rise at one speed, in the first stage */
struct geyser_rise_step
{
	uint16_t frames;    /* frames the stretch lasts */
	uint16_t rise_speed;    /* upward speed in sixteenths of a unit a frame */
};

/* the state of a set of colours that animates by going through frames */
struct palette_cycle
{
	uint8_t delay;    /* frames each step lasts */
	int8_t frame_count;    /* steps in the cycle */
	int8_t frame;    /* step shown now */
	int8_t timer;    /* frames left of the current step */
};

/* the pulses sent to one coin counter of the cabinet */
struct coin_counter
{
	uint8_t on_frames;    /* frames the counter is still held on */
	uint8_t off_frames;    /* frames it then has to stay off */
	uint8_t pending_coins;    /* coins still to be counted */
	uint8_t chute_multiplier;    /* coins counted for each coin put in that chute */
};

/* a place on the text layer, such as where a menu cursor goes */
struct text_cell_position
{
	int8_t column;    /* text column; negative ends a list of cursor places */
	uint8_t row;    /* text row */
};

/* one row of a filled triangle or quadrilateral on the bitmap */
struct polygon_span
{
	uint32_t address;    /* bitmap position of the row's left pixel */
	int16_t length;    /* pixels from the left end to the right one; negative: the row is skipped */
};

/* one of the 16 colours last used while a picture is unpacked, kept in a ring */
struct picture_colour_slot
{
	uint8_t next;    /* the slot after it in the ring */
	uint8_t previous;    /* the slot before it in the ring */
	uint8_t colour;    /* the colour it holds */
};

/* What drawing on the bitmap keeps, one use at a time: video/shapes.c, and video/bitmap.c while it unpacks a picture */
union bitmap_work
{
	uint8_t recent_literals[16];             /* unpack_lz_bytes: the last ones, in a ring */
	struct picture_colour_slot colours[16];    /* the recent colours of the picture being unpacked */
	struct polygon_span spans[0x320];    /* the rows of the shape being filled */
	uint16_t points[0x980];    /* the points of the circle that the unused circle drawing works out */
	struct flood_fill_record queue[234];    /* spans waiting for the flood fill */
};

/* one corner of a shape drawn or tested on the screen */
struct quad_vertex
{
	int16_t x;    /* screen x of the corner */
	int16_t y;    /* screen y of the corner */
};

/* the header of a saved rectangle of the bitmap; its rows follow it */
struct saved_bitmap_rect
{
	uint32_t row_bits;    /* bits in each row */
	uint32_t rows;    /* number of rows */
};


/* 16 colours of the program's data, what the copy queue takes; as bytes: the title's are at an odd address */
struct palette_row
{
	uint16_t colours[16];    /* one for each pen of the row, in order */
};

/* where one sprite picture is and how big it is */
struct sprite_frame_record
{
	uint16_t width;    /* width of the picture, in pixels */
	uint16_t height;    /* low byte: height in pixels; high byte: high part of its address */
	uint16_t bank_bits;    /* which bank of picture memory it is in */
	uint16_t address;    /* where it starts in its bank */
};

/* a fixed message queued on screen, such as game over */
struct string_record
{
	uint16_t x;    /* screen x of the text */
	uint16_t y;    /* screen y of the text */
	uint16_t palette;    /* colours of the letters */
	uint16_t scale;    /* size of the letters; 512 is twice the normal size */
	const uint8_t *string;    /* the characters of the message */
};


/* How load_palette_list copies an entry's source */
enum palette_copy_mode
{
	PALETTE_WITH_PEN_0      = 0,
	PALETTE_BLOCK           = 2,
	PALETTE_REPEAT          = 4,
	PALETTE_WITH_PEN_0_AS_6 = 6    /* no list has it */
};

/* one block of colours that a palette list loads */
struct palette_list_entry
{
	const uint16_t *source;       /* the colours; PALETTE_REPEAT: how many times each palette goes */
	uint32_t count;               /* of them */
	uint16_t palette_offset;    /* where in the palette they go */
	uint16_t copy_mode;    /* how they are copied, one of palette_copy_mode */
	const uint16_t *palettes;    /* PALETTE_REPEAT */
};

/* a list of blocks of colours loaded together */
struct palette_load_list
{
	uint16_t count;    /* how many blocks */
	const struct palette_list_entry *entries;    /* one for each block */
};


/* one step of a chasing hazard's path, taken by scroll position or by how far it got */
struct chase_step_with_limit
{
	uint16_t position;    /* scroll position from which the step is taken */
	int16_t limit;    /* coordinate of the hazard that also makes it take the step */
	int16_t screen_threshold;    /* screen x that decides whether it is lagging and has to catch up */
	int16_t catch_up_factor;    /* share of the camera's speed it catches up at, in 256ths; negative ends the path */
	int16_t base_speed;    /* its normal speed, and the least it moves at */
	uint16_t wait;    /* frames before the next step can be taken */
};

/* one step of the biting head's path */
struct biting_head_path_entry
{
	uint16_t position;    /* scroll position from which the step is taken */
	int16_t limit;    /* x or y of the head that also makes it take the step; -32768: none */
	int16_t screen_threshold;    /* screen x that decides whether the head is lagging and has to catch up */
	int16_t catch_up_factor;    /* share of the camera's speed it catches up at, in 256ths; negative ends the path */
	int16_t base_speed;    /* its normal speed, and the least it moves at */
	uint16_t wait;    /* frames before the next step can be taken */
	uint16_t direction;    /* way the head goes, 1024 steps a turn */
};

/* one step of the fire that burns along a rope bridge */
struct bridge_fire_script_entry
{
	int16_t height;    /* the step is taken once the top of the fire is above this height */
	uint16_t position;    /* scroll position that also makes it take the step; 0: none */
	int16_t screen_threshold;    /* screen x that decides whether the fire is lagging; negative changes its state */
	int16_t catch_up_factor;    /* share of the camera's speed it catches up at, in 256ths; negative removes it */
	int16_t base_speed;    /* its normal speed, and the least it moves at */
	uint16_t wait;    /* frames before the next step can be taken */
};

/* where an advancing wall of fire starts, and its path */
struct fire_front_path_start
{
	int16_t x;    /* x it starts at */
	int16_t y;    /* y it starts at */
	int16_t floor_z;    /* height of the floor under it */
	uint16_t direction;    /* way it advances, 1024 steps a turn */
	const struct chase_step_with_limit *path;    /* the steps it then follows */
};

/* where a biting head starts, and its path */
struct biting_head_path_start
{
	int16_t x;    /* x it starts at */
	int16_t y;    /* y it starts at */
	const struct biting_head_path_entry *path;    /* the steps it then follows */
};

/* where a rising saw starts, and its path */
struct rising_saw_path_start
{
	int16_t x;    /* x it starts at */
	int16_t y;    /* y it starts at */
	int16_t z;    /* height it starts at */
	const struct chase_step_with_limit *path;    /* the steps it then follows */
};

/* one brick thrown when a brick wall breaks */
struct brick_wall_brick
{
	uint16_t sprite_flags;    /* sprite flags of the brick */
	uint16_t offset_x;    /* screen x from the wall */
	uint16_t offset_y;    /* screen y from the wall */
	uint16_t speed_x;    /* speed along x, in sixteenths of a unit */
	uint16_t speed_y;    /* speed along y, in sixteenths of a unit */
	const struct brick_look *look;    /* its colours and animation */
};

/* one of the looks a flying brick can have */
struct brick_look
{
	uint16_t palette;    /* its colours */
	const struct frame_animation *animation;    /* how it tumbles */
};

/* one puff of dust raised when a brick wall breaks */
struct brick_dust_puff
{
	uint16_t sprite_flags;    /* sprite flags of the puff */
	uint16_t offset_x;    /* screen x from the wall */
	uint16_t offset_y;    /* screen y from the wall */
	uint16_t delay;    /* frames before the puff shows */
};

/* one step of the biting head's jaw */
struct biting_head_bite_step
{
	uint16_t jaw_frame;    /* picture of the jaw */
	uint8_t hold;    /* frames the jaw stays like that */
};

/* one of the rolling boulders on fire */
struct burning_boulder_record
{
	int16_t x;    /* x it starts at */
	int16_t start_delay;    /* frames before it starts */
	const struct chase_step_with_limit *path;    /* none: the boulder that follows */
};

/* where one flame sits on a burning boulder */
struct burning_boulder_flame_offset
{
	int16_t dx;    /* offset from the boulder along x */
	int16_t dy;    /* offset from the boulder along y */
	const struct frame_animation *animation;    /* how the flame burns */
};

/* one of the four speeds a falling ember is thrown with, picked at random */
struct falling_ember_speed
{
	int16_t speed_z;    /* upward speed, in 256ths of a unit a frame */
	int16_t speed_y;    /* speed along y, in 256ths of a unit a frame */
};

/* where a carrier that takes a player through a scene starts and how it moves */
struct scene_carrier_record
{
	int16_t x;    /* x it starts at */
	int16_t y;    /* y it starts at */
	int16_t z;    /* height it starts at */
	int32_t speed_x;    /* speed along x, 16.16 units a frame */
	int32_t speed_y;    /* speed along y, 16.16 units a frame */
	int32_t speed_z;    /* speed in height, 16.16 units a frame */
	uint16_t end_position;    /* scroll position at which it is removed */
};

/* where one puff of steam rises beside the lava flow */
struct lava_steam_puff_offset
{
	int16_t dx;    /* offset of the puff along x */
	int16_t dy;    /* offset of the puff along y */
};

/* one entry of a list that sets off groups as the scroll goes on */
struct group_slot_trigger_record
{
	uint16_t position;    /* scroll position that sets it off */
	int16_t slot;    /* group to set off; negative ends the list, -32768 also unlocks the goal */
	uint16_t delay;    /* frames from then until the group acts, kept in its slot */
};


/* what the state keeps, and no data has */
struct palette_set_cycle
{
	const struct palette_row *frames;    /* the rows of all the frames */
	uint32_t dest;    /* first palette colour that is written */
	uint8_t timer;    /* frames left of the current step */
	uint8_t rows_left;    /* rows still to copy in this step */
	uint8_t delay;    /* frames each step lasts */
	uint8_t rows;    /* rows of 16 colours copied each step */
	int8_t frame;    /* step shown now */
	int8_t frame_count;    /* steps in the cycle */
};

/* a piece of text waiting to be drawn with sprites this frame */
struct queued_string
{
	int16_t x;    /* screen x of the first character */
	int16_t y;    /* screen y */
	uint16_t palette;    /* colours of the letters */
	uint16_t scale;    /* size of the letters; 256 is normal */
	const uint8_t *text;    /* the characters, ending in 0 */
};

/* a copy of colours to the palette left for the next vertical blank */
struct vblank_copy
{
	const uint16_t *source;    /* where the colours are read from */
	uint32_t dest;    /* first colour written; the top byte says how many times the copy is made */
	uint16_t halfwords;    /* colours in each copy */
};



/* the program ROM's tables of records, by name: name[i].field */
extern const struct spike_panel_screen_offset *spike_panel_head_offsets;
/* by frame: offset of the panel's first part from its head */
extern const struct spike_panel_part_offset *spike_panel_part_1_offsets;
/* by frame: screen offset of the panel's second part */
extern const struct spike_panel_screen_offset *spike_panel_part_2_offsets;
/* by back wall frame: its offset from the box */
extern const struct flame_machine_offset *flame_machine_back_wall_offsets;
/* by sway step: offset of the arm as it sways */
extern const struct flame_machine_arm_sway *flame_machine_arm_sway_offsets;
extern const struct flame_machine_offset *flame_machine_flame_offsets;    /* by cannon: where its flame starts */
/* by arm frame: where the arm holds the spiked disc */
extern const struct spiked_disc_hold_offset *spiked_disc_hold_offsets;
extern const struct hitbox_size_pair *ice_launcher_hitbox_sizes;    /* by frame: size of the launcher's hitbox */
extern const struct hitbox_offset_pair *ice_launcher_hitbox_offsets;    /* by frame: offset of the launcher's hitbox */
extern const struct crawler_walk_row *crawler_walk_steps;    /* by kind of crawler: frame sequence of its walk */
/* by kind of crawler: hitbox of its head and tail */
extern const struct hitbox_size_and_offset *crawler_collision_boxes;
/* by kind of crawler: distance between its segments */
extern const struct crawler_piece_offset *crawler_segment_offsets;
extern const struct crawler_piece_offset *crawler_tail_offsets;    /* by kind of crawler: extra offset of its tail */
extern const struct crawler_piece_offset *crawler_head_offsets;    /* by kind of crawler: extra offset of its head */
extern const struct hitbox_size_and_offset *wall_piece_boxes;    /* by variant: hitbox of a wall piece */
extern const struct hitbox_size_and_offset *shaking_block_boxes;    /* by variant: hitbox of a shaking block */
extern const struct fence_offset *fence_post_offsets;    /* by direction: offset to the next fence post */
extern const struct fence_post_box *fence_post_boxes;    /* by direction: size of a fence post's hitbox */
/* by direction: offset of a fence post's hitbox */
extern const struct fence_post_box_offset *fence_post_box_offsets;
extern const struct fence_offset *fence_arc_offsets;    /* by direction: offset of the electric arc from its post */
/* by kind of floor block in stage 3: its shape and whether it falls */
extern const struct stage_03_floor_block_kind *stage_03_floor_block_kinds;
extern const struct rock_debris_piece *roller_wall_fragments;    /* the pieces of the wall the roller bursts through */
extern const struct door_roller_spawn *door_roller_layout;    /* where each of the door's rollers appears */
/* by kind of screen sign: its sprite, duration and animation */
extern const struct screen_sign_kind *screen_sign_kinds;
extern const struct rock_debris_piece *ram_target_debris;    /* the pieces a ram target bursts into */
extern const struct sink_swirl_effect *sink_swirl_effects;    /* the two effects of the sinking swirl */
extern const struct stone_block_position *stone_block_positions;    /* by variant: where a stone block goes */
extern const struct geyser_line_start *geyser_line_starts;    /* by variant: where a line of geysers starts */
extern const struct object_start_place *scene_anchor_positions;    /* by variant: where a scene anchor goes */
extern const uint8_t *character_taken_bits;    /* by character: its bit in characters_taken */
extern const struct chooser_voice_row *chooser_voice_sounds;    /* by character: the 4 voices it may say when chosen */
/* values that swap the sprite buffers, by which is at the back */
extern const struct sprite_buffer_swap *sprite_buffer_swaps;
/* by line direction: row and column steps to draw it */
extern const struct line_direction_step *line_direction_steps;
extern const struct stage_palette *stage_palettes;    /* by stage: its palette and how many colours */
extern const struct floor_slope *floor_slopes;    /* by slope type: which axis it rises along and how steeply */
extern const struct floor_block_type *floor_types;    /* by a floor block's type: its floor type and attribute */
extern const struct opening_scene_position (*opening_scene_player_positions)[3];
extern const struct climb_wall *climb_walls;    /* by floor attribute: the wall that can be climbed */
extern const struct floor_push *pushing_floors;    /* by floor attribute: how a floor pushes the player */
extern const struct slippery_floor *slippery_floors;    /* by floor attribute: how a slippery floor behaves */
extern const struct floor_push *liquid_floors;    /* by floor attribute: the push of a liquid floor */
/* by character: the teetering animations for far and near edges */
extern const struct teeter_sides *teetering_animations;
/* by floor type: the player state it forces, 0: none */
extern const struct floor_type_player_state *floor_type_player_states;
/* by screen edge: which way it pushes the player back */
extern const struct screen_edge_push *screen_edge_push_directions;
/* by player: screen place of its health gauge, with 3 players */
extern const struct screen_point *hud_gauge_positions_3p;
/* by player: screen place of its health gauge, with 2 players */
extern const struct screen_point *hud_gauge_positions_2p;
/* by player: screen place of its portrait, with 3 players */
extern const struct screen_point *hud_portrait_positions_3p;
/* by player: screen place of its portrait, with 2 players */
extern const struct screen_point *hud_portrait_positions_2p;
extern const struct hud_portrait_sprite *hud_portrait_sprites;    /* by character: portrait sprite and palette */
/* by character: the palettes that alternate while electrocuted */
extern const struct shocked_palette_row *shocked_palettes;
/* by character: where it shrinks away from in a stage scene */
extern const struct screen_point *shrink_away_positions;
/* by stage: scroll range where the screen edge makes a player cry out */
extern const struct edge_voice_scroll_range *edge_voice_scroll_ranges;
/* by coin setting: coins per credit, bonus and slot multipliers */
extern const struct coin_setting_value *coin_setting_values;

#include "state_game.h"
extern struct game *game;    /* the game's state */

#endif
