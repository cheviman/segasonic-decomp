/**
 *    Name:        arcade/test_mode.c
 *    Description: the test mode: the menu, the memory, input and sound tests, the CRT test, the game and coin assignments, the bookkeeping screen, the backup clear, the output test, the exit
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

/* test_screen: what run_test_mode runs */
enum test_screen
{
	SCREEN_MENU,
	SCREEN_CONTINUE_MODE,
	SCREEN_MEMORY,
	SCREEN_INPUTS,
	SCREEN_SOUND,
	SCREEN_CRT,
	SCREEN_GAME_ASSIGNMENTS,
	SCREEN_COIN_ASSIGNMENTS,
	SCREEN_BOOKKEEPING,
	SCREEN_BACKUP_CLEAR,
	SCREEN_OUTPUTS,
	SCREEN_EXIT,
	SCREEN_MENU_AGAIN,
};

/* test_cursor on the menu (item n opens test_screen n + 1) */
enum menu_item
{
	MENU_ITEM_OUTPUTS = 9,
	MENU_ITEM_EXIT = 10,
};

/* test_cursor on the first page of COIN ASSIGNMENTS; the last one is past the cursor's list */
enum coin_item
{
	COIN_ITEM_CHUTE_TYPE,
	COIN_ITEM_CREDITS_TO_START,
	COIN_ITEM_COIN_SETTING,
	COIN_ITEM_MANUAL,
	COIN_ITEM_EXIT,
	COIN_ITEM_PAST_LIST,
};

/* test_cursor on the manual coin setting's page; the last one is past the cursor's list */
enum manual_item
{
	MANUAL_ITEM_COINS_PER_CREDIT,
	MANUAL_ITEM_BONUS_ADDER,
	MANUAL_ITEM_CHUTE_1,
	MANUAL_ITEM_CHUTE_2,
	MANUAL_ITEM_EXIT,
	MANUAL_ITEM_PAST_LIST,
};

/* the colour sets of the input test's three trackball balls, one a player */
#define PALETTE_TEST_BALL_1P  0x130u
#define PALETTE_TEST_BALL_2P  0x140u
#define PALETTE_TEST_BALL_3P  0x150u

/* test_cursor on the GAME ASSIGNMENTS screen; the last one is past the cursor's list */
enum assignment_item
{
	ASSIGN_DIFFICULTY,
	ASSIGN_VITALITY,
	ASSIGN_ADVERTISE_SOUND,
	ASSIGN_MONITOR_FLIP,
	ASSIGN_CABINET_TYPE,
	ASSIGN_START_BUTTONS,
	ASSIGN_MOVING_SEAT,
	ASSIGN_EXIT,
	ASSIGN_SMALL_LARGE,
};

/* test_cursor on the BACKUP DATA CLEAR screen */
enum backup_clear_item
{
	BACKUP_CLEAR_YES,
	BACKUP_CLEAR_NO,
	BACKUP_CLEAR_YES_AGAIN,
};

/* test_screen_ready on the C.R.T. TEST */
enum crt_test_step
{
	CRT_TEST_START,
	CRT_TEST_DRAW_BARS,
	CRT_TEST_SHOW_BARS,
	CRT_TEST_DRAW_LINES,
	CRT_TEST_SHOW_LINES,
};


#define SOUND_TEST_LAST 140

/* the bitmap's background: colour 9 in both pixels of a word */
#define BACKGROUND_FILL       0x909u

/* a trackball of the input test has rolled all four ways */
#define ALL_QUADRANTS         15u

/* the input test's panel behind player 2's cursor */
#define PANEL_COLOR_2P        14u

/* the difficulty and vitality bars: their background and their filled part */
#define SETTING_BAR_BACK      23u
#define SETTING_BAR_FILL      73u

/* the text attribute of the coin assignments' numbers */
#define COIN_NUMBER_ATTRIBUTE VIDEO_TEXT_COLOUR(9u)

/* the last coin setting, from 0, with common and with individual chutes */
#define LAST_COIN_SETTING             25
#define LAST_COIN_SETTING_INDIVIDUAL  14

/* shortest_game before any game has ended */
#define NO_SHORTEST_GAME      UINT32_MAX

/* Draws the list of texts at place. */
static void show_text(const void *place)
{
	draw_text_list(place);
}

/* Back to the TEST MODE menu, the cursor on the item the screen was opened from. */
static void return_to_test_menu(void)
{
	game->test_cursor = game->test_menu_item;
	game->test_screen = SCREEN_MENU;
	game->test_screen_ready = 1u;
	draw_test_menu();
}

/* Back to the TEST MODE menu, the cursor on EXIT. */
static void return_to_menu_at_exit(void)
{
	game->test_cursor = MENU_ITEM_EXIT;
	game->test_screen = SCREEN_MENU;
	game->test_screen_ready = 1u;
	draw_test_menu();
}

/* The screen after this one, from its first frame. */
static void next_test_screen(void)
{
	game->test_screen++;
	game->test_screen_ready = 0u;
}

/* A screen is done: in continue mode on to the next test, else back to the menu. */
static void leave_test_screen(void)
{
	if (game->test_continue_mode != 0u)
		next_test_screen();
	else
		return_to_test_menu();
}

/* No colour offset, neither of the two: the picture with its own colours. */
static void clear_color_offsets(void)
{
	set_colour_offsets(0);
	set_second_colour_offsets(0);
}

/* The bitmap layer in 8 bpp, all of it colour 9. */
static void fill_bitmap_background(void)
{
	video_mode_set(VIDEO_MODE_BITMAP_8BPP);
	video_pages_fill(0u, 112u, BACKGROUND_FILL);
}

/* fill_rect, the rectangle mirrored about the screen's centre on a flipped screen. */
static void fill_test_rect(uint32_t left, uint32_t top, uint32_t right, uint32_t bottom, uint8_t color)
{
	if (video_mode(VIDEO_MODE_FLIP) != 0u)
		fill_rect(320u - left, 224u - top, 320u - right, 224u - bottom, color);
	else
		fill_rect(left, top, right, bottom, color);
}

/* test_cursor's column and row in positions, the cursor going back to 0 past the list's end (a negative
   column). */
static void place_test_cursor(const struct text_cell_position *positions)
{
	while (positions[game->test_cursor].column < 0)
		game->test_cursor = 0u;
	game->test_cursor_column = positions[game->test_cursor].column;
	game->test_cursor_row = positions[game->test_cursor].row;
}

/* Enters the test mode: display off, show_eeprom_write_count when service is held, palettes, the
   picture's settings, sprites, init_sound and every player stopped, objects reset, text and bitmap layers cleared (8 bpp, colour 9), the moving
   seat's outputs and colour offsets off, test_mode on, on the menu; then the first run_test_mode. */
void start_test_mode(void)
{
	video_display_off();
	game->show_eeprom_write_count = 0u;
	if ((game->input_ports_active & INPUT_TEST_MOVE) != 0u)
		game->show_eeprom_write_count = 1u;
	game->display_off_frames = 20u;
	load_default_palettes();
	init_video_settings();
	init_sprites();
	init_sound();
	platform_outputs_set(platform_outputs() & ~SEAT_OUTPUT_2);
	queue_sound(SOUND_STOP_ALL);
	wait_for_frames();
	reset_objects();
	clear_sprite_buckets();
	set_screen_mode(0u);
	video_text_clear();
	clear_bitmap_layer(0u);
	video_planes_set_hidden(VIDEO_PLANE_0 | VIDEO_PLANE_1 | VIDEO_PLANE_2 | VIDEO_PLANE_3);
	set_bitmap_scroll(0u, 1u);
	game->test_mode = true;
	game->test_screen = SCREEN_MENU;
	game->test_cursor = 0u;
	game->test_continue_mode = 0u;
	game->test_screen_ready = 0u;
	platform_outputs_set(platform_outputs() & ~(SEAT_OUTPUT_1 | SEAT_OUTPUT_2));
	clear_color_offsets();
	game->backup_clear_timer = 0u;
	video_plane_mixing(VIDEO_PLANE_BITMAP, VIDEO_MIXING(1u, 2u, 0u));
	fill_bitmap_background();
	run_test_mode();
}

/* One frame of the test mode: the screen test_screen names. */
void run_test_mode(void)
{
	switch (game->test_screen)
	{
	case SCREEN_MENU:
	case SCREEN_MENU_AGAIN:
		test_menu();
		break;
	case SCREEN_CONTINUE_MODE:
		toggle_test_continue_mode();
		break;
	case SCREEN_MEMORY:
		test_memory();
		break;
	case SCREEN_INPUTS:
		test_inputs();
		break;
	case SCREEN_SOUND:
		test_sound();
		break;
	case SCREEN_CRT:
		test_crt();
		break;
	case SCREEN_GAME_ASSIGNMENTS:
		test_game_assignments();
		break;
	case SCREEN_COIN_ASSIGNMENTS:
		test_coin_assignments();
		break;
	case SCREEN_BOOKKEEPING:
		test_bookkeeping();
		break;
	case SCREEN_BACKUP_CLEAR:
		test_backup_clear();
		break;
	case SCREEN_OUTPUTS:
		test_outputs();
		break;
	case SCREEN_EXIT:
		exit_test_mode();
		break;
	}
}

/* The TEST MODE menu: drawn on its first frame with the cursor on EXIT; the move switch takes the cursor
   down the items, wrapping, past OUTPUT TEST without a moving seat; the pick switch opens the item. */
void test_menu(void)
{
	erase_test_cursor(test_menu_cursor_positions);
	if (game->test_screen_ready == 0u)
	{
		game->test_screen_ready++;
		video_text_clear();
		game->test_cursor = MENU_ITEM_EXIT;
		draw_test_menu();
		return;
	}
	if ((game->inputs_pressed & INPUT_TEST_MOVE) != 0u)
	{
		game->test_cursor++;
		if (platform_saved_moving_seat() == 0u && game->test_cursor == MENU_ITEM_OUTPUTS)
			game->test_cursor++;
	}
	place_test_cursor(test_menu_cursor_positions);
	blink_test_cursor();
	if ((game->inputs_pressed & INPUT_TEST_PICK) != 0u)
	{
		game->test_screen = game->test_cursor + 1u;
		game->test_menu_item = game->test_cursor;
		game->test_screen_ready = 0u;
	}
}

/* Prints the TEST MODE menu on a cleared text layer, its OUTPUT TEST line only with a moving seat, and
   the EEPROM's write count (decimal, at 31,26) when show_eeprom_write_count is set. */
void draw_test_menu(void)
{
	game->test_cursor_positions = test_menu_cursor_positions;
	video_text_clear();
	if (game->show_eeprom_write_count != 0u)
		draw_hex_8(to_bcd((uint16_t)game->eeprom_write_count), video_text_cell(31, 26));    /* cut: the count's low 16 bits are shown */
	show_text(test_menu_text);
	if (platform_saved_moving_seat() != 0u)
		show_text(test_menu_output_test_text);
}

/* The menu's first item: switches between INDIVIDUAL MODE and CONTINUE MODE, printing which, and is back
   on the menu at once. In continue mode each test goes on to the next instead of the menu. */
void toggle_test_continue_mode(void)
{
	game->test_continue_mode = ~game->test_continue_mode;
	show_text(game->test_continue_mode != 0u ? continue_mode_text : individual_mode_text);
	game->test_screen = SCREEN_MENU;
	game->test_screen_ready = 1u;
}

/* MEMORY TEST, all on its first frame: the picture and the sound set up again, and the 19 chips listed. There is
   no board under the game whose memory could fail: every one is good. */
void test_memory(void)
{
	if (game->test_screen_ready == 0u)
	{
		uint32_t test = 0;

		game->test_screen_ready++;
		video_text_clear();
		show_text(memory_test_text);
		show_text(memory_test_dashes_text);
		game->show_eeprom_write_count = 0u;
		platform_sound_hold(1u);
		video_display_off();
		game->display_off_frames = 120u;
		load_default_palettes();
		load_text_font();
		init_video_settings();
		reset_objects();
		init_sound();
		init_sprites();
		clear_sprite_buckets();
		set_screen_mode(0u);
		video_text_clear();
		clear_bitmap_layer(0u);
		video_planes_set_hidden(VIDEO_PLANE_0 | VIDEO_PLANE_1 | VIDEO_PLANE_2 | VIDEO_PLANE_3);
		set_bitmap_scroll(0u, 1u);
		fill_bitmap_background();
		clear_color_offsets();
		show_text(memory_test_text);
		show_text(memory_test_done_text);
		show_text(memory_test_dashes_text);
		for (test = 0; test < 19u; test++)
			show_text(memory_test_good_texts[test]);
	}
	if ((game->inputs_pressed & INPUT_TEST_PICK) != 0u)
		leave_test_screen();
}

/* One of the input test's cursors, at its panel's middle */
static void set_up_test_cursor(struct object *cursor, int16_t y, uint16_t palette)
{
	cursor->screen_x = 236;
	cursor->screen_y = y;
	cursor->sprite_frame = PICTURE_SONIC_ATTACK_JUMP_SPIN_BALL;
	cursor->sprite_palette = palette;
	cursor->sprite_scale = SCALE_FULL / 2;
	cursor->sprite_layer = 0u;
	cursor->sprite_flags = 0u;
}

/* The INPUT TEST's first frame: its texts, a panel a player on the bitmap layer (the third for 3 players)
   and the three cursors. */
static void start_input_test(void)
{
	struct object *cursor = game->input_test_cursors;
	struct object *sprite_block = NULL;

	game->test_screen_ready = 1u;
	game->input_test_switch_pressed = 0u;
	game->input_test_switch_released = 0u;
	video_text_clear();
	video_plane_mixing(VIDEO_PLANE_BITMAP, VIDEO_MIXING(1u, 2u, 0u));
	show_text(input_test_text);
	if (game->setting_cabinet_type != 0u)
		show_text(input_test_text_3p);
	show_text(input_test_chute_2_text);
	if (game->setting_coin_chute_type != 0u && game->setting_cabinet_type != 0u)
		show_text(input_test_chute_3_text);
	if (game->setting_no_start_buttons != 0u)
		show_text(input_test_start_erase_text);
	fill_test_rect(160u, 48u, 312u, 96u, 2u);
	fill_test_rect(160u, 104u, 312u, 152u, PANEL_COLOR_2P);
	if (game->setting_cabinet_type != 0u)
		fill_test_rect(160u, 160u, 312u, 208u, 6u);
	sprite_block = allocate_piece();
	game->screen_sprite_block = sprite_block;
	set_up_test_cursor(&cursor[0], 72, PALETTE_TEST_BALL_1P);
	set_up_test_cursor(&cursor[1], 128, PALETTE_TEST_BALL_2P);
	set_up_test_cursor(&cursor[2], 184, PALETTE_TEST_BALL_3P);
	game->trackball_1_quadrants = 0u;
	game->trackball_2_quadrants = 0u;
	game->trackball_3_quadrants = 0u;
}

/* Every switch's ON or OFF text, by input_ports_active. */
static void show_input_switches(void)
{
	uint32_t switches = 0, i = 0;
	const uint8_t *const *on_texts = NULL, *const *off_texts = NULL;
	const uint8_t *input_bits = NULL;

	if (game->setting_no_start_buttons != 0u)
	{
		switches = 6u;
		input_bits = input_test_bits_no_start_2p;
		on_texts = input_test_on_texts_no_start_2p;
		off_texts = input_test_off_texts_no_start_2p;
		if (game->setting_cabinet_type != 0u)
		{
			switches = 7u;
			input_bits = input_test_bits_no_start_3p;
			on_texts = input_test_on_texts_no_start_3p;
			off_texts = input_test_off_texts_no_start_3p;
		}
	}
	else
	{
		switches = 8u;
		input_bits = input_test_bits_2p;
		on_texts = input_test_on_texts_2p;
		off_texts = input_test_off_texts_2p;
		if (game->setting_cabinet_type != 0u)
		{
			switches = 10u;
			input_bits = input_test_bits_3p;
			on_texts = input_test_on_texts_3p;
			off_texts = input_test_off_texts_3p;
		}
	}
	for (i = switches; i-- > 0u;)
	{
		const uint8_t *const *texts = (game->input_ports_active & (1u << input_bits[i])) != 0u ? on_texts : off_texts;

		show_text(texts[i]);
	}
	show_text((game->input_ports_active & INPUT_COIN_1) != 0u ? input_test_coin_1_on_text : input_test_coin_1_off_text);
	show_text((game->input_ports_active & INPUT_COIN_2) != 0u ? input_test_coin_2_on_text : input_test_coin_2_off_text);
	if (game->setting_cabinet_type != 0u && game->setting_coin_chute_type != 0u)
		show_text((game->input_ports_active & INPUT_COIN_3) != 0u ? input_test_coin_3_on_text : input_test_coin_3_off_text);
}

/* Leaves the INPUT TEST once test is let go after being pressed; a test held from the menu counts only
   after it was let go. */
static void check_input_test_exit(void)
{
	if ((game->input_ports_active & INPUT_TEST_PICK) != 0u && game->input_test_switch_released == 0u)
		return;
	game->input_test_switch_released = 1u;
	if ((game->input_ports_active & INPUT_TEST_PICK) != 0u)
		game->input_test_switch_pressed = 1u;
	else if (game->input_test_switch_pressed != 0u)
	{
		free_piece(game->screen_sprite_block);
		init_sprites();
		fill_bitmap_background();
		leave_test_screen();
	}
}

/* INPUT TEST: set up on its first frame; then every frame each switch shows ON or OFF and the trackballs
   move the cursors. Test, pressed and released, leaves. */
void test_inputs(void)
{
	if (game->test_screen_ready == 0u)
	{
		start_input_test();
		return;
	}
	show_input_switches();
	move_input_test_cursors();
	check_input_test_exit();
}

/* Notes which way a trackball rolled and moves its cursor by a quarter of the movement */
static void move_test_cursor(struct object *cursor, const struct trackball_motion *motion, uint8_t *quadrants)
{
	*quadrants |= get_trackball_quadrant(motion->x, motion->y);
	cursor->screen_x += motion->x >> 2;
	cursor->screen_y += motion->y >> 2;
}

/* Queues and draws the input test's cursors (the third for 3 players), prints GOOD for each trackball that
   has moved all four ways, then moves each cursor by its trackball / 4, within x 165-306 and its panel's
   rows. */
void move_input_test_cursors(void)
{
	const int16_t *bottom_limits = input_test_cursor_bottom_limits;
	const int16_t *top_limits = input_test_cursor_top_limits;
	struct object *cursor = game->input_test_cursors;
	uint32_t n = 0;

	for (n = 0; n < 2; n++)
	{
		queue_sprite_in_layer(&cursor[n]);
	}
	if (game->trackball_1_quadrants == ALL_QUADRANTS)
		show_text(input_test_trackball_1_good_text);
	if (game->trackball_2_quadrants == ALL_QUADRANTS)
		show_text(input_test_trackball_2_good_text);
	if (game->setting_cabinet_type != 0u)
	{
		queue_sprite_in_layer(&cursor[2]);
		if (game->trackball_3_quadrants == ALL_QUADRANTS)
			show_text(input_test_trackball_3_good_text);
	}
	draw_queued_strings(build_sprite_list());
	move_test_cursor(&cursor[0], &game->trackballs[0], &game->trackball_1_quadrants);
	move_test_cursor(&cursor[1], &game->trackballs[1], &game->trackball_2_quadrants);
	move_test_cursor(&cursor[2], &game->trackballs[2], &game->trackball_3_quadrants);
	for (n = 0; n < 3; n++)
	{
		if (cursor[n].screen_x <= 165)
			cursor[n].screen_x = 165;
		if (cursor[n].screen_x >= 306)
			cursor[n].screen_x = 306;
		/* the limits' entries run backwards, from 3 */
		if (bottom_limits[3u - n] <= cursor[n].screen_y)
			cursor[n].screen_y = bottom_limits[3u - n];
		if (cursor[n].screen_y <= top_limits[3u - n])
			cursor[n].screen_y = top_limits[3u - n];
	}
}

/* The direction bit of a trackball move: 1 (dx and dy not negative), 2 (dy negative), 4 (dx negative)
   or 8 (both negative); a trackball at rest counts as 1. */
uint8_t get_trackball_quadrant(int8_t dx, int8_t dy)
{
	if (dx < 0)
		return dy < 0 ? 8u : 4u;
	return dy < 0 ? 2u : 1u;
}

/* Prints sound_test_number in decimal at 20,12. */
static void draw_sound_test_number(void)
{
	draw_test_hex_4(to_bcd(game->sound_test_number), video_text_cell(20, 12));
}

/* SOUND TEST: sound_test_number shown at 20,12; service steps it 0-140 (wrapping) and plays it after
   stopping the players and the voices (number 0: nothing more); test stops the players and leaves. */
void test_sound(void)
{
	uint8_t sound_id = 0;

	if (game->test_screen_ready == 0u)
	{
		video_text_clear();
		game->sound_test_number = 0u;
		show_text(sound_test_text);
		game->test_screen_ready++;
		queue_sound(SOUND_STOP_ALL);
		draw_sound_test_number();
		return;
	}
	if ((game->inputs_pressed & INPUT_TEST_PICK) != 0u)
	{
		queue_sound(SOUND_STOP_ALL);
		leave_test_screen();
		return;
	}
	if ((game->inputs_pressed & INPUT_TEST_MOVE) == 0u)
		return;
	game->sound_test_number++;
	queue_sound(SOUND_STOP_ALL);
	queue_sound(SOUND_STOP_VOICES);
	wrap_sound_test_number();
	sound_id = game->sound_test_number;
	if (sound_id == 0u)
	{
		queue_sound(SOUND_STOP_ALL);
		sound_id = SOUND_STOP_VOICES;
	}
	queue_sound(sound_id);
	draw_sound_test_number();
}

/* sound_test_number past SOUND_TEST_LAST goes back to 0. */
void wrap_sound_test_number(void)
{
	if (game->sound_test_number > SOUND_TEST_LAST)
		game->sound_test_number = 0u;
}

/* Unused: sound_test_number past SOUND_TEST_LAST (where stepping down from 0 lands too) becomes
   SOUND_TEST_LAST, the downward twin of wrap_sound_test_number; test_sound only steps up. */
void wrap_sound_test_number_down(void)
{
	if (game->sound_test_number > SOUND_TEST_LAST)
		game->sound_test_number = SOUND_TEST_LAST;
}

/* Four rows of 32 colour bars, 8 pixels wide and 32 high. */
static void draw_crt_color_bars(void)
{
	const struct crt_test_color_bar_row *bar_row = crt_test_color_bars;
	uint32_t row = 0, bar = 0;

	for (row = 0; row < 4u; row++, bar_row++)
	{
		game->crt_test_x = bar_row->x;
		game->crt_test_y = bar_row->y;
		game->crt_test_color = bar_row->first_color;
		for (bar = 0; bar < 32u; bar++)
		{
			const uint32_t left = game->crt_test_x, top = game->crt_test_y;

			fill_test_rect(left, top, left + 7u, top + 31u, game->crt_test_color);
			game->crt_test_x += 8u;
			game->crt_test_color++;
		}
	}
}

/* the border's and the crosshatch's colour */
#define CRT_GRID_COLOR 0x7Eu

/* The border (crt_test_border_lines) and a crosshatch of lines every 8 pixels. */
static void draw_crt_grid(void)
{
	const struct crt_test_line *line = crt_test_border_lines;
	uint32_t lines_left = 0;

	for (lines_left = 4u; lines_left != 0u; lines_left--, line++)
		draw_line(line->end_x, line->end_y, line->start_x, line->start_y, CRT_GRID_COLOR);
	game->crt_test_x = 0u;
	game->crt_test_y = 0u;
	for (lines_left = 28u; lines_left != 0u; lines_left--)
	{
		draw_line(319u, game->crt_test_x, 0u, game->crt_test_x, CRT_GRID_COLOR);
		game->crt_test_x += 8u;
	}
	for (lines_left = 40u; lines_left != 0u; lines_left--)
	{
		draw_line(game->crt_test_y, 223u, game->crt_test_y, 0u, CRT_GRID_COLOR);
		game->crt_test_y += 8u;
	}
}

/* C.R.T. TEST: page 1/2 is four rows of colour bars on the bitmap layer; the pick switch shows 2/2, a
   border and a crosshatch; pressed again it fills the bitmap with colour 9 and leaves. */
void test_crt(void)
{
	if (game->test_screen_ready == CRT_TEST_START)
	{
		game->test_screen_ready = CRT_TEST_DRAW_BARS;
		video_text_clear();
		show_text(crt_test_1_text);
	}
	switch (game->test_screen_ready)
	{
	case CRT_TEST_DRAW_BARS:
		draw_crt_color_bars();
		game->test_screen_ready++;
		break;
	case CRT_TEST_SHOW_BARS:
		if ((game->inputs_pressed & INPUT_TEST_PICK) != 0u)
		{
			video_text_clear();
			game->test_screen_ready++;
		}
		break;
	case CRT_TEST_DRAW_LINES:
		video_mode_set(VIDEO_MODE_BITMAP_8BPP);
		video_pages_fill(0u, 112u, 0u);
		show_text(crt_test_2_text);
		draw_crt_grid();
		game->test_screen_ready++;
		break;
	case CRT_TEST_SHOW_LINES:
		if ((game->inputs_pressed & INPUT_TEST_PICK) != 0u)
		{
			fill_bitmap_background();
			leave_test_screen();
		}
		break;
	}
}

/* Prints whether the sound of the attract mode is on. */
static void show_advertise_sound_setting(void)
{
	show_text(game->setting_advertise_sound != 0u ? advertise_sound_on_text : advertise_sound_off_text);
}

/* Prints whether the start buttons are in use. */
static void show_start_button_setting(void)
{
	show_text(game->setting_no_start_buttons != 0u ? start_button_no_use_text : start_button_use_text);
}

/* Prints whether the moving seat is in use. */
static void show_moving_seat_setting(void)
{
	show_text(game->setting_moving_seat != 0u ? moving_seat_use_text : moving_seat_no_use_text);
}

/* The GAME ASSIGNMENTS screen's first frame: every setting's text, the cursor on EXIT. */
static void show_game_assignments(void)
{
	game->test_settings_changed = 0u;
	game->test_screen_ready++;
	video_text_clear();
	show_text(game_assignments_text);
	game->test_cursor_positions = game_assignments_cursor_positions;
	game->test_cursor = ASSIGN_EXIT;
	draw_difficulty_setting();
	draw_vitality_setting();
	game->setting_advertise_sound &= 1u;
	show_advertise_sound_setting();
	show_text((game->setting_monitor_flip & 2u) != 0u ? monitor_flip_reverse_text
	                                                  : monitor_flip_normal_text);
	show_text(cabinet_type_texts[game->setting_cabinet_type & 1u]);
	game->setting_no_start_buttons &= 1u;
	show_start_button_setting();
	if ((game->setting_cabinet_type & 1u) != 0u && game->setting_moving_seat != 0u)
	{
		game->setting_moving_seat = 0u;
		game->test_settings_changed = 1u;
	}
	show_moving_seat_setting();
	if (platform_saved_moving_seat() == 0u)
		show_text(moving_seat_erase_text);
}

/* MONITOR FLIP changed: the screen set up again the other way round. */
static void flip_the_monitor(void)
{
	game->test_settings_changed = 1u;
	game->setting_monitor_flip += 2u;
	game->setting_monitor_flip &= 2u;
	show_text(game->setting_monitor_flip != 0u ? monitor_flip_reverse_text
	                                           : monitor_flip_normal_text);
	fill_bitmap_background();
	set_screen_mode(0u);
	draw_difficulty_setting();
	draw_vitality_setting();
}

/* CABINET TYPE changed: a 3-player cabinet has no moving seat. */
static void change_cabinet_type(void)
{
	game->test_settings_changed = 1u;
	game->setting_cabinet_type++;
	game->setting_cabinet_type &= 1u;
	show_text(cabinet_type_texts[game->setting_cabinet_type]);
	if (platform_saved_moving_seat() != 0u && game->setting_cabinet_type != 0u)
	{
		game->test_settings_changed = 1u;
		game->setting_moving_seat = 0u;
		show_moving_seat_setting();
	}
}

/* Test on the GAME ASSIGNMENTS screen: changes the setting under the cursor; EXIT saves the EEPROM when a
   setting changed and leaves. */
static void change_game_assignment(void)
{
	switch (game->test_cursor)
	{
	case ASSIGN_DIFFICULTY:
		game->test_settings_changed = 1u;
		game->setting_difficulty++;
		draw_difficulty_setting();
		break;
	case ASSIGN_VITALITY:
		game->test_settings_changed = 1u;
		game->setting_initial_vitality++;
		draw_vitality_setting();
		break;
	case ASSIGN_ADVERTISE_SOUND:
		game->test_settings_changed = 1u;
		game->setting_advertise_sound++;
		game->setting_advertise_sound &= 1u;
		show_advertise_sound_setting();
		break;
	case ASSIGN_MONITOR_FLIP:
		flip_the_monitor();
		break;
	case ASSIGN_CABINET_TYPE:
		change_cabinet_type();
		break;
	case ASSIGN_START_BUTTONS:
		game->test_settings_changed = 1u;
		game->setting_no_start_buttons++;
		game->setting_no_start_buttons &= 1u;
		show_start_button_setting();
		break;
	case ASSIGN_MOVING_SEAT:
		if (game->setting_cabinet_type == 0u)
		{
			game->test_settings_changed = 1u;
			game->setting_moving_seat++;
			game->setting_moving_seat &= 1u;
			show_moving_seat_setting();
		}
		break;
	case ASSIGN_EXIT:
		game->setting_cabinet_config = game->setting_cabinet_type | (game->setting_coin_chute_type << 1);
		if (game->test_settings_changed != 0u)
			eeprom_save();
		fill_bitmap_background();
		leave_test_screen();
		break;
	case ASSIGN_SMALL_LARGE:
		game->test_settings_changed = 1u;
		game->setting_small_large++;
		game->setting_small_large &= 1u;
		show_text(small_large_texts[game->setting_small_large]);
		break;
	}
}

/* GAME ASSIGNMENTS: service moves the cursor (past MOVING SEAT without the moving seat), test changes
   difficulty, vitality, advertise sound, monitor flip, cabinet type (type 1 turns the moving seat off),
   start buttons or moving seat, or leaves. Item SMALL/LARGE is past the cursor list. */
void test_game_assignments(void)
{
	if (game->test_screen_ready == 0u)
		show_game_assignments();
	erase_test_cursor(game_assignments_cursor_positions);
	if ((game->inputs_pressed & INPUT_TEST_MOVE) != 0u)
	{
		game->test_cursor++;
		if (game->test_cursor == ASSIGN_MOVING_SEAT && platform_saved_moving_seat() == 0u)
			game->test_cursor++;
		set_test_cursor();
	}
	blink_test_cursor();
	if ((game->inputs_pressed & INPUT_TEST_PICK) != 0u)
		change_game_assignment();
}

/* A setting's bar, 8 rows from top: its background, then 32 pixels for each step of level and one more */
static void draw_setting_bar(uint32_t top, uint32_t level)
{
	fill_test_rect(120u, top, 248u, top + 8u, SETTING_BAR_BACK);
	fill_test_rect(120u, top, 120u + (level + 1u) * 32u, top + 8u, SETTING_BAR_FILL);
}

/* Draws setting_initial_vitality (0-3, back to 0 when out of range) as its vitality_setting_numbers
   value at text cell 25,9 and as a bar on the bitmap layer at rows 88-96; flipped on a flipped screen. */
void draw_vitality_setting(void)
{
	if (game->setting_initial_vitality > 3u)
		game->setting_initial_vitality = 0u;
	draw_test_hex_4(vitality_setting_numbers[game->setting_initial_vitality], video_text_cell(25, 9));
	draw_setting_bar(88u, game->setting_initial_vitality);
}

/* Draws setting_difficulty (0-3, back to 0 when out of range) as its number + 1 at text cell 27,5 and as
   a bar on the bitmap layer at rows 56-64; flipped on a flipped screen. */
void draw_difficulty_setting(void)
{
	if (game->setting_difficulty > 3u)
		game->setting_difficulty = 0u;
	draw_test_hex_2(game->setting_difficulty + 1u, video_text_cell(27, 5));
	draw_setting_bar(56u, game->setting_difficulty);
}

/* CHUTE TYPE: switches between common and individual chutes and goes back to the first coin setting,
   unless the setting is the manual one */
static void change_coin_chute_type(void)
{
	game->test_settings_changed = 1u;
	game->setting_coin_chute_type++;
	game->setting_coin_chute_type &= 1u;
	show_text(game->setting_coin_chute_type != 0u ? coin_chute_type_individual_text : coin_chute_type_common_text);
	if (game->setting_coin_number < 0)
	{
		show_text(coin_setting_erase_text);
		show_text(coin_chute_2_label_erase_text);
		show_text(coin_setting_number_manual_text);
		if (game->setting_coin_chute_type == 0u)
		{
			show_text(coin_setting_text_manual);
			show_text(coin_chute_labels_text);
		}
		else
			show_text(coin_setting_text_manual_individual);
		return;
	}
	show_text(coin_setting_erase_text);
	show_text(coin_chute_2_label_erase_text);
	draw_coin_setting_number(1u);
	if (game->setting_coin_chute_type == 0u)
	{
		show_text(coin_chute_labels_text);
		show_text(coin_setting_text_1);
		game->setting_coin_number = 0;
	}
	else
	{
		show_text(coin_setting_text_1_individual);
		game->setting_coin_number_individual = 0;
	}
	apply_coin_setting();
}

/* CREDITS TO START: 1 or 2 */
static void change_credits_to_start(void)
{
	game->test_settings_changed = 1u;
	game->setting_credits_to_start++;
	if (game->setting_credits_to_start == 3u)
		game->setting_credits_to_start = 1u;
	show_text(credits_to_start_texts[game->setting_credits_to_start / 2]);
}

/* MANUAL SETTING: goes to its page, on the wide screen */
static void open_coin_manual_page(void)
{
	game->test_settings_changed = 1u;
	game->coin_manual_page++;
	game->test_screen_ready = 0u;
	set_screen_mode(1u);
	video_mode_set(VIDEO_MODE_WIDE);
	test_coin_assignments_manual_page();
}

/* EXIT: saves the EEPROM when a setting changed and leaves */
static void leave_coin_assignments(void)
{
	game->setting_cabinet_config = game->setting_cabinet_type | (game->setting_coin_chute_type << 1);
	if (game->test_settings_changed != 0u)
		eeprom_save();
	leave_test_screen();
}

/* COIN ASSIGNMENTS: service moves the cursor, test acts on the item: chute type (COMMON/INDIVIDUAL;
   setting 1 again unless manual), credits to start (1 or 2), the next coin/credit setting
   (apply_coin_setting), MANUAL SETTING (test_coin_assignments_manual_page while coin_manual_page is set)
   or EXIT, saving the EEPROM if test_settings_changed. */
void test_coin_assignments(void)
{
	if (game->test_screen_ready == 0u)
	{
		game->test_screen_ready++;
		game->test_settings_changed = 0u;
		game->test_cursor = COIN_ITEM_EXIT;
		test_coin_assignments_draw_main_page();
		return;
	}
	if (game->coin_manual_page != 0u)
	{
		test_coin_assignments_manual_page();
		return;
	}
	erase_test_cursor(coin_assignments_cursor_positions);
	if ((INPUT_TEST_MOVE & game->inputs_pressed) != 0u)
	{
		game->test_cursor++;
		set_test_cursor();
	}
	blink_test_cursor();
	if ((INPUT_TEST_PICK & game->inputs_pressed) == 0u)
		return;
	switch (game->test_cursor)
	{
	case COIN_ITEM_CHUTE_TYPE:
	case COIN_ITEM_PAST_LIST:
		change_coin_chute_type();
		return;
	case COIN_ITEM_CREDITS_TO_START:
		change_credits_to_start();
		return;
	case COIN_ITEM_COIN_SETTING:
		game->setting_coin_number++;
		game->setting_coin_number_individual++;
		apply_coin_setting();
		return;
	case COIN_ITEM_MANUAL:
		open_coin_manual_page();
		return;
	case COIN_ITEM_EXIT:
		leave_coin_assignments();
		return;
	}
	unreachable();
}

/* Draws the COIN ASSIGNMENTS main page (coin_manual_page 0): clamps setting_coins_per_credit,
   setting_bonus_adder and the chute multipliers to 1-9 (an adder of 1 then becomes 0), then prints the
   chute type, the coin/credit setting and its number (MANUAL SETTING when setting_coin_number is
   negative) and the credits to start. */
void test_coin_assignments_draw_main_page(void)
{
	video_text_clear();
	game->coin_manual_page = 0u;
	game->test_cursor_positions = coin_assignments_cursor_positions;
	if (game->setting_coin_number < 0)
		game->setting_coin_number_individual = 0;
	clamp_coin_setting(&game->setting_coins_per_credit);
	clamp_coin_setting(&game->setting_bonus_adder);
	if (game->setting_bonus_adder == 1u)
		game->setting_bonus_adder = 0u;
	clamp_coin_setting(&game->setting_chute_1_multiplier);
	clamp_coin_setting(&game->setting_chute_2_multiplier);
	if (game->setting_coin_chute_type == 0u)
	{
		show_text(coin_chute_type_common_text);
		show_text(coin_assignments_common_text);
		if (game->setting_coin_number >= 0)
		{
			show_text(coin_setting_texts[game->setting_coin_number]);
			draw_coin_setting_number(game->setting_coin_number + 1);
		}
	}
	else
	{
		show_text(coin_chute_type_individual_text);
		show_text(coin_setting_texts_individual[game->setting_coin_number_individual]);
		show_text(coin_assignments_text);
		draw_coin_setting_number(individual_coin_setting_numbers[game->setting_coin_number_individual]);
	}
	show_text(credits_to_start_texts[game->setting_credits_to_start / 2]);
	if (game->setting_coin_number >= 0)
		return;
	game->setting_coin_number_individual = -1;
	show_text(coin_setting_erase_text);
	show_text(coin_setting_number_manual_text);
	show_text(game->setting_coin_chute_type != 0u ? coin_setting_text_manual_individual : coin_setting_text_manual);
}

/* Unused: does nothing; left over after test_coin_assignments' credits-to-start item. */
void test_coin_assignments_spare_return(void)
{

}

/* Applies the chosen coin/credit setting: setting_coin_number wraps past LAST_COIN_SETTING and
   setting_coin_number_individual past LAST_COIN_SETTING_INDIVIDUAL to 0; prints its text and number (common
   or individual chutes) and copies its 4 bytes of coin_setting_values into setting_coins_per_credit,
   setting_bonus_adder and the two chute multipliers. test_settings_changed = 1. */
void apply_coin_setting(void)
{
	uint32_t coin_setting = 0;
	const struct coin_setting_value *coin_values = NULL;

	game->test_settings_changed = 1u;
	show_text(coin_setting_number_erase_text);
	show_text(coin_setting_erase_text);
	if (game->setting_coin_number > LAST_COIN_SETTING)
		game->setting_coin_number = 0;
	if (game->setting_coin_number_individual > LAST_COIN_SETTING_INDIVIDUAL)
		game->setting_coin_number_individual = 0;
	if (game->setting_coin_chute_type != 0u)
	{
		show_text(coin_setting_texts_individual[game->setting_coin_number_individual]);
		coin_setting = individual_coin_setting_numbers[game->setting_coin_number_individual];
	}
	else
	{
		show_text(coin_setting_texts[game->setting_coin_number]);
		coin_setting = game->setting_coin_number + 1;
	}
	draw_coin_setting_number(coin_setting);
	coin_values = &coin_setting_values[coin_setting - 1u];    /* settings are numbered from 1 */
	game->setting_coins_per_credit = coin_values->coins_per_credit;
	game->setting_bonus_adder = coin_values->bonus_coins;
	game->setting_chute_1_multiplier = coin_values->chute_1_coin_value;
	game->setting_chute_2_multiplier = coin_values->chute_2_coin_value;
}

/* Prints setting_number in decimal at text cell 31,9. */
void draw_coin_setting_number(uint32_t setting_number)
{
	draw_hex_2(to_bcd(setting_number), COIN_NUMBER_ATTRIBUTE, video_text_cell(31, 9));
}

/* Coin slot 1's multiplier and the word after it */
static void show_chute_1_multiplier(void)
{
	draw_hex_2(game->setting_chute_1_multiplier, COIN_NUMBER_ATTRIBUTE, video_text_cell(30, 12));
	show_text(game->setting_chute_1_multiplier != 1u ? chute_1_coins_text : chute_1_coin_text);
}

/* Coin slot 2's multiplier and the word after it */
static void show_chute_2_multiplier(void)
{
	draw_hex_2(game->setting_chute_2_multiplier, COIN_NUMBER_ATTRIBUTE, video_text_cell(30, 18));
	show_text(game->setting_chute_2_multiplier != 1u ? chute_2_coins_text : chute_2_coin_text);
}

/* The credit table again, over blank rows */
static void redraw_coin_credit_table(void)
{
	show_text(coin_credit_rows_erase_text);
	draw_coin_credit_table();
}

/* The manual page's first frame: its texts, the settings and the credit table, the cursor on EXIT */
static void show_coin_manual_page(void)
{
	game->test_screen_ready++;
	video_text_clear();
	game->test_cursor_positions = coin_manual_cursor_positions;
	game->test_cursor = MANUAL_ITEM_EXIT;
	show_text(game->setting_coin_chute_type != 0u ? coin_manual_page_text : coin_manual_page_common_text);
	show_text(coins_per_credit_texts[game->setting_coins_per_credit]);
	show_text(bonus_adder_texts[game->setting_bonus_adder]);
	show_chute_1_multiplier();
	draw_coin_credit_table();
	if (game->setting_coin_chute_type == 0u)
		show_chute_2_multiplier();
}

/* Test on the manual page: changes the setting under the cursor, or goes back to the main page */
static void change_manual_coin_setting(void)
{
	switch (game->test_cursor)
	{
	case MANUAL_ITEM_COINS_PER_CREDIT:
	case MANUAL_ITEM_PAST_LIST:
		game->setting_coin_number = -1;
		game->setting_coins_per_credit++;
		if (game->setting_coins_per_credit > 9u)
			game->setting_coins_per_credit = 1u;
		show_text(coins_per_credit_texts[game->setting_coins_per_credit]);
		redraw_coin_credit_table();
		return;
	case MANUAL_ITEM_BONUS_ADDER:
		game->setting_coin_number = -1;
		game->setting_bonus_adder++;
		if (game->setting_bonus_adder > 9u)
			game->setting_bonus_adder = 0u;
		if (game->setting_bonus_adder == 1u)
			game->setting_bonus_adder = 2u;
		show_text(bonus_adder_texts[game->setting_bonus_adder]);
		redraw_coin_credit_table();
		return;
	case MANUAL_ITEM_CHUTE_1:
		game->setting_coin_number = -1;
		game->setting_chute_1_multiplier++;
		if (game->setting_chute_1_multiplier > 9u)
			game->setting_chute_1_multiplier = 1u;
		show_chute_1_multiplier();
		redraw_coin_credit_table();
		return;
	case MANUAL_ITEM_CHUTE_2:
		game->setting_coin_number = -1;
		game->setting_chute_2_multiplier++;
		if (game->setting_chute_2_multiplier > 9u)
			game->setting_chute_2_multiplier = 1u;
		show_chute_2_multiplier();
		redraw_coin_credit_table();
		return;
	case MANUAL_ITEM_EXIT:
		game->test_cursor = COIN_ITEM_MANUAL;
		set_screen_mode(0u);
		test_coin_assignments_draw_main_page();
		return;
	}
	unreachable();
}

/* The MANUAL SETTING page, printed on its first frame: coins per credit (1-9), bonus adder (0 or 2-9)
   and the chute multipliers (1-9, chute 2 only with common chutes), each changed by test
   (setting_coin_number -1: manual) with the credit table redrawn; EXIT goes back to the main page. */
void test_coin_assignments_manual_page(void)
{
	if (game->test_screen_ready == 0u)
	{
		show_coin_manual_page();
		return;
	}
	erase_test_cursor(coin_manual_cursor_positions);
	if ((INPUT_TEST_MOVE & game->inputs_pressed) != 0u)
	{
		game->test_cursor++;
		if (game->setting_coin_chute_type != 0u && game->test_cursor == MANUAL_ITEM_CHUTE_2)
			game->test_cursor++;
		set_test_cursor();
	}
	blink_test_cursor();
	if ((INPUT_TEST_PICK & game->inputs_pressed) == 0u)
		return;
	change_manual_coin_setting();
}

/* Unused: does nothing; left over after the coins-per-credit item of test_coin_assignments_manual_page. */
void test_coin_assignments_spare_return_2(void)
{

}

/* Keeps the setting byte at setting within 1-9. */
void clamp_coin_setting(uint8_t *setting)
{
	/* the top half of the byte's values counts as below 1 */
	if (*setting == 0u || *setting > INT8_MAX)
		*setting = 1u;
	else if (*setting > 9u)
		*setting = 9u;
}

/* The manual page's "1 COIN COUNTS AS" table: draw_coin_credit_cell for 9 down to 1 coins in chute 1
   and, with common chutes (setting_coin_chute_type 0), in chute 2. */
void draw_coin_credit_table(void)
{
	const struct text_cell_position *cell_position = chute_1_credit_cell_positions;
	uint32_t coins = 0;

	for (coins = 9u; coins != 0u; coins--)
		cell_position = draw_coin_credit_cell(game->setting_chute_1_multiplier, coins, cell_position);
	if (game->setting_coin_chute_type != 0u)
		return;
	cell_position = chute_2_credit_cell_positions;
	for (coins = 9u; coins != 0u; coins--)
		cell_position = draw_coin_credit_cell(game->setting_chute_2_multiplier, coins, cell_position);
}

/* Prints the credits for coins (the count) in a chute with multiplier, by setting_coins_per_credit and
   setting_bonus_adder: the whole credits, 9 at most, and any part as a fraction over
   setting_coins_per_credit (draw_fraction), at the cell cell_position names; returns the next cell. */
const struct text_cell_position *draw_coin_credit_cell(uint16_t multiplier, uint16_t coins, const struct text_cell_position *cell_position)
{
	const uint32_t coins_per_credit = game->setting_coins_per_credit;
	const uint32_t bonus_adder = game->setting_bonus_adder;
	uint32_t coin_count = coins, credits = 0, part = 0, part_unit = 0, fraction_numerator = 0;
	int32_t whole_credits = 0;
	video_text_place text_position = {0};

	/* credits and part are 16.16 */
	if (bonus_adder == 0u)
		credits = divide_s32((coin_count * multiplier) * FIXED(1), coins_per_credit);
	else
	{
		multiplier *= coin_count;
		credits = divide_s32((multiplier + multiplier * bonus_adder) * FIXED(1), coins_per_credit * bonus_adder);
	}
	whole_credits = credits / FIXED(1);
	part = credits % FIXED(1);
	part_unit = divide_s32(FIXED(1), coins_per_credit) % FIXED(1);    /* one coin's part of a credit */
	if (part_unit != 0u && part != 0u)
		fraction_numerator = divide_s32(part, part_unit);
	if (whole_credits >= 9)
	{
		whole_credits = 9;
		fraction_numerator = 0u;
	}
	text_position = video_text_cell(cell_position->column, cell_position->row);
	cell_position++;
	if (fraction_numerator != 0u)
	{
		draw_fraction(2u, fraction_numerator, coins_per_credit, &text_position);
		video_text_move(&text_position, -2);
	}
	video_text_left(&text_position);
	draw_test_hex_2(to_bcd(whole_credits), text_position);
	return cell_position;
}

/* draw_hex_4 of value at text_position in text colour 1. */
void draw_test_hex_4(uint16_t value, video_text_place text_position)
{
	draw_hex_4(value, VIDEO_TEXT_COLOUR(1u), text_position);
}

/* draw_hex_2 of value at text_position in text colour 1. */
void draw_test_hex_2(uint8_t value, video_text_place text_position)
{
	draw_hex_2(value, VIDEO_TEXT_COLOUR(1u), text_position);
}

/* A count in decimal, four digits from a text cell */
static void draw_count(uint32_t count, uint32_t column, uint32_t row)
{
	draw_test_hex_4(to_bcd(count), video_text_cell(column, row));
}

/* Hours, minutes and seconds in their columns of a row, two decimal digits each */
static void draw_time(uint32_t hours, uint32_t minutes, uint32_t seconds, uint32_t row)
{
	draw_test_hex_2(to_bcd(hours), video_text_cell(26, row));
	draw_test_hex_2(to_bcd(minutes), video_text_cell(29, row));
	draw_test_hex_2(to_bcd(seconds), video_text_cell(32, row));
}

/* A count of frames as days, hours, minutes and seconds on a row */
static void draw_total_time(uint32_t frames, uint32_t frames_high, uint32_t row)
{
	uint32_t seconds = 0, minutes = 0, hours = 0, days = 0;

	split_frame_count(frames, frames_high, &seconds, &minutes, &hours, &days);
	draw_count(days, 21, row);
	draw_time(hours, minutes, seconds, row);
}

/* The coins per chute and their total, the credits and the games */
static void draw_bookkeeping_counts(const struct saved_bookkeeping *saved)
{
	const bool third_chute = game->setting_coin_chute_type != 0u && game->setting_cabinet_type != 0u;
	uint32_t total_coins = saved->coin_chutes[0] + saved->coin_chutes[1];

	draw_count(saved->coin_chutes[0], 26, 3);
	draw_count(saved->coin_chutes[1], 26, 4);
	if (third_chute)
	{
		draw_count(saved->coin_chutes[2], 26, 5);
		total_coins += saved->coin_chutes[2];
	}
	draw_count(total_coins, 26, 7);
	draw_count(saved->coin_credits, 26, 9);
	draw_count(saved->service_credits, 26, 10);
	draw_count(saved->coin_credits + saved->service_credits, 26, 11);
	draw_count(saved->games, 26, 13);
}

/* The total and play times, then the average, longest and shortest game */
static void draw_bookkeeping_times(const struct saved_bookkeeping *saved)
{
	uint32_t seconds = 0, minutes = 0, hours = 0, days = 0;

	draw_total_time(saved->power_on_time, saved->power_on_time_high, 15);
	draw_total_time(saved->play_time, saved->play_time_high, 16);
	seconds = minutes = hours = 0u;
	if (saved->games != 0u)
	{
		/* cut: the average is kept to 32 bits of frames */
		const uint32_t average = (((uint64_t)saved->player_time_high << 32) | saved->player_time) / saved->games;

		split_frame_count(average, 0u, &seconds, &minutes, &hours, &days);
	}
	draw_time(hours, minutes, seconds, 17);
	split_frame_count(saved->longest_game, 0u, &seconds, &minutes, &hours, &days);
	draw_time(hours, minutes, seconds, 18);
	seconds = minutes = hours = 0u;
	if (saved->shortest_game != NO_SHORTEST_GAME)
		split_frame_count(saved->shortest_game, 0u, &seconds, &minutes, &hours, &days);
	draw_time(hours, minutes, seconds, 19);
}

/* The BOOKKEEPING screen's first frame: everything on it, from the bookkeeping */
static void show_bookkeeping(void)
{
	const uint8_t *text = NULL;
	struct saved_bookkeeping saved;

	game->test_screen_ready++;
	video_text_clear();
	text = draw_text_list(bookkeeping_text);    /* what follows: the list after this one */
	game->test_cursor_positions = bookkeeping_cursor_positions;
	game->test_cursor = 0u;
	platform_bookkeeping_load(SAVED_BLOCK, &saved);
	if (game->setting_coin_chute_type == 0u || game->setting_cabinet_type == 0u)
		text = bookkeeping_chute_3_erase_text;
	show_text(text);
	draw_bookkeeping_counts(&saved);
	draw_bookkeeping_times(&saved);
}

/* BOOKKEEPING, printed once from the bookkeeping: the coins per chute (chute 3 only for
   individual chutes on a 3-player cabinet) and their total, coin, service and total credits, games, then
   the total, play, average, longest and shortest times (split_frame_count). Test leaves. */
void test_bookkeeping(void)
{
	if (game->test_screen_ready == 0u)
		show_bookkeeping();
	if ((INPUT_TEST_PICK & game->inputs_pressed) == 0u)
		return;
	leave_test_screen();
}

/* BACKUP DATA CLEAR is done: back to the menu; in continue mode on to OUTPUT TEST with a moving seat,
   else to the menu on EXIT. */
static void leave_backup_clear(void)
{
	if (game->test_continue_mode == 0u)
		return_to_test_menu();
	else if (platform_saved_moving_seat() != 0u)
		next_test_screen();
	else
		return_to_menu_at_exit();
}

/* BACKUP DATA CLEAR: the move switch goes between YES and NO; the pick switch on YES prints COMPLETED,
   clears the bookkeeping and the ranking and leaves 120 frames later, on NO at once. */
void test_backup_clear(void)
{
	if (game->test_screen_ready == 0u)
	{
		game->test_screen_ready++;
		video_text_clear();
		show_text(backup_clear_text);
		game->test_cursor_positions = backup_clear_cursor_positions;
		game->test_cursor = BACKUP_CLEAR_NO;
		game->backup_clear_timer = 0u;
	}
	if (game->backup_clear_timer != 0u)
	{
		game->backup_clear_timer++;
		if (game->backup_clear_timer >= 120u)
			leave_backup_clear();
		return;
	}
	erase_test_cursor(backup_clear_cursor_positions);
	if ((game->inputs_pressed & INPUT_TEST_MOVE) != 0u)
	{
		game->test_cursor++;
		set_test_cursor();
	}
	blink_test_cursor();
	if ((game->inputs_pressed & INPUT_TEST_PICK) == 0u)
		return;
	switch (game->test_cursor)
	{
	case BACKUP_CLEAR_YES:
	case BACKUP_CLEAR_YES_AGAIN:
		show_text(backup_clear_completed_text);
		reset_bookkeeping();
		reset_ranking();
		show_text(backup_clear_done_text);
		game->backup_clear_timer++;
		return;
	case BACKUP_CLEAR_NO:
		leave_backup_clear();
		return;
	}
	unreachable();
}

/* OUTPUT TEST: prints whether the moving seat is in use; every frame the seat's two outputs are turned off
   and, with the moving seat, held 1P and 2P jump turn them on, with ON/OFF texts. The pick switch goes
   back to the menu (in continue mode on EXIT, with CONTINUE MODE printed). */
void test_outputs(void)
{
	const void *text = NULL;

	if (game->test_screen_ready == 0u)
	{
		game->test_screen_ready++;
		video_text_clear();
		show_text(output_test_text);
		show_text(game->setting_moving_seat != 0u ? output_test_seat_text : output_test_no_use_text);
		return;
	}
	platform_outputs_set(platform_outputs() & ~(SEAT_OUTPUT_1 | SEAT_OUTPUT_2));
	if ((game->inputs_pressed & INPUT_TEST_PICK) != 0u)
	{
		if (game->test_continue_mode == 0u)
		{
			return_to_test_menu();
			return;
		}
		return_to_menu_at_exit();
		show_text(continue_mode_text);
		return;
	}
	if (game->setting_moving_seat == 0u)
		return;
	text = output_test_1p_off_text;
	if ((game->input_ports_active & INPUT_1P_JUMP) != 0u)
	{
		platform_outputs_set(platform_outputs() | SEAT_OUTPUT_1);
		text = output_test_1p_on_text;
	}
	show_text(text);
	text = output_test_2p_off_text;
	if ((game->input_ports_active & INPUT_2P_JUMP) != 0u)
	{
		platform_outputs_set(platform_outputs() | SEAT_OUTPUT_2);
		text = output_test_2p_on_text;
	}
	show_text(text);
}

/* Takes back the three players' credits and bonus coins and leaves the test mode. */
static void end_test_mode(void)
{
	game->credit_blocks[0].bonus_coins = 0u;
	game->credit_blocks[0].credits = 0u;
	game->credit_blocks[1].bonus_coins = 0u;
	game->credit_blocks[1].credits = 0u;
	game->credit_blocks[2].bonus_coins = 0u;
	game->credit_blocks[2].credits = 0u;
	game->test_mode = false;
}

/* EXIT: clears the three players' credits and bonus coins and test_mode, leaving the test mode; when
   the EEPROM has been written 10000 times or more it first shows the EEPROM caution and waits for the pick
   switch. */
void exit_test_mode(void)
{
	if (game->test_screen_ready == 0u)
	{
		/* cut: the count's low 16 bits, read signed */
		if ((int16_t)game->eeprom_write_count < 10000)
		{
			end_test_mode();
			return;
		}
		video_text_clear();
		show_text(eeprom_caution_text);
		game->test_screen_ready++;
	}
	if ((game->inputs_pressed & INPUT_TEST_PICK) != 0u)
		end_test_mode();
}

/* Draws the blinking '>' at test_cursor_column/test_cursor_row. */
void blink_test_cursor(void)
{
	draw_blinking_test_cursor(test_cursor_arrow);
}

/* Writes cursor_char's character at test_cursor_column/test_cursor_row, or a blank while
   test_cursor_blink, counted down at each call, is below 1; the count goes back to 30 at -15. */
void draw_blinking_test_cursor(const uint8_t *cursor_char)
{
	if (game->test_cursor_blink-- < 1)
		cursor_char = test_cursor_space;
	if (game->test_cursor_blink <= -15)
		game->test_cursor_blink = 30;
	video_text_word(video_text_cell(game->test_cursor_column, game->test_cursor_row), VIDEO_TEXT_COLOUR(1u) | cursor_char[0]);
}

/* Writes a blank at test_cursor's place in cursor_positions (test_cursor_column/test_cursor_row loaded
   from it), through draw_blinking_test_cursor, which also counts test_cursor_blink down. */
void erase_test_cursor(const struct text_cell_position *cursor_positions)
{
	const struct text_cell_position *entry = &cursor_positions[game->test_cursor];

	game->test_cursor_column = entry->column;
	game->test_cursor_row = entry->row;
	draw_blinking_test_cursor(test_cursor_space);
}

/* place_test_cursor in the current screen's list (test_cursor_positions). */
void set_test_cursor(void)
{
	place_test_cursor(game->test_cursor_positions);
}

/* Reads the moving seat DIP switch; when it differs from the saved one it is saved, with
   setting_moving_seat (an on switch also sets setting_cabinet_type 0, and setting_cabinet_config with
   it), and the EEPROM is written. */
void check_moving_seat_dip(void)
{
	/* the DIP switch reads low when it is on */
	const uint8_t seat_dip_on = (platform_buttons(PLATFORM_PORT_F) & 1u) ^ 1u;

	if ((platform_saved_moving_seat() & 1u) == seat_dip_on)
		return;
	game->setting_moving_seat = seat_dip_on;
	platform_saved_moving_seat_set(seat_dip_on);
	if (seat_dip_on != 0u)
	{
		game->setting_cabinet_type = 0u;
		game->setting_cabinet_config = game->setting_coin_chute_type << 1;
	}
	eeprom_save();
}
