/**
 *    Name:        scenes/ring_tally.c
 *    Description: the ring tally after a stage (GAME_MODE_RESULTS): the total and the players' panels
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

/* a player whose object has one of these flags gets no panel */
#define TALLY_PLAYER_OUT (FLAG_OUT_OF_PLAY | FLAG_WAITING)

/* a panel's step */
enum tally_panel_phase
{
	PANEL_COUNT,
	PANEL_BONUS,
	PANEL_BONUS_SHOW,
	PANEL_NO_BONUS,
	PANEL_NO_BONUS_SHOW,
	PANEL_BONUS_UNUSED    /* handled as PANEL_BONUS; nothing sets it */
};

/* a digit's sprite when it shows nothing */
#define NO_DIGIT_FRAME      0x9E40
#define NO_HUNDRED_FRAME    0x9DF0

/* the pictures of a panel */
#define FRAME_BONUS_LABEL    0x9EF0
#define FRAME_NO_BONUS_LABEL 0x9EF8
#define FRAME_PANEL_BACKDROP 0x9DD8
#define FRAME_RING_ICON      0x9E90

/* the percentage is rounded on one bit of its 16.16 fraction */
#define PERCENT_ROUND_BIT    0x800u
#define PERCENT_ROUND_ADD    0x100u

/* The results start: ring_tally_percent = the players' stage rings * 100 /
   stage_ring_counts[stage]; at stage_ring_bonus_percents[stage] or more the players with the most rings
   get the bonus (pick_ring_bonus_players). A panel per player in the game, the percentage, the ticker
   and the end sound. */
void start_ring_tally(void)
{
	static const handler_function panel_updates[3] =
	{
		ring_tally_player_1_update,
		ring_tally_player_2_update,
		ring_tally_player_3_update,
	};
	struct object *bodies[3];
	struct object *panel = NULL, *total = NULL, *ticker = NULL, *end_sound = NULL;
	uint8_t rings[3];
	bool gets_bonus[3];
	uint32_t stage_rings = stage_ring_counts[game->stage];
	uint32_t percent = 0;    /* 16.16 */
	int i;

	game->stage_results_done = 0;
	game->ring_tally_panels_counting = 0;
	game->ring_tally_counted = 0;
	for (i = 0; i < 3; i++)
		bodies[i] = game->players[i].object;
	for (i = 0; i < 3; i++)
		rings[i] = game->players[i].stage_rings;    /* cut: the low byte of each count */
	percent = divide_s32(FIXED(rings[0] + rings[1] + rings[2]), stage_rings) * 100;
	if ((percent & PERCENT_ROUND_BIT) != 0)
		percent += PERCENT_ROUND_ADD;
	game->ring_tally_percent = percent / FIXED(1);
	pick_ring_bonus_players(rings, gets_bonus);
	if (game->free_object_count == 0)
		return;
	if (game->ring_tally_percent < stage_ring_bonus_percents[game->stage])
	{
		for (i = 0; i < 3; i++)
			gets_bonus[i] = false;
	}
	for (i = 0; i < 3; i++)
	{
		struct player *player = &game->players[i];

		if ((bodies[i]->flags & TALLY_PLAYER_OUT) != 0)
			continue;
		panel = object_or_held(allocate_object_outside_loop(), panel);
		panel->handler = panel_updates[i];
		panel->ring_tally_player.started = 0;
		panel->ring_tally_player.ring_total = rings[i];    /* cut: signed, a bug kept: 128 or more count none */
		panel->tally_gets_bonus = gets_bonus[i];
		panel->ring_tally_player.character = bodies[i]->kind;
		game->ring_tally_panels_counting++;
		panel->ring_tally_player.player = player;
	}
	total = object_or_held(allocate_object_outside_loop(), panel);
	total->handler = ring_tally_percent_update;
	total->ring_tally_percent.started = 0;
	total->ring_tally_percent.percent = game->ring_tally_percent;
	ticker = object_or_held(allocate_object_outside_loop(), total);
	ticker->handler = ring_tally_ticker_update;
	ticker->scene_started = 0;
	end_sound = object_or_held(allocate_object_outside_loop(), ticker);
	end_sound->handler = ring_tally_end_sound_wait;
}

/* a ring count as the comparison of the most rings reads it */
static int8_t signed_count(uint8_t rings)
{
	return rings;    /* cut: a bug kept, 128 rings or more count as fewer */
}

/* The bonus goes to the players with the most rings, ties included. */
void pick_ring_bonus_players(const uint8_t rings[3], bool gets_bonus[3])
{
	int8_t most = signed_count(rings[0]);
	int i;

	for (i = 1; i < 3; i++)
	{
		if (signed_count(rings[i]) > most)
			most = signed_count(rings[i]);
	}
	for (i = 0; i < 3; i++)
		gets_bonus[i] = signed_count(rings[i]) == most;
}

/* the colours of what the tally draws */
#define PALETTE_PERCENT_DIGITS  0x8BF0u
#define PALETTE_TOTAL_LABEL     0x8C00u
#define PALETTE_PERCENT_BOX     0x8BA0u
#define PALETTE_BONUS_LABEL     0xC40u
#define PALETTE_PANEL_BACKDROP  0xC50u
#define PALETTE_RING_ICON       0xC20u
#define PALETTE_RING_DIGITS     0xC10u

/* a digit of the percentage, at screen x column */
static void place_percent_digit(struct object *digit, int column)
{
	digit->sprite_palette = PALETTE_PERCENT_DIGITS;
	digit->sprite_scale = SCALE_FULL;
	digit->screen_y = 49;
	digit->screen_x = column;
	digit->sprite_layer = 0;
	digit->sprite_flags = 0;
}

/* number in decimal on three digit sprites, with the pictures of 'frames' */
static void show_number(struct object *units_digit, struct object *tens_digit, struct object *hundreds_digit,
                        const uint16_t *frames, uint8_t number)
{
	units_digit->sprite_frame = frames[number % 10];
	tens_digit->sprite_frame = frames[number / 10 % 10];
	hundreds_digit->sprite_frame = frames[number / 100];
}

/* The percentage's first frame: "TOTAL RINGS", the sprite behind the digits and the three digits. */
static void build_percent_view(void)
{
	struct object *piece = NULL;    /* with no piece free, the last one is used again */

	current_object->ring_tally_percent.started = 1;
	current_object->sprite_frame = PICTURE_RING_TALLY_TOTAL_TOTAL_RINGS_LABEL;
	current_object->sprite_palette = PALETTE_TOTAL_LABEL;
	current_object->sprite_scale = SCALE_FULL;
	current_object->screen_y = 16;
	current_object->screen_x = 160;
	current_object->sprite_layer = 0;
	current_object->sprite_flags = 0;
	piece = allocate_piece();
	current_object->ring_tally_percent.background = piece;
	piece->sprite_frame = PICTURE_RING_TALLY_TOTAL_PERCENT_BOX;
	piece->sprite_palette = PALETTE_PERCENT_BOX;
	piece->sprite_scale = SCALE_FULL;
	piece->screen_y = 48;
	piece->screen_x = 160;
	piece->sprite_layer = 1;
	piece->sprite_flags = 0;
	piece = object_or_held(allocate_piece(), piece);
	current_object->ring_tally_percent.ones_digit = piece;
	place_percent_digit(piece, 158);
	piece = object_or_held(allocate_piece(), piece);
	current_object->ring_tally_percent.tens_digit = piece;
	place_percent_digit(piece, 142);
	piece = object_or_held(allocate_piece(), piece);
	current_object->ring_tally_percent.hundreds_digit = piece;
	place_percent_digit(piece, 126);
	current_object->ring_tally_percent.roll_delay = 1;
	current_object->ring_tally_percent.blink_delay = 2;
	current_object->ring_tally_percent.blink_index = 0;
	current_object->ring_tally_percent.results_timer = 300;
}

/* The percentage: the digits roll at random every frame until ring_tally_counted, then show the
   percentage (update_ring_tally_percent). Removed when stage_results_done. */
void ring_tally_percent_update(void)
{
	if (current_object->ring_tally_percent.started == 0)
	{
		build_percent_view();
		return;
	}
	if (game->stage_results_done != 0)
	{
		delete_current_object();
		return;
	}
	queue_sprite_in_layer(current_object);
	queue_sprite_in_layer(current_object->ring_tally_percent.background);
	if (game->ring_tally_counted != 0)
	{
		uint8_t shown_percent = current_object->ring_tally_percent.percent;    /* cut: the low byte */

		update_ring_tally_percent();
		ring_tally_percent_set_digits(shown_percent);
		return;
	}
	current_object->ring_tally_percent.roll_delay--;
	if (current_object->ring_tally_percent.roll_delay != 0)
	{
		ring_tally_percent_draw_digits();
		return;
	}
	current_object->ring_tally_percent.roll_delay = 1;
	ring_tally_percent_set_digits(next_random());
}

/* Sets the three digit sprites (percent_digit_sprites) to shown_percent in decimal (the hundreds 0 or
   1), then draws them. */
void ring_tally_percent_set_digits(uint8_t shown_percent)
{
	/* the hundreds show only 0 or 1 */
	show_number(current_object->ring_tally_percent.ones_digit, current_object->ring_tally_percent.tens_digit,
	            current_object->ring_tally_percent.hundreds_digit, percent_digit_sprites, shown_percent % 200);
	ring_tally_percent_draw_digits();
}

/* Queues the percentage's ones and tens digits in their layers, the hundreds only when its frame is
   NO_HUNDRED_FRAME. */
void ring_tally_percent_draw_digits(void)
{
	struct object *hundreds_digit = NULL;

	queue_sprite_in_layer(current_object->ring_tally_percent.ones_digit);
	queue_sprite_in_layer(current_object->ring_tally_percent.tens_digit);
	hundreds_digit = current_object->ring_tally_percent.hundreds_digit;
	if (hundreds_digit->sprite_frame == NO_HUNDRED_FRAME)
		queue_sprite_in_layer(hundreds_digit);
}

/* After results_timer (300 frames) stage_results_done; while the percentage is at or above the stage's
   bonus percentage, the sprite behind the digits cycles ring_tally_blink_palettes every 2 frames. */
void update_ring_tally_percent(void)
{
	struct object *background = NULL;

	if (--current_object->ring_tally_percent.results_timer == 0)
		game->stage_results_done = 1;
	if (stage_ring_bonus_percents[game->stage] > current_object->ring_tally_percent.percent)
		return;
	current_object->ring_tally_percent.blink_delay--;
	if (current_object->ring_tally_percent.blink_delay != 0)
		return;
	current_object->ring_tally_percent.blink_delay = 2;
	current_object->ring_tally_percent.blink_index++;
	current_object->ring_tally_percent.blink_index &= 3;
	background = current_object->ring_tally_percent.background;
	background->sprite_palette = ring_tally_blink_palettes[current_object->ring_tally_percent.blink_index] | PALETTE_MARK;
}

/* Waits for ring_tally_counted; then the game over voice if ring_tally_percent is under the stage's bonus
   percentage, and it is removed. */
void ring_tally_end_sound_wait(void)
{
	if (game->ring_tally_counted == 0)
		return;
	if (game->ring_tally_percent < stage_ring_bonus_percents[game->stage])
		queue_sound(SOUND_GAME_OVER_VOICE);
	delete_current_object();
}

/* The counting sound: every 6 frames until ring_tally_counted, then removed. */
void ring_tally_ticker_update(void)
{
	if (current_object->scene_started == 0)
	{
		current_object->scene_started = 1;
		current_object->timer = 0;
	}
	if (game->ring_tally_counted != 0)
	{
		delete_current_object();
		return;
	}
	current_object->timer++;
	if (current_object->timer >= 6)
	{
		current_object->timer = 0;
		queue_sound(SOUND_TALLY_TICK);
	}
}

/* a panel's first frame, after it is built: the count starts */
static void start_panel_count(void)
{
	current_object->ring_tally_player.step_delay = 4;
	current_object->ring_tally_player.palette_delay = 2;
	current_object->ring_tally_player.step = PANEL_COUNT;
	current_object->ring_tally_player.rings_counted = 0;
	current_object->ring_tally_player.started = 1;
}

/* a panel just built, moved from the left to the column center */
static void move_panel(int center)
{
	struct object *piece;

	current_object->screen_x = center;
	piece = current_object->ring_tally_player.bonus_label;
	piece->screen_x = center;
	piece = current_object->ring_tally_player.backdrop;
	piece->screen_x = center;
	piece = current_object->ring_tally_player.ring_icon;
	piece->screen_x = center;
	piece = current_object->ring_tally_player.units_digit;
	piece->screen_x = center + 22;
	piece = current_object->ring_tally_player.tens_digit;
	piece->screen_x = center + 13;
	piece = current_object->ring_tally_player.hundreds_digit;
	piece->screen_x = center + 4;
}

/* Player 1's panel: the first frame builds it at the left (build_ring_tally_panel) and starts the count;
   then update_ring_tally_panel. */
void ring_tally_player_1_update(void)
{
	if (current_object->ring_tally_player.started != 0)
	{
		update_ring_tally_panel();
		return;
	}
	build_ring_tally_panel(current_object->ring_tally_player.character);
	start_panel_count();
}

/* Player 2's panel: built in the middle (screen x 160), or in player 3's place on the right
   (ring_tally_player_3_update) when cabinet_config bit 0 is clear; then update_ring_tally_panel. */
void ring_tally_player_2_update(void)
{
	if (current_object->ring_tally_player.started != 0)
	{
		update_ring_tally_panel();
		return;
	}
	if ((game->cabinet_config & 1) == 0)
	{
		ring_tally_player_3_update();
		return;
	}
	build_ring_tally_panel(current_object->ring_tally_player.character);
	move_panel(160);
	start_panel_count();
}

/* Player 3's panel: built on the right (screen x 256); then update_ring_tally_panel. */
void ring_tally_player_3_update(void)
{
	if (current_object->ring_tally_player.started != 0)
	{
		update_ring_tally_panel();
		return;
	}
	build_ring_tally_panel(current_object->ring_tally_player.character);
	move_panel(256);
	start_panel_count();
}

/* one sprite of a panel */
static void place_panel_piece(struct object *piece, uint16_t frame, uint16_t palette, int column, int line, uint8_t layer)
{
	piece->sprite_frame = frame;
	piece->sprite_palette = palette | PALETTE_MARK;
	piece->screen_x = column;
	piece->screen_y = line;
	piece->sprite_layer = layer;
	piece->sprite_flags = 0;
	piece->sprite_scale = SCALE_FULL;
}

/* A player's panel: the portrait of character (ring_tally_portraits, with its result faces), and
   its pieces: the bonus label (without the bonus another frame), the backdrop, the ring icon and three
   digits. */
void build_ring_tally_panel(uint32_t character)
{
	const struct ring_tally_portrait *portrait = ring_tally_portraits[character];
	struct object *piece = NULL;    /* with no piece free, the last one is used again */

	current_object->sprite_palette = portrait->sprite_palette | PALETTE_MARK;
	current_object->sprite_frame = portrait->sprite_frame;
	current_object->sprite_flags = 0;
	current_object->sprite_scale = SCALE_FULL;
	current_object->screen_y = 160;
	current_object->screen_x = 64;
	current_object->sprite_layer = 0;
	current_object->ring_tally_player.result_frames = &portrait->result;
	piece = allocate_piece();
	current_object->ring_tally_player.bonus_label = piece;
	place_panel_piece(piece, current_object->tally_gets_bonus == 0 ? FRAME_NO_BONUS_LABEL : FRAME_BONUS_LABEL, PALETTE_BONUS_LABEL, 64, 89, 0);
	piece = object_or_held(allocate_piece(), piece);
	current_object->ring_tally_player.backdrop = piece;
	place_panel_piece(piece, FRAME_PANEL_BACKDROP, PALETTE_PANEL_BACKDROP, 64, 160, 1);
	piece = object_or_held(allocate_piece(), piece);
	current_object->ring_tally_player.ring_icon = piece;
	place_panel_piece(piece, FRAME_RING_ICON, PALETTE_RING_ICON, 64, 112, 0);
	piece = object_or_held(allocate_piece(), piece);
	current_object->ring_tally_player.units_digit = piece;
	place_panel_piece(piece, NO_DIGIT_FRAME, PALETTE_RING_DIGITS, 86, 117, 0);
	piece = object_or_held(allocate_piece(), piece);
	current_object->ring_tally_player.tens_digit = piece;
	place_panel_piece(piece, NO_DIGIT_FRAME, PALETTE_RING_DIGITS, 77, 117, 0);
	piece = object_or_held(allocate_piece(), piece);
	current_object->ring_tally_player.hundreds_digit = piece;
	place_panel_piece(piece, NO_DIGIT_FRAME, PALETTE_RING_DIGITS, 68, 117, 0);
}

/* Queues the panel's digits, the leading zeros hidden. */
static void queue_panel_digits(void)
{
	struct object *tens_digit = NULL, *hundreds_digit = NULL;

	queue_sprite_in_layer(current_object->ring_tally_player.units_digit);
	hundreds_digit = current_object->ring_tally_player.hundreds_digit;
	if (hundreds_digit->sprite_frame != NO_DIGIT_FRAME)
	{
		queue_sprite_in_layer(hundreds_digit);
		queue_sprite_in_layer(current_object->ring_tally_player.tens_digit);
		return;
	}
	tens_digit = current_object->ring_tally_player.tens_digit;
	if (tens_digit->sprite_frame != NO_DIGIT_FRAME)
		queue_sprite_in_layer(tens_digit);
}

/* The panel by step: counting up; the bonus (give_result_bonus, the character's sound and the bonus sound), then
   the bonus result with the backdrop cycling; or, without the bonus, its sound and the other result
   face. Removed when stage_results_done. */
void update_ring_tally_panel(void)
{
	if (game->stage_results_done != 0)
	{
		delete_current_object();
		return;
	}
	switch (current_object->ring_tally_player.step)
	{
	case PANEL_COUNT:
		update_ring_tally_panel_count_up();
		return;
	case PANEL_BONUS:
	case PANEL_BONUS_UNUSED:
		give_result_bonus(current_object->ring_tally_player.player);
		queue_sound(ring_tally_character_sounds[current_object->ring_tally_player.character]);
		queue_sound(SOUND_TALLY_BONUS);
		current_object->ring_tally_player.step++;
		update_ring_tally_panel_count_up();
		return;
	case PANEL_BONUS_SHOW:
		current_object->sprite_frame = current_object->ring_tally_player.result_frames->bonus_frame;
		queue_sprite_in_layer(current_object);
		queue_sprite_in_layer(current_object->ring_tally_player.bonus_label);
		cycle_ring_tally_backdrop_palette();
		queue_sprite_in_layer(current_object->ring_tally_player.backdrop);
		queue_sprite_in_layer(current_object->ring_tally_player.ring_icon);
		queue_panel_digits();
		return;
	case PANEL_NO_BONUS:
		queue_sound(SOUND_TALLY_NO_BONUS);
		current_object->ring_tally_player.step++;
		/* fall through */
	case PANEL_NO_BONUS_SHOW:
		current_object->sprite_frame = current_object->ring_tally_player.result_frames->no_bonus_frame;
		queue_sprite_in_layer(current_object);
		queue_sprite_in_layer(current_object->ring_tally_player.bonus_label);
		queue_sprite_in_layer(current_object->ring_tally_player.ring_icon);
		queue_panel_digits();
		return;
	}
}

/* the panel's digit sprites to the rings counted so far */
static void show_rings_counted(void)
{
	show_number(current_object->ring_tally_player.units_digit, current_object->ring_tally_player.tens_digit,
	            current_object->ring_tally_player.hundreds_digit, ring_tally_digits,
	            current_object->ring_tally_player.rings_counted);
}

/* Draws the panel (leading zeros hidden) and every 2 frames shows one more ring up to ring_total
   (rings_counted and ring_total compare as signed bytes); then it counts out of
   ring_tally_panels_counting (the last sets ring_tally_counted) and goes to the bonus step, or past it. */
void update_ring_tally_panel_count_up(void)
{
	queue_sprite_in_layer(current_object);
	queue_sprite_in_layer(current_object->ring_tally_player.ring_icon);
	queue_panel_digits();
	current_object->ring_tally_player.step_delay--;
	if (current_object->ring_tally_player.step_delay != 0)
		return;
	if (current_object->ring_tally_player.rings_counted >= current_object->ring_tally_player.ring_total)
	{
		game->ring_tally_panels_counting--;
		if (game->ring_tally_panels_counting == 0)
			game->ring_tally_counted = 1;
		current_object->ring_tally_player.step++;
		if (current_object->tally_gets_bonus == 0)
			current_object->ring_tally_player.step += PANEL_NO_BONUS - PANEL_BONUS;
	}
	show_rings_counted();
	current_object->ring_tally_player.step_delay = 2;
	current_object->ring_tally_player.rings_counted++;
}

/* Every 2 frames the panel's backdrop (the concentric squares) takes the next of
   the 7 ring_tally_backdrop_palettes. */
void cycle_ring_tally_backdrop_palette(void)
{
	struct object *backdrop = NULL;

	current_object->ring_tally_player.palette_delay--;
	if (current_object->ring_tally_player.palette_delay != 0)
		return;
	current_object->ring_tally_player.palette_delay = 2;
	current_object->ring_tally_player.palette_index++;
	if (current_object->ring_tally_player.palette_index < 0 || current_object->ring_tally_player.palette_index > 6)
		current_object->ring_tally_player.palette_index = 0;
	backdrop = current_object->ring_tally_player.backdrop;
	backdrop->sprite_palette = ring_tally_backdrop_palettes[current_object->ring_tally_player.palette_index] | PALETTE_MARK;
}
