/**
 *    Name:        scenes/ranking.c
 *    Description: the ranking: entering initials at game over, loading and resetting the table, the TOP15 display
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

#define RANKS        15        /* the TOP15 records, the lowest first */
#define ENTRY_PIECES 4         /* of a ranking entry: three letters and the end mark */
#define LETTERS      3         /* the initials of a record */
#define END_MARK_PLACE LETTERS    /* of the cursor: after the three letters */
#define DIAL_MIDDLE  128       /* half way into a place or a letter, of 256 */
#define PORTRAIT_STEPS 20      /* of a portrait's animation in the TOP15 */
#define RANKING_SCORE_BITS 0x7FFF    /* of a record's rings, what is shown */
#define SPREAD_LENGTH (FIXED(1) / 8)      /* between the TOP15 title's letters */
#define DRIFT_SPEED   (FIXED(1) / 256)    /* gained by the TOP15 background each frame */

/* ranking letter codes ('a'-'z' are 0-25, the last one is the blank) and the places of the digits in
   ranking_letter_sprites */
enum ranking_letter
{
	LETTER_DIGIT_0 = 32,    /* of ranking_letter_sprites: the score's digits */
	LETTER_DIGIT_3 = 35,
	LETTER_BLANK = 43,
	LETTER_COUNT = 44
};

/* the colours of what the ranking draws */
#define PALETTE_RANKING_TEXT   0x8AD0u    /* letters, rank, stage and initials */
#define PALETTE_RANKING_SCORE  0x8AC0u
#define PALETTE_RANKING_NAME   0x8B10u
#define PALETTE_TOP15          0x8B20u
#define PALETTE_OUT_OF_RANK    0x8F70u

/* a piece of a player's ranking entry: the pieces are objects of the small size */
static struct object *entry_piece(uint8_t player, int number)
{
	return &game->ranking_entries[player].pieces[number];
}

/* where a player's entry is across the screen: the second half of ranking_entry_x is for the cabinet of
   two players */
static uint16_t ranking_entry_x_of(uint8_t player)
{
	return ranking_entry_x[(game->cabinet_config & 1) == 0 ? player + 3 : player];
}

/* the size of a trackball movement; a bug kept: that of -32768 stays negative */
static int16_t movement_size(int16_t movement)
{
	return movement < 0 ? -movement : movement;
}

/* Starts a player's ranking entry at game over: rings below every record give OUT OF RANK! for 120
   frames; else the player's ranking entry (three letters and an end mark) with rank, rings, character,
   stages_reached and 1200 frames of time. Sets the player's
   bit in ranking_entry_players. The rank is RANKS for out of rank, 0 for the best. */
void start_ranking_entry(void)
{
	const struct ranking_record *records = game->ranking_records;
	struct object *entry = NULL, *piece = NULL, *previous = NULL;
	uint8_t player = 0;
	uint16_t rank = RANKS;
	int16_t rings = 0;
	int i;

	current_player->game_over_done = 0;
	rings = current_player->rings;
	for (i = 0; i < RANKS && rings >= records[i].rings; i++)
		rank--;
	player = current_object->player;
	game->ranking_entry_players |= 1u << player;
	entry = &game->ranking_entries[player].entry;
	if (rank == RANKS)
	{
		entry->screen_x = ranking_entry_x_of(player);
		entry->ranking_entry.out_of_rank_timer = 120;
		entry->ranking_entry.player_block = current_player;
		entry->ranking_entry.out_of_rank = 1;
		return;
	}
	entry->child = entry_piece(player, 0);
	init_object(entry);
	for (i = 0; i < ENTRY_PIECES; i++)
	{
		piece = entry_piece(player, i);
		piece->child = entry_piece(player, i + 1);
		init_piece(piece);
	}
	piece->child = NULL;
	entry->ranking_entry.player_block = current_player;
	entry->ranking_entry.player_number = player;
	entry->screen_x = ranking_entry_x_of(player);
	entry->screen_y = 208;
	entry->ranking_entry.button_bit = ranking_entry_buttons[player];
	entry->ranking_entry.time_left = 1200;
	entry->ranking_entry.rank = rank;
	entry->ranking_entry.character = current_object->kind;
	entry->ranking_entry.rings = current_player->rings;
	entry->ranking_entry.stages_reached = current_player->stages_reached;
	entry->ranking_entry.out_of_rank = 0;
	previous = entry;
	for (i = 0; i < LETTERS; i++)
	{
		piece = previous->child;
		piece->sprite_frame = PICTURE_RANKING_LETTERS;
		piece->screen_x = previous->screen_x + 13;
		piece->screen_y = previous->screen_y;
		piece->sprite_palette = PALETTE_RANKING_TEXT;
		piece->ranking_letter.dial_fraction = DIAL_MIDDLE;
		previous = piece;
	}
	piece = previous->child;
	piece->screen_x = previous->screen_x + 13;
	piece->screen_y = previous->screen_y;
	piece->sprite_frame = PICTURE_RANKING_LETTERS_END_KEY;
	piece->sprite_palette = PALETTE_RANKING_TEXT;
}

/* A player's ranking entry, while the player is in PLAYER_GAME_OVER: OUT OF RANK! blinks for out_of_rank_timer, then
   game_over_done; else the button goes to the next letter (the cursor, up to 3) or on the
   end mark saves (enter_ranking_initials_save_record); enter_ranking_initials_count_down does the rest. */
void enter_ranking_initials(void)
{
	struct object *entry = NULL;
	const uint8_t player = current_object->player;

	if ((game->ranking_entry_players & (1u << player)) == 0)
		return;
	entry = &game->ranking_entries[player].entry;
	if (entry->ranking_entry.out_of_rank != 0)
	{
		if (entry->ranking_entry.out_of_rank_timer-- == 0)
		{
			entry->ranking_entry.player_block->game_over_done = 1;
			game->ranking_entry_players &= ~(1u << current_object->player);
			return;
		}
		if (entry->ranking_entry.out_of_rank_timer % 4 != 0)
			queue_string_at(entry->screen_x, 200, PALETTE_OUT_OF_RANK, SCALE_FULL, out_of_rank_text);
		return;
	}
	if ((game->inputs_pressed & (1u << entry->ranking_entry.button_bit)) == 0)
	{
		enter_ranking_initials_count_down(entry);
		return;
	}
	if (entry->ranking_entry.cursor_place == END_MARK_PLACE)
	{
		enter_ranking_initials_save_record(entry);
		return;
	}
	entry->ranking_entry.cursor_place++;
	if (entry->ranking_entry.cursor_place > END_MARK_PLACE)
		entry->ranking_entry.cursor_place = END_MARK_PLACE;
	enter_ranking_initials_count_down(entry);
}

/* the letter code into the entry's initial 'slot' (0-2) */
static void set_ranking_initial(struct object *entry, uint8_t slot, uint8_t letter_code)
{
	if (slot == 0)
		entry->ranking_entry.first_initial = letter_code;
	else if (slot == 1)
		entry->ranking_entry.second_initial = letter_code;
	else if (slot == 2)
		entry->ranking_entry.third_initial = letter_code;
}

/* Trackball x moves the fine cursor; on a new place it goes to the middle of it. */
static void move_ranking_cursor(struct object *object, int16_t movement)
{
	const int16_t position = object->ranking_entry.cursor + movement;

	object->ranking_entry.cursor = position;
	if (position < 0)
		object->ranking_entry.cursor = 0;
	if (object->ranking_entry.last_cursor_place != object->ranking_entry.cursor_place)
	{
		object->ranking_entry.cursor_fraction = DIAL_MIDDLE;
		object->ranking_entry.last_cursor = object->ranking_entry.cursor;
	}
}

/* Trackball y changes the letter of the chosen piece, the one at slot. */
static void change_ranking_letter(struct object *piece, struct object *entry, uint8_t slot, int16_t movement)
{
	const int16_t position = piece->ranking_letter.dial + movement;

	piece->ranking_letter.dial = position;
	if (position < 0)
		piece->ranking_letter.code = LETTER_BLANK;
	if (piece->ranking_letter.code > LETTER_BLANK)
		piece->ranking_letter.code = 0;
	if (piece->ranking_letter.shown_code != piece->ranking_letter.code)
		piece->ranking_letter.dial_fraction = DIAL_MIDDLE;
	piece->ranking_letter.shown_code = piece->ranking_letter.code;
	set_ranking_initial(entry, slot, piece->ranking_letter.code);
}

/* The three letters and the end mark after the third, the chosen one blinking. */
static void draw_ranking_entry_pieces(void)
{
	const struct object *last_letter = NULL;
	struct object *letter = NULL, *end_mark = NULL;
	int i;

	letter = &game->ranking_entries[current_object->player].entry;
	for (i = 0; i < LETTERS; i++)
	{
		letter = letter->child;
		if (!letter->ranking_letter.chosen)
			queue_sprite_on_top(letter);
		else
		{
			letter->ranking_letter.chosen = 0;
			letter->sprite_frame = ranking_letter_sprites[letter->ranking_letter.code];
			letter->ranking_letter.blink_count++;
			if (letter->ranking_letter.blink_count % 4 != 0)
				queue_sprite_on_top(letter);
		}
	}
	last_letter = letter;
	end_mark = letter->child;
	if (end_mark->ranking_letter.chosen)
	{
		end_mark->ranking_letter.chosen = 0;
		if (end_mark->ranking_letter.blink_count-- == 0)
		{
			end_mark->ranking_letter.blink_count = 3;
			return;
		}
	}
	end_mark->screen_x = last_letter->screen_x + 24;
	end_mark->screen_y = last_letter->screen_y;
	queue_sprite_on_top(end_mark);
}

/* The ranking entry's frame: time_left counts down (at 0 the record is saved), with the seconds and the
   rank drawn above. Trackball x moves a fine cursor between the letters and the end mark, 256 to a
   place. Trackball y changes the chosen letter the same way, 256 to a letter. The chosen piece blinks. */
void enter_ranking_initials_count_down(struct object *entry)
{
	const struct trackball_motion *trackball = NULL;
	int16_t dx = 0, dy = 0;
	struct object *chosen = NULL;
	uint8_t slot = 0;
	int i;

	if (entry->ranking_entry.time_left-- == 0)
	{
		enter_ranking_initials_save_record(entry);
		return;
	}
	queue_string_at(entry->screen_x, entry->screen_y - 32, PALETTE_RANKING_TEXT, SCALE_FULL,
	                countdown_second_texts[entry->ranking_entry.time_left / 60]);
	queue_string_at(entry->screen_x + 32, entry->screen_y - 32, PALETTE_RANKING_TEXT, SCALE_FULL,
	                ranking_rank_texts[entry->ranking_entry.rank]);
	trackball = &game->trackballs[entry->ranking_entry.player_number];
	dx = trackball->x;
	dy = trackball->y;
	if (movement_size(dy) < movement_size(dx))
		move_ranking_cursor(entry, dx);
	slot = entry->ranking_entry.cursor_place;
	if (slot > END_MARK_PLACE)
	{
		slot = END_MARK_PLACE;
		entry->ranking_entry.cursor_place = slot;
	}
	chosen = entry;
	for (i = 0; i <= slot; i++)
		chosen = chosen->child;
	chosen->ranking_letter.chosen = 1;
	if (slot != END_MARK_PLACE && dy != 0)
		change_ranking_letter(chosen, entry, slot, dy);
	draw_ranking_entry_pieces();
}

/* Ends the entry (game_over_done): if the rings beat the lowest record, the lower records move down one
   and the new one goes in (initials 'sex', 'xxx', 'x x' and 'xx ' become 'tak'), and the ranking
   is saved. Clears the player's bit in ranking_entry_players. */
void enter_ranking_initials_save_record(struct object *entry)
{
	struct ranking_record *records = game->ranking_records;
	int16_t rings = 0;
	uint32_t initials = 0;
	uint16_t above = 0;
	int place = 0;

	entry->ranking_entry.player_block->game_over_done = 1;
	rings = entry->ranking_entry.rings;
	if (rings < records[0].rings)
	{
		game->ranking_entry_players &= ~(1u << current_object->player);
		return;
	}
	for (above = RANKS - 1; above != 0; above--)
	{
		if (rings < records[place + 1].rings)
			break;
		records[place] = records[place + 1];
		place++;
	}
	initials = entry->ranking_entry.initials;
	if (initials == INITIALS_SEX || initials == INITIALS_XXX || initials == INITIALS_X_X || initials == INITIALS_XX_)
		entry->ranking_entry.initials = INITIALS_TAK;
	records[place].rings = entry->ranking_entry.rings;
	records[place].character = entry->ranking_entry.character;
	records[place].stages_reached = entry->ranking_entry.stages_reached;
	records[place].first_initial = entry->ranking_entry.first_initial;
	records[place].second_initial = entry->ranking_entry.second_initial;
	records[place].third_initial = entry->ranking_entry.third_initial;
	records[place].initials_end = entry->ranking_entry.initials_end;
	ranking_save();
	game->ranking_entry_players &= ~(1u << current_object->player);
}

/* Loads the ranking the platform saved, when its checksum holds; else reset_ranking. */
void load_ranking(void)
{
	struct saved_ranking record;

	platform_ranking_load(&record);
	if (platform_ranking_checksum() != platform_ranking_crc(&record))
		reset_ranking();
	else
		ranking_restore(&record);
}

/* Fills ranking with default_ranking's 15 records (their ASCII initials through
   ascii_to_ranking_letter), then has the platform save it with its checksum. */
void reset_ranking(void)
{
	const struct default_ranking_record *defaults = default_ranking;
	struct ranking_record *records = game->ranking_records;
	int i;

	for (i = 0; i < RANKS; i++)
	{
		records[i].rings = defaults[i].rings;
		records[i].character = defaults[i].character_and_stages;    /* cut: the low byte */
		records[i].stages_reached = defaults[i].character_and_stages >> 8;
		records[i].first_initial = ascii_to_ranking_letter(defaults[i].first_letter);
		records[i].second_initial = ascii_to_ranking_letter(defaults[i].second_letter);
		records[i].third_initial = ascii_to_ranking_letter(defaults[i].third_letter);
		records[i].initials_end = defaults[i].letters_end;
	}
	ranking_save();
}

/* Turns an initial of default_ranking into a ranking letter code: 'a'-'z', ' ' and '3'; a bug kept: any other
   character hangs in an endless loop. */
uint8_t ascii_to_ranking_letter(uint8_t letter)
{
	if (letter >= 'a' && letter < 128)    /* ASCII only */
		return letter - 'a';
	if (letter == ' ')
		return LETTER_BLANK;
	while (letter != '3')
	{
	}
	return LETTER_DIGIT_3;
}

/* Starts the TOP15 screen: the display object at 160,-420 over the picture of the ground layer. */
void start_ranking_display(void)
{
	struct object *display = allocate_object_or_start_list();

	display->parent = current_object;
	display->child = NULL;
	init_object(display);
	show_ground_layer_picture();
	display->screen_x = 160;
	display->screen_y = -420;
	display->handler = build_ranking_display;
}

/* one sprite of a TOP15 row */
static void set_row_sprite(struct object *sprite, int column, uint16_t frame, uint16_t palette)
{
	sprite->screen_x = column;
	sprite->sprite_frame = frame;
	sprite->sprite_palette = palette;
}

/* Builds the TOP15 screen once: for each of the 15 records (lowest first, rows 15 up to 1) a row of 12
   sprites (rank, initials, portrait, name, four score digits, stage) run by ranking_row_update; the five
   title letters (ranking_title_spin_in), ranking_title_layout toggled; then ranking_display_scroll_in. */
void build_ranking_display(void)
{
	struct object *last = NULL;
	struct object *made = NULL;
	/* the title's O, 1, T and 5: the P is the first one */
	static const uint16_t title_frames[4] = { PICTURE_RANKING_LETTERS_14, PICTURE_RANKING_LETTERS_33, PICTURE_RANKING_LETTERS_19, PICTURE_RANKING_LETTERS_37 };
	const struct ranking_record *records = game->ranking_records;
	const struct ranking_row_number *numbers = ranking_row_numbers;
	struct object *sprite = NULL;    /* where a spawn fails, the rows go on writing the last sprite */
	int row, i;

	current_object->ranking_display.drift_direction = 384;
	current_object->handler = ranking_display_scroll_in;
	for (row = 0; row < RANKS; row++)
	{
		const struct ranking_record *record = &records[row];
		uint16_t score = 0;
		uint8_t character = 0;

		game->spawn_count = 12;    /* the row's sprites */
		made = spawn_object_with_pieces(&last);
		sprite = object_or_held(made, sprite);
		set_row_sprite(sprite, 12, ranking_letter_sprites[numbers[row].tens_code], PALETTE_RANKING_TEXT);
		sprite->ranking_row.row = RANKS - row;
		sprite->handler = ranking_row_update;
		sprite = sprite->child;
		set_row_sprite(sprite, 24, ranking_letter_sprites[numbers[row].units_code], PALETTE_RANKING_TEXT);
		score = record->rings & RANKING_SCORE_BITS;
		sprite = sprite->child;
		set_row_sprite(sprite, 192, ranking_letter_sprites[score / 1000 + LETTER_DIGIT_0], PALETTE_RANKING_SCORE);
		sprite = sprite->child;
		set_row_sprite(sprite, 204, ranking_letter_sprites[score % 1000 / 100 + LETTER_DIGIT_0], PALETTE_RANKING_SCORE);
		sprite = sprite->child;
		set_row_sprite(sprite, 216, ranking_letter_sprites[score % 100 / 10 + LETTER_DIGIT_0], PALETTE_RANKING_SCORE);
		sprite = sprite->child;
		set_row_sprite(sprite, 228, ranking_letter_sprites[score % 10 + LETTER_DIGIT_0], PALETTE_RANKING_SCORE);
		character = record->character % 3;
		sprite = sprite->child;
		sprite->sprite_flags |= SPRITE_OPAQUE;
		sprite->screen_x = 104;
		sprite->sprite_palette = ranking_portrait_palettes[character];
		sprite->character_portrait.character = character;
		sprite = sprite->child;
		set_row_sprite(sprite, 150, ranking_name_sprites[character], PALETTE_RANKING_NAME);
		sprite = sprite->child;
		set_row_sprite(sprite, 276, ranking_stage_sprites[(record->stages_reached + 8) % 9], PALETTE_RANKING_TEXT);    /* from stage 1's */
		sprite = sprite->child;
		set_row_sprite(sprite, 48, ranking_letter_sprites[record->first_initial % LETTER_COUNT], PALETTE_RANKING_TEXT);
		sprite = sprite->child;
		set_row_sprite(sprite, 60, ranking_letter_sprites[record->second_initial % LETTER_COUNT], PALETTE_RANKING_TEXT);
		sprite = sprite->child;
		set_row_sprite(sprite, 72, ranking_letter_sprites[record->third_initial % LETTER_COUNT], PALETTE_RANKING_TEXT);
	}
	game->spawn_count = 5;    /* the title's letters */
	made = spawn_object_with_pieces(&last);
	sprite = object_or_held(made, sprite);
	game->ranking_title_layout = (game->ranking_title_layout + 1) & 1;
	sprite->screen_x = 160;
	sprite->screen_y = 112;
	sprite->sprite_scale = SCALE_FULL / 16;
	sprite->sprite_frame = PICTURE_RANKING_LETTERS_15;
	sprite->sprite_palette = PALETTE_TOP15;
	sprite->handler = ranking_title_spin_in;
	for (i = 0; i < 4; i++)
	{
		sprite = sprite->child;
		sprite->sprite_frame = title_frames[i];
		sprite->sprite_palette = PALETTE_TOP15;
	}
}

/* The TOP15 letters spin in: scale + 2 up to twice their size, spin_angle + 8 a frame, the spread between
   them SPREAD_LENGTH that way; at full scale with direction DIRECTION_MINUS_X they pause
   (ranking_title_pause, 28 frames). */
void ranking_title_spin_in(void)
{
	if (current_object->sprite_scale < SCALE_FULL * 2)
		current_object->sprite_scale += 2;
	current_object->ranking_title.spin_angle = (current_object->ranking_title.spin_angle + 8) & DIRECTION_WRAP;
	direction_to_speed(SPREAD_LENGTH, current_object->ranking_title.spin_angle,
	                   &current_object->ranking_title.spread_x, &current_object->ranking_title.spread_y);
	if (current_object->sprite_scale < SCALE_FULL * 2 || current_object->ranking_title.spin_angle != DIRECTION_MINUS_X)
	{
		draw_ranking_title();
		return;
	}
	current_object->ranking_title.pause_timer = 28;
	current_object->handler = ranking_title_pause;
	ranking_title_pause();
}

/* Holds the TOP15 title for pause_timer (28) frames, then ranking_title_rise. */
void ranking_title_pause(void)
{
	if (current_object->ranking_title.pause_timer-- != 0)
	{
		draw_ranking_title();
		return;
	}
	current_object->handler = ranking_title_rise;
	ranking_title_rise();
}

/* Moves the TOP15 title up 1 pixel a frame to screen y 35, then leaves it to draw_ranking_title. */
void ranking_title_rise(void)
{
	current_object->screen_y--;
	if (current_object->screen_y > 35)
	{
		draw_ranking_title();
		return;
	}
	current_object->screen_y = 35;
	current_object->handler = draw_ranking_title;
	draw_ranking_title();
}

/* the title letter after 'letter', put at the first one's place and scale */
static struct object *next_title_letter(struct object *letter)
{
	letter = letter->child;
	letter->sprite_scale = current_object->sprite_scale;
	letter->screen_x = current_object->screen_x;
	letter->screen_y = current_object->screen_y;
	return letter;
}

/* Draws the five TOP15 letters at the first one's scale: the centre one, two at +-(spread_x, spread_y),
   and the outer two at +-2 spread_x with +-2 spread_y added along x (ranking_title_layout 0) or y (1). */
void draw_ranking_title(void)
{
	struct object *letter = current_object;

	queue_sprite(letter);
	letter = next_title_letter(letter);
	letter->screen_x += current_object->ranking_title.spread_x_int;
	letter->screen_y += current_object->ranking_title.spread_y_int;
	queue_sprite(letter);
	letter = next_title_letter(letter);
	letter->screen_x -= current_object->ranking_title.spread_x_int;
	letter->screen_y -= current_object->ranking_title.spread_y_int;
	queue_sprite(letter);
	letter = next_title_letter(letter);
	letter->screen_x += current_object->ranking_title.spread_x_int * 2;
	if (game->ranking_title_layout == 0)
		letter->screen_x += current_object->ranking_title.spread_y_int * 2;
	else
		letter->screen_y += current_object->ranking_title.spread_y_int * 2;
	queue_sprite(letter);
	letter = next_title_letter(letter);
	letter->screen_x -= current_object->ranking_title.spread_x_int * 2;
	if (game->ranking_title_layout == 0)
		letter->screen_x -= current_object->ranking_title.spread_y_int * 2;
	else
		letter->screen_y -= current_object->ranking_title.spread_y_int * 2;
	queue_sprite(letter);
}

/* Brings the TOP15 screen down 1 pixel a frame (screen_y up to 36) while the background drifts; then
   the portraits animate (rows_animate) and ranking_display_hold. */
void ranking_display_scroll_in(void)
{
	current_object->screen_y++;
	if (current_object->screen_y < 36)
	{
		drift_ranking_background();
		return;
	}
	current_object->ranking_display.rows_animate = 1;
	current_object->handler = ranking_display_hold;
	ranking_display_hold();
}

/* Holds the TOP15 screen for 300 frames (hold_timer), the background drifting, then tells the rows to
   remove themselves (rows_remove) and ends with ranking_display_end. */
void ranking_display_hold(void)
{
	current_object->ranking_display.hold_timer++;
	if (current_object->ranking_display.hold_timer <= 300)
	{
		drift_ranking_background();
		return;
	}
	current_object->ranking_display.rows_remove = 1;
	current_object->handler = ranking_display_end;
	drift_ranking_background();
}

/* a step of the drift in the current direction, and the ground layer to where it is */
static void step_ranking_background(void)
{
	int32_t gain_x = 0, gain_y = 0;

	direction_to_speed(DRIFT_SPEED, current_object->ranking_display.drift_direction, &gain_x, &gain_y);
	current_object->ranking_display.drift_x += gain_x;
	current_object->ranking_display.drift_y += gain_y;
	game->ground_layer_scroll_x_int = current_object->ranking_display.drift_x_int;
	game->ground_layer_scroll_y_int = current_object->ranking_display.drift_y_int;
}

/* Drifts the TOP15 background: the direction swings between 384 and 640 by 2 a frame, the drift gains
   DRIFT_SPEED that way and the ground layer scrolls to its whole part. A second number, swing, goes up and
   down as well and nothing uses it. */
void drift_ranking_background(void)
{
	if (current_object->ranking_display.drift_turning_back)
	{
		current_object->ranking_display.drift_direction -= 2;
		if (current_object->ranking_display.drift_direction < 384)
			current_object->ranking_display.drift_turning_back = 0;
	}
	else
	{
		current_object->ranking_display.drift_direction += 2;
		if (current_object->ranking_display.drift_direction > 640)
		{
			current_object->ranking_display.drift_turning_back = 1;
			current_object->ranking_display.drift_direction -= 2;
		}
	}
	if (!current_object->ranking_display.swing_falling)
	{
		current_object->ranking_display.swing += 8;
		if (current_object->ranking_display.swing > 768)
			current_object->ranking_display.swing_falling = 1;
	}
	if (current_object->ranking_display.swing_falling)
	{
		const uint16_t swing = current_object->ranking_display.swing;

		current_object->ranking_display.swing = swing - 8;
		if (swing < 8)
		{
			current_object->ranking_display.swing = 0;
			current_object->ranking_display.swing_falling = 0;
		}
	}
	step_ranking_background();
}

/* Sets ranking_done and removes the TOP15 display object (delete_object_and_children). */
void ranking_display_end(void)
{
	game->ranking_done = 1;
	delete_object_and_children();
}

/* the row's sprite after 'sprite', put at the row's screen y and queued on top */
static struct object *queue_next_row_sprite(struct object *sprite)
{
	sprite = sprite->child;
	sprite->screen_y = current_object->screen_y;
	queue_sprite_on_top(sprite);
	return sprite;
}

/* the portrait's frame at its step (the top row's second set) */
static void set_portrait_frame(struct object *portrait)
{
	const uint16_t *frames = ranking_portrait_frames[portrait->character_portrait.character];
	int step = portrait->character_portrait.step;

	if (current_object->ranking_row.row == 1)
		step += PORTRAIT_STEPS;
	portrait->sprite_frame = frames[step];
}

/* A TOP15 row: at the display's screen_y + row * 23, its 12 sprites on top (bucket 0); once
   rows_animate is set the portrait plays its ranking_portrait_frames (the second set of 20 for row 1),
   one every 2 frames; removed with its sprites when rows_remove is set. */
void ranking_row_update(void)
{
	const struct object *display = current_object->parent;
	struct object *sprite = NULL, *portrait = NULL;
	int i;

	current_object->ranking_row.animate = display->ranking_display.rows_animate;
	if (display->ranking_display.rows_remove != 0)
	{
		delete_object_and_children();
		return;
	}
	current_object->screen_y = display->screen_y;
	current_object->screen_y += current_object->ranking_row.row * 23;
	queue_sprite_on_top(current_object);
	sprite = current_object;
	for (i = 0; i < 5; i++)
		sprite = queue_next_row_sprite(sprite);
	portrait = sprite->child;
	portrait->screen_y = current_object->screen_y;
	if (current_object->ranking_row.animate == 0)
		set_portrait_frame(portrait);
	else if (portrait->character_portrait.frame_delay-- == 0)
	{
		portrait->character_portrait.frame_delay = 1;
		set_portrait_frame(portrait);
		if (portrait->character_portrait.step < PORTRAIT_STEPS - 1)
			portrait->character_portrait.step++;
	}
	queue_sprite_on_top(portrait);
	sprite = portrait;
	for (i = 0; i < 5; i++)
		sprite = queue_next_row_sprite(sprite);
}
