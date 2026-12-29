/**
 *    Name:        arcade/coins.c
 *    Description: coins and credits: the coin inputs and counters, the credits and start prompts drawn outside a game
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

#define CREDIT_BLOCKS        3u
#define MAX_CREDITS          9        /* what a credit block holds */
#define FREE_PLAY_ADDER      1u       /* the bonus_adder setting that means free play */
#define SHARED_COIN_COUNTER  0xFCu    /* shared_coin_counter's mark: both chutes take the same coins */
#define LAMP_EVENT_COIN      0x11u    /* the lamps' event for a coin */
#define COIN_PULSE_FRAMES    6u       /* a coin counter's pulse: so long on, and so long off */
#define JOIN_PAID            0xFFFFFFFFu    /* pay_and_join: paid for */
#define KEPT_HIGH_BYTE       0xFF00u  /* of the bookkeeping's coin credits, when credit_pool goes into the low one */

/* the texts of a start prompt, in prompt_texts */
enum start_prompt
{
	PROMPT_PUSH_START,
	PROMPT_INSERT_MORE,
	PROMPT_INSERT_COIN,
	PROMPT_TWO_CREDITS,
};

/* A chute's coin counter as at the start, with its coins a coin. */
static void set_up_coin_counter(uint32_t chute, uint8_t multiplier)
{
	game->coin_counters[chute] = (struct coin_counter){ .chute_multiplier = multiplier };
}

/* From init_system: the settings into credit_coin_cost, credits_per_start, the chute multipliers,
   bonus_adder (1 is free_play), health_setting and starting_health; coin counters and sounds cleared;
   shared_coin_counter marked when both multipliers match. The credit blocks get back their credits
   from saved_credits (no coins, at most 9). */
void apply_settings(void)
{
	struct saved_bookkeeping saved;

	game->credit_coin_cost = game->setting_coins_per_credit;
	game->credits_per_start = game->setting_credits_to_start;
	game->health_setting = game->setting_difficulty;
	game->starting_health = starting_health_by_vitality[game->setting_initial_vitality & 3u];
	set_up_coin_counter(0u, game->setting_chute_1_multiplier);
	set_up_coin_counter(1u, game->setting_chute_2_multiplier);
	game->service_coin_sounds = 0u;
	game->coin_sounds = 0u;
	game->shared_coin_counter = game->coin_counters[1].chute_multiplier == game->coin_counters[0].chute_multiplier ? SHARED_COIN_COUNTER : 0u;
	game->bonus_adder = game->setting_bonus_adder;
	game->free_play = game->bonus_adder == FREE_PLAY_ADDER;
	platform_bookkeeping_load(SAVED_BLOCK, &saved);
	for (uint32_t block = 0; block < CREDIT_BLOCKS; block++)
	{
		const int8_t credits = (int8_t)(saved.saved_credits[block] >> 8);    /* cut: read signed, so a saved byte over 127 passes the cap as it is */

		game->credit_blocks[block] = (struct credit_block){ .credits = credits > MAX_CREDITS ? MAX_CREDITS : credits };
	}
}

/* A coin sound still to play, played. */
static void play_pending_coin_sound(uint8_t *pending)
{
	if (*pending == 0u)
		return;
	queue_sound(SOUND_COIN);
	(*pending)--;
}

/* A service press: a service credit to every credit block the cabinet has in use, booked. Hands back how many. */
static uint16_t give_service_credits(void)
{
	uint16_t given = 0;
	struct saved_bookkeeping saved;

	switch (game->cabinet_config)
	{
	case CABINET_2_PLAYERS:
	case CABINET_3_PLAYERS:
		break;
	case CABINET_2_PLAYERS_OWN_CHUTES:
		given += add_service_credit(&game->credit_blocks[1]);
		break;
	case CABINET_3_PLAYERS_OWN_CHUTES:
	case CABINET_UNUSED:
		given += add_service_credit(&game->credit_blocks[2]);
		given += add_service_credit(&game->credit_blocks[1]);
		break;
	}
	given += add_service_credit(&game->credit_blocks[0]);
	platform_bookkeeping_load(SAVED_BLOCK, &saved);
	saved.service_credits += given;
	platform_bookkeeping_store(SAVED_BLOCK, &saved);
	return given;
}

/* A coin let go at a chute: the lamps' coin event, and the coin counted (add_coin). */
static uint16_t take_coin(uint32_t counter, uint32_t chute, struct credit_block *credit_block)
{
	platform_lamps_set(LAMP_EVENT_COIN);
	return add_coin(counter, chute, credit_block);
}

/* The coins of the chutes let go, each to its block by cabinet_config, booked. Hands back the credits they made.
   With chutes of their own the last chute's block comes first and the first chute's last. */
static uint16_t add_released_coins(uint32_t released)
{
	struct credit_block *credit_block = &game->credit_blocks[0];
	uint16_t added = 0;
	struct saved_bookkeeping saved;

	switch (game->cabinet_config)
	{
	case CABINET_2_PLAYERS:
	case CABINET_3_PLAYERS:
	case CABINET_UNUSED:
		/* the second chute has the second counter, unless the two share one */
		if ((released & INPUT_COIN_2) != 0u)
			added += take_coin(game->shared_coin_counter == 0u ? 1u : 0u, 1u, credit_block);
		break;
	case CABINET_2_PLAYERS_OWN_CHUTES:
		if ((released & INPUT_COIN_2) != 0u)
			added += take_coin(0u, 1u, credit_block);
		credit_block++;
		break;
	case CABINET_3_PLAYERS_OWN_CHUTES:
		if ((released & INPUT_COIN_3) != 0u)
			added += take_coin(0u, 2u, credit_block);
		credit_block++;
		if ((released & INPUT_COIN_2) != 0u)
			added += take_coin(0u, 1u, credit_block);
		credit_block++;
		break;
	}
	if ((released & INPUT_COIN_1) != 0u)
		added += take_coin(0u, 0u, credit_block);
	platform_bookkeeping_load(SAVED_BLOCK, &saved);
	saved.coin_credits += added;
	platform_bookkeeping_store(SAVED_BLOCK, &saved);
	return added;
}

/* At each VBLANK: clears the blocks' changed flags; unless free_play, plays one pending coin and one
   service sound (SOUND_COIN), gives the service credits on a service press (INPUT_TEST_MOVE),
   adds the coins of the chutes released (add_released_coins) and pulses the coin counters. */
void update_coins(void)
{
	uint16_t coin_credits = 0, service_credits = 0;
	uint32_t released = 0;

	for (uint32_t block = 0; block < CREDIT_BLOCKS; block++)
		game->credit_blocks[block].changed = 0u;
	if (game->free_play != 0u)
		return;
	play_pending_coin_sound(&game->coin_sounds);
	play_pending_coin_sound(&game->service_coin_sounds);
	if ((game->inputs_pressed & INPUT_TEST_MOVE) != 0u)
		service_credits = give_service_credits();
	released = game->inputs_released & (INPUT_COIN_1 | INPUT_COIN_2 | INPUT_COIN_3);
	if (released != 0u)
		coin_credits = add_released_coins(released);
	if (game->shared_coin_counter == 0u)
		pulse_coin_counter(1u, service_credits != 0u || coin_credits != 0u);
	pulse_coin_counter(0u, service_credits != 0u || coin_credits != 0u);
}

/* Pulses a chute's coin counter (the cabinet output of the same number): on and off for COIN_PULSE_FRAMES,
   once per pending coin. Then saves the credits (save_credits) when some were added this frame. */
void pulse_coin_counter(uint32_t chute, bool credits_added)
{
	struct coin_counter *counter = &game->coin_counters[chute];

	if (counter->on_frames == 0u && counter->off_frames == 0u)
	{
		if (counter->pending_coins != 0u)
		{
			counter->pending_coins--;
			platform_outputs_set(platform_outputs() | 1u << chute);
			counter->on_frames = COIN_PULSE_FRAMES;
			counter->off_frames = COIN_PULSE_FRAMES;
		}
	}
	else if (counter->on_frames == 0u)
		counter->off_frames--;
	else if (--counter->on_frames == 0u)
		platform_outputs_set(platform_outputs() & ~(1u << chute));
	if (credits_added)
		save_credits();
}

/* Gives credit_block a service credit unless it is full: changed flag, credits + 1,
   service_coin_sounds + 1, and its coins and bonus_coins cleared when it fills up. Hands back
   the credits given, 1 or 0. */
uint16_t add_service_credit(struct credit_block *credit_block)
{
	if (MAX_CREDITS <= credit_block->credits)
		return 0u;
	credit_block->changed = 1u;
	credit_block->credits++;
	game->service_coin_sounds++;
	if (MAX_CREDITS <= credit_block->credits)
	{
		credit_block->bonus_coins = 0u;
		credit_block->coins = 0u;
	}
	return 1u;
}

/* Counts a coin: one more in the bookkeeping of its chute (0 to 2), a pulse more pending for a coin counter
   (0 or 1). Unless credit_block is full: changed flag, coin_sounds + 1, and the counter's multiplier
   of coins, plus a bonus coin every bonus_adder, become credits at credit_coin_cost each,
   up to the maximum. Hands back the credits made. */
uint16_t add_coin(uint32_t counter, uint32_t chute, struct credit_block *credit_block)
{
	uint8_t multiplier = 0, coin_cost = 0, coins = 0;
	uint16_t made = 0;
	struct saved_bookkeeping saved;

	platform_bookkeeping_load(SAVED_BLOCK, &saved);
	saved.coin_chutes[chute]++;
	platform_bookkeeping_store(SAVED_BLOCK, &saved);
	game->coin_counters[counter].pending_coins++;
	if (MAX_CREDITS <= credit_block->credits)
		return 0u;
	credit_block->changed = 1u;
	game->coin_sounds++;
	multiplier = game->coin_counters[counter].chute_multiplier;
	if (game->bonus_adder != 0u)
	{
		coins = credit_block->bonus_coins + multiplier;
		while (game->bonus_adder <= coins)
		{
			credit_block->coins++;
			coins -= game->bonus_adder;
		}
		credit_block->bonus_coins = coins;
	}
	coin_cost = game->credit_coin_cost;
	coins = credit_block->coins + multiplier;
	do
	{
		if (coins < coin_cost)
		{
			credit_block->coins = coins;
			return made;
		}
		coins -= coin_cost;
		made++;
		credit_block->credits++;
	} while (credit_block->credits < MAX_CREDITS);
	credit_block->credits = MAX_CREDITS;
	credit_block->bonus_coins = 0u;
	credit_block->coins = 0u;
	return made;
}

/* Copies the coins and credits of the three credit blocks to saved_credits, then
   update_bookkeeping_checksum, then copies them to saved_credits_backup. */
void save_credits(void)
{
	static const enum saved_copy copies[2] = { SAVED_BLOCK, SAVED_BACKUP };

	for (uint32_t copy = 0; copy < 2u; copy++)
	{
		struct saved_bookkeeping saved;

		platform_bookkeeping_load(copies[copy], &saved);
		for (uint32_t block = 0; block < CREDIT_BLOCKS; block++)
			saved.saved_credits[block] = game->credit_blocks[block].coins | game->credit_blocks[block].credits << 8;
		platform_bookkeeping_store(copies[copy], &saved);
		if (copy == 0u)
			update_bookkeeping_checksum();
	}
}

/* A player's own count and start prompt, at their places. */
static void draw_own_credits(struct credit_block *credit_block, uint16_t count_position, uint16_t prompt_position)
{
	video_text_place text_position = video_text_named(count_position);

	draw_credit_count(credit_block, &text_position);
	blink_start_prompt(credit_block, start_prompt_texts, video_text_named(prompt_position));
}

/* Draws the credits outside a game, by cabinet_config: with common chutes block 1's count, the
   big prompt over the demos (blink_demo_prompt) and "2 credits 1 play" when credits_per_start is 2 (not
   in free play); with individual chutes each player's block: its count (draw_credit_count) and start
   prompt (blink_start_prompt). */
void draw_attract_credits(void)
{
	video_text_place text_position = { 0 };

	switch (game->cabinet_config)
	{
	case CABINET_2_PLAYERS:
	case CABINET_3_PLAYERS:
	case CABINET_UNUSED:
		text_position = video_text_named(common_credit_position[0]);
		draw_credit_count(&game->credit_blocks[0], &text_position);
		blink_demo_prompt();
		if (game->credits_per_start == 2u && game->free_play == 0u)
			print_text_at(two_credits_one_play_text, &text_position);
		break;
	case CABINET_2_PLAYERS_OWN_CHUTES:
		draw_own_credits(&game->credit_blocks[1], credit_position_p3[0], start_prompt_position_p3[0]);
		draw_own_credits(&game->credit_blocks[0], credit_positions_3p[0], start_prompt_positions_3p[0]);
		break;
	case CABINET_3_PLAYERS_OWN_CHUTES:
		draw_own_credits(&game->credit_blocks[2], credit_position_p3[0], start_prompt_position_p3[0]);
		draw_own_credits(&game->credit_blocks[1], credit_position_p2[0], start_prompt_position_p2[0]);
		draw_own_credits(&game->credit_blocks[0], credit_positions_3p[0], start_prompt_positions_3p[0]);
		break;
	}
}

/* Unused: a player's own count and start prompt erased. */
static void erase_own_credits(uint16_t count_position, uint16_t prompt_position)
{
	erase_credit_count(video_text_place_of(count_position));
	erase_start_prompt(video_text_place_of(prompt_position), start_prompt_texts);
}

/* Unused: the undo of draw_attract_credits by cabinet_config: erase_credit_count and erase_start_prompt
   at the common or per-player positions. It takes the positions as they are, not as text cells' (video_text_named), so its writes
   would miss the text map, and with individual chutes they are not all draw_attract_credits' ones. */
void erase_attract_credits(void)
{
	switch (game->cabinet_config)
	{
	case CABINET_2_PLAYERS:
	case CABINET_3_PLAYERS:
	case CABINET_UNUSED:
		erase_credit_count(video_text_place_of(common_credit_position[0]));
		erase_start_prompt(video_text_place_of(common_start_prompt_position[0]), common_start_prompt_texts);
		return;
	case CABINET_2_PLAYERS_OWN_CHUTES:
		erase_own_credits(credit_position_p2[0], start_prompt_position_p2[0]);
		erase_own_credits(credit_position_p3[0], start_prompt_positions_3p[0]);
		return;
	case CABINET_3_PLAYERS_OWN_CHUTES:
		erase_own_credits(credit_position_p3[0], start_prompt_position_p3[0]);
		erase_own_credits(credit_position_p2[0], start_prompt_position_p2[0]);
		erase_own_credits(credit_position_p3[0], start_prompt_positions_3p[0]);
		return;
	}
}

/* Every 16th frame redraws credit_block's start prompt at text_position: erased (the seats'
   outputs off) while bit 5 - frames_per_wait of frame_counter is set; else "Push start button" with
   free_play or enough credits, "Insert coin" with nothing in, or "Insert more coin" ("2 credits start"
   by turns when 2 are needed). */
void blink_start_prompt(struct credit_block *credit_block, const uint8_t *const *prompt_texts, video_text_place text_position)
{
	const uint32_t blink_bit = 5u - game->frames_per_wait;
	const uint8_t *text = prompt_texts[PROMPT_PUSH_START];

	if (game->frame_counter % 16u != 0u)
		return;
	if ((game->frame_counter & (1u << blink_bit)) != 0u)
	{
		platform_outputs_set(platform_outputs() & ~(SEAT_OUTPUT_1 | SEAT_OUTPUT_2));
		erase_text_lines(&text, &text_position);
		return;
	}
	if (game->free_play == 0u && game->credits_per_start > credit_block->credits)
	{
		if (credit_block->coins == 0u && credit_block->credits == 0u)
			text = prompt_texts[PROMPT_INSERT_COIN];
		else if (game->credits_per_start == 2u && (game->frame_counter & (1u << (blink_bit + 1u))) != 0u)
			text = prompt_texts[PROMPT_TWO_CREDITS];
		else
			text = prompt_texts[PROMPT_INSERT_MORE];
	}
	print_text_lines(&text, &text_position);
}

/* Unused: turns the seats' outputs off and erases prompt 1 of prompt_texts ("Insert more coin") at
   text_position (erase_text_lines). */
void erase_start_prompt(video_text_place text_position, const uint8_t *const *prompt_texts)
{
	const uint8_t *text = prompt_texts[PROMPT_INSERT_MORE];

	platform_outputs_set(platform_outputs() & ~(SEAT_OUTPUT_1 | SEAT_OUTPUT_2));
	erase_text_lines(&text, &text_position);
}

/* Redraws credit_block's count at text_position (draw_credit_count_now) the first time, while its bit of
   stage_init_flags (INIT_MESSAGE_1_ERASED to 3 for blocks 1 to 3) is clear, or when the block's changed flag is
   set. */
void draw_credit_count(struct credit_block *credit_block, video_text_place *text_position)
{
	uint32_t drawn = INIT_MESSAGE_1_ERASED;
	uint32_t old_flags = 0;

	if (credit_block != &game->credit_blocks[0])
	{
		drawn = INIT_MESSAGE_2_ERASED;
		if (credit_block != &game->credit_blocks[1])
			drawn = INIT_MESSAGE_3_ERASED;
	}
	old_flags = game->stage_init_flags;
	game->stage_init_flags = old_flags | drawn;
	if ((old_flags & drawn) == 0u || credit_block->changed != 0u)
		draw_credit_count_now(credit_block, text_position);
}

/* the text cell 'cells' to the right of place */
static video_text_place text_beside(video_text_place place, int32_t cells)
{
	video_text_move(&place, cells);
	return place;
}

/* Draws credit_block's count at text_position: "Free play" with
   free_play; else "credit" ("credits" from 2), the count as two BCD digits (one below 10), then the
   coins toward the next credit as a small fraction over credit_coin_cost (draw_fraction), cleared when
   none or when a credit costs 1 coin. */
void draw_credit_count_now(struct credit_block *credit_block, video_text_place *text_position)
{
	const uint8_t credits = credit_block->credits;
	const uint8_t *text = free_play_text;
	const uint8_t tens = (credits / 10u) << 4;
	uint16_t cell = 0;

	if (game->free_play != 0u)
	{
		print_text_here(&text, text_position);
		return;
	}
	text = credits_label_text;
	cell = print_text_here(&text, text_position);
	if (credits >= 2u)
		video_text_word(text_beside(*text_position, -2), VIDEO_TEXT_CHARACTER(cell, 's'));
	if (tens == 0u)
	{
		video_text_word(text_beside(*text_position, 1), 0u);
		video_text_left(text_position);
	}
	draw_credit_digits(tens | credits % 10u, cell, *text_position);
	video_text_move(text_position, 2u);
	if (game->credit_coin_cost != 1u && credit_block->coins != 0u)
		draw_fraction(0u, credit_block->coins, game->credit_coin_cost, text_position);
	else
		video_text_words(*text_position, 0u, 0u);
}

/* four rows of a digit, 8 pixels each, the top one in the low byte */
static uint32_t four_rows(const uint8_t *rows)
{
	return rows[0] | rows[1] << 8 | rows[2] << 16 | (uint32_t)rows[3] << 24;    /* cut: the top row reaches bit 31, past an int */
}

/* Unused: hands back the pixel rows of a small fraction: numerator_top_rows and numerator_bottom_rows
   from fraction_digit_font for numerator, 3 rows higher, and denominator_top_rows and
   denominator_bottom_rows for denominator ORed with the slash (fraction_slash_top_rows,
   fraction_slash_bottom_rows). */
void build_fraction_glyph(uint32_t numerator, uint32_t denominator, uint32_t *p_numerator_top_rows, uint32_t *p_numerator_bottom_rows, uint32_t *p_denominator_top_rows, uint32_t *p_denominator_bottom_rows)
{
	const uint8_t *numerator_rows = &fraction_digit_font[numerator * 8u + 3u];
	const uint8_t *denominator_rows = &fraction_digit_font[denominator * 8u];

	*p_numerator_top_rows = four_rows(numerator_rows);
	*p_numerator_bottom_rows = four_rows(numerator_rows + 4);
	*p_denominator_top_rows = four_rows(denominator_rows) | fraction_slash_top_rows[0];
	*p_denominator_bottom_rows = four_rows(denominator_rows + 4) | fraction_slash_bottom_rows[0];
}

/* Unused: blanks the credit line at text_position: erase_text_here over credits_label_text ("credit "),
   then over the record after it, the 4 cells of the count and fraction. Only erase_attract_credits calls
   it. */
void erase_credit_count(video_text_place text_position)
{
	const uint8_t *text = credits_label_text;

	erase_text_here(0u, &text, &text_position);
	erase_text_here(0u, &text, &text_position);
}

/* credit_pool into the low byte of a copy's coin credits */
static void save_credit_pool(enum saved_copy copy)
{
	struct saved_bookkeeping saved;

	platform_bookkeeping_load(copy, &saved);
	saved.coin_credits = (saved.coin_credits & KEPT_HIGH_BYTE) | game->credit_pool;
	platform_bookkeeping_store(copy, &saved);
}

/* Unused: unless free_play, adds credits_to_add to credit_pool, at most 9 (credit_pool_coins cleared at
   the cap), and copies it to the bookkeeping's coin credits and its backup copy around
   update_bookkeeping_checksum. Hands back the credits added (0 with free play). */
uint8_t add_to_credit_pool(uint8_t credits_to_add)
{
	const uint8_t new_total = credits_to_add + game->credit_pool;

	if (game->free_play != 0u)
		return 0u;
	if ((int8_t)new_total >= MAX_CREDITS)    /* cut: a total over 127 counts as under the cap */
	{
		game->credit_pool_coins = 0u;
		credits_to_add -= new_total - MAX_CREDITS;
	}
	game->credit_pool += credits_to_add;
	save_credit_pool(SAVED_BLOCK);
	update_bookkeeping_checksum();
	save_credit_pool(SAVED_BACKUP);
	return credits_to_add;
}

/* Unused: unless free_play, takes credits_to_take from credit_pool and copies it to
   the bookkeeping's coin credits and its backup copy around update_bookkeeping_checksum. */
void take_from_credit_pool(uint8_t credits_to_take)
{
	if (game->free_play == 0u)
	{
		game->credit_pool -= credits_to_take;
		save_credit_pool(SAVED_BLOCK);
		update_bookkeeping_checksum();
		save_credit_pool(SAVED_BACKUP);
	}
}

/* The place of the current player's text, by the cabinet's number of players */
static video_text_place player_credit_text_place(const uint16_t *positions_2p, const uint16_t *positions_3p)
{
	const uint16_t *positions = (game->cabinet_config & CABINET_THREE_PLAYERS_BIT) != 0u ? positions_3p : positions_2p;

	return video_text_named(positions[current_object->player]);
}

/* The credit block the current player plays from: the common one, or its own with chutes of their own */
static struct credit_block *player_credit_block(void)
{
	switch (game->cabinet_config)
	{
	case CABINET_2_PLAYERS:
	case CABINET_3_PLAYERS:
	case CABINET_UNUSED:
		return &game->credit_blocks[0];
	case CABINET_2_PLAYERS_OWN_CHUTES:
	case CABINET_3_PLAYERS_OWN_CHUTES:
		return &game->credit_blocks[current_object->player];
	default:
		unreachable();
	}
}

/* The credits the current player can use, drawn at once: those of block 1, or of the player's own block
   with chutes of their own. */
void draw_player_credits(void)
{
	video_text_place place = player_credit_text_place(credit_positions_2p, credit_positions_3p);

	draw_credit_count_now(player_credit_block(), &place);
}

/* Blinks the start prompt (blink_start_prompt, start_prompt_texts) at the player's prompt position, with
   the credits of player_credit_block. */
void draw_player_start_prompt(void)
{
	blink_start_prompt(player_credit_block(), start_prompt_texts, player_credit_text_place(start_prompt_positions_2p, start_prompt_positions_3p));
}

/* The bit of inputs_pressed a player (0 to 2) joins with: its start button, or its trackball button on a
   cabinet with no start buttons. */
uint32_t join_button(uint32_t player)
{
	static const uint32_t starts[3] = { INPUT_1P_START, INPUT_2P_START, INPUT_3P_START };
	static const uint32_t trackball_buttons[3] = { INPUT_1P_JUMP, INPUT_2P_JUMP, INPUT_3P_JUMP };

	return game->setting_no_start_buttons != 0u ? trackball_buttons[player] : starts[player];
}

/* The credit block the current player pays cost from, when it holds that much and the player's button was just
   pressed; else NULL. */
static struct credit_block *joining_credit_block(uint8_t cost)
{
	const uint32_t player = current_object->player;
	uint32_t block = 0;

	switch (game->cabinet_config)
	{
	case CABINET_2_PLAYERS:
	case CABINET_3_PLAYERS:
	case CABINET_UNUSED:
		break;
	case CABINET_2_PLAYERS_OWN_CHUTES:
		if (player > 1u)
			return NULL;
		block = player;
		break;
	case CABINET_3_PLAYERS_OWN_CHUTES:
		if (player > 2u)
			return NULL;
		block = player;
		break;
	default:
		unreachable();
	}
	if (game->credit_blocks[block].credits < cost)
		return NULL;
	if ((game->inputs_pressed & join_button(player % 3u)) == 0u)
		return NULL;
	return &game->credit_blocks[block];
}

/* Joins the player when it has cost credits (none on free play) and its button is newly pressed
   (joining_credit_block): credits taken, the lamps' event of the player, its seat's output off on 2-player
   setups, credits saved, JOIN_PAID handed back; else 0. */
uint32_t pay_and_join(uint8_t cost)
{
	struct credit_block *credit_block = NULL;
	uint8_t lamp_event = 5u;

	if (game->free_play != 0u)
		cost = 0u;
	credit_block = joining_credit_block(cost);
	if (credit_block == NULL)
		return 0u;
	credit_block->credits -= cost;
	credit_block->bonus_coins = 0u;
	if (current_object->player == 0u)
		lamp_event = 1u;
	else if (current_object->player == 1u)
		lamp_event = 3u;
	platform_lamps_set(lamp_event);
	if (current_player->state == PLAYER_CONTINUE)
		platform_lamps_set(lamp_event);
	if ((game->cabinet_config & CABINET_THREE_PLAYERS_BIT) == 0u)
		platform_outputs_set(platform_outputs() & ~(current_object->player == 0u ? SEAT_OUTPUT_1 : SEAT_OUTPUT_2));
	save_credits();
	return JOIN_PAID;
}
