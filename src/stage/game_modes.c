/**
 *    Name:        stage/game_modes.c
 *    Description: the game modes (run_game_mode) and what a stage frame runs: starting a stage, layer blending, the stage clear check, the player summary, stage slots and events, restart points, the player objects, the GAME OVER banner and the demo prompt
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include <stdbool.h>
#include <string.h>

#include "game.h"

/* The bits of the layers' blends, after names.h's */
#define LAYER_BLENDED 0x1000u
#define LAYER_BLEND_MASK 0x3Fu
#define BLEND_FACTOR_MASK 0xF00u
#define BLEND_ENABLED 0x800u

/* A stage clear banner's flags: it is the CLEARED one, not the stage's name */
#define BANNER_CLEARED 1u

/* game->stage_init_flags that are set up again in the next stage's slot: its four low bits, the spawners' among them */
#define INIT_OF_STAGE_SLOT  0xFu

/* eggman_speech_scripts' script for stage 9, taken from the object's sprite_frame */
#define SPEECH_SCRIPT_STAGE_09  2u

/* the colour sets of what this file draws */
#define PALETTE_CLEAR_BANNER          0x89A0u    /* the stage clear screen's banners */
#define PALETTE_CLEAR_BANNER_LETTERS  0x8980u    /* the letters a banner breaks into */
#define PALETTE_GAME_OVER_BANNER      0x8970u
#define PALETTE_DEMO_PROMPT           0x8960u    /* the demos' start or coin prompt */
#define PALETTE_BANNER_SPARKLE        0x81B0u    /* the sparkle that goes along a banner */
#define PALETTE_LETTER_SPARKLE        0x8990u    /* the sparkle a broken letter leaves */

/* the two pictures of the demos' prompt */
#define PICTURE_PUSH_START            0x89B8u
#define PICTURE_INSERT_COIN           0x89A8u

/* game->stage_start_kind: whether starting a stage counts one cleared and restarts the players */
enum
{
	START_COUNTS_STAGE = 0,
	START_SELECTED = 1,    /* from the stage select */
	START_DEMO = 0xFF,     /* no restart of the player objects */
};

#define CLEARED_STAGES_MAX   14

/* platform_lamps_set's events */
#define LAMPS_STAGE_START       21
#define LAMPS_STAGE_START_ODD   20    /* an odd number of stages cleared, from 3 */
#define LAMPS_GAME_OVER         31

/* a queue_sprite_at_depth depth below every line of the screen: drawn over the stage */
#define DEPTH_IN_FRONT 255u

/* mixer_offset_select's bits of the four tile map layers */
#define OFFSET_SELECT_TILE_LAYERS 30u


/* the stage select's page of the bitmap's text, and how many pairs of cells clear it */
#define STAGE_SELECT_PAGE        56u
#define STAGE_SELECT_CELL_PAIRS  14336u

/* a stage_08_scroll_script position from here up is no place: the row waits for the seesaw */
#define SCROLL_STEP_WAITS_FOR_SEESAW 32768u

#define CONTINUE_SECOND_FRAMES 60     /* frames a count of CONTINUE? lasts */
#define STAGE_08_RUSH_SPEED    28u    /* the scroll while stage 8's rush runs */

/* signs only these events put up: at the end of stage 9's drift and in its speech */
#define SIGN_STAGE_09_DRIFT_END  15
#define SIGN_STAGE_09_SPEECH     14

/* True the first time the set-up of this bit is asked for; the bit stays set */
static bool set_up_once(uint32_t bit)
{
	const uint32_t done = game->stage_init_flags;

	game->stage_init_flags = done | bit;
	return (done & bit) == 0u;
}

/* A game is on, not a demo */
static bool game_running(void)
{
	return game->game_in_progress;
}

/* Whether a player is not playing */
static bool player_out(uint32_t player_number)
{
	return (game->player_statuses[player_number] & STATUS_IN_PLAY) == 0u;
}

/* With no player left, saves the mode and goes to game over, which the caller runs */
static bool game_over_without_players(void)
{
	if ((game->player_statuses[0] | game->player_statuses[1] | game->player_statuses[2] | game->player_status_spare) != 0u)
		return false;
	game->saved_game_mode = game->game_mode;
	game->game_mode = GAME_MODE_GAME_OVER;
	game->game_mode_timer = 0;
	return true;
}

/* Empties the lists of what can touch what. */
static void clear_contact_lists(void)
{
	game->hitter_list = NULL;
	game->touchable_list = NULL;
	game->platform_list = NULL;
	game->rider_list = NULL;
	game->wall_list = NULL;
	game->zone_list = NULL;
}

/* The camera's speeds and the stage's passing states, cleared as a scene is set up */
static void clear_stage_motion(void)
{
	game->camera_ground_speed_vx = 0u;
	game->camera_ground_speed_vy = 0u;
	game->camera_slope_speed_vx = 0u;
	game->camera_slope_speed_vy = 0u;
	game->camera_slope_speed = 0u;
	game->camera_slope_direction = 0u;
	game->camera_scroll_direction = 0u;
	game->player_dropping_in = false;
	game->player_dropping_in_before = false;
	game->grey_screen_active = false;
	game->grey_screen_ended = false;
	game->player_mishap = false;
	game->all_players_path_request = 0u;
}

/* What a scene that does not start a stage clears as it is set up */
static void clear_scene_state(void)
{
	clear_stage_motion();
	game->game_mode_timer = 0;
	game->players_pulled = 0u;
	game->stage_exit_started = false;
	game->stage_06_shake = 0u;
}

/* The frame's contacts: zones, hits, walls and platforms. */
static void check_contacts(void)
{
	check_zones();
	check_hits();
	check_walls();
	check_platforms();
}

/* The spawners of what comes into view, each in turn. */
static void spawn_stage_objects(void)
{
	spawn_objects_by_type();
	spawn_ring_rows();
	spawn_walls();
	spawn_bridge_groups();
	spawn_object_groups();
	spawn_objects_by_handler();
}

/* The stage frame where the scroll stands: the floors near the view, the restart point, the spawners and
   the contacts */
static void run_stage_objects(void)
{
	find_nearby_floor_blocks();
	update_restart_point();
	spawn_stage_objects();
	check_contacts();
}

/* A stage's frame: the scroll, from speed, and its tiles, then run_stage_objects. */
void run_stage_frame(uint32_t speed)
{
	scroll_stage(speed);
	run_stage_objects();
}

/* Sets cleared_stages and, by it, the stage to play (stage_order); no stage set-up is done yet */
static void set_cleared_stages(uint16_t count)
{
	game->cleared_stages = count;
	game->stage = stage_order[count];
	game->stage_init_flags = 0u;
}

/* The modes a stage's events switch to, and those that follow them: runs the one game_mode names */
static void run_stage_event_mode(void)
{
	switch (game->game_mode)
	{
	case GAME_MODE_STAGE_05_SWITCH:
	case GAME_MODE_STAGE_05_SWITCH_B:
		game_mode_stage_05_switch();
		return;
	case GAME_MODE_STAGE_04_QUAKES:
		game_mode_stage_04_quakes();
		return;
	case GAME_MODE_STAGE_08_RUSH:
		game_mode_stage_08_rush();
		return;
	case GAME_MODE_MESSAGES:
		game_mode_messages();
		return;
	case GAME_MODE_STAGE_06_OPENING:
		game_mode_stage_06_opening();
		return;
	case GAME_MODE_SCREEN_WIPE:
		game_mode_screen_wipe();
		return;
	case GAME_MODE_STAGE_09_DRIFT:
		game_mode_stage_09_drift();
		return;
	case GAME_MODE_STAGE_09_WIPE:
		game_mode_stage_09_wipe();
		return;
	case GAME_MODE_STAGE_09_SPEECH:
		game_mode_stage_09_speech();
		return;
	case GAME_MODE_STAGE_03_END:
		game_mode_stage_03_end();
		return;
	case GAME_MODE_SCROLL_HELD:
		game_mode_scroll_held();
		return;
	case GAME_MODE_ROPE_BRIDGE:
		game_mode_rope_bridge();
		return;
	case GAME_MODE_STAGE_08_SCRIPT:
		game_mode_stage_08_script();
		return;
	case GAME_MODE_STAGE_08_RIDE:
		game_mode_stage_08_ride();
		return;
	case GAME_MODE_ESCAPE:
		game_mode_escape();
		return;
	}
}

/* One frame of the game: runs the mode game_mode names. A mode that changes game_mode runs the new one in
   the same frame (run_game_mode again). At most 4 deep in a frame: a mode, play, an event mode of
   stage_events (or the stage change), game over; an event mode reached from play does not go back to it in
   that frame. */
void run_game_mode(void)
{
	uint32_t speed = 0u;

	switch (game->game_mode)
	{
	case GAME_MODE_START_GAME:
	case GAME_MODE_NEW_GAME:
		game_mode_start_game();
		return;
	case GAME_MODE_INTRO:
		game_mode_intro();
		return;
	case GAME_MODE_START_STAGE:
		start_stage(&speed);
		return;
	case GAME_MODE_PLAY:
	case GAME_MODE_PLAY_5:
	case GAME_MODE_PLAY_6:
		game_mode_play_stage();
		return;
	case GAME_MODE_MAP:
		game_mode_map();
		return;
	case GAME_MODE_GAME_OVER:
		game_mode_game_over();
		return;
	case GAME_MODE_STAGE_SELECT:
		game_mode_stage_select();
		return;
	case GAME_MODE_SCROLL_ONLY:
		game_mode_scroll_only();
		return;
	case GAME_MODE_CONTINUE:
		game_mode_continue();
		return;
	case GAME_MODE_STAGE_CLEAR:
		game_mode_stage_clear();
		return;
	case GAME_MODE_ENDING:
		game_mode_ending();
		return;
	case GAME_MODE_CHARACTER_SELECT:
		game_mode_character_select();
		return;
	case GAME_MODE_RESULTS:
		game_mode_stage_results();
		return;
	case GAME_MODE_STAGE_CHANGE:
		game_mode_stage_change_fade();
		return;
	case GAME_MODE_YOU_FAILED:
		game_mode_you_failed();
		return;
	default:
		run_stage_event_mode();
		return;
	}
}

/* No player playing: only the spare status is set, so it does not look like game over */
static void clear_player_statuses(void)
{
	game->player_statuses[0] = 0u;
	game->player_statuses[1] = 0u;
	game->player_statuses[2] = 0u;
	game->player_status_spare = STATUS_PLAYING;
}

/* Starting a game or a demo: the screen and the player blocks cleared, no player playing, the player
   objects started. A game starts from no stage cleared and goes to character select; a demo takes its
   stage from demo_input and starts it. */
void game_mode_start_game(void)
{
	game->display_off_frames = 2u;
	video_display_off();
	video_text_clear();
	clear_first_page_and_scrolls();
	if (game_running())
	{
		set_cleared_stages(0u);
		game->current_screen = SYSTEM_MODE_GAME;
		game->game_frames = 0u;
	}
	else
		game->stage = game->demo->stage_number;
	game->stage_start_kind = START_COUNTS_STAGE;
	clear_player_statuses();
	game->stage_init_flags = 0u;
	game->intro_character = -1;
	game->players_in_play = 0;
	set_screen_mode(0u);
	clear_player_blocks();
	start_player_objects();
	if (game_running())
		game->game_mode = GAME_MODE_CHARACTER_SELECT;
	else
	{
		game->stage_start_kind = START_DEMO;
		game->game_mode = GAME_MODE_START_STAGE;
	}
	game->running_game_mode = GAME_MODE_START_GAME;
	reset_electric_fence();
}

/* The contacts, the scroll and every stage gimmick as a stage starts them */
static void reset_stage_state(void)
{
	uint32_t i = 0u;

	clear_contact_lists();
	game->skip_player_summary = true;
	clear_stage_motion();
	game->scroll_drift_vx = 0u;
	game->scroll_drift_vy = 0u;
	game->scroll_drift_speed = 0u;
	game->scroll_drift_direction = 0u;
	for (i = 0u; i < 3u; i++)
		game->players_finished[i] = false;
	game->goal_unlocked = 0u;
	game->map_screen_active = false;
	game->per_player_view_mode = 0u;
	game->players_pulled = 0u;
	game->handle_rod_drop_players = 0u;
	game->stage_exit_started = false;
	game->chaser_object = NULL;
	game->scroll_resume_request = false;
	game->demo_prompt_shown = 0u;
	game->stage_08_rush_running = false;
	game->players_frozen = false;
	game->rope_bridge_collapsing = false;
	game->barred_gate_closing = false;
	game->stage_08_riding = false;
	game->stage_08_ride_phase = false;
	game->ending_finished = 0u;
	game->stage_09_drift_fast = 0u;
	game->group_leader_0_held = false;
	game->group_leaders_1_3_held = false;
	game->sand_block_leader_active = false;
	game->chaser_stopped = false;
	game->sliding_door_opened = false;
	game->stage_b_sound_done = false;
	game->spiked_press_object = NULL;
	game->icicle_dropper_ready = true;
}

/* A stage starts: cleared_stages + 1 (at most 14) if stage_start_kind is 0, player objects restarted
   unless it is negative, contact lists and stage state cleared; blending, view (a demo's start section
   from demo_input), map, goal, floors, spawns, stage_start_sounds[stage], palette; then play. In a game the
   start lamps are set (another pattern when cleared_stages is odd and at least 3). *speed gets the number of the last
   player object restarted: a scroll that runs before the player summary has counted the players moves by it. */
void start_stage(uint32_t *speed)
{
	if (game->stage_start_kind == START_COUNTS_STAGE)
	{
		set_cleared_stages(game->cleared_stages + 1u);
		if (game->cleared_stages > CLEARED_STAGES_MAX)
			set_cleared_stages(CLEARED_STAGES_MAX);
	}
	if (game->stage_start_kind != START_DEMO)
		*speed = restart_player_objects();
	reset_stage_state();
	apply_stage_layer_blending();
	start_stage_view();
	if (!game_running())
	{
		game->stage_start_section = game->demo->start_section;
		move_camera_to_start_section();
	}
	load_stage_map_pointers();
	load_stage_goal();
	find_nearby_floor_blocks();
	start_spawns_by_type();
	play_sound(stage_start_sounds[game->stage]);
	game->game_mode = GAME_MODE_PLAY;
	game->running_game_mode = GAME_MODE_START_STAGE;
	game->stage_start_kind = START_COUNTS_STAGE;
	if (game->game_in_progress)
	{
		const int16_t cleared = game->cleared_stages;

		platform_lamps_set(cleared >= 2 && (cleared & 1) != 0 ? LAMPS_STAGE_START_ODD : LAMPS_STAGE_START);
	}
	load_stage_palette();
}

/* A frame of play: the player summary (on stage 11 in a game it also closes joining, once); game over
   with no player left; the stage clear check; then, unless that changed the mode, the grey screen, the
   stage frame and the stage's events. A changed mode runs at once. */
void game_mode_play_stage(void)
{
	uint32_t speed = 0u;

	game->running_game_mode = GAME_MODE_PLAY;
	game->next_stage_slot_request = 0u;
	update_player_summary(&speed);
	if (game->game_in_progress && !game->joining_closed && game->stage == STAGE_EGGMANS_TOWER_1)
	{
		game->joining_closed = true;
		game->players[0].hud_message_shown = false;
		game->players[1].hud_message_shown = false;
		game->players[2].hud_message_shown = false;
	}
	if (game_over_without_players())
	{
		run_game_mode();
		return;
	}
	check_stage_clear();
	if (game->game_mode == GAME_MODE_PLAY)
	{
		speed = update_grey_screen();
		continue_to_next_stage_slot();
		run_stage_frame(speed);
		run_stage_events();
		if (game->game_mode == GAME_MODE_PLAY)
			return;
	}
	run_game_mode();
}

/* The intro at a game's start (stage 7, how to play): set up once (contact lists and camera cleared, view
   at start section 6, map, goal, floors, spawns, palette, stage_start_sounds[stage]); then the stage frame
   without zones, rings, walls or groups, until a player in play presses the button or game_mode_timer
   reaches 540: then the stage starts. */
void game_mode_intro(void)
{
	if (set_up_once(INIT_INTRO))
	{
		clear_contact_lists();
		clear_scene_state();
		start_stage_view();
		game->stage_start_section = 6u;
		move_camera_to_start_section();
		load_stage_map_pointers();
		load_stage_goal();
		find_nearby_floor_blocks();
		start_spawns_by_type();
		load_stage_palette();
		game->running_game_mode = GAME_MODE_INTRO;
		play_sound(stage_start_sounds[game->stage]);
	}
	scroll_stage(0u);
	find_nearby_floor_blocks();
	update_restart_point();
	spawn_objects_by_type();
	spawn_objects_by_handler();
	check_hits();
	check_walls();
	check_platforms();

	/* a player in play presses the button */
	const bool skipped = (game->player_statuses[0] == STATUS_PLAYING && (game->inputs_pressed & INPUT_1P_JUMP) != 0u)
		|| (game->player_statuses[1] == STATUS_PLAYING && (game->inputs_pressed & INPUT_2P_JUMP) != 0u)
		|| (game->player_statuses[2] == STATUS_PLAYING && (game->inputs_pressed & INPUT_3P_JUMP) != 0u);

	if (!skipped)
	{
		game->game_mode_timer++;
		if (game->game_mode_timer < 540)
			return;
	}
	game->game_mode = GAME_MODE_START_STAGE;
	game->system_mode_step = 0u;
}

/* Takes CONTINUE ? and its count off the screen. */
static void erase_continue_texts(void)
{
	const uint8_t *count_text = continue_text + 2;
	video_text_place count_cell = video_text_cell(24, 14);

	erase_text(continue_text);
	erase_text_here(0u, &count_text, &count_cell);
}

/* A continue taken: the saved mode goes on, with every player out and the contact lists empty. */
static void resume_after_continue(void)
{
	game->game_mode = game->saved_game_mode;
	clear_player_statuses();
	clear_contact_lists();
	erase_continue_texts();
}

/* The mode nothing sets: CONTINUE ? (printed while continue_count is 9) and continue_count at text cell
   (24, 14), down 1 a second (a button press at once); after 1 the texts go and the game is over. A start
   pressed with credits (by cabinet_config) puts every player out, empties the contact lists, erases the
   texts and returns to the saved mode. */
void game_mode_continue(void)
{
	if (game->continue_count == 9u)
		draw_text(continue_text);
	game->running_game_mode = GAME_MODE_CONTINUE;
	check_contacts();
	if ((game->inputs_pressed & (INPUT_1P_JUMP | INPUT_2P_JUMP | INPUT_3P_JUMP)) != 0u)
		game->continue_second_frames = CONTINUE_SECOND_FRAMES;
	game->continue_second_frames++;
	if (game->continue_second_frames >= CONTINUE_SECOND_FRAMES)
	{
		game->continue_second_frames = 0;
		if (game->continue_count-- <= 1)
		{
			game->game_mode = GAME_MODE_GAME_OVER;
			game->game_mode_timer = 0;
			erase_continue_texts();
			return;
		}
	}
	draw_hex_2(game->continue_count, 0u, video_text_cell(24, 14));

	const bool start_1 = game->credit_blocks[0].credits != 0u && (game->inputs_pressed & INPUT_1P_START) != 0u;
	const bool start_2 = game->credit_blocks[1].credits != 0u && (game->inputs_pressed & INPUT_2P_START) != 0u;
	const bool start_3 = game->credit_blocks[2].credits != 0u && (game->inputs_pressed & INPUT_3P_START) != 0u;

	switch (game->cabinet_config)
	{
	case CABINET_2_PLAYERS:
	case CABINET_3_PLAYERS:
	case CABINET_UNUSED:
		if (game->credit_blocks[0].credits != 0u && (game->inputs_pressed & (INPUT_1P_START | INPUT_2P_START | INPUT_3P_START)) != 0u)
			resume_after_continue();
		return;
	case CABINET_2_PLAYERS_OWN_CHUTES:
		if (start_2 || start_1)
			resume_after_continue();
		return;
	case CABINET_3_PLAYERS_OWN_CHUTES:
		if (start_3 || start_2 || start_1)
			resume_after_continue();
		return;
	}
}

/* Between stages: on its first frame the voices stop and the map music starts; no blending; runs the island map screen
   (run_map_screen) and starts the next stage once the map screen starts wiping to it. */
void game_mode_map(void)
{
	if (game->running_game_mode != GAME_MODE_MAP)
	{
		play_sound(SOUND_STOP_VOICES);
		play_sound(SOUND_MUSIC_MAP);
	}
	game->running_game_mode = GAME_MODE_MAP;
	game->mixer_blend &= ~BLEND_ENABLED;
	run_map_screen();
	game->map_screen_active = true;
	if (game->map_screen_step == SCREEN_WIPING_TO_NEXT)
		game->game_mode = GAME_MODE_START_STAGE;
}

/* The first event of stages 3, 4, 10, 12 and 16: the stage frame (the scroll held on stage 4) while
   update_screen_wipe opens the screen's windows, then play once all four edges are in place. */
void game_mode_screen_wipe(void)
{

	game->running_game_mode = GAME_MODE_SCREEN_WIPE;
	if (game->stage == STAGE_LANDSLIDE_LIMBO)
		game->scroll_mode = SCROLL_STOPPED;
	run_stage_frame(0u);
	if (update_screen_wipe())
		game->game_mode = GAME_MODE_PLAY;
}

/* A banner of the stage clear screen, revealed a step at a time by its handler; the caller places it and
   gives it its animation. NULL with no object free. */
static struct object *allocate_clear_banner(handler_function handler, uint16_t flags)
{
	struct object *banner = allocate_object_outside_loop();

	if (banner == NULL)
		return NULL;
	banner->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_FROM_LEFT;
	banner->sprite_palette = PALETTE_CLEAR_BANNER;
	banner->handler = handler;
	banner->flags = flags;
	banner->stage_clear_banner.sparkle_offset = 16u;
	banner->animation_frame = FRAME_NONE;
	banner->animation_speed = 4;
	banner->animation_timer = 4;
	return banner;
}

/* The stage's name and, under it, CLEARED, with their sounds */
static void make_clear_banners(void)
{
	const struct stage_name_banner *name = stage_name_banners[game->stage];
	struct object *banner = allocate_clear_banner(stage_clear_banner_reveal, 0u);

	if (banner == NULL)
		return;
	banner->screen_x = name->screen_x;
	banner->screen_y = name->screen_y;
	banner->animation = name->animation;
	banner = allocate_clear_banner(cleared_banner_wait, BANNER_CLEARED);
	if (banner == NULL)
		return;
	banner->screen_x = cleared_banner_x[0];
	banner->screen_y = cleared_banner_y[0];
	banner->animation = cleared_banner_animation;
	play_sound(SOUND_STOP_ALL);
	play_sound(SOUND_MUSIC_STAGE_CLEAR);
}

/* A stage cleared: once, the clear timer and the two banners; they break from 120 frames before the timer
   runs out. The stage frame goes on; then the results. */
void game_mode_stage_clear(void)
{

	if (set_up_once(INIT_STAGE_CLEAR))
	{
		game->stage_name_shown = false;
		game->banner_break = false;
		game->stage_clear_timer = 330u;
		game->stage_exit_started = false;
		make_clear_banners();
	}
	if (game->stage_clear_timer <= 120)
		game->banner_break = true;
	game->running_game_mode = GAME_MODE_STAGE_CLEAR;
	game->next_stage_slot_request = 0u;
	run_stage_frame(0u);
	if (game->stage_clear_timer-- <= 1)
		game->game_mode = GAME_MODE_RESULTS;
}

/* A start with enough credits on the game over screen: a new game, at once. */
static void start_new_game(void)
{
	game->system_mode = SYSTEM_MODE_GAME;
	game->game_mode = GAME_MODE_START_GAME;
	game->system_mode_step = 0u;
	game_mode_start_game();
}

/* Game over: on its first frame everything stops, the game over voice (another on stage 17) and the game
   over lamps; then the GAME OVER banner (its text after the ending) with the contacts running; from 120 frames back to
   the attract screens. A start with enough credits begins a new game. */
void game_mode_game_over(void)
{
	uint8_t credits_needed = 0u;

	if (game->game_mode_timer == 0)
	{
		queue_sound(SOUND_STOP_ALL);
		queue_sound(game->stage == STAGE_ESCAPE ? SOUND_GAME_OVER_VOICE_11 : SOUND_GAME_OVER_VOICE);
		game->joining_closed = false;
		game->character_select_timer = 0;
		platform_lamps_set(LAMPS_GAME_OVER);
	}
	game->running_game_mode = GAME_MODE_GAME_OVER;
	if (game->ending_finished == 0u)
		draw_game_over_banner();
	else
	{
		queue_string_record(game_over_string);
	}
	check_contacts();
	game->game_mode_timer++;
	if (game->game_mode_timer >= 120)
	{
		game->game_in_progress = false;
		game->attract_step = 0u;
		game->demo_prompt_shown = 0u;
		game->stage_init_flags &= ~INIT_MESSAGE_1_ERASED;
		advance_attract_screen();
		game->display_off_frames = 2u;
		video_display_off();
		colour_offset_off(SCREEN_TEXT | SCREEN_LAYERS | SCREEN_SPRITES);
		set_colour_offsets(0);
	}
	credits_needed = game->free_play != 0u ? 0u : game->credits_per_start;
	switch (game->cabinet_config)
	{
	case CABINET_2_PLAYERS:
	case CABINET_3_PLAYERS:
	case CABINET_UNUSED:
		if (credits_needed <= game->credit_blocks[0].credits && (game->inputs_pressed & (INPUT_1P_START | INPUT_2P_START | INPUT_3P_START)) != 0u)
			start_new_game();
		return;
	case CABINET_2_PLAYERS_OWN_CHUTES:
		break;
	case CABINET_3_PLAYERS_OWN_CHUTES:
		if (credits_needed <= game->credit_blocks[2].credits && (game->inputs_pressed & INPUT_3P_START) != 0u)
		{
			start_new_game();
			return;
		}
		break;
	}
	if ((game->credit_blocks[1].credits >= credits_needed && (game->inputs_pressed & INPUT_2P_START) != 0u) || (game->credit_blocks[0].credits >= credits_needed && (game->inputs_pressed & INPUT_1P_START) != 0u))
		start_new_game();
}

/* Choosing characters at a game's start: set up once (contact lists, camera and characters_taken cleared;
   the stage's view, map pointers, goal, spawns and palette; the start lamps), then the spawners and
   contacts each frame; the intro after at least 3 frames, once character_select_timer is 0. */
void game_mode_character_select(void)
{

	if (set_up_once(INIT_CHARACTER_SELECT))
	{
		clear_contact_lists();
		clear_scene_state();
		game->nearby_floor_block_count = 0u;
		game->characters_taken = 0u;
		game->players_in_join_chooser = 0u;
		game->free_character_count = 0u;
		game->character_select_timer &= ~LOW_BYTE;    /* only the low byte is cleared */
		start_stage_view();
		load_stage_map_pointers();
		load_stage_goal();
		start_spawns_by_type();
		load_stage_palette();
		game->running_game_mode = GAME_MODE_CHARACTER_SELECT;
		platform_lamps_set(LAMPS_STAGE_START);
	}
	update_restart_point();
	spawn_objects_by_type();
	spawn_objects_by_handler();
	check_hits();
	check_walls();
	check_platforms();
	game->game_mode_timer++;
	if (game->game_mode_timer >= 3 && game->character_select_timer == 0)
	{
		game->game_mode = GAME_MODE_INTRO;
		game->system_mode_step = 0u;
	}
}

/* The stage's results: once, the ring tally; the stage frame goes on until stage_results_done is set, then
   the map screen. */
void game_mode_stage_results(void)
{

	if (set_up_once(INIT_STAGE_RESULTS))
	{
		game->game_mode_timer = 480;
		start_ring_tally();
	}
	game->running_game_mode = GAME_MODE_RESULTS;
	game->next_stage_slot_request = 0u;
	run_stage_frame(0u);
	if (game->stage_results_done != 0u)
	{
		game->game_mode = GAME_MODE_MAP;
		game->game_mode_timer = 0;
	}
}

/* The stage frame while a stage change fades. */
static void run_fading_stage_frame(uint32_t speed)
{
	game->running_game_mode = GAME_MODE_STAGE_CHANGE;
	game->next_stage_slot_request = 0u;
	update_player_summary(&speed);
	continue_to_next_stage_slot();
	run_stage_frame(speed);
}

/* The stage change of stages 11-15: fades to black with the stage frame going on, then starts the next
   stage and fades it in from black (game_mode_timer -1) before play; stage 17 plays straight after it
   starts. The layers' colour offsets are on during the fades. */
void game_mode_stage_change_fade(void)
{
	uint32_t speed = 0u;

	if (game->game_mode_timer == 0)
	{
		game->game_mode_timer = 1;
		game->fade_step = FADE_STEP_SET_UP;
		colour_offset_on(SCREEN_ALL);
	}
	if (game->game_mode_timer < 0)
	{
		game->fade_kind = FADE_FROM_BLACK;
		update_fade();
		if (game->fade_kind >= 0)
		{
			run_fading_stage_frame(speed);
			return;
		}
		game->game_mode = GAME_MODE_PLAY;
		colour_offset_off(SCREEN_ALL);
		run_game_mode();
		return;
	}
	game->fade_kind = FADE_TO_BLACK;
	update_fade();
	if (game->fade_kind >= 0)
	{
		run_fading_stage_frame(speed);
		return;
	}
	start_stage(&speed);
	game->game_mode = GAME_MODE_STAGE_CHANGE;
	game->game_mode_timer = -1;
	game->fade_step = FADE_STEP_SET_UP;
	colour_offset_on(SCREEN_ALL);
	if (game->stage != STAGE_ESCAPE)
	{
		run_fading_stage_frame(speed);
		return;
	}
	game->game_mode = GAME_MODE_PLAY;
}

/* A colour offset rises to 31 (white), a step every 4 frames; level counts the frames */
static void fade_to_white(uint16_t *level, int16_t *offset)
{
	if (*offset < 31)
	{
		(*level)++;
		*offset = *level >> 2;
	}
}

/* YOU FAILED, from the stage 11 escape: once, every sound stops and the colour offsets come on; the screen whitens
   while the stage frame runs without the scroll; then game_mode_timer counts: YOU FAILED's sound at 2, the YOU
   FAILED text from 120, you_failed_done at 300; game over once no player is left. */
void game_mode_you_failed(void)
{
	uint32_t speed = 0u;

	if (game->game_mode_timer == 0)
	{
		game->game_mode_timer++;
		game->running_game_mode = GAME_MODE_YOU_FAILED;
		game->you_failed_done = false;
		game->you_failed_fade_red = 0u;
		game->you_failed_fade_green = 0u;
		game->you_failed_fade_blue = 0u;
		set_colour_offsets(0);
		colour_offset_on(SCREEN_LAYERS | SCREEN_SPRITES);
		queue_sound(SOUND_STOP_ALL);
	}
	game->next_stage_slot_request = 0u;
	update_player_summary(&speed);
	run_stage_objects();
	fade_to_white(&game->you_failed_fade_red, &game->color_offset_red);
	fade_to_white(&game->you_failed_fade_green, &game->color_offset_green);
	fade_to_white(&game->you_failed_fade_blue, &game->color_offset_blue);
	if (!game->you_failed_done && game->color_offset_red >= 31 && game->color_offset_green >= 31 && game->color_offset_blue >= 31)
		game->game_mode_timer++;
	if (game->game_mode_timer == 2)
		play_sound(SOUND_YOU_FAILED);
	if (game->game_mode_timer >= 120)
	{
		queue_string_record(you_failed_string);
		colour_offset_off(SCREEN_SPRITES);
	}
	if (game->game_mode_timer >= 300)
		game->you_failed_done = true;
	game_over_without_players();
}

/* Unused: with the service button held, player 1's jump button goes to the debug stage select. */
void check_stage_select_buttons(void)
{
	if ((game->input_ports_active & INPUT_SERVICE) != 0u && (game->inputs_pressed & INPUT_1P_JUMP) != 0u)
		game->game_mode = GAME_MODE_STAGE_SELECT;
}

/* Adds player 1's trackball x motion to the step sum (restarting it when the direction changes) and
   returns a step: 1 each 64 counts one way, -1 the other, else 0. */
static int read_trackball_step(void)
{
	int16_t *step_sum = &game->trackball_step_sums[0];
	const int16_t motion = game->trackballs[0].x;
	int step = 0;

	if ((*step_sum < 0) != (motion < 0))
		*step_sum = 0;
	*step_sum = *step_sum + motion;
	if (*step_sum >= 64)
		step = 1;
	else if (*step_sum <= -64)
		step = -1;
	if (step != 0)
		*step_sum = 0;
	return step;
}

/* Restarts the step sum and reads the trackball once */
static void reset_trackball_step(void)
{
	game->trackball_step_sums[0] = 0;
	read_trackball_step();
}

/* Prints one of the stage select's texts at a text cell */
static void print_stage_select_text(const uint8_t *text, uint32_t column, uint32_t row)
{
	video_text_place place = video_text_cell(column, row);

	print_text_here(&text, &place);
}

/* Erases the text printed at a text cell */
static void erase_stage_select_text(const uint8_t *text, uint32_t column, uint32_t row)
{
	video_text_place place = video_text_cell(column, row);

	erase_text_here(0u, &text, &place);
}

/* The debug stage select (only the unused check_stage_select_buttons sets it): once, stage 3, its texts,
   and the bitmap's text page cleared; player 1's trackball steps stage through 0-17, drawn at text
   cell (24, 21); start 1 takes cleared_stages from stage_select_cleared_values[stage] and starts it. */
void game_mode_stage_select(void)
{
	int step = 0;

	if (set_up_once(INIT_STAGE_SELECT))
	{
		video_cell_place cell;
		uint32_t i = 0u;

		game->stage = STAGE_TRAP_TOWER;
		print_stage_select_text(stage_select_mode_text, 14, 20);
		print_stage_select_text(stage_number_text, 18, 21);
		reset_trackball_step();
		cell = video_cell_at(STAGE_SELECT_PAGE, 0u, 0u);
		for (i = 0u; i < STAGE_SELECT_CELL_PAIRS; i++)
		{
			video_tile_words(cell, 0u, 0u);
			video_cell_move(&cell, 2u);
		}
	}
	step = read_trackball_step();
	if (step != 0)
	{
		int16_t stage = game->stage + step;

		if (stage < STAGE_TOWER_TOP)
			stage = STAGE_ESCAPE;
		else if (stage > STAGE_ESCAPE)
			stage = STAGE_TOWER_TOP;
		game->stage = stage;
	}
	draw_hex_4(game->stage, 0u, video_text_cell(24, 21));
	if ((game->inputs_pressed & INPUT_1P_START) == 0u)
		return;
	set_cleared_stages(stage_select_cleared_values[game->stage]);
	game->game_mode = GAME_MODE_START_STAGE;
	game->stage_init_flags &= ~INIT_STAGE_SELECT;
	game->stage_start_kind = START_SELECTED;
	erase_stage_select_text(stage_select_mode_text, 14, 20);
	erase_stage_select_text(stage_number_text, 18, 21);
	erase_stage_select_text(stage_number_text, 24, 21);
}

/* A mode no code or stage event sets: only the scroll, the tile layers, continue_to_next_stage_slot and
   the nearby floor blocks; nothing changes the mode. */
void game_mode_scroll_only(void)
{

	scroll_stage(0u);
	continue_to_next_stage_slot();
	find_nearby_floor_blocks();
}

/* Stage 5's switch event, at scroll 256 (the second of its two modes is never set): with a player left,
   update_stage_05_event; with none, game over at once. */
void game_mode_stage_05_switch(void)
{
	game->running_game_mode = GAME_MODE_STAGE_05_SWITCH;
	if (game_over_without_players())
	{
		run_game_mode();
		return;
	}
	update_stage_05_event();
}

/* scene_step of stage 4's quakes */
enum quakes_step
{
	QUAKES_START,
	QUAKES_FIRST,
	QUAKES_SECOND,
	QUAKES_FINISH,
	QUAKES_START_2,
};

/* Stage 4's event at scroll 0: by scene_step the start (also step 4), the first quake, the second and the
   finish; then the scroll, tiles, restart point and the hit, wall and platform checks (no spawners). */
void game_mode_stage_04_quakes(void)
{

	game->running_game_mode = GAME_MODE_STAGE_04_QUAKES;
	switch (game->scene_step)
	{
	case QUAKES_START:
	case QUAKES_START_2:
		stage_04_quakes_start();
		break;
	case QUAKES_FIRST:
		stage_04_first_quake();
		break;
	case QUAKES_SECOND:
		stage_04_second_quake();
		break;
	case QUAKES_FINISH:
		stage_04_quakes_finish();
		break;
	}
	scroll_stage(0u);
	update_restart_point();
	check_hits();
	check_walls();
	check_platforms();
}

/* scene_step of stage 8's rush */
enum rush_step
{
	RUSH_START,
	RUSH_WAIT,
	RUSH_RUN,
	RUSH_START_2,
};

/* Stage 8's event at scroll 0: the players frozen for 180 frames, then the scroll runs at speed 28; with
   the stage frame going on (no zones), at scroll_position 2560 play goes on, the players free and the
   scroll following them. */
void game_mode_stage_08_rush(void)
{

	game->running_game_mode = GAME_MODE_STAGE_08_RUSH;
	if (game->scene_step == RUSH_START || game->scene_step == RUSH_START_2)
	{
		game->scene_timer = 180;
		game->stage_08_rush_running = true;
		game->players_frozen = true;
		game->scene_step++;
	}
	if (game->scene_step == RUSH_RUN)
	{
		game->scroll_mode = SCROLL_AT_SPEED;
		game->scroll_speed = STAGE_08_RUSH_SPEED;
	}
	else if (game->scene_timer-- <= 1)
	{
		game->scene_step++;
		game->scroll_mode = SCROLL_AT_SPEED;
		game->scroll_speed = STAGE_08_RUSH_SPEED;
	}
	find_nearby_floor_blocks();
	scroll_stage(0u);
	spawn_stage_objects();
	check_hits();
	check_walls();
	check_platforms();
	if (game->scroll_position >= 2560u)
	{
		game->game_mode = GAME_MODE_PLAY;
		game->stage_08_rush_running = false;
		game->players_frozen = false;
		game->scroll_mode = SCROLL_FOLLOW_PLAYERS;
	}
}

/* Takes the mode and speed of a row of stage 8's scroll script and goes on to the next row */
static void take_scroll_step(const struct stage_08_scroll_step *step)
{
	game->stage_08_script_scroll_mode = step->mode;
	game->stage_08_script_scroll_speed = step->speed;
	game->scene_step++;
}

/* Stage 8's event at scroll 12544: set up on scene_step 0, then each entry of stage_08_scroll_script
   gives the scroll its mode and speed once scroll_position reaches its position (one that waits: once
   seesaw_launched is set and scene_timer runs out). The stage frame; game over with no player left; at
   scroll 24704 play goes on, following the players, at speed 5. */
void game_mode_stage_08_script(void)
{
	const struct stage_08_scroll_step *step = NULL;
	uint32_t speed = 0u;

	game->running_game_mode = GAME_MODE_STAGE_08_SCRIPT;
	if (game->scene_step == 0u)
	{
		game->scene_step++;
		game->players[0].sequence_step = 0u;
		game->players[1].sequence_step = 0u;
		game->players[2].sequence_step = 0u;
		game->stage_08_script_scroll_mode = stage_08_script_first_scroll_mode[0];
		game->stage_08_script_scroll_speed = stage_08_script_first_scroll_speed[0];
		game->seesaw_launched = false;
		game->scene_timer = 30;
		game->scene_object = NULL;
	}
	game->next_stage_slot_request = 0u;
	update_player_summary(&speed);
	if (game_over_without_players())
	{
		run_game_mode();
		return;
	}
	step = &stage_08_scroll_script[game->scene_step];
	if (game->scroll_position >= step->position)
		take_scroll_step(step);
	else if (step->position >= SCROLL_STEP_WAITS_FOR_SEESAW && game->seesaw_launched && game->scene_timer-- <= 1)
	{
		game->scene_timer = 0;
		take_scroll_step(step);
	}
	game->scroll_mode = game->stage_08_script_scroll_mode;
	game->scroll_speed = game->stage_08_script_scroll_speed;
	run_stage_frame(speed);
	if (game->scroll_position >= 24704u)
	{
		game->game_mode = GAME_MODE_PLAY;
		game->scroll_speed = 5;
		game->scroll_mode = SCROLL_FOLLOW_PLAYERS;
	}
}

/* scene_step of the messages */
enum messages_step
{
	MESSAGES_START,
	MESSAGES_STOP_SCROLL,
	MESSAGES_SHOW,
	MESSAGES_START_2,
};

/* A mode no code or stage event sets: by scene_step the start (also step 3), the scroll stopping and the
   messages; then the scroll, tiles, restart point, walls and the hit, wall and platform checks. */
void game_mode_messages(void)
{

	game->running_game_mode = GAME_MODE_MESSAGES;
	switch (game->scene_step)
	{
	case MESSAGES_START:
	case MESSAGES_START_2:
		messages_mode_start();
		break;
	case MESSAGES_STOP_SCROLL:
		messages_mode_stop_scroll();
		break;
	case MESSAGES_SHOW:
		messages_mode_show();
		break;
	}
	scroll_stage(0u);
	update_restart_point();
	spawn_walls();
	check_hits();
	check_walls();
	check_platforms();
}

/* A frame of the opening scene's first part: at 420 frames the next part starts. */
static void stage_06_opening_frame(void)
{
	spawn_objects_by_handler();
	if (game->scene_timer == 360)
		game->stage_06_background_step = BACKGROUND_JAWS;
	update_stage_06_background();
	if (game->scene_timer >= 240 && game->scene_timer <= 299 && (game->scene_timer & 7) == 0)
	{
		colour_offset_on(SCREEN_SPRITES);
		step_colour_offsets(-1);
	}
	if (game->scene_timer >= 420)
	{
		game->scene_step++;
		game->stage_06_background_step = BACKGROUND_ISLAND_TOWER;
	}
}

/* A frame of the opening scene's lightning, which ends in the stage. */
static void stage_06_lightning_frame(void)
{
	spawn_objects_by_handler();
	spawn_stage_06_lightning();
	update_stage_06_background();
	if (game->scene_timer >= 300)
		game->game_mode = GAME_MODE_START_STAGE;
}

/* Stage 6's opening scene (the first of a game): by scene_step, the opening objects and background for
   420 frames (the jaws background from 360; the colour offsets down 1 every 8 frames from 240 to 299), then
   the island tower background, the offsets reset and 300 frames of lightning; then the stage. */
void game_mode_stage_06_opening(void)
{
	game->running_game_mode = GAME_MODE_STAGE_06_OPENING;
	switch (game->scene_step)
	{
	case OPENING_START:
	case OPENING_START_2:
		game->scene_step++;
		game->scene_timer = 1;
		stage_06_opening_frame();
		return;
	case OPENING_SCENE:
		game->scene_timer++;
		stage_06_opening_frame();
		return;
	case OPENING_LIGHTNING_START:
		game->scene_step++;
		colour_offset_off(SCREEN_SPRITES);
		set_colour_offsets(0);
		game->scene_timer = 1;
		stage_06_lightning_frame();
		return;
	case OPENING_LIGHTNING:
		game->scene_timer++;
		stage_06_lightning_frame();
		return;
	}
}

/* Stage 9's event at scroll 19456: stage_09_drift_frame until scroll_position 32945, where the scroll stops
   until every player is out of play or done drifting; then a sign, no fast scroll, the scroll following the
   players and play, run at once. */
void game_mode_stage_09_drift(void)
{
	uint32_t done_count = 0u;
	uint32_t i = 0u;

	game->running_game_mode = GAME_MODE_STAGE_09_DRIFT;
	if (game->scroll_position < 32945u)
	{
		stage_09_drift_frame();
		return;
	}
	for (i = 0u; i < 3u; i++)
	{
		if (game->player_statuses[i] != STATUS_PLAYING || game->players[i].drift_done)
			done_count++;
	}
	if (done_count != 3u)
	{
		game->scroll_mode = SCROLL_STOPPED;
		stage_09_drift_frame();
		return;
	}
	spawn_sign(1604, 5278, SIGN_STAGE_09_DRIFT_END, 360);
	game->stage_09_drift_fast = 0u;
	game->scroll_mode = SCROLL_FOLLOW_PLAYERS;
	game->game_mode = GAME_MODE_PLAY;
	run_game_mode();
}

/* scene_step of stage 9's opening wipe */
enum wipe_step
{
	WIPE_START,
	WIPE_OPENING,
	WIPE_DONE,
	WIPE_START_2,
};

/* Stage 9's event at scroll 0: the scroll held for 120 frames while update_screen_wipe opens the screen,
   then the scroll goes on; stage_09_drift_frame every frame, and from scroll_position 5804 play, run at
   once. */
void game_mode_stage_09_wipe(void)
{
	game->running_game_mode = GAME_MODE_STAGE_09_WIPE;
	switch (game->scene_step)
	{
	case WIPE_START:
	case WIPE_START_2:
		game->scene_step++;
		game->scene_timer = 120;
		break;
	case WIPE_OPENING:
		break;
	case WIPE_DONE:
		if (game->scroll_position < 5804u)
		{
			stage_09_drift_frame();
			return;
		}
		game->game_mode = GAME_MODE_PLAY;
		run_game_mode();
		return;
	}
	game->scroll_mode = SCROLL_STOPPED;
	if (game->scene_timer-- <= 1)
	{
		game->scene_step++;
		game->scroll_mode = SCROLL_AT_SPEED;
	}
	update_screen_wipe();
	stage_09_drift_frame();
}

/* scene_step of Eggman's speech on stage 9 */
enum speech_step
{
	SPEECH_START,
	SPEECH_WAITING,
	SPEECH_COUNTDOWN,
	SPEECH_START_2,
};

/* Once a player is in play and none in its floor 8 sequence has yet to bounce: an icicle dropper and
   Eggman's speech, then 300 frames to go. Adds those still to bounce to *unbounced. */
static void start_stage_09_speech(uint32_t *unbounced)
{
	uint32_t playing = 0u;
	uint32_t i = 0u;
	struct object *dropper = NULL, *speech = NULL;

	for (i = 0u; i < 3u; i++)
	{
		if (game->player_statuses[i] != STATUS_PLAYING)
			continue;
		playing++;
		if (game->players[i].state == PLAYER_FLOOR_8_SEQUENCE && !game->players[i].sequence_bounced)
			(*unbounced)++;
	}
	if (playing == 0u || *unbounced != 0u || game->free_object_count < 2)
		return;
	game->scene_step++;
	dropper = allocate_object_outside_loop();
	dropper->sprite_frame = 0u;
	dropper->handler = icicle_dropper_start;
	speech = object_or_held(allocate_object_outside_loop(), dropper);
	speech->sprite_frame = SPEECH_SCRIPT_STAGE_09;
	speech->handler = eggman_speech_start;
	game->scene_timer = 299;
}

/* Stage 9's event at scroll 6144, the scroll stopped: the speech (start_stage_09_speech), and 300 frames
   later play with the scroll following the players; a sign at scene_timer 60. The stage frame; game over
   with no player left. */
void game_mode_stage_09_speech(void)
{
	uint32_t speed = 0u;

	game->running_game_mode = GAME_MODE_STAGE_09_SPEECH;
	switch (game->scene_step)
	{
	case SPEECH_START:
	case SPEECH_START_2:
		game->scene_step++;
		break;
	case SPEECH_WAITING:
		start_stage_09_speech(&speed);
		break;
	case SPEECH_COUNTDOWN:
		if (game->scene_timer-- <= 1)
		{
			game->scroll_mode = SCROLL_FOLLOW_PLAYERS;
			game->game_mode = GAME_MODE_PLAY;
			run_game_mode();
			return;
		}
		break;
	}
	if (game->scene_timer == 60)
		spawn_sign(-529, 2800, SIGN_STAGE_09_SPEECH, 40);
	update_player_summary(&speed);
	game->scroll_mode = SCROLL_STOPPED;
	if (game_over_without_players())
	{
		run_game_mode();
		return;
	}
	run_stage_frame(speed);
}

/* Stage 3's event at scroll 41824: the stage frame with the scroll stopped until the stage clear check
   changes the mode (run at once); game over with no player left. */
void game_mode_stage_03_end(void)
{

	game->running_game_mode = GAME_MODE_STAGE_03_END;
	game->next_stage_slot_request = 0u;
	if (game_over_without_players())
	{
		run_game_mode();
		return;
	}
	check_stage_clear();
	if (game->game_mode != GAME_MODE_STAGE_03_END)
	{
		run_game_mode();
		return;
	}
	game->scroll_mode = SCROLL_STOPPED;
	run_stage_frame(0u);
}

/* Stage 3's event at scroll 7040 and 34320: the stage frame without the scroll or tiles until
   scroll_resume_request is set, then play with the scroll following the players; game over with no player
   left. */
void game_mode_scroll_held(void)
{
	uint32_t speed = 0u;

	game->running_game_mode = GAME_MODE_SCROLL_HELD;
	update_player_summary(&speed);
	if (game_over_without_players())
	{
		run_game_mode();
		return;
	}
	run_stage_objects();
	if (game->scroll_resume_request)
	{
		game->scroll_resume_request = false;
		game->scroll_mode = SCROLL_FOLLOW_PLAYERS;
		game->game_mode = GAME_MODE_PLAY;
	}
}

/* The last stage's (17) event at scroll 0: the ending. */
void game_mode_ending(void)
{
	game->running_game_mode = GAME_MODE_ENDING;
	update_ending();
}

/* Stage 16's event at scroll 3200: the player summary (game over with no player left); a player in play
   whose x passes 380 sets barred_gate_closing; then the rope bridge's frame. */
void game_mode_rope_bridge(void)
{
	uint32_t speed = 0u;
	uint32_t i = 0u;

	game->running_game_mode = GAME_MODE_ROPE_BRIDGE;
	game->next_stage_slot_request = 0u;
	update_player_summary(&speed);
	if (game_over_without_players())
	{
		run_game_mode();
		return;
	}
	/* stops at the player who passes, or at 3 */
	for (i = 0u; i < 3u; i++)
	{
		if (game->player_statuses[i] == STATUS_PLAYING && game->players[i].object->x_int > 380)
		{
			game->barred_gate_closing = true;
			break;
		}
	}
	rope_bridge_frame(speed);
}

/* scene_step of stage 8's ride */
enum ride_step
{
	RIDE_START,
	RIDE_FOLLOW,
	RIDE_STOP,
	RIDE_SCROLL,
	RIDE_FOLLOW_2,
};

/* Stage 8's ride at scroll 31373: by scene_step following, stopping and scrolling on;
   the stage frame; game over with no player left; at scroll_position 33952 play goes on at scroll speed 5,
   with no planks in the first bridge. */
void game_mode_stage_08_ride(void)
{
	uint32_t speed = 0u;

	game->running_game_mode = GAME_MODE_STAGE_08_RIDE;
	if (game->scene_step == RIDE_START)
	{
		game->scene_step = RIDE_FOLLOW;
		game->stage_08_riding = false;
	}
	game->next_stage_slot_request = 0u;
	update_player_summary(&speed);
	if (game_over_without_players())
	{
		run_game_mode();
		return;
	}
	switch (game->scene_step)
	{
	case RIDE_START:
	case RIDE_FOLLOW:
	case RIDE_FOLLOW_2:
		stage_08_ride_follow();
		break;
	case RIDE_STOP:
		stage_08_ride_stop();
		break;
	case RIDE_SCROLL:
		stage_08_ride_scroll();
		break;
	}
	run_stage_frame(speed);
	if (game->scroll_position >= 33952u)
	{
		game->game_mode = GAME_MODE_PLAY;
		game->scroll_speed = 5;
		game->bridge_0_plank_count = 0u;
	}
}

/* The escape's alarm: at its first frame the flash, the camera shake, the earthquake and the escape's music; the music again
   at frame 780 */
static void run_escape_alarm(void)
{
	game->escape_alarm_timer++;
	if (game->escape_alarm_timer == 780u)
		play_sound(SOUND_MUSIC_ESCAPE);
	else if (game->escape_alarm_timer == 1u)
	{
		start_escape_alarm_flash();
		game->camera_shake_active = 1u;
		play_sound(SOUND_EARTHQUAKE);
		play_sound(SOUND_MUSIC_ESCAPE);
	}
}

/* The goal unlocked and every player finished or out; the original looks for player 3 being out
   in player 1's test, so player 3 out counts as player 1 finished */
static bool escape_over(void)
{
	return game->stage_exit_started
		&& (game->players_finished[0] || player_out(0u) || player_out(2u))
		&& (game->players_finished[1] || player_out(1u))
		&& game->players_finished[2] && game->goal_unlocked == GOAL_UNLOCKED;
}

/* Stage 11's escape at scroll 3840: the countdown started once; the stage frame after the stage clear
   check (game over with no player left); the alarm once escape_started; the countdown runs until the
   escape is over; at 0 seconds, YOU FAILED. */
void game_mode_escape(void)
{
	uint32_t speed = 0u;

	game->running_game_mode = GAME_MODE_ESCAPE;
	if (game->scene_step == 0u)
	{
		game->scene_step = SCENE_STEP_STARTED;
		game->escape_alarm_timer = 0u;
		start_escape_countdown();
	}
	game->next_stage_slot_request = 0u;
	update_player_summary(&speed);
	if (game_over_without_players())
	{
		run_game_mode();
		return;
	}
	check_stage_clear();
	if (game->game_mode != GAME_MODE_ESCAPE)
	{
		run_game_mode();
		return;
	}
	run_stage_frame(speed);
	if (game->escape_started != 0u)
		run_escape_alarm();
	if (!escape_over() && !game->no_player_in_play)
		update_escape_countdown();
	if (game->escape_seconds == 0u)
	{
		game->game_mode = GAME_MODE_YOU_FAILED;
		game->game_mode_timer = 0;
	}
}

/* The CLEARED banner, not drawn yet: once stage_name_shown is set it is revealed
   (stage_clear_banner_reveal). */
void cleared_banner_wait(void)
{
	if (game->stage_name_shown)
		current_object->handler = stage_clear_banner_reveal;
}

/* Reveals a stage clear banner a step at a time (its animation), a sparkle 16 further along at each step;
   at the last step it holds (stage_clear_banner_hold) and, but for the CLEARED banner, sets stage_name_shown. */
void stage_clear_banner_reveal(void)
{
	if (current_object->animation_timer == current_object->animation_speed)
	{
		spawn_banner_sparkle(current_object->stage_clear_banner.sparkle_offset);
		current_object->stage_clear_banner.sparkle_offset += 16u;
	}
	if (animate(current_object).at_last_step)
	{
		current_object->handler = stage_clear_banner_hold;
		if ((current_object->flags & BANNER_CLEARED) == 0u)
			game->stage_name_shown = true;
	}
	stage_clear_banner_hold();
}

/* Makes an object one of the letters of the broken banner: its number (banner_letters_left) in kind, odd
   ones y-flipped, banner_letter_offset_x along from the banner */
static void start_banner_letter(struct object *letter)
{
	letter->sprite_flags = VIDEO_SPRITE_UNZOOMED;
	if ((game->banner_letters_left & 1) != 0)
		letter->sprite_flags |= SPRITE_FLIP_Y;
	letter->sprite_palette = PALETTE_CLEAR_BANNER_LETTERS;
	letter->flags = 0u;
	letter->handler = banner_letter_spin;
	letter->kind = game->banner_letters_left;
	letter->animation = banner_letter_animation;
	letter->animation_frame = FRAME_NONE;
	letter->animation_timer = 0;
	letter->animation_speed = 2;
	/* the first letter is the banner itself, so the others start from where it moves to */
	letter->screen_x = current_object->screen_x;
	letter->screen_x += game->banner_letter_offset_x;
	game->banner_letter_offset_x += 16u;
	letter->screen_y = current_object->screen_y;
}

/* A shown stage clear banner: queued in front until banner_break; then a sound and it splits into
   letters (banner_letter_spin): itself and new objects, as many as its animation has last_frame, 16 apart
   from 8 past its x. */
void stage_clear_banner_hold(void)
{
	if (game->banner_break)
	{
		struct object *letter = current_object;

		play_sound(SOUND_SPEARS);
		game->banner_letters_left = current_object->animation->last_frame;
		game->banner_letter_offset_x = 8u;
		for (;;)
		{
			start_banner_letter(letter);
			if (game->banner_letters_left-- <= 1 || game->free_object_count == 0)
				break;
			letter = allocate_object();
		}
	}
	if (current_object->animation_frame != FRAME_NONE)
		queue_sprite_at_depth(current_object, DEPTH_IN_FRONT);
}

/* A sparkle of a stage clear banner, playing animation with palette at the current object's place */
static void start_banner_sparkle(struct object *sparkle, uint16_t palette, const void *animation)
{
	sparkle->sprite_flags = VIDEO_SPRITE_UNZOOMED;
	sparkle->sprite_palette = palette;
	sparkle->flags = 0u;
	sparkle->handler = banner_sparkle_animate;
	sparkle->animation = animation;
	sparkle->animation_frame = FRAME_NONE;
	sparkle->animation_timer = 0;
	sparkle->animation_speed = 2;
	sparkle->screen_x = current_object->screen_x;
	sparkle->screen_y = current_object->screen_y;
}

/* Spawns a ring sparkle offset_x along the banner from its screen position. */
void spawn_banner_sparkle(uint16_t offset_x)
{
	struct object *sparkle = NULL;

	game->sparkle_offset_x = offset_x;
	if (game->free_object_count == 0)
		return;
	sparkle = allocate_object();
	start_banner_sparkle(sparkle, PALETTE_BANNER_SPARKLE, ring_sparkle_animation);
	sparkle->screen_x += game->sparkle_offset_x;
}

/* A banner sparkle: animates, queued in front, and is removed when its animation wraps. */
void banner_sparkle_animate(void)
{
	if (animate(current_object).wrapped)
		delete_current_object();
	else
		queue_sprite_at_depth(current_object, DEPTH_IN_FRONT);
}

/* A letter of a broken stage clear banner: spins through banner_letter_animation, queued in front, and
   is removed at its end; at step 12 an odd letter (kind holds its number) spawns a sparkle, y-flipped when
   kind bit 1 is set. */
void banner_letter_spin(void)
{
	if (current_object->animation_speed == current_object->animation_timer && current_object->animation_frame == 12u && (current_object->kind & 1u) != 0u
		&& game->free_object_count != 0)
	{
		struct object *sparkle = allocate_object();

		start_banner_sparkle(sparkle, PALETTE_LETTER_SPARKLE, banner_sparkle_animation);
		if ((current_object->kind & 2u) != 0u)
			sparkle->sprite_flags |= SPRITE_FLIP_Y;
	}
	if (animate(current_object).wrapped)
		delete_current_object();
	else
		queue_sprite_at_depth(current_object, DEPTH_IN_FRONT);
}

/* Sets the stage's layer blending: turns it off for the seven layers (text, ground, middle, front, far, bitmap
   and the unused one), then for each entry of stage_layer_blending[stage] gives the layer it names the entry's
   blend mask and bit, and puts the entry's blend factor in mixer_blend with blending enabled. */
void apply_stage_layer_blending(void)
{
	const struct layer_blend_list *list = stage_layer_blending[game->stage];
	uint16_t *const layer_blends[7] = {
		&game->mixer_text_blend, &game->mixer_ground_layer_blend, &game->mixer_middle_layer_blend, &game->mixer_front_layer_blend,
		&game->mixer_far_layer_blend, &game->mixer_bitmap_blend, &game->mixer_unused,
	};
	uint32_t i = 0u;

	for (i = 0u; i < 7u; i++)
		*layer_blends[i] &= ~LAYER_BLENDED;
	for (i = 0u; i < list->count; i++)
	{
		const struct layer_blend_record *record = &list->records[i];
		uint16_t *layer_blend;

		if (record->layer >= 7u)
			continue;
		layer_blend = layer_blends[record->layer];
		*layer_blend &= ~LAYER_BLEND_MASK;
		*layer_blend |= record->blend_mask;
		*layer_blend |= 1u << (record->layer_bit & 31u);
		game->mixer_blend &= ~BLEND_FACTOR_MASK;
		game->mixer_blend |= record->blend_factor;
		game->mixer_blend |= BLEND_ENABLED;
	}
}

/* Once scroll_position reaches goal_scroll_position with stage_exit_started set (and player_status_spare
   0): players_finished is set for each player not playing (out, continuing, ranking, joining or waiting),
   and when all of them and goal_unlocked are set the stage is cleared: the stage clear mode, or the stage
   change on stages 11-15. False while the goal is not passed, with nothing checked. */
void check_stage_clear(void)
{
	uint32_t i = 0u;

	if (game->goal_scroll_position > game->scroll_position || game->player_status_spare != 0u || !game->stage_exit_started)
		return;
	for (i = 0u; i < 3u; i++)
	{
		const uint8_t status = game->player_statuses[i];

		if (status == STATUS_OUT || status == STATUS_WAITING || status == STATUS_RANKING || status == STATUS_JOINING
			|| status == STATUS_CONTINUE)
			game->players_finished[i] = true;
	}
	if (game->players_finished[0] && game->players_finished[1] && game->players_finished[2] && game->goal_unlocked == GOAL_UNLOCKED)
	{
		game->game_mode_timer = 0;
		game->game_mode = game->stage >= STAGE_EGGMANS_TOWER_1 && game->stage <= STAGE_EGGMANS_TOWER_5 ? GAME_MODE_STAGE_CHANGE : GAME_MODE_STAGE_CLEAR;
	}
}

/* Zeroes the three player blocks. */
void clear_player_blocks(void)
{
	memset(game->players, 0, sizeof game->players);
}

/* The grey screen while a player asks for it: with grey_screen_request set in any player block,
   grey_screen_active is set and the tile map layers are selected in mixer_offset_select; when none asks any more they are cleared
   and grey_screen_ended is set for that one frame. */
uint32_t update_grey_screen(void)
{
	uint32_t player = 0u;

	game->grey_screen_ended = false;
	while (player < 2u && game->players[player].grey_screen_request == 0u)
		player++;
	if (game->players[player].grey_screen_request != 0u)
	{
		game->grey_screen_active = true;
		game->mixer_offset_select |= OFFSET_SELECT_TILE_LAYERS;
	}
	else if (game->grey_screen_active)
	{
		game->grey_screen_ended = true;
		game->grey_screen_active = false;
		game->mixer_offset_select &= ~OFFSET_SELECT_TILE_LAYERS;
	}
	/* the players after the first that asks, which the stage frame takes as its scroll's speed value */
	return 2u - player;
}

/* Sums up the players: player_dropping_in while one is dropping in (scroll mode 0 meanwhile, then the saved
   one back), no_player_in_play when none is in play, player_mishap when a player still in has its
   mishap_flag (all three cleared), players_in_play (also frame_speed, which a scroll mode with
   no speed of its own moves with). With
   skip_player_summary set it only clears the three flags. */
void update_player_summary(uint32_t *frame_speed)
{
	uint8_t dropping_in = 0u, in_play = 0u;
	uint32_t i = 0u;

	game->player_dropping_in = false;
	game->no_player_in_play = false;
	game->player_mishap = false;
	if (game->skip_player_summary)
		return;
	for (i = 0u; i < 3u; i++)
	{
		if (game->player_statuses[i] == STATUS_ENTERING)
			dropping_in++;
		if (!player_out(i))
			in_play++;
	}
	if (dropping_in == 0u)
	{
		if (game->player_dropping_in_before)
			game->scroll_mode = game->saved_scroll_mode;
	}
	else
	{
		game->player_dropping_in = true;
		if (!game->player_dropping_in_before || game->scroll_mode != SCROLL_AT_SPEED)
			game->saved_scroll_mode = game->scroll_mode;
		game->scroll_mode = SCROLL_AT_SPEED;
		if (game->scroll_mode_script[-1].mode != SCROLL_AT_SPEED)
			game->scroll_speed = 5;
	}
	game->player_dropping_in_before = game->player_dropping_in;
	if (in_play == 0u)
		game->no_player_in_play = true;
	for (i = 0u; i < 3u; i++)
	{
		struct object *player_object = game->players[i].object;
		if ((player_object->flags & FLAG_OUT_OF_PLAY) == 0u && game->players[i].mishap_flag)
		{
			game->player_mishap = true;
			game->players[0].mishap_flag = false;
			game->players[1].mishap_flag = false;
			game->players[2].mishap_flag = false;
			break;
		}
	}
	game->players_in_play = in_play;
	*frame_speed = in_play;
}

/* When next_stage_slot_request is set, which nothing does (it is only ever cleared): keeps the floor block
   where this stage links to the next (stage_link_points) and the one it reaches there, their x, y and
   height; then the next stage, its map pointers, and the set-ups of a stage's slot to be done again. */
void continue_to_next_stage_slot(void)
{
	const struct stage_link_point *link = NULL;
	const struct floor_block *from = NULL, *to = NULL;

	if (game->next_stage_slot_request == 0u)
		return;
	link = stage_link_points[game->stage];
	from = floor_block_numbered(link->from_block);
	game->stage_link_from_block = link->from_block;
	game->stage_link_from_x = from->x_min;
	game->stage_link_from_y = from->y_min;
	game->stage_link_from_height = from->height;
	to = &stage_floor_blocks[game->stage + 1]->blocks[link->to_block];
	game->stage_link_to_block = link->to_block;
	game->stage_link_to_x = to->x_min;
	game->stage_link_to_y = to->y_min;
	game->stage_link_to_height = to->height;
	game->stage++;
	load_stage_map_pointers();
	game->stage_init_flags &= ~INIT_OF_STAGE_SLOT;
}

/* Points current_restart_point, floor_blocks and floor_block_bounds at stage's lists
   (stage_restart_points, stage_floor_blocks, stage_floor_block_bounds). */
void load_stage_map_pointers(void)
{
	game->current_restart_point = stage_restart_points[game->stage]->points;
	game->floor_blocks = stage_floor_blocks[game->stage];
	game->floor_block_bounds = stage_floor_block_bounds[game->stage];
}

/* The stage's events: once scroll_position reaches the next (scroll position, game mode) record of
   stage_events[stage], it switches to that mode (scene_step and scene_timer 0), unless the scroll is already
   256 or more past it (stage 17 takes it anyway); the cursor moves on either way. */
void run_stage_events(void)
{
	const struct stage_event *event = NULL;

	if (set_up_once(INIT_STAGE_EVENTS))
		game->stage_event_cursor = stage_events[game->stage];
	event = game->stage_event_cursor;
	if (event->position > game->scroll_position)
		return;
	if (game->stage == STAGE_ESCAPE || game->scroll_position - event->position < 256)
	{
		game->game_mode = event->next_game_mode;
		game->scene_step = 0u;
		game->scene_timer = 0;
	}
	game->stage_event_cursor = event + 1;
}

/* Moves current_restart_point on through the stage's restart records to the first that reaches past
   scroll_position. */
void update_restart_point(void)
{
	const struct restart_point *point = game->current_restart_point;

	while (point->until <= game->scroll_position)
		point++;
	game->current_restart_point = point;
}

/* Restarts the player objects for a stage from player_objects_alt (player_start_stage for each player,
   which reset_objects_from_list turns into player_resume or player_join, and the three shadows). */
uint32_t restart_player_objects(void)
{
	game->player_handler_list = player_restart_objects;
	return reset_objects_from_list();
}

/* Starts the player objects afresh from player_objects (player_1_start to player_3_start and the three
   shadows). */
void start_player_objects(void)
{
	game->player_handler_list = player_objects;
	reset_objects_from_list();
}

/* The object goes on with all that 'before' had, but for its handler and its place in the object list. */
static void go_on_as(struct object *object, const struct object *before)
{
	const struct object allocated = *object;

	*object = *before;
	object->handler = allocated.handler;
	object->next = allocated.next;
	object->previous = allocated.previous;
}

/* Empties the object list (reset_objects), then starts an object per handler of the player handler list (a
   count, then handlers), walking the players: player_start_stage becomes
   player_join for a player who is_joining, or player_resume when it is on its last health, continuing or in
   the ranking. Stops when no object is free. Returns the number of the last player restarted after the
   first. */
uint32_t reset_objects_from_list(void)
{
	const struct object_start_list *list = NULL;
	uint32_t player_number = 0u;
	const struct player *player = &game->players[0];
	int32_t i = 0;

	reset_objects();
	list = game->player_handler_list;
	/* the list's first object is made whatever its count says */
	for (i = 0; i == 0 || i < list->count; i++)
	{
		struct object *started = NULL;
		const struct object kept = *game->free_objects[game->free_object_count != 0 ? game->free_object_count - 1 : 0];

		if (i == 0)
			started = allocate_object_or_start_list();
		else
		{
			if (game->free_object_count == 0)
				break;
			started = allocate_object();
		}
		started->handler = list->starts[i].handler;
		if (started->handler == player_start_stage)
		{
			/* the players come first in every list: each takes the object it had, and goes on with its number, its
			   character, its health and the rest */
			go_on_as(started, &kept);
			if (player->is_joining)
				started->handler = player_join;
			else
			{
				uint32_t slot = 0u;
				uint8_t status = 0u;

				if (i != 0)
				{
					player_number = player != &game->players[1] ? 2u : 1u;
					slot = player_number;
				}
				status = game->player_statuses[slot];
				if (status == STATUS_CONTINUE || status == STATUS_LAST_HEALTH || status == STATUS_RANKING)
					started->handler = player_resume;
			}
		}
		player++;
	}
	return player_number;
}

/* Draws the GAME OVER banner (the words with Eggman behind them) with the banner sprite, at screen 160, 108,
   on top of everything. */
void draw_game_over_banner(void)
{
	game->banner_sprite.sprite_flags = VIDEO_SPRITE_UNZOOMED;
	game->banner_sprite.screen_x = 160u;
	game->banner_sprite.screen_y = 108u;
	game->banner_sprite.sprite_frame = PICTURE_HUD_GAME_OVER_BANNER_GAME_OVER;
	game->banner_sprite.sprite_palette = PALETTE_GAME_OVER_BANNER;
	queue_sprite_on_top(&game->banner_sprite);
}

/* The demos' prompt: every 32 frames demo_prompt_shown flips, and on showing, the banner sprite is set to
   PUSH START BUTTON, or INSERT COIN(S) short of credits, at screen 160, 100. It is queued on top
   while shown in a demo; otherwise the moving seats' outputs are turned off. */
void blink_demo_prompt(void)
{
	const bool in_demo = game->current_screen == SYSTEM_MODE_DEMO_1 || game->current_screen == SYSTEM_MODE_DEMO_2;

	if (game->frame_counter % 32 != 0)
	{
		if (in_demo && game->demo_prompt_shown != 0u)
		{
			queue_sprite_on_top(&game->banner_sprite);
			return;
		}
	}
	else
	{
		uint16_t prompt_frame = PICTURE_PUSH_START;

		game->demo_prompt_shown = ~game->demo_prompt_shown;
		if (game->demo_prompt_shown != 0u)
		{
			game->banner_sprite.sprite_flags = VIDEO_SPRITE_UNZOOMED;
			game->banner_sprite.screen_x = 160u;
			game->banner_sprite.screen_y = 100u;
			game->banner_sprite.sprite_palette = PALETTE_DEMO_PROMPT;
			if (game->free_play == 0u && game->credit_blocks[0].credits < game->credits_per_start)
				prompt_frame = PICTURE_INSERT_COIN;
			game->banner_sprite.sprite_frame = prompt_frame;
			if (in_demo)
			{
				queue_sprite_on_top(&game->banner_sprite);
				return;
			}
		}
	}
	platform_outputs_set(platform_outputs() & ~(SEAT_OUTPUT_1 | SEAT_OUTPUT_2));
}
