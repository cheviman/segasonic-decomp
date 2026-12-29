/*
 *    Name:        state_game.h
 *    Description: the game's state: its variables, over the objects and the players
 *    Version:     0.1.0
 *    Created:     25-12-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
struct game
{
	struct object objects[128];    /* every object in play: players, enemies, items and scenery */
	struct object object_pieces[0xFF];    /* second pool: the further parts of objects made of several */
	uint16_t object_count;    /* how many objects are in the object list */
	struct object *first_object;    /* head of the object list */
	struct object *last_object;    /* tail of the object list */
	/* clear_game_state clears all from here on */
	const struct type_spawn_record *type_spawn_cursor;
	/* stage the type spawn list was started for; when it differs, the list starts again */
	uint16_t type_spawn_stage;
	int16_t spawn_count;    /* how many objects the next spawn with pieces makes */
	struct object *spawn_first;    /* first object of the chain being made; parent of its pieces */
	struct object *spawn_last;    /* last object of the chain while it is built; the next one becomes its child */
	struct object *deleted_child;    /* child being freed while an object and its children are deleted */
	int16_t nearest_player_distance;    /* distance to the nearest player, or nearest x distance; 32767: none */
	uint16_t direction_to_player_1;    /* angle to player 1; 32767: out of play */
	uint16_t direction_to_player_2;    /* angle to player 2; 32767: out of play */
	uint16_t direction_to_player_3;    /* angle to player 3; 32767: out of play */
	int16_t distance_to_player_1;    /* distance to player 1 (32767: out), or the x distance to a target object */
	int16_t distance_to_player_2;    /* distance to player 2 (32767: out), or the y distance to a target object */
	int16_t distance_to_player_3;    /* distance to player 3; 32767: out of play */
	uint8_t active_player_count;    /* how many players are in play */
	uint8_t nearest_player;    /* nearest player, 0 to 2 */
	int16_t nearest_player_floor_z;    /* height of the floor under the nearest player */
	uint16_t released_ring_angle;    /* direction the released rings fly in */
	int16_t rings_to_release;    /* rings still to throw out */
	uint8_t released_ring_flip;    /* palette change of released rings and their shadows: 0 none, 1 or 2 */
	uint8_t released_rings_random;    /* 1: each released ring gets a random extra speed and spread */
	uint8_t ranking_done;    /* 1: the ranking screen has finished, the attract mode goes on */
	/* 0: the outer title letters move along x only, 1: along x and y; swaps each time */
	uint8_t ranking_title_layout;
	/* blend flag set by the escape alarm, probably by mistake; nothing reads it */
	uint8_t electric_fence_state;    /* 1: posts in place, 0xFF: fence removed, 0: new game */
	bool vines_hold_players;    /* false: players can let go of the vines, otherwise they are held */
	uint32_t flame_machine_flags;    /* flame machine's state bits: built, cannons, arms, discs, flash, destroyed */
	int8_t flame_machine_flash_step;    /* palette step of the flash after a hit, from 4 down; negative: over */
	struct object *tornado_object;    /* the tornado chasing in the desert stage; cactuses read it */
	uint16_t whirlwind_spin_step;    /* spin step given to the next whirlwind, raised by 11 each time, 0 to 63 */
	uint8_t centipede_command;    /* order to the centipede's segments: 0 follow, 1 hold, 9 remove yourselves */
	int8_t players_choosing_character;    /* how many players are still choosing a character */
	uint8_t characters_taken;    /* one bit per character in use: Sonic, Ray, Mighty */
	uint8_t players_in_join_chooser;    /* one bit per player choosing a character after joining */
	uint8_t free_character_count;    /* characters nobody has taken yet */
	int16_t character_select_timer;    /* frames left to choose a character, from 600 */
	uint8_t ranking_entry_players;    /* one bit per player still entering ranking initials */
	/* event bits of the stage, set by its scripts and read by objects; cleared each stage */
	uint32_t stage_trigger_bits;
	uint8_t title_scene_built;    /* 1: the title scene is already set up */
	int8_t title_sonic_step;    /* step of Sonic's rise on the title, then of the loop that follows */
	/* spare piece a screen draws a single sprite with: logo, map dot, test cursors */
	struct object *screen_sprite_block;
	int16_t title_step_timer;    /* counts up to 0, then Sonic takes the next title step */
	int16_t title_timer;    /* frames on the title; it is done at 600 */
	uint8_t title_done;    /* 1: the title animation has finished, the attract mode goes on */
	uint8_t camera_limits_reached;    /* what stopped the camera: bit 0 section end, bit 1 x limit, bit 2 y limit */
	int16_t stage_start_section;    /* path section the camera starts the stage at */
	uint8_t scroll_skip_value_index;    /* which of the three debug panel values is drawn this frame, 0 to 2 */
	uint8_t scroll_skip_next_armed;    /* 1: 1P jump is up, the next press moves one section forward */
	uint8_t scroll_skip_back_armed;    /* 1: 2P jump is up, the next press moves one section back */
	uint8_t scroll_skip_exit_armed;    /* 1: 2P start is up, the next press closes the debug panel */
	uint8_t scroll_skip_call_armed;    /* 1: 1P start is up, the next press moves the camera to that section */
	uint8_t scroll_skip_open;    /* 1: the unused scroll skip debug panel is open */
	int16_t scroll_skip_last_point;    /* last section the debug panel may start this stage at */
	uint8_t nearby_floor_blocks_locked;    /* 1: the floor blocks near the players are not searched again */
	int32_t camera_velocity_x;    /* how fast the camera moves along x, 16.16 per frame */
	int32_t camera_velocity_y;    /* how fast the camera moves along y, 16.16 per frame */
	uint32_t loaded_tile_sets;    /* the four tile sets in video memory, a byte each */
	uint16_t tile_set_slot;    /* which of the four wanted tile sets is checked this frame, 0 to 3 */
	int16_t push_edge_top;    /* screen row a player reaches to push the scroll up; -1: none */
	int16_t push_edge_bottom;    /* screen row a player reaches to push the scroll down; -1: none */
	int16_t push_edge_right;    /* screen column a player reaches to push the scroll right; -1: none */
	int16_t push_edge_left;    /* screen column a player reaches to push the scroll left; -1: none */
	uint8_t scroll_way;    /* way the screen scrolls, which gives the edges the players push */
	uint8_t players_pushing_edge;    /* one bit per player pushing a leading edge of the screen */
	uint8_t players_facing_scroll;    /* one bit per player heading the way the screen scrolls */
	uint8_t players_in_play_bits;    /* one bit per player in play and not waiting */
	uint8_t player_at_trailing_edge;    /* 1: a player is at a trailing edge, so nobody speeds the scroll up */
	uint8_t player_past_leading_edge;    /* 1: a player is 10 or more past a leading edge, the scroll goes faster */
	uint32_t tile_sets_in_progress;    /* wanted tile sets being loaded one slot a frame */
	/* times the last stage map's third sound played; the sound at 90 never comes */
	uint8_t map_stage_09_sound_count;
	uint8_t input_test_switch_pressed;    /* 1: the test switch is down again; releasing it leaves the input test */
	uint8_t input_test_switch_released;    /* 0 until the test switch held on entering the input test is let go */
	uint8_t camera_shake_phase;    /* 0 before a shake's first frame, then 1 */
	uint32_t camera_shake_base_y;    /* camera y without the shake, 16.16 */
	int16_t camera_shake_step;    /* how far the shake has gone, raised by 10 a frame up to its length */
	uint8_t camera_shake_frame;    /* frame counter of the shake; only even ones move the view */
	uint8_t camera_shake_active;    /* 1: the screen is shaking */
	int16_t camera_shake_length;    /* the shake ends when its step reaches this */
	uint16_t camera_shake_wave;    /* where the shake starts in the sine table */
	uint8_t stage_03_end_started;    /* 1: the climb at the end of stage 3 is set up */
	uint8_t trackball_1_quadrants;    /* input test: directions trackball 1 was rolled, one bit each, 15: good */
	uint8_t stage_03_end_step;    /* end of stage 3: 0 speed up, 1 climb, 2 slow down, 3 stopped, 4 speed up again */
	uint8_t trackball_2_quadrants;    /* input test: directions trackball 2 was rolled, one bit each, 15: good */
	int8_t stage_03_end_timer;    /* frames left of the climb at the end of stage 3, from 120 */
	uint8_t trackball_3_quadrants;    /* input test: directions trackball 3 was rolled, one bit each, 15: good */
	int8_t scroll_ended;    /* negative once the scroll reached its end: no more scrolling or new tiles */
	uint8_t stage_00_exit_step;    /* step of the first stage's exit scene: tower, climb, whiten, zoom in */
	uint8_t stage_00_exit_delay;    /* frames between the steps of the exit's fade to white, 5 */
	int16_t stage_00_exit_timer;    /* frames of the first stage's exit scene */
	int16_t stage_00_exit_zoom;    /* counts from 512 down to 66; the exit layers' zoom is its inverse */
	const uint8_t *follow_base_speed_list;    /* follow speeds of the sections still to come */
	uint16_t follow_base_speed;    /* section's scroll speed while following the players, before their own speed */
	uint8_t sega_logo_step;    /* step of the SEGA logo animation, 0 to 6; 7: done */
	int8_t sega_logo_frame;    /* animation frame of the SEGA logo, 0 to 30 */
	int8_t sega_logo_timer;    /* frames within the current step of the SEGA logo */
	int16_t sega_logo_scale;    /* size of the SEGA logo as it grows, up to 0xFF */
	uint8_t fade_step;    /* 0: set the fade up, 1: fading, 2: done, 3: set up too */
	int8_t fade_kind;    /* 0: to black, 1: from white, 2: from black, 3: to white; -1: done */
	uint16_t fade_delay;    /* frames until the next fade step */
	int8_t stage_05_switch_step;    /* step of stage 5's switch of scenery; -1: done */
	int16_t fade_delta;    /* added to the three colour offsets at each fade step */
	uint8_t stage_06_background_step;    /* step of the background's sequence in stage 6 */
	struct palette_set_cycle palette_set_cycles[2];    /* two palette sets that cycle in stage 6 */
	uint8_t window_wipe_closing;    /* 1: the window wipe goes from the window out to the screen edges */
	uint8_t map_screen_step;    /* step of the map screen between stages: wipe, fade, intro, running */
	uint16_t window_wipe_left;    /* left side of the wipe's window, in screen pixels */
	uint16_t window_wipe_right;    /* right side of the wipe's window, in screen pixels */
	uint16_t window_wipe_top;    /* top side of the wipe's window, in screen pixels */
	uint16_t window_wipe_bottom;    /* bottom side of the wipe's window, in screen pixels */
	int32_t window_wipe_left_speed;    /* movement of the wipe's left edge per frame, 16.16 */
	int32_t window_wipe_right_speed;    /* movement of the wipe's right edge per frame, 16.16 */
	int32_t window_wipe_top_speed;    /* movement of the wipe's top edge per frame, 16.16 */
	int32_t window_wipe_bottom_speed;    /* movement of the wipe's bottom edge per frame, 16.16 */
	/* where the wipe's left edge is now, 16.16 */
	WHOLE_AND_HALVES(int32_t window_wipe_left_edge, uint16_t window_wipe_left_edge_fraction, int16_t window_wipe_left_edge_int);
	/* where the wipe's right edge is now, 16.16 */
	WHOLE_AND_HALVES(int32_t window_wipe_right_edge, uint16_t window_wipe_right_edge_fraction, int16_t window_wipe_right_edge_int);
	/* where the wipe's top edge is now, 16.16 */
	WHOLE_AND_HALVES(int32_t window_wipe_top_edge, uint16_t window_wipe_top_edge_fraction, int16_t window_wipe_top_edge_int);
	/* where the wipe's bottom edge is now, 16.16 */
	WHOLE_AND_HALVES(int32_t window_wipe_bottom_edge, uint16_t window_wipe_bottom_edge_fraction, int16_t window_wipe_bottom_edge_int);
	uint16_t map_stage_icon;    /* sprite frame of the stage icon on the map screen */
	struct bridge_load bridge_0_load_list;    /* planks of the first bridge with someone standing on them this frame */
	uint16_t bridge_0_sags[0x50];    /* how far each plank of the first bridge sinks */
	struct bridge_load bridge_1_load_list;    /* planks of the second bridge with someone standing on them this frame */
	uint16_t bridge_1_sags[0x50];    /* how far each plank of the second bridge sinks */
	int16_t wall_editor_arrow_count;    /* arrows of the unused wall editor drawn so far, up to 7 */
	uint16_t group_slots[0x40];    /* object group triggers: 0 free, 1 taken, bit 15 fired with a delay below it */
	uint8_t bridge_slots[0x40];    /* one mark per bridge: 0 free, 1 taken, 0x80 or 0xFF where it was broken */
	uint16_t nearby_floor_block_count;    /* how many floor blocks are near the players */
	uint16_t nearby_floor_blocks[0x1f];    /* numbers of the floor blocks near the players */
	union bitmap_work bitmap_work;    /* scratch space shared by the picture unpacker, polygons and flood fill */
	int16_t string_count;    /* how many strings are queued this frame */
	struct queued_string queued_strings[0x2b];    /* strings waiting to be drawn this frame */
	struct palette_cycle palette_cycle_records[2];    /* states of up to two palette cycles of the title and ending */
	int16_t circle_wipe_left;    /* left end of the closing circle on the line being drawn, screen x */
	int16_t circle_wipe_right;    /* right end of the closing circle on the line being drawn, screen x */
	uint16_t circle_wipe_line;    /* screen line the circle wipe is working out, 0 to 223 */
	int16_t circle_wipe_radius;    /* radius of the circle wipe, growing by 3 */
	uint8_t test_screen;    /* test mode screen: 0 menu, 1 to 10 the tests and settings, 11 exit */
	uint8_t test_screen_ready;    /* 0: the test screen still has to draw itself */
	uint8_t test_cursor;    /* menu item under the test mode's cursor */
	const struct text_cell_position *test_cursor_positions;    /* text cells of the items of the current test menu */
	uint8_t test_cursor_column;    /* text column of the test mode's cursor */
	uint8_t test_cursor_row;    /* text row of the test mode's cursor */
	int8_t test_cursor_blink;    /* cursor blink: counts down from 30, hidden below 1, again at -15 */
	uint8_t test_menu_item;    /* main menu item to come back to */
	uint8_t test_continue_mode;    /* 0: each test goes back to the menu, otherwise on to the next one */
	uint8_t sound_test_number;    /* sound picked in the sound test */
	uint16_t crt_test_x;    /* x of the colour bar cell being drawn in the screen test */
	uint16_t crt_test_y;    /* y of the colour bar cell being drawn in the screen test */
	uint8_t crt_test_color;    /* colour of the bar cell being drawn in the screen test */
	uint16_t debug_sprite_x;    /* screen x of the unused debug sprite */
	uint16_t debug_sprite_y;    /* screen y of the unused debug sprite */
	uint8_t debug_sprite_spawned;    /* not 0: the unused debug sprite mover already exists */
	uint8_t coin_manual_page;    /* not 0: the manual coin setting page is shown */
	uint8_t title_ray_mighty_started;    /* 1: Ray and Mighty's entrance on the title has started */
	uint8_t title_ray_mighty_frame;    /* which animation frame Ray and Mighty show; stays on the last */
	uint8_t title_ray_mighty_delay;    /* frames until Ray and Mighty's next animation frame */
	uint8_t title_ray_mighty_wait;    /* frames before Ray and Mighty appear, from 40 */
	uint8_t ending_first_scene_done;    /* 1: the first scene of the ending is over, its objects leave */
	uint8_t ending_scene_step;    /* 0: draw the scene, 1: make its objects, 2: running */
	uint8_t test_settings_changed;    /* 1: a setting changed, so leaving saves it */
	uint8_t ring_tally_counted;    /* 1: every player's panel has finished counting */
	uint16_t ring_tally_percent;    /* percentage of the stage's rings the three players collected */
	uint8_t ring_tally_panels_counting;    /* panels of the ring tally still counting */
	uint8_t fade_speed;    /* change of the colour offsets per fade step */
	uint8_t stage_results_done;    /* 1: the stage results are over, on to the map */
	uint8_t backup_clear_timer;    /* frames since the backup was cleared; 0: not yet, leaves at 120 */
	uint8_t back_edge_frames;    /* frames a player has held the trailing edge near a section's end, up to 64 */
	uint8_t show_eeprom_write_count;    /* 1: service held on entering test mode, the menu shows the save count */
	uint8_t flood_fill_direction;    /* side of the parent where the span being filled was found: 0xFF above, 1 below */
	uint8_t flood_fill_y;    /* row of the span being filled */
	uint16_t flood_fill_right_x;    /* right end of the span being filled */
	uint32_t flood_fill_right_address;    /* bitmap position of the span's right end */
	uint16_t flood_fill_left_x;    /* left end of the span being filled, where the row scans start */
	uint32_t flood_fill_left_address;    /* bitmap position of the span's left end */
	uint16_t flood_fill_parent_right_x;    /* right end of the parent span, already filled */
	uint32_t flood_fill_parent_right_address;    /* bitmap position of the parent span's right end */
	uint16_t flood_fill_parent_left_x;    /* left end of the parent span, already filled */
	uint16_t flood_fill_push_parent_right_x;    /* parent right end written into the spans being queued */
	uint32_t flood_fill_push_parent_right_address;    /* parent right position written into the spans being queued */
	uint16_t flood_fill_push_parent_left_x;    /* parent left end written into queued spans, moved past each one */
	struct ranking_record ranking_records[0xf];    /* the ranking table, fifteen entries */
	/* trail of the centipede's head, a ring the segments follow */
	struct centipede_path_point centipede_path_points[0x33];
	char wall_editor_side_text[12];    /* label of the side picked in the unused wall editor; nothing reads it */
	uint16_t tile_block_row;    /* start of the camera's row in the stage's block map */
	uint16_t tile_block_column;    /* camera's column in the stage's block map */
	int16_t view_x;    /* map x of the screen's left side */
	int16_t view_y;    /* map y of the screen's top */
	uint32_t wanted_tile_sets;    /* the four tile sets the blocks around the camera need, a byte each */
	int32_t camera_x;    /* camera x along the stage map, 16.16 */
	int32_t camera_y;    /* camera y along the stage map, 16.16 */
	int32_t section_direction_x;    /* camera movement along x per unit of speed in this section, 16.16 */
	int32_t section_direction_y;    /* camera movement along y per unit of speed in this section, 16.16 */
	const int16_t *section_direction_x_list;    /* x directions of the sections still to come */
	const int16_t *section_direction_y_list;    /* y directions of the sections still to come */
	int16_t section_limit_x;    /* camera x from the stage's origin where the section stops moving in x */
	const int16_t *section_limit_x_list;    /* x limits of the sections still to come */
	uint16_t scroll_end;    /* scroll position where the stage stops scrolling */
	int16_t scroll_speed;    /* how far the camera moves each frame */
	const uint8_t *section_speed_list;    /* scroll speeds of the sections still to come */
	uint16_t scroll_position;    /* distance travelled along the camera path; spawns and events go by it */
	int16_t section_limit_y;    /* camera y from the stage's origin where the section stops moving in y */
	const int16_t *section_limit_y_list;    /* y limits of the sections still to come */
	uint16_t view_offset_x;    /* stage's distance from the camera to the screen's left side */
	uint16_t view_offset_y;    /* stage's distance from the camera to the screen's top */
	uint16_t camera_y_pixels;    /* camera y in whole pixels, 0 to 4095 */
	uint16_t camera_x_pixels;    /* camera x in whole pixels, 0 to 8191 */
	uint16_t scroll_mode_timer;    /* frames left of the current scroll mode step */
	const struct scroll_mode_step *scroll_mode_script;    /* next step of the stage's list of scroll modes */
	uint16_t scroll_mode;    /* 0 scroll, 1 stop, 2 wait, 3 slow, 4 speed up, 5/6 floors lock, 7/8 follow */
	uint16_t scroll_mode_duration;    /* length of the current scroll mode step, reloaded into its timer */
	uint8_t scroll_ramp_speed;    /* speed while speeding up, from 1 to the scroll speed */
	int16_t far_layer_block_column;    /* column of the far layer's block under its scroll */
	int16_t far_layer_block_row;    /* row of the far layer's block under its scroll */
	uint16_t camera_origin_x;    /* stage's starting camera x, which the x limits count from */
	uint16_t camera_origin_y;    /* stage's starting camera y, which the y limits count from */
	const uint16_t *section_end_list;    /* scroll positions where this section and the next ones end */
	uint16_t row_scroll_wave_step;    /* place in the sine wave while filling the row scroll tables, 0 to 127 */
	uint16_t stage_block_map_width;    /* width of the stage's block map, in blocks */
	uint16_t far_layer_block_map_width;    /* width of the far layer's block map, in blocks */
	uint32_t contact_saved_x;    /* player's x kept while they are moved back to test which side of a box they hit */
	uint32_t roller_part_x;    /* x of the spiked roller part being set up */
	int32_t push_motion_x;    /* player's motion along x with the push added */
	int16_t ring_row_rings_left;    /* rings still to make of the row being made */
	uint16_t ring_row_template;    /* object template the row's rings are made from */
	uint32_t contact_saved_y;    /* player's y kept while they are moved back to test which side of a box they hit */
	uint32_t roller_step_x;    /* x distance from one spiked roller part to the next, 16.16 */
	int32_t push_motion_y;    /* player's motion along y with the push added */
	uint16_t ring_row_x;    /* x of the row's next ring */
	uint16_t ring_row_y;    /* y of the row's next ring */
	uint32_t roller_part_y;    /* y of the spiked roller part being set up */
	uint16_t ring_row_dx;    /* x step from one ring of the row to the next */
	uint16_t ring_row_dy;    /* y step from one ring of the row to the next */
	uint32_t roller_step_y;    /* y distance from one spiked roller part to the next, 16.16 */
	/* camera speed measured on the ground plane; chasers go by it */
	WHOLE_AND_HALVES(uint32_t camera_ground_speed, uint16_t camera_ground_speed_fraction, uint16_t camera_ground_speed_int);
	uint32_t camera_ground_speed_vx;    /* camera x velocity the ground speed was last worked out for */
	uint32_t camera_ground_speed_vy;    /* camera y velocity the ground speed was last worked out for */
	uint16_t stage_link_from_block;    /* link floor block of this stage, in the unused seamless stage change */
	int32_t stage_link_from_x;    /* x of this stage's link block */
	int32_t stage_link_from_y;    /* y of this stage's link block */
	uint16_t stage_link_from_height;    /* height of this stage's link block */
	uint16_t stage_link_to_block;    /* link floor block of the next stage */
	int32_t stage_link_to_x;    /* x of the next stage's link block */
	int32_t stage_link_to_y;    /* y of the next stage's link block */
	uint16_t stage_link_to_height;    /* height of the next stage's link block */
	uint8_t next_stage_slot_request;    /* not 0: go straight on to the next stage; the game only clears it */
	int8_t group_depth_step;    /* draw depth step between members of an object group: 0 or -8 */
	uint16_t bridge_1_plank_count;    /* planks of the second bridge; 0: no sag */
	int16_t chaser_speed;    /* current speed of the stage's chaser, in 1/16 pixel per frame */
	const struct group_spawn_record *group_spawn_cursor;    /* next record of the stage's object group spawn list */
	struct object *group_leaders[4];    /* leader objects of the object groups, by number */
	uint32_t camera_slope_speed_vx;    /* camera x velocity the slope speed was last worked out for */
	uint32_t camera_slope_speed_vy;    /* camera y velocity the slope speed was last worked out for */
	/* camera speed measured along the sloped ground; players and chasers use it */
	WHOLE_AND_HALVES(uint32_t camera_slope_speed, uint16_t camera_slope_speed_fraction, uint16_t camera_slope_speed_int);
	uint16_t camera_slope_direction;    /* camera's direction along the sloped ground, 0 to 1023 */
	uint8_t player_statuses[3];    /* where each of the three players stands: out, in play, continuing and so on */
	uint8_t player_status_spare;    /* always 0, a fourth status that only takes part in the game over tests */
	uint16_t saved_scroll_mode;    /* scroll mode to give back once no player is dropping in */
	bool player_dropping_in;    /* true: a player is dropping in from above */
	bool player_dropping_in_before;    /* last frame's player_dropping_in */
	bool skip_player_summary;    /* true: the per-frame summary of the players is not made */
	bool no_player_in_play;    /* true: no player is in play */
	bool grey_screen_active;    /* true: the screen is greyed for a player, chasers and traps hold still */
	bool grey_screen_ended;    /* true on the frame the grey screen ends, to put palettes back */
	uint16_t camera_scroll_direction;    /* direction the camera scrolls on the screen, 0 to 1023 */
	uint8_t all_players_path_request;    /* scripted path every player is sent on; 0: none */
	bool player_mishap;    /* true: a player was hurt or placed back in the stage this frame */
	struct object *bridge_0_last_plank;    /* last plank of the first bridge; when it falls the bridge stops sagging */
	struct object *bridge_1_last_plank;    /* last plank of the second bridge; when it falls the bridge stops sagging */
	uint8_t group_takes_slot;    /* not 0: the group being spawned takes a free trigger slot */
	uint8_t running_game_mode;    /* number of the game mode that ran last, for player and object code */
	uint16_t group_slot_index;    /* trigger slot the group being spawned took */
	struct object *stage_05_geyser;    /* geyser of the stage 5 ending that carries the player */
	/* frames in the current game mode; the results screens count with it too */
	WHOLE_AND_HALVES(int16_t game_mode_timer, int8_t continue_second_frames, int8_t continue_count);
	uint8_t saved_game_mode;    /* game mode when the game went over, for a continue to resume */
	const struct messages_mode_entry *messages_mode_next;    /* next message of the messages mode */
	/* the machine of the opening, whose zoom and place the players' scene copies */
	struct object *opening_machine_object;
	const struct stage_06_lightning_strike *stage_06_lightning_cursor;    /* next lightning strike of stage 6 */
	uint16_t cleared_stages;    /* how many stages were cleared, up to 14; picks the next stage */
	uint16_t stage_06_shake;    /* strength of stage 6's screen shake, dying out; its high byte is the offset */
	int8_t stage_06_shake_sign;    /* changes sign each frame of the shake; negative: the offset is subtracted */
	bool cage_bar_hit;    /* true: a cage bar was hit, so the hint signs stop */
	struct object *spiked_press_object;    /* the spiked press, whose frame counts the cage and the goal wait for */
	struct object *propped_board_object;    /* the propped board, whose movement its riders follow */
	const struct attract_demo *demo;    /* record of the attract demo being played */
	const int8_t *demo_input;    /* the next of its inputs */
	uint8_t current_screen;    /* 0 boot, 2 ranking, 3 title, 4 and 5 demos, 6 game */
	struct object *chaser_object;    /* object now chasing the players; NULL: none */
	struct object *rising_fire_object;    /* the unseen climbing fire that the rising flames follow */
	const struct fire_vent_spawn *fire_vent_cursor;    /* next record of the list of fire vents to spawn */
	struct object *lava_columns[2];    /* standing lava column on each side; a newer one replaces it */
	bool players_finished[3];    /* true per player that has walked the stage's exit path */
	uint8_t goal_unlocked;    /* not 0: the goal can be reached; stage 9 counts up to 3 */
	uint16_t goal_scroll_position;    /* scroll position the camera must reach before the goal counts */
	uint16_t goal_direction;    /* which coordinate and side cross the goal line, 0 to 3 */
	int16_t goal_line;    /* x or y the players must cross to reach the goal */
	uint8_t roller_ram_count;    /* charges the spiked roller has made, in its unused ramming state */
	bool machine_wrecked;    /* true: the spiked roller has smashed the machine */
	bool map_screen_active;    /* true on the map screen, where stage objects remove themselves */
	/* marks that make stage 3's floor blocks fall: roller sinking, then landing */
	bool stage_03_floor_block_falls[2];
	struct object *zone_list;    /* objects whose boxes are tested against the hitters this frame */
	uint8_t per_player_view_mode;    /* never set: each player would have their own view height */
	bool roller_ram_hit;    /* true when a ram charge hits; only unused code reads it */
	bool exit_gate_landed;    /* true once the exit gate has come down */
	uint8_t players_pulled;    /* not 0: the players are pulled toward scene_object */
	struct object *moving_floor_object;    /* leader of the moving ice platforms, whose speed riders get */
	uint16_t camera_slope_factor;    /* slope factor the slope speed was last worked out for */
	const struct floor_block *scroll_drift_block;    /* floor block the scroll drift was last worked out for */
	int32_t scroll_drift_vx;    /* camera x velocity the drift was last worked out for */
	int32_t scroll_drift_vy;    /* camera y velocity the drift was last worked out for */
	uint32_t scroll_drift_speed;    /* speed the scroll drags a carried or pulled player with */
	uint16_t scroll_drift_direction;    /* direction the scroll drags players in, 0 to 1023 */
	uint8_t handle_rod_drop_players;    /* 1: the rod's near post fell, players climbing near it drop */
	bool stage_exit_started;    /* true once a player starts the exit path; players entering after that wait */
	struct object *biting_head;    /* the biting head, which smashes the spike gate pillars it gets near */
	bool scroll_resume_request;    /* true: the camera held in stage 3 may scroll again */
	uint8_t demo_prompt_shown;    /* blinks the big prompt over the demos, turned on and off */
	bool joining_closed;    /* true: no more joining or continuing */
	bool stage_08_rush_running;    /* true while GAME_MODE_STAGE_08_RUSH runs its scene */
	bool players_frozen;    /* true: the players cannot steer or jump */
	bool banner_break;    /* true: the stage clear banners break into letters */
	bool stage_name_shown;    /* true once the stage name banner is fully shown */
	int16_t stage_clear_timer;    /* frames left of the stage clear banners, from 330 */
	int32_t bridge_swing_angle;    /* angle each plank of the collapsing bridge adds to the next, 16.16 */
	/* change of the bridge's swing angle per frame, 16.16 */
	WHOLE_AND_HALVES(int32_t bridge_swing_speed, uint16_t bridge_swing_speed_fraction, int16_t bridge_swing_speed_int);
	bool rope_bridge_collapsing;    /* true: the rope bridge is falling */
	bool barred_gate_closing;    /* true: the barred gate closes */
	struct object *scene_object;    /* object the players are pulled to or carried by */
	struct object *rising_saws[3];    /* the three rising saws, by column, for the grate steps */
	struct object *lead_burning_boulder;    /* boulder with the speed script, which the other one copies */
	bool seesaw_launched;    /* true once the burning boulder has landed on the seesaw */
	bool burning_boulder_released;    /* true: the waiting boulder drops onto the seesaw */
	uint16_t stage_08_script_scroll_mode;    /* scroll mode that the script of GAME_MODE_STAGE_08_SCRIPT holds */
	uint16_t stage_08_script_scroll_speed;    /* scroll speed that the script of GAME_MODE_STAGE_08_SCRIPT holds */
	struct object *player_carriers[3];    /* for each player, the object that carries them off */
	int8_t intro_character;    /* character whose turn it is in the intro; -1: none yet */
	bool stage_08_riding;    /* true once stage 8's ride on the bridge has started */
	bool metal_platform_lifted;    /* true: the metal platform flew off, the lava flow countdown runs */
	bool stage_08_ride_phase;    /* true from the stop before stage 8's ride until the bridge settles */
	int16_t goal_line_min;    /* where the goal line starts on the other axis; 0: no ends */
	int16_t goal_line_max;    /* where the goal line ends on the other axis */
	bool biting_head_done;    /* true: the biting head reached its stop, the saws start */
	uint8_t ending_finished;    /* 1: Sonic has run across the ending, the players and game over go on */
	uint8_t stage_09_drift_fast;    /* 1: stage 9's drift scrolls at speed 32 */
	bool icicle_dropper_ready;    /* true: the next icicle dropper may start */
	bool group_leader_0_held;    /* true: the first group leader waits */
	bool sand_block_leader_active;    /* true: the sand block leader is on the move */
	bool group_leaders_1_3_held;    /* true: group leaders 1 to 3 wait */
	bool chaser_stopped;    /* true: the chaser has stopped, what waits for it starts */
	bool sliding_door_opened;    /* true once the sliding door is open */
	int8_t escape_countdown_frames;    /* frames of the current second of the escape countdown, 0 to 59 */
	uint8_t escape_seconds;    /* seconds left to escape, from 20; 0: failed */
	uint8_t escape_started;    /* 1: the button was pressed, the escape is on */
	struct object *escape_tens_digit;    /* sprite of the countdown's tens digit */
	struct object *escape_units_digit;    /* sprite of the countdown's units digit */
	uint16_t you_failed_fade_red;    /* counts the red offset's fade to white, four frames a step */
	uint16_t you_failed_fade_green;    /* counts the green offset's fade to white, four frames a step */
	uint16_t you_failed_fade_blue;    /* counts the blue offset's fade to white, four frames a step */
	bool you_failed_done;    /* true: the screen is white, the players' continue countdown starts */
	uint16_t escape_alarm_timer;    /* frames of the escape alarm; the music sounds at 1 and at 780 */
	bool stage_b_sound_done;    /* true once the first player has made the sound at the end of the sequence */
	uint8_t health_setting;    /* difficulty setting, which sets rings per health point and the maximum */
	uint8_t starting_health;    /* health a player starts with, by the vitality setting */
	int8_t players_in_play;    /* how many players are in play */
	bool geyser_front_start;    /* true: the rising geyser front starts */
	bool escape_countdown_running;    /* true: a player is running again, so the seconds count down */
	uint8_t caged_character;    /* character of the caged player, which picks their message and voice */
	bool machine_fire_done;    /* true: the machine's fire is over, the last roller drops in at once */
	uint16_t roller_back_zone_index;    /* back zone of the spiked roller being set up */
	int16_t burning_boulder_release_timer;    /* frames the boulder has waited; it drops by itself at 600 */
	int16_t free_object_count;    /* how many objects are free to allocate */
	struct object *free_objects[0x80];    /* stack of the free objects */
	int16_t free_piece_count;    /* how many object pieces are free to allocate */
	struct object *free_pieces[0xff];    /* stack of the free object pieces */
	uint8_t sound_queue_read;    /* next sound of the queue to send, 0 to 31 */
	uint8_t sound_queue_write;    /* where the next queued sound goes, 0 to 31 */
	uint8_t sound_queue[0x7e];    /* ring of 32 sounds waiting to be sent */
	uint16_t vblank_copy_count;    /* copies queued for the next vertical blank */
	struct vblank_copy vblank_copy_queue[0x33];    /* copies to video memory waiting for the vertical blank */
	int8_t frames_to_wait;    /* frames left before the next game frame */
	uint8_t frames_per_wait;    /* frames each game frame lasts */
	uint8_t debug_pause;    /* not 0: paused by the unused debug pause */
	bool test_mode;    /* true while the test mode runs */
	uint8_t vblank_copies_pending;    /* 1: there are copies queued for the vertical blank */
	uint8_t system_mode_step;    /* step of the current screen's handler; 0: set up */
	uint8_t system_mode;    /* screen handler that runs; 6: the game */
	bool sprite_list_ready;    /* true: the frame's sprites are ready to be shown */
	bool game_in_progress;    /* true from a start to game over; false: attract and demos */
	uint16_t service_inputs;    /* service switches as last read by an unused routine, 0: pressed */
	uint16_t service_inputs_previous;    /* service switches of the read before */
	uint16_t service_inputs_pressed;    /* service switches just pressed */
	uint16_t service_inputs_released;    /* service switches just released */
	uint32_t input_ports;    /* the controls as read this frame, a 0 bit: pressed */
	uint32_t input_ports_active;    /* the controls held this frame, a 1 bit: pressed */
	uint32_t inputs_pressed;    /* controls newly pressed this frame, the three jump buttons among them */
	uint32_t inputs_released;    /* controls newly released this frame */
	uint8_t frame_counter;    /* frames counted round, for blinking */
	uint8_t display_off_frames;    /* frames the picture stays off while a screen is set up */
	int16_t attract_timer;    /* counts up each frame; the warning and demos end at 0 */
	uint8_t power_time_save_divider;    /* down 4 a frame; on wrapping, every 64 frames, power-on time is saved */
	uint32_t power_on_time;    /* frames the machine has been on, low 32 bits */
	uint16_t power_on_time_high;    /* upper 16 bits of the power-on frame count */
	uint32_t game_frames;    /* frames since the game started, for play time */
	uint8_t attract_step;    /* place in the attract sequence, 0 to 7 */
	uint8_t game_mode;    /* what each frame of the game runs, stage select among them */
	struct trackball_motion trackballs[3];    /* how much each player's moved in the frame */
	uint16_t stage;    /* stage being played, which picks its tables */
	const struct floor_block_list *floor_blocks;    /* floor blocks of the stage */
	/* screen boxes of the stage's floor blocks, to find the near ones */
	const struct floor_outline_list *floor_block_bounds;
	struct object *hitter_list;    /* objects that test this frame against everything touchable, the players */
	struct object *touchable_list;    /* objects the hitters can touch this frame: rings, enemies, items */
	const struct ring_row *ring_spawn_cursor;    /* next ring row of the stage to make */
	const struct restart_point *current_restart_point;    /* last restart point the scroll passed */
	const struct group_spawn_record *bridge_spawn_cursor;    /* next bridge of the stage to make */
	struct object *rider_list;    /* objects that can stand on platforms this frame */
	struct object *platform_list;    /* platforms that can be stood on this frame */
	int16_t group_member_count;    /* members of the group still to make */
	uint16_t group_step_x;    /* x step from one group member to the next */
	uint16_t group_step_y;    /* y step from one group member to the next */
	uint16_t group_member_x;    /* x of the next group member */
	uint16_t group_member_y;    /* y of the next group member */
	uint32_t bridge_plank_record;    /* kind of plank the bridge being made is built of */
	uint8_t group_member_number;    /* number of the group member being made, from 0 */
	struct object *wall_list;    /* walls in play this frame */
	uint16_t bridge_0_plank_count;    /* planks of the first bridge; 0: no sag */
	const struct wall_spawn *wall_spawn_cursor;    /* next wall of the stage to make */
	int16_t trackball_step_sums[3];    /* movement gathered from each trackball */
	uint32_t stage_init_flags;    /* one bit per set-up already done in this stage */
	/* next record of the stage's spawn list that names its handlers */
	const struct handler_spawn_record *handler_spawn_cursor;
	/* next stage event: a scroll position and the game mode it starts */
	const struct stage_event *stage_event_cursor;
	uint8_t scene_step;    /* step of the current scripted scene of the stage */
	int16_t scene_timer;    /* frames of the scripted game modes, counting up or down */
	struct object *stage_05_platform;    /* stone platform that bursts into the geyser at stage 5's end */
	uint8_t stage_start_kind;    /* 0: counts a stage cleared, 1: stage select, 0xFF: demo, no restart */
	uint32_t slope_velocity_y;    /* camera's y velocity corrected for the slope */
	/* height the player stands on, from the floor or a platform */
	WHOLE_AND_HALVES(int32_t step_floor_z, uint16_t step_floor_z_fraction, uint16_t step_floor_z_int);
	uint32_t ride_start_x;    /* x where the player's ride appears on stage 8 */
	uint32_t ice_row_start_x;    /* x of the first block of the ice row being made */
	uint32_t wall_corner_x;    /* x of the wall's far corner */
	uint32_t side_step_screen_x;    /* x a climbing player would move to by a step sideways */
	uint16_t machine_fireballs_left;    /* fireballs of the machine still to make */
	uint16_t banner_letter_offset_x;    /* x of the next broken banner letter from the banner */
	uint16_t sparkle_offset_x;    /* x along the banner of the sparkle being made */
	int16_t slip_pieces_left;    /* pieces of a player's slip still to make */
	uint16_t contact_box_side;    /* side of the box the player ran into, 0: none */
	uint16_t scatter_direction;    /* direction kept for the next ring to mirror; not 0 also stops speed and jump */
	int16_t board_props_left;    /* props of the board still to make */
	int16_t door_rollers_left;    /* rollers behind the door wall still to make */
	int16_t cage_bars_left;    /* cage bars still to make */
	int16_t flame_chaser_gap;    /* shortest distance the flame chaser throws at */
	uint16_t scenery_sprite_kind;    /* kind of the scenery sprite being made */
	uint16_t trench_flame_y;    /* y of the next flame of the trench */
	int16_t bridge_flames_left;    /* flames of the bridge still to make */
	uint16_t icicle_row_offset;    /* offset of the next icicle of the row, 72 more for each */
	uint16_t buried_part_depth;    /* draw depth of a buried part, just behind its parent */
	uint16_t biting_head_depth;    /* draw depth of the biting head's parts */
	int16_t saw_shaft_part;    /* part of the saw shaft base being made, 0 to 2 */
	int16_t geysers_left;    /* geysers of the row still to make */
	int16_t railing_segments_left;    /* railing segments still to make */
	uint16_t wall_sprite_offset_x;    /* wall's sprite x offset, to tell which of its sprites are off screen */
	uint16_t escape_seconds_bcd;    /* seconds left as two decimal digits, for drawing */
	uint16_t template_spawn_x;    /* x of the ring being made from a template */
	uint8_t saved_sprite_offset_y;    /* sprite y offset kept while it is changed for one step */
	int8_t roller_parts_left;    /* spiked roller parts still to make */
	int8_t fireball_lane;    /* lane of the fireballs being made, 3 down to 1 */
	int8_t boulder_flames_left;    /* flames of the burning boulder still to make */
	int8_t grate_step_number;    /* number of the grate step being made, 0 to 2 */
	uint8_t pull_up_done;    /* 0xFF once the pull up over a wall's top has finished */
	/* pair template of the last catapult set up; nothing reads it */
	const struct grate_debris_piece *grate_debris_record;    /* next piece of the grate's debris list */
	/* list of the player objects to start: at a restart or at the stage's start */
	const struct object_start_list *player_handler_list;
	uint8_t boulder_flame_number;    /* number of the burning boulder's next flame */
	uint32_t slip_piece_speed;    /* speed of the next slip piece, its sign swaps between them */
	uint32_t bridge_flame_offset_y;    /* y of the next bridge flame from the first, 16.16 */
	/* y of the geyser row being made */
	WHOLE_AND_HALVES(uint32_t geyser_y, uint16_t geyser_y_fraction, uint16_t geyser_y_int);
	/* y of the next railing segment */
	WHOLE_AND_HALVES(uint32_t railing_segment_y, uint16_t railing_segment_y_fraction, uint16_t railing_segment_y_int);
	uint32_t group_floor_block;    /* floor block of the group's members */
	int16_t banner_letters_left;    /* letters of the broken banner still to make */
	int16_t board_rings_left;    /* rings of the board still to make */
	int16_t cage_bar_x;    /* x of the next cage bar */
	int16_t trench_flames_left;    /* flames of the trench still to make */
	uint16_t escape_digit_scale;    /* size of the countdown digits, growing through each second */
	uint16_t template_spawn_y;    /* y of the ring being made from a template */
	uint8_t saw_blade_offset_x;    /* sprite x offset of the saw blade being made */
	const struct spiked_roller_part *roller_part_record;    /* part layout of the spiked roller being built */
	uint32_t step_blocking_floor_block;    /* higher floor block that stopped the player's step */
	uint32_t ice_cube_floor_block;    /* floor block of the ice cubes being made */
	uint32_t wall_corner_y;    /* y of the wall's far corner */
	int32_t step_projected_y;    /* map y a climbing player would move to by a step sideways */
	int16_t cage_bar_y;    /* y of the cage bars */
	int16_t grate_debris_left;    /* debris pieces of the grate still to make */
	uint16_t template_spawn_z;    /* height of the ring being made from a template */
	uint16_t template_spawn_index;    /* object template of the ring being made */
	uint8_t group_bridge_number;    /* bridge being built, 0 or 1 */
	const uint16_t *geyser_delay_cursor;    /* next delay of the geysers in the row */
	uint16_t group_direction;    /* direction of the group's members */
	const uint8_t *roller_part_frame_cursor;    /* animation frame of the next spiked roller part */
	struct object *group_leader;    /* leader of the group being spawned */
	uint16_t roller_first_state;    /* state the spiked roller being built starts in */
	bool group_silent;    /* true: the floor blocks of this group fall without sound */
	struct object *group_previous_member;    /* plank made before this one of the bridge */
	uint32_t random_position;    /* place in the random number table, which moves with each number read */
	handler_function vblank_hook;    /* routine run as each vertical blank ends */
	uint16_t sprite_buffer_flip;    /* counts sprite buffer swaps to pick the next buffer */
	uint32_t sprite_back_buffer;    /* sprite list buffer the game fills next */
	uint32_t sprite_list_start;    /* where this frame's sprite list is being written */
	uint16_t sprite_list_end_command;    /* sprite command that ends the list */
	union
	{
		struct video_blending blending;    /* as it goes to the picture */
		struct
		{
			/* mixer blend controls of the text, layers and bitmap; bit 14: colour offset */
			uint16_t mixer_text_blend, mixer_ground_layer_blend, mixer_middle_layer_blend, mixer_front_layer_blend, mixer_far_layer_blend, mixer_bitmap_blend, mixer_unused;
			uint16_t mixer_offset_select;    /* which layers use which colour offset, or show in grey */
			/* colour offset of red, green and blue, which fades move; -32 black, 31 white */
			int16_t color_offset_red, color_offset_green, color_offset_blue;
			/* second colour offset of red, green and blue */
			int16_t color_offset_2_red, color_offset_2_green, color_offset_2_blue;
			/* sprite grouping and shadow controls; bit 15: the sprites' colour offset */
			uint16_t mixer_sprite_control;
			uint16_t mixer_blend;    /* mixer blending controls, bit 11 turns blending on */
		};
	};
	uint8_t bitmap_8bpp;    /* 1: the bitmap has 8 bits per pixel */
	uint32_t bitmap_address;    /* bitmap position the drawing is based on */
	int16_t bitmap_window_left;    /* left side of the area the bitmap drawing is kept in */
	int16_t bitmap_window_top;    /* top of the area the bitmap drawing is kept in */
	int16_t bitmap_window_right;    /* right side of the area the bitmap drawing is kept in */
	int16_t bitmap_window_bottom;    /* bottom of the area the bitmap drawing is kept in */
	handler_function vblank_start_hook;    /* routine run as each vertical blank starts */
	union
	{
		struct video_scrolls next_scrolls;    /* as it goes to the picture */
		struct
		{
			/* scroll of the ground layer along x, 16.16 */
			WHOLE_AND_HALVES(uint32_t ground_layer_scroll_x, uint16_t ground_layer_scroll_x_fraction, uint16_t ground_layer_scroll_x_int);
			/* scroll of the ground layer along y, 16.16 */
			WHOLE_AND_HALVES(uint32_t ground_layer_scroll_y, uint16_t ground_layer_scroll_y_fraction, uint16_t ground_layer_scroll_y_int);
			/* scroll of the middle layer along x, 16.16 */
			WHOLE_AND_HALVES(uint32_t middle_layer_scroll_x, uint16_t middle_layer_scroll_x_fraction, uint16_t middle_layer_scroll_x_int);
			/* scroll of the middle layer along y, 16.16 */
			WHOLE_AND_HALVES(uint32_t middle_layer_scroll_y, uint16_t middle_layer_scroll_y_fraction, uint16_t middle_layer_scroll_y_int);
			/* scroll of the front layer along x, 16.16 */
			WHOLE_AND_HALVES(uint32_t front_layer_scroll_x, uint16_t front_layer_scroll_x_fraction, uint16_t front_layer_scroll_x_int);
			/* scroll of the front layer along y, 16.16 */
			WHOLE_AND_HALVES(uint32_t front_layer_scroll_y, uint16_t front_layer_scroll_y_fraction, uint16_t front_layer_scroll_y_int);
			/* scroll of the far layer along x, 16.16 */
			WHOLE_AND_HALVES(uint32_t far_layer_scroll_x, uint16_t far_layer_scroll_x_fraction, uint16_t far_layer_scroll_x_int);
			/* scroll of the far layer along y, 16.16 */
			WHOLE_AND_HALVES(uint32_t far_layer_scroll_y, uint16_t far_layer_scroll_y_fraction, uint16_t far_layer_scroll_y_int);
			/* zoom centre of the ground and middle layers */
			uint16_t ground_layer_center_x, ground_layer_center_y, middle_layer_center_x, middle_layer_center_y;
			/* zoom centre of the front and far layers */
			uint16_t front_layer_center_x, front_layer_center_y, far_layer_center_x, far_layer_center_y;
			/* which tile pages each of the four layers shows */
			uint16_t ground_layer_pages[2], middle_layer_pages[2], front_layer_pages[2], far_layer_pages[2];
		};
	};
	uint8_t video_layer_opaque_shadow;    /* layers drawn with no transparent colour, to be latched */
	/* layer scrolls, centres and pages going to the picture at the next blank */
	struct video_scrolls latched_scrolls;
	uint16_t layer_script_words[0x80];    /* dictionary of tile words the layer scripts reuse */
	uint8_t video_layer_opaque_latched;    /* opaque layers going to the picture at the next blank */
	uint8_t credit_pool;    /* credit count of the unused credit routines, up to 9 */
	uint8_t free_play;    /* 1: no credits are needed */
	uint8_t credit_coin_cost;    /* coins needed for a credit */
	uint8_t credit_pool_coins;    /* coins toward the next credit, only cleared by the unused routines */
	uint8_t shared_coin_counter;    /* not 0: both coin chutes are counted as chute 1 */
	uint8_t sound_allowed_byte;    /* lets an unused routine turn output 8 on; only ever cleared */
	struct coin_counter coin_counters[2];    /* the cabinet's, a chute each */
	uint8_t bonus_adder;    /* coins that give one coin more; 0: none, 1: free play */
	uint16_t credits_per_start;    /* credits a new game costs, 1 or 2 */
	struct credit_block credit_blocks[3];    /* the coins and credits of each player */
	uint8_t cabinet_config;    /* bit 0: three player cabinet, bit 1: a coin chute per player */
	uint8_t service_coin_sounds;    /* service credit sounds still to play */
	uint8_t coin_sounds;    /* coin sounds still to play */
	uint32_t eeprom_magic;    /* mark of valid saved settings */
	uint16_t eeprom_rom_stamp;    /* program checksum saved with the settings; another one resets them */
	uint16_t eeprom_unused_06;    /* unused place in the saved settings */
	uint16_t eeprom_checksum;    /* checksum of the saved settings */
	uint32_t eeprom_write_count;    /* times the settings were saved; test mode warns from 10000 */
	uint8_t setting_advertise_sound;    /* 1: the attract mode has sound */
	uint8_t setting_coins_per_credit;    /* coins per credit set in test mode, 1 to 9 */
	uint8_t setting_chute_1_multiplier;    /* coins that one coin in chute 1 counts as */
	uint8_t setting_chute_2_multiplier;    /* coins that one coin in chute 2 counts as */
	uint8_t setting_bonus_adder;    /* coins that give one coin more; 0: none, 1: free play */
	uint8_t setting_cabinet_config;    /* bit 0: three player cabinet, bit 1: individual coin chutes */
	uint8_t setting_credits_to_start;    /* credits a new game costs, 1 or 2 */
	uint8_t setting_unused_15[3];    /* no setting uses these */
	uint8_t setting_monitor_flip;    /* bit 1: the picture is turned around */
	uint8_t setting_unused_19;    /* no setting uses it */
	uint8_t setting_coin_chute_type;    /* 0: one common coin chute, 1: one per player */
	int8_t setting_coin_number;    /* coin setting chosen, from 0; -1: manual setting */
	uint8_t setting_unused_1c[4];    /* no setting uses these */
	uint8_t setting_difficulty;    /* game difficulty, 0 to 3, shown as 1 to 4 */
	uint8_t setting_unused_21;    /* no setting uses it */
	uint8_t setting_initial_vitality;    /* starting health chosen, 0 to 3 */
	uint8_t setting_no_start_buttons;    /* 0: the start buttons start, 1: the attack buttons do */
	uint8_t setting_moving_seat;    /* 1: the moving seat is used */
	uint8_t setting_cabinet_type;    /* 0: two player cabinet, 1: three player cabinet */
	int8_t setting_coin_number_individual;    /* coin setting chosen with individual chutes, 0 to 14 */
	uint8_t setting_small_large;    /* 0: small, 1: large; its test menu item is never reached */
	uint8_t setting_unused_28[0x18];    /* no setting uses these */
	uint32_t eeprom_backup;    /* second copy of the saved settings: its mark */
	uint16_t eeprom_backup_rom_stamp;    /* second copy of the settings' program checksum */
	uint16_t eeprom_backup_unused_06;    /* second copy of an unused place */
	uint16_t eeprom_backup_checksum;    /* checksum of the second copy of the settings */
	uint32_t eeprom_backup_write_count;    /* second copy of the save count */
	uint8_t backup_setting_advertise_sound;    /* second copy of setting_advertise_sound */
	uint8_t backup_setting_coins_per_credit;    /* second copy of setting_coins_per_credit */
	uint8_t backup_setting_chute_1_multiplier;    /* second copy of setting_chute_1_multiplier */
	uint8_t backup_setting_chute_2_multiplier;    /* second copy of setting_chute_2_multiplier */
	uint8_t backup_setting_bonus_adder;    /* second copy of setting_bonus_adder */
	uint8_t backup_setting_cabinet_config;    /* second copy of setting_cabinet_config */
	uint8_t backup_setting_credits_to_start;    /* second copy of setting_credits_to_start */
	uint8_t backup_setting_unused_15[3];    /* second copy of unused settings */
	uint8_t backup_setting_monitor_flip;    /* second copy of setting_monitor_flip */
	uint8_t backup_setting_unused_19;    /* second copy of an unused setting */
	uint8_t backup_setting_coin_chute_type;    /* second copy of setting_coin_chute_type */
	int8_t backup_setting_coin_number;    /* second copy of setting_coin_number */
	uint8_t backup_setting_unused_1c[4];    /* second copy of unused settings */
	uint8_t backup_setting_difficulty;    /* second copy of setting_difficulty */
	uint8_t backup_setting_unused_21;    /* second copy of an unused setting */
	uint8_t backup_setting_initial_vitality;    /* second copy of setting_initial_vitality */
	uint8_t backup_setting_no_start_buttons;    /* second copy of setting_no_start_buttons */
	uint8_t backup_setting_moving_seat;    /* second copy of setting_moving_seat */
	uint8_t backup_setting_cabinet_type;    /* second copy of setting_cabinet_type */
	int8_t backup_setting_coin_number_individual;    /* second copy of setting_coin_number_individual */
	uint8_t backup_setting_small_large;    /* second copy of setting_small_large */
	uint8_t backup_setting_unused_28[0x18];    /* second copy of unused settings */
	struct object *sprite_buckets[0x100];    /* lists of objects to draw this frame, one for each depth */
	struct player players[3];    /* the three players */
	/* for each player, the objects of the character chooser shown on joining */
	struct join_chooser_block join_choosers[3];
	struct ranking_entry_block ranking_entries[3];    /* for each player, the objects of the ranking initials entry */
	struct object map_marker_blocks[14];    /* objects of the map screen's markers */
	struct object wall_editor_arrows[7];    /* arrows of the unused wall editor */
	struct object banner_sprite;    /* object of the big banner drawn over the screen */
	struct object input_test_cursors[3];    /* objects of the input test's trackball cursors */
	struct object biting_head_clips[2];    /* two sprite list entries that clip the biting head */
	struct object freed_path;    /* what the ending puts among the free pieces that is none */
};
