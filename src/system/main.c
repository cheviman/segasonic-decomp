/**
 *    Name:        system/main.c
 *    Description: the machine's main program: power-on and boot, the frame loop, the attract mode and the system modes, the frame wait and the controls, what each vertical blank does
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

/* game->system_mode_step in an attract screen: two values set it up */
enum screen_step
{
	SCREEN_STEP_SET_UP = 0,
	SCREEN_STEP_SET_UP_2 = 2,
};

/* game->system_mode_step of the warning screen (attract_warning) */
enum warning_step
{
	WARNING_SET_UP = 0,
	WARNING_WAIT = 1,
	WARNING_DONE = 2,
	WARNING_SET_UP_2 = 4,
};

#define TRACKBALL_AXES       6u
#define TRACKBALL_FASTEST    96       /* a movement past it either way is left out */
#define DEMO_BUTTONS_SHIFT   25u      /* where a demo's three buttons sit in the inputs */
#define DEMO_BUTTONS         (7u << DEMO_BUTTONS_SHIFT)
#define OUTPUTS_AT_POWER_ON  0x10u    /* the cabinet's outputs at the start */
#define LAMPS_ALL            0x1Fu    /* the lamps' event that lights them all */
#define SPRITE_FLIP_KEPT     0xFF04u  /* what a frame keeps of sprite_buffer_flip: which pair of buffers it is on, and the high byte */
#define DISPLAY_OFF_DONE     0xFFu    /* display_off_frames: nothing to count, the picture is on */
#define POWER_SAVE_STEP      4u       /* what power_time_save_divider loses a frame: it goes round every 64 */

/* Power-on: the machine is set up; then for ever:
   init_system, frames (wait_for_frame, game_frame) until test_mode is set, test mode while it lasts,
   then over again from the title. */
void boot(void)
{
	platform_frame_events(vblank_start, vblank_end);
	game->system_mode = 0u;
	game->system_mode_step = 0u;
	game->current_screen = SYSTEM_MODE_WARNING;
	for (;;)
	{
		init_system();
		for (;;)
		{
			wait_for_frame();
			if (game->test_mode)
				break;
			game_frame();
		}
		start_test_mode();
		do
		{
			wait_for_frame();
			run_test_mode();
		} while (game->test_mode);
		game->system_mode = SYSTEM_MODE_TITLE;
		game->system_mode_step = 0u;
	}
}

/* The frame once the start check is done: the system mode's handler, run_objects, build_sprite_list and
   draw_queued_strings. */
static void run_system_mode_frame(void)
{
	switch (game->system_mode)
	{
	case SYSTEM_MODE_WARNING:
		attract_warning();
		break;
	case SYSTEM_MODE_IDLE:
		system_mode_idle();
		break;
	case SYSTEM_MODE_RANKING:
		attract_ranking();
		break;
	case SYSTEM_MODE_TITLE:
		attract_title();
		break;
	case SYSTEM_MODE_DEMO_1:
		attract_demo_1();
		break;
	case SYSTEM_MODE_DEMO_2:
		attract_demo_2();
		break;
	case SYSTEM_MODE_GAME:
		run_game_mode();
		break;
	case SYSTEM_MODE_WAIT:
		wait_attract_timer();
		break;
	}
	run_objects();
	draw_queued_strings(build_sprite_list());
}

/* A start pressed (a player's trackball button with setting_no_start_buttons) with credits enough for it,
   by cabinet_config: the common block for any player, or the player's own with chutes of their own. */
static bool start_pressed(uint32_t needed)
{
	switch (game->cabinet_config)
	{
	case CABINET_2_PLAYERS:
	case CABINET_3_PLAYERS:
	case CABINET_UNUSED:
		if (game->credit_blocks[0].credits < needed)
			return false;
		if ((game->inputs_pressed & (join_button(0u) | join_button(1u))) != 0u)
			return true;
		return (game->cabinet_config & CABINET_THREE_PLAYERS_BIT) != 0u && (game->inputs_pressed & join_button(2u)) != 0u;
	case CABINET_3_PLAYERS_OWN_CHUTES:
		if (game->credit_blocks[2].credits >= needed && (game->inputs_pressed & join_button(2u)) != 0u)
			return true;
		/* then players 2 and 1, as on a cabinet of two */
		/* fall through */
	case CABINET_2_PLAYERS_OWN_CHUTES:
		return (game->credit_blocks[1].credits >= needed && (game->inputs_pressed & join_button(1u)) != 0u)
			|| (game->credit_blocks[0].credits >= needed && (game->inputs_pressed & join_button(0u)) != 0u);
	}
	return false;
}

/* A frame of boot's loop: frame_counter + 1; outside the warning screen and the game the attract credits, and
   a start with credits (start_pressed) starts the game (run_frame_start_game); else system_mode's handler,
   run_objects, build_sprite_list, draw_queued_strings. */
void game_frame(void)
{
	game->frame_counter++;
	if (game->system_mode == SYSTEM_MODE_WARNING || game->system_mode == SYSTEM_MODE_GAME)
	{
		run_system_mode_frame();
		return;
	}
	draw_attract_credits();
	if (start_pressed(game->free_play != 0u ? 0u : game->credits_per_start))
		run_frame_start_game();
	else
		run_system_mode_frame();
}

/* A start pressed with credits: system_mode to the game, game_mode to its start, system_mode_step 0,
   game_in_progress set; then the rest of the frame: run_game_mode, run_objects, build_sprite_list,
   draw_queued_strings. */
void run_frame_start_game(void)
{
	game->system_mode = SYSTEM_MODE_GAME;
	game->game_mode = GAME_MODE_START_GAME;
	game->system_mode_step = 0u;
	game->game_in_progress = true;
	run_system_mode_frame();
}

/* A scene of the attract mode starts afresh: the stage frame's set-ups of the scenes before it are
   forgotten. */
static void clear_attract_init_flags(void)
{
	game->stage_init_flags &= ~(INIT_MESSAGE_1_ERASED | INIT_MESSAGE_2_ERASED | INIT_MESSAGE_3_ERASED);
}

/* The first frame of an attract screen */
static bool screen_starting(void)
{
	return game->system_mode_step == SCREEN_STEP_SET_UP || game->system_mode_step == SCREEN_STEP_SET_UP_2;
}

/* The title: once, the display off for 2 frames, screen mode 0, the text layer and the
   objects cleared, the title's state reset and current_screen 3; then every frame the (C) SEGA 1992 line
   and run_title_screen, until title_done sends it on to the next attract screen. */
void attract_title(void)
{
	if (screen_starting())
	{
		game->display_off_frames = 2u;
		video_display_off();
		set_screen_mode(0u);
		video_text_clear();
		reset_objects();
		game->sega_logo_step = 0u;
		game->title_scene_built = 0u;
		game->scroll_skip_open = 0u;
		game->current_screen = SYSTEM_MODE_TITLE;
		game->system_mode_step++;
		clear_attract_init_flags();
	}
	draw_text(title_copyright_text);
	run_title_screen();
	if (game->title_done != 0u)
		advance_attract_screen();
}

/* The ranking: once, screen mode 0, the text layer, page 0 and the objects cleared,
   start_ranking_display and current_screen 2; the next attract screen once ranking_done is set. */
void attract_ranking(void)
{
	if (screen_starting())
	{
		set_screen_mode(0u);
		video_text_clear();
		clear_first_page_and_scrolls();
		reset_objects();
		game->ranking_done = 0u;
		start_ranking_display();
		game->current_screen = SYSTEM_MODE_RANKING;
		game->system_mode_step++;
		clear_attract_init_flags();
	}
	if (game->ranking_done != 0u)
		advance_attract_screen();
}

/* A frame of a demo: set up once (the game from its start on the recorded inputs, for 576 frames),
   then the game runs until attract_timer reaches 0, and the next attract screen follows. */
static void run_attract_demo(uint8_t screen, const struct attract_demo *demo)
{
	if (screen_starting())
	{
		game->system_mode_step++;
		game->current_screen = screen;
		clear_attract_init_flags();
		game->game_mode = GAME_MODE_START_GAME;
		game->attract_timer = -576;
		game->demo = demo;
		game->demo_input = demo->inputs;
	}
	if (game->attract_timer == 0)
		advance_attract_screen();
	else
		run_game_mode();
}

/* The first demo: current_screen 4, demo_input at attract_demo_1_recording
   (run_attract_demo). */
void attract_demo_1(void)
{
	run_attract_demo(SYSTEM_MODE_DEMO_1, attract_demo_1_recording);
}

/* The second demo: as attract_demo_1, with current_screen 5 and attract_demo_2_recording. */
void attract_demo_2(void)
{
	run_attract_demo(SYSTEM_MODE_DEMO_2, attract_demo_2_recording);
}

/* Moves the attract mode to its next screen: attract_step + 1 (wrapping after 8), system_mode =
   attract_sequence[attract_step], system_mode_step 0. */
void advance_attract_screen(void)
{
	uint32_t next_step = 0;

	game->system_mode_step = 0u;
	next_step = (game->attract_step + 1u) & 7u;
	game->system_mode = attract_sequence[next_step];
	game->attract_step = next_step;
}

/* Sets the machine up, at power-on and after test mode: the game's variables cleared, the
   controls' ports, the frame and system state, sound, settings and bookkeeping, mixer, palettes,
   sprites, font, the picture's settings and objects, three read_controls,
   check_moving_seat_dip and init_game_settings. */
void init_system(void)
{
	clear_game_state();
	init_io_ports();
	game->frames_to_wait = 0;
	game->frames_per_wait = 0u;
	game->debug_pause = 0u;
	game->test_mode = false;
	game->vblank_copies_pending = 0u;
	game->sprite_list_ready = false;
	game->game_in_progress = false;
	game->vblank_copy_count = 0u;
	game->attract_step = 0u;
	game->stage_init_flags = 0u;
	game->random_position = 0u;
	init_sound();
	load_settings();
	load_bookkeeping();
	apply_settings();
	init_mixer();
	load_default_palettes();
	init_sprites();
	load_text_font();
	init_video_settings();
	reset_objects();
	read_controls();
	read_controls();
	read_controls();
	check_moving_seat_dip();
	init_game_settings();
}

/* The mixer's blends in the state, from mixer_text_blend on, which vblank_start sends out */
static struct video_blending *mixer_blending(void)
{
	return &game->blending;
}

/* Loads the mixer: the layers' default mixing, and the blending of it into mixer_text_blend and the ones
   after it, which vblank_start copies out every frame. */
void init_mixer(void)
{
	const struct video_mixing_table *table = mixer_defaults;

	video_mixing_defaults(table);
	memcpy(mixer_blending(), &table->blending, sizeof table->blending);
}

/* Sets the cabinet's outputs and the display up, and turns every lamp on. */
void init_io_ports(void)
{
	platform_outputs_set(OUTPUTS_AT_POWER_ON);
	video_tile_bank_external(0u);
	video_display_reset();
	platform_outputs_set(OUTPUTS_AT_POWER_ON);
	video_tile_bank_external(0u);
	platform_lamps_set(LAMPS_ALL);
}

/* Zeroes the game's variables, keeping
   system_mode and system_mode_step. */
void clear_game_state(void)
{
	const uint8_t system_mode = game->system_mode, system_mode_step = game->system_mode_step;

	memset(&game->type_spawn_cursor, 0, sizeof *game - offsetof(struct game, type_spawn_cursor));
	game->system_mode = system_mode;
	game->system_mode_step = system_mode_step;
}

/* The game's settings at init_system: cabinet_config from setting_cabinet_config, game_in_progress,
   demo_prompt_shown and joining_closed 0, the ranking loaded (load_ranking) and the stages'
   order copied. */
void init_game_settings(void)
{
	game->cabinet_config = game->setting_cabinet_config;
	game->game_in_progress = false;
	game->demo_prompt_shown = 0u;
	game->joining_closed = false;
	load_ranking();
}

/* Sets frames_to_wait = frames_per_wait, then wait_for_frame; frames_per_wait is 0 (only the unused
   init_sprites_swapping_every_frame sets 1), so it waits one frame. */
void wait_for_frames(void)
{
	game->frames_to_wait = game->frames_per_wait;
	wait_for_frame();
}

/* Waits for the next frame: sets sprite_list_ready, polls until vblank_end has counted frames_to_wait
   below 0, reloads it from frames_per_wait, points the sprite list at the back buffer,
   attract_timer + 1, and reads the controls (read_controls). */
void wait_for_frame(void)
{
	game->sprite_list_ready = true;
	platform_wait_frame(&game->frames_to_wait);
	game->frames_to_wait = game->frames_per_wait;
	game->sprite_buffer_flip &= SPRITE_FLIP_KEPT;
	game->sprite_list_start = game->sprite_back_buffer;
	game->attract_timer++;
	read_controls();
}

/* the three trackballs' x and y, in turn */
static int16_t *trackball_axis(uint32_t axis)
{
	struct trackball_motion *trackball = &game->trackballs[axis / 2u];

	return axis % 2u == 0u ? &trackball->x : &trackball->y;
}

/* Reads the controls: ports B, A, F, E together (B on top) through play_demo_buttons into input_ports
   and input_ports_active, inputs_pressed and inputs_released from the change (active low); the six
   trackball counts into trackballs (one beyond +-96 keeps the last), the counters
   cleared, x negated; play_demo_trackballs. */
void read_controls(void)
{
	uint32_t inputs = 0u, previous = 0u;
	int8_t moved[TRACKBALL_AXES];
	uint32_t axis = 0u;

	inputs = platform_buttons(PLATFORM_PORT_B);
	inputs = (inputs << 8) | platform_buttons(PLATFORM_PORT_A);
	inputs = (inputs << 8) | platform_buttons(PLATFORM_PORT_F);
	inputs = (inputs << 8) | platform_buttons(PLATFORM_PORT_E);
	inputs = play_demo_buttons(inputs);
	previous = game->input_ports;
	game->input_ports = inputs;
	game->input_ports_active = ~inputs;
	game->inputs_pressed = previous & ~inputs;
	game->inputs_released = ~previous & inputs;
	platform_input_read(moved);
	for (axis = 0u; axis < TRACKBALL_AXES; axis++)
	{
		if (moved[axis] <= TRACKBALL_FASTEST && moved[axis] >= -TRACKBALL_FASTEST)
			*trackball_axis(axis) = moved[axis];
	}
	for (axis = 0u; axis < 3u; axis++)
		game->trackballs[axis].x = -game->trackballs[axis].x;
	play_demo_trackballs();
}

/* A demo is being played: current_screen 4 or 5, running_game_mode 3, no game in progress, no test
   mode. */
static bool demo_playing(void)
{
	return !game->game_in_progress && !game->test_mode && (game->current_screen == SYSTEM_MODE_DEMO_1 || game->current_screen == SYSTEM_MODE_DEMO_2) && game->running_game_mode == GAME_MODE_PLAY;
}

/* In a demo: puts the 3 low bits of the byte at demo_input into bits 25-27 of inputs, the demo players'
   buttons, and moves demo_input on by one. Returns inputs. */
uint32_t play_demo_buttons(uint32_t inputs)
{
	if (demo_playing())
	{
		inputs = (inputs & ~DEMO_BUTTONS) | (*game->demo_input & 7u) << DEMO_BUTTONS_SHIFT;
		game->demo_input++;
	}
	return inputs;
}

/* In a demo: the next 6 signed bytes at demo_input become the trackballs' motion, and
   demo_input moves past them. */
void play_demo_trackballs(void)
{
	uint32_t axis = 0u;

	if (!demo_playing())
		return;
	for (axis = 0u; axis < TRACKBALL_AXES; axis++)
		*trackball_axis(axis) = *game->demo_input++;
}

/* Unused: a debug pause on start 3 (inputs_pressed bit 7): debug_pause + 1 (no vblank_hook), then frames
   go by (wait_for_frame, attract_timer held still) until start 3 is pressed again; debug_pause - 1. */
void pause_on_start_3(void)
{
	if ((game->inputs_pressed & INPUT_3P_START) == 0u)
		return;
	game->debug_pause++;
	do
	{
		game->attract_timer--;
		wait_for_frame();
	} while ((game->inputs_pressed & INPUT_3P_START) == 0u);
	game->debug_pause--;
}

/* Splits a frame count (frames_high:frames, a bookkeeping time) into days, hours,
   minutes and seconds, each from the last remainder: the first three
   divisors take 59.64 frames a second, the last 60. */
void split_frame_count(uint32_t frames, uint32_t frames_high, uint32_t *seconds, uint32_t *minutes, uint32_t *hours, uint32_t *days)
{
	const uint64_t total = (uint64_t)frames_high << 32 | frames;    /* cut: the high half goes over the low one's 32 bits */
	uint32_t rest = total % FRAMES_PER_DAY;

	*days = total / FRAMES_PER_DAY;
	*hours = rest / FRAMES_PER_HOUR;
	rest %= FRAMES_PER_HOUR;
	*minutes = rest / FRAMES_PER_MINUTE;
	rest %= FRAMES_PER_MINUTE;
	*seconds = rest / FRAMES_PER_SECOND;
}

/* The warning screen after power-on: step 0 sets attract_timer -600, turns the display
   off for 3 frames, loads the font, the picture's settings and sprites, screen mode 1 (wide),
   init_sound, and prints warning_screen_text; step 1 waits for attract_timer (wait_attract_timer); step
   2 goes on to the next attract screen. */
void attract_warning(void)
{
	switch (game->system_mode_step)
	{
	case WARNING_SET_UP:
	case WARNING_SET_UP_2:
		game->attract_timer = -600;
		game->system_mode_step++;
		game->display_off_frames = 3u;
		video_display_off();
		load_text_font();
		init_video_settings();
		init_sprites();
		set_screen_mode(1u);
		init_sound();
		draw_text_list(warning_screen_text);
		game->sound_allowed_byte = 0u;
		game->current_screen = SYSTEM_MODE_WARNING;
		break;
	case WARNING_WAIT:
		wait_attract_timer();
		break;
	case WARNING_DONE:
		advance_attract_screen();
		break;
	}
}

/* The idle mode, which attract_sequence never holds: only clears system_mode_step. */
void system_mode_idle(void)
{
	game->system_mode_step = 0u;
}

/* The wait mode, and step 1 of attract_warning: once attract_timer reaches 0, system_mode_step + 1 and
   frame_counter 0. */
void wait_attract_timer(void)
{
	if (game->attract_timer == 0)
	{
		game->system_mode_step++;
		game->frame_counter = 0u;
	}
}

/* Counts display_off_frames down; at 0 the display goes back on, and the count rests. */
static void count_display_off(void)
{
	if (game->display_off_frames == DISPLAY_OFF_DONE)
		return;
	game->display_off_frames--;
	if (game->display_off_frames == 0u)
	{
		video_display_on();
		game->display_off_frames = DISPLAY_OFF_DONE;
	}
}

/* The frame's start: the layers' mixing sent out, the pending vblank copies, vblank_start_hook, a sound
   command (send_sound_command); outside test mode count_frames_and_check_test_switch and, unless
   free_play, update_coins; then count_display_off. */
void vblank_start(void)
{
	video_blending_send(mixer_blending());
	if (game->vblank_copies_pending != 0u)
		run_vblank_copies();
	game->vblank_start_hook();
	send_sound_command();
	if (!game->test_mode)
	{
		count_frames_and_check_test_switch();
		if (game->free_play == 0u)
			update_coins();
	}
	count_display_off();
}

/* The end of the frame's blanking: runs vblank_hook (the sprite buffer swap) unless debug_pause is set,
   counts frames_to_wait down for wait_for_frame. */
void vblank_end(void)
{
	if (game->debug_pause == 0u)
		game->vblank_hook();
	game->frames_to_wait--;
}

/* A state the game takes to be impossible: it only runs the vertical blank's copies. */
void impossible_state_trap(void)
{
	run_vblank_copies();
}

/* Runs the copies queued for the vertical blank: each of the vblank_copy_count entries of vblank_copy_queue
   (source, dest, colour count) copies its block to dest, and on after it as many times over as dest's top
   byte says; vblank_copy_count and vblank_copies_pending are cleared. */
void run_vblank_copies(void)
{
	const struct vblank_copy *copy = game->vblank_copy_queue;
	video_colour_place dest_end = {0};
	int16_t left = game->vblank_copy_count;

	game->vblank_copies_pending = 0u;
	game->vblank_copy_count = 0u;
	for (; left > 0; left--, copy++)
	{
		uint32_t dest = copy->dest;
		int repeats = (int8_t)(dest >> 24);    /* cut: the top byte is read signed: over 127 it is one copy */

		for (;;)
		{
			dest_end = video_program_colours(copy->source, video_colour_place_of(dest), copy->halfwords);
			if (repeats-- <= 1)
				break;
			dest = video_colour_number(dest_end);
		}
	}
}

/* Sends one queued sound a frame (vblank_start): the next id of sound_queue (32 entries) is looked up in
   sound_commands and its two bytes sent to the sound program. */
void send_sound_command(void)
{
	const uint32_t read_index = game->sound_queue_read;
	const struct sound_command_bytes *command = NULL;

	if (read_index == game->sound_queue_write)
		return;
	command = &sound_commands[game->sound_queue[read_index]];
	platform_sound_command(command->group, command->number);
	game->sound_queue_read = (read_index + 1u) % SOUND_QUEUE_RING;
}

/* Unused: ports F and E (service, test, coins, starts and the switches) together in
   service_inputs, the last one in service_inputs_previous, with service_inputs_pressed and
   service_inputs_released from the change (active low): as read_controls does. */
void read_service_inputs(void)
{
	const uint8_t port_f_bits = platform_buttons(PLATFORM_PORT_F);
	const uint8_t port_e_bits = platform_buttons(PLATFORM_PORT_E);
	const uint16_t inputs = (port_f_bits << 8) | port_e_bits;
	const uint16_t previous = game->service_inputs;

	game->service_inputs = inputs;
	game->service_inputs_previous = previous;
	game->service_inputs_pressed = previous & ~inputs;
	game->service_inputs_released = ~previous & inputs;
}

/* The power-on time into a copy of the bookkeeping. */
static void save_power_on_time(enum saved_copy copy)
{
	struct saved_bookkeeping record;

	platform_bookkeeping_load(copy, &record);
	record.power_on_time = game->power_on_time;
	record.power_on_time_high = game->power_on_time_high;
	platform_bookkeeping_store(copy, &record);
}

/* From vblank_start outside test mode: power_on_time + 1 (carrying into power_on_time_high), saved
   to the bookkeeping and its backup copy every 64 frames; game_frames + 1; test_mode set when the test
   switch or the cabinet's test button (INPUT_TEST_PICK) is pressed without service (INPUT_SERVICE). */
void count_frames_and_check_test_switch(void)
{
	const bool save_now = game->power_time_save_divider < POWER_SAVE_STEP;

	game->power_on_time++;
	if (game->power_on_time == 0u)
		game->power_on_time_high++;
	game->power_time_save_divider -= POWER_SAVE_STEP;
	if (save_now)
	{
		save_power_on_time(SAVED_BLOCK);
		update_bookkeeping_checksum();
		save_power_on_time(SAVED_BACKUP);
	}
	game->game_frames++;
	if ((game->inputs_pressed & INPUT_TEST_PICK) != 0u && (game->inputs_pressed & INPUT_SERVICE) == 0u)
		game->test_mode = true;
}

/* Reset: boot. */
void reset(void)
{
	boot();
}
