/**
 *    Name:        scenes/character_select.c
 *    Description: choosing a character: the PLAYER SELECT chooser at a new game and the chooser of a player joining
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

#define CHARACTERS      3
#define CHARACTER_POSES 4         /* of each in chooser_portrait_frames; the last one is "chosen" */
#define TAKEN_PALETTE   PALETTE_SHADOW_PLAIN    /* a portrait that cannot be chosen */
#define TURN_FRAMES     24        /* a turn of the chooser to the next character */
#define TURN_MOVEMENT   8         /* added up each frame the trackball moves */
#define TURN_PLACE      256       /* added up for one character further */
#define SIDE_SCALE      (SCALE_FULL * 3 / 4)    /* of the portraits at the sides */
#define BIG_TEXT_SCALE  (SCALE_FULL * 5 / 4)    /* of the countdowns' digits */
#define LAST_TITLE_PALETTE 12    /* of player_select_title_palettes */

/* the colours of what the choosers draw */
#define PALETTE_COUNTDOWN       0x8AD0u
#define PALETTE_HEADING         0x8D90u
#define PALETTE_CHARACTER_NAME  0x8DB0u
#define PALETTE_PLAYER_LABEL    0x8DA0u
#define PALETTE_SELECT_PANEL    0x8DC0u

/* the character's bit in characters_taken */
static uint32_t character_bit(uint32_t character)
{
	return 1u << character_taken_bits[character];
}

/* Has a player already taken this character? */
static bool character_taken(uint32_t character)
{
	return (game->characters_taken & character_bit(character)) != 0;
}

/* the character 'step' places from 'character', around the three */
static uint8_t wrap_character(int character, int step)
{
	const int next = character + step;

	return next < 0 ? CHARACTERS - 1 : next % CHARACTERS;
}

/* 'character', or the first one after it that nobody has taken */
static uint8_t first_free_character(uint8_t character)
{
	while (character_taken(character))
		character = wrap_character(character, 1);
	return character;
}

/* Adds the trackball's movement up on the side it goes to and starts the other side again. Returns the
   characters the chooser turns, to the right positive: one for each TURN_PLACE added up. */
static int8_t chooser_turns(uint16_t *right_count, uint16_t *left_count, int16_t movement)
{
	int8_t turns = 0;

	if (movement < 0)
	{
		*right_count = 0;
		*left_count += TURN_MOVEMENT;
	}
	else
	{
		*right_count += TURN_MOVEMENT;
		*left_count = 0;
	}
	turns = *right_count / TURN_PLACE - *left_count / TURN_PLACE;
	*left_count %= TURN_PLACE;
	*right_count %= TURN_PLACE;
	return turns;
}

/* a player's chooser x: the second half of chooser_x_by_player is for the cabinet of two players */
static uint16_t chooser_x_of(uint32_t player)
{
	return chooser_x_by_player[(game->cabinet_config & 1) == 0 ? player + 3 : player];
}

/* the player's trackball movement along x since the last frame */
static int16_t player_trackball_x(uint32_t player)
{
	return game->trackballs[player < 2 ? player : 2].x;
}

/* Unused: clears characters_taken, players_in_join_chooser and character_select_timer. */
void reset_character_select(void)
{
	game->characters_taken = 0;
	game->players_in_join_chooser = 0;
	game->character_select_timer = 0;
}

/* a side portrait of the chooser, smaller, beside the middle one at x */
static void show_side_portrait(struct object *portrait, uint32_t character, int x)
{
	portrait->sprite_flags |= SPRITE_OPAQUE;
	portrait->sprite_frame = chooser_portrait_frames[character * CHARACTER_POSES];
	portrait->sprite_palette = chooser_portrait_palettes[character];
	portrait->screen_x = x;
	portrait->screen_y = 136;
	portrait->character_portrait.character = character;
	portrait->sprite_scale = SCALE_FULL * 3 / 4;
}

/* The first chooser's screen: the background picture and the PLAYER SELECT heading with its countdown.
   Returns the countdown's object. */
static struct object *open_player_select(struct object **last)
{
	struct object *countdown = NULL, *heading = NULL;

	video_planes_set_hidden(VIDEO_PLANE_0 | VIDEO_PLANE_1 | VIDEO_PLANE_2 | VIDEO_PLANE_3 | VIDEO_PLANE_BITMAP);
	video_backdrop_table(0);
	show_ground_layer_picture();
	game->spawn_count = 10;
	countdown = spawn_object_with_pieces(last);
	countdown->screen_x = 280;
	countdown->screen_y = 31;
	countdown->sprite_palette = PALETTE_COUNTDOWN;
	countdown->handler = character_select_countdown_update;
	heading = countdown->child;
	heading->screen_x = 144;
	heading->screen_y = 32;
	heading->sprite_frame = PICTURE_CHARACTER_SELECT_HEADING;
	heading->sprite_palette = PALETTE_HEADING;
	heading->select_heading.palette_step = 1;
	return countdown;
}

/* Opens a player's chooser at a new game (the first one also opens the screen),
   character_select_timer 600: the first free character from the player's number, the next two smaller at
   its sides, a name, the player label, a panel. right_count and left_count start at its screen x and
   y. */
void start_character_chooser(void)
{
	struct object *last = NULL;
	struct object *countdown = NULL;    /* where the spawn fails, it is written as the chooser */
	struct object *made = NULL;
	struct object *chooser = NULL, *left_portrait = NULL, *right_portrait = NULL;
	struct object *name_label = NULL, *player_label = NULL, *panel = NULL;
	uint8_t player = 0, character = 0;
	uint16_t chooser_x = 0;

	count_free_characters();
	game->players_choosing_character++;
	if (game->character_select_timer <= 0)
		countdown = open_player_select(&last);
	game->character_select_timer = 600;
	game->spawn_count = 8;
	made = spawn_object_with_pieces(&last);
	chooser = object_or_held(made, countdown);
	chooser->character_chooser.player_block = current_player;
	player = current_object->player;
	chooser->character_chooser.player_number = player;
	character = first_free_character(player);
	chooser->sprite_frame = chooser_portrait_frames[character * CHARACTER_POSES];
	chooser->sprite_palette = chooser_portrait_palettes[character];
	chooser_x = chooser_x_of(player);
	chooser->screen_x = chooser_x;
	chooser->screen_y = 160;
	chooser->sprite_flags |= SPRITE_OPAQUE;
	chooser->character_chooser.character = player;
	chooser->character_chooser.turn_direction = 1;
	chooser->handler = character_chooser_wait;
	chooser->character_chooser.right_count = chooser->screen_x;
	chooser->character_chooser.left_count = chooser->screen_y;
	character = wrap_character(character, 1);
	left_portrait = chooser->child;
	show_side_portrait(left_portrait, character, chooser_x - 24);
	character = wrap_character(character, 1);
	right_portrait = left_portrait->child;
	show_side_portrait(right_portrait, character, chooser_x + 24);
	name_label = right_portrait->child;
	name_label->sprite_palette = PALETTE_CHARACTER_NAME;
	name_label->sprite_frame = character_name_sprites[player];
	name_label->screen_x = chooser_x;
	name_label->screen_y = 184;
	player_label = name_label->child;
	player_label->sprite_frame = chooser_player_labels[player];
	player_label->sprite_palette = PALETTE_PLAYER_LABEL;
	player_label->screen_x = chooser_x;
	player_label->screen_y = 208;
	panel = player_label->child;
	panel->sprite_flags = SPRITE_FROM_TOP;
	panel->sprite_frame = PICTURE_CHARACTER_SELECT_PANEL;
	panel->sprite_palette = PALETTE_SELECT_PANEL;
	panel->screen_x = chooser_x;
	panel->screen_y = 48;
}

/* The chooser's handler: confirms (character_chooser_confirm) on its player's button, with one free
   character left or with character_select_timer below 30. Trackball x adds 8 a frame to right_count or
   left_count; when one of the two reaches the next 256 it turns that way
   (character_chooser_turn), else character_chooser_idle. */
void character_chooser_wait(void)
{
	int16_t movement = 0;
	uint8_t player = 0;
	int8_t turns = 0;

	if (game->free_character_count == 1 || game->character_select_timer < 30)
	{
		character_chooser_confirm();
		return;
	}
	player = current_object->character_chooser.player_number;
	if ((game->inputs_pressed & (1u << chooser_button_bits[player])) != 0)
	{
		character_chooser_confirm();
		return;
	}
	movement = player_trackball_x(player);
	if (movement != 0)
		turns = chooser_turns(&current_object->character_chooser.right_count,
		                      &current_object->character_chooser.left_count, movement);
	if (turns == 0)
	{
		character_chooser_idle();
		return;
	}
	current_object->character_chooser.turn_direction = turns;
	current_object->character_chooser.step_timer = 0;
	current_object->character_chooser.turn_timer = TURN_FRAMES;
	current_object->handler = character_chooser_turn;
	character_chooser_turn();
}

/* Gives the player the first free character from the one shown: it becomes the kind of the chooser's
   parent and goes into characters_taken; free_character_count and players_choosing_character drop (none
   left choosing: character_select_timer 60). The portrait goes back in place in the chosen pose; a random
   voice of the character (chooser_voice_sounds) and the landing sound. */
void character_chooser_confirm(void)
{
	uint8_t character = 0;

	current_object->character_chooser.character = first_free_character(current_object->character_chooser.character);
	character = current_object->character_chooser.character;
	current_object->parent->kind = character;
	game->characters_taken |= character_bit(character);
	game->free_character_count--;
	game->players_choosing_character--;
	if (game->players_choosing_character < 1)
		game->character_select_timer = 60;
	current_object->sprite_scale = SCALE_FULL;
	current_object->screen_x = chooser_x_of(current_object->character_chooser.player_number);
	current_object->screen_y = 160;
	character = current_object->character_chooser.character;
	current_object->sprite_frame = chooser_portrait_frames[character * CHARACTER_POSES + CHARACTER_POSES - 1];
	current_object->sprite_palette = chooser_portrait_palettes[character];
	current_object->handler = character_chooser_chosen;
	play_sound(chooser_voice_sounds[current_object->character_chooser.character].sounds[next_random() & 3]);
	play_sound(SOUND_LANDING);
	character_chooser_chosen();
}

/* No turn this frame: a taken character turns the chooser on (character_chooser_turn); otherwise the
   portrait steps through chooser_idle_steps every 4 frames and is drawn with the side portraits (taken
   ones dimmed) and the labels. At most 2 deep with character_chooser_turn: idle calls it
   for a taken character, and turn then finds its timer full and does not call back. */
void character_chooser_idle(void)
{
	struct object *portrait = NULL;
	int i;

	if (character_taken(current_object->character_chooser.character))
	{
		current_object->character_chooser.step_timer = 0;
		current_object->character_chooser.turn_timer = TURN_FRAMES;
		current_object->handler = character_chooser_turn;
		character_chooser_turn();
		return;
	}
	if (current_object->character_chooser.step_timer-- == 0)
	{
		const uint8_t pose = chooser_idle_steps[current_object->character_chooser.idle_step];

		current_object->character_chooser.step_timer = 3;
		current_object->sprite_frame = chooser_portrait_frames[current_object->character_chooser.character * CHARACTER_POSES + pose];
		current_object->character_chooser.idle_step = (current_object->character_chooser.idle_step + 1) & 3;
	}
	queue_sprite(current_object);
	portrait = current_object;
	for (i = 0; i < 2; i++)
	{
		portrait = portrait->child;
		if (character_taken(portrait->character_portrait.character))
			portrait->sprite_palette = TAKEN_PALETTE;
		queue_sprite(portrait);
	}
	draw_character_chooser_labels(portrait);
}

/* Draws the chooser's three label parts, which follow last_portrait: the name, refreshed to
   character_name_sprites[character] when name_changed is set (then cleared), the player label and the
   panel. */
void draw_character_chooser_labels(struct object *last_portrait)
{
	struct object *name_label = NULL, *player_label = NULL, *panel = NULL;

	name_label = last_portrait->child;
	if (current_object->character_chooser.name_changed != 0)
		name_label->sprite_frame = character_name_sprites[current_object->character_chooser.character];
	queue_sprite(name_label);
	player_label = name_label->child;
	queue_sprite(player_label);
	panel = player_label->child;
	queue_sprite(panel);
	current_object->character_chooser.name_changed = 0;
}

/* a side portrait, back at its place x with the character it shows now, dimmed when that one is taken */
static void reset_side_portrait(struct object *portrait, int turns_from_middle, int x)
{
	portrait->screen_x = x;
	portrait->screen_y = 136;
	portrait->sprite_scale = SCALE_FULL * 3 / 4;
	portrait->character_portrait.character = (current_object->character_chooser.character + turns_from_middle) % CHARACTERS;
	portrait->sprite_frame = chooser_portrait_frames[portrait->character_portrait.character * CHARACTER_POSES];
	portrait->sprite_palette = chooser_portrait_palettes[portrait->character_portrait.character];
	if (character_taken(portrait->character_portrait.character))
		portrait->sprite_palette = TAKEN_PALETTE;
}

/* The frame of a turn: the middle portrait slides and shrinks, the side ones slide and scale that way.
   Returns the right side portrait, the last one drawn. */
static struct object *slide_chooser_portraits(void)
{
	struct object *left_portrait = NULL, *right_portrait = NULL;
	const int16_t slide = current_object->character_chooser.turn_direction;
	const int16_t shrink = slide * 2;

	current_object->screen_x += slide;
	current_object->screen_y--;
	if (shrink >= 0)
		current_object->sprite_scale -= shrink;
	else
		current_object->sprite_scale += shrink;
	queue_sprite(current_object);
	left_portrait = current_object->child;
	if (slide == 1)
	{
		left_portrait->screen_x += slide;
		left_portrait->screen_y += slide;
		left_portrait->sprite_scale += shrink;
	}
	else
		left_portrait->screen_x -= shrink;
	queue_sprite(left_portrait);
	right_portrait = left_portrait->child;
	if (slide == -1)
	{
		right_portrait->screen_x += slide;
		right_portrait->screen_y -= slide;
		right_portrait->sprite_scale -= shrink;
	}
	else
		right_portrait->screen_x -= shrink;
	queue_sprite(right_portrait);
	return right_portrait;
}

/* A turn of 24 frames: the middle portrait slides by turn_direction and shrinks while the side ones
   slide and scale toward that side; then the next character that way shows (taken side ones dimmed),
   turning on again while it is taken. Confirms at once with one free character, and keeps
   character_select_timer at 29 or more meanwhile. Calls character_chooser_idle for a free character
   only, which does not call back. */
void character_chooser_turn(void)
{
	struct object *right_portrait = NULL;

	for (;;)
	{
		uint8_t character = 0;

		if (game->free_character_count == 1)
		{
			character_chooser_confirm();
			return;
		}
		if (game->character_select_timer < 30)
			game->character_select_timer = 29;
		if (current_object->character_chooser.turn_timer-- != 0)
			break;
		current_object->screen_x = chooser_x_of(current_object->character_chooser.player_number);
		current_object->screen_y = 160;
		current_object->sprite_scale = SCALE_FULL;
		current_object->character_chooser.character = wrap_character(current_object->character_chooser.character,
		                                                             current_object->character_chooser.turn_direction);
		reset_side_portrait(current_object->child, 1, current_object->screen_x - 24);
		reset_side_portrait(current_object->child->child, 2, current_object->screen_x + 24);
		character = current_object->character_chooser.character;
		current_object->sprite_frame = chooser_portrait_frames[character * CHARACTER_POSES];
		current_object->sprite_palette = chooser_portrait_palettes[character];
		if (!character_taken(character))
		{
			current_object->character_chooser.name_changed = 1;
			current_object->handler = character_chooser_wait;
			character_chooser_idle();
			return;
		}
		current_object->sprite_palette = TAKEN_PALETTE;
		current_object->character_chooser.step_timer = 0;
		current_object->character_chooser.turn_timer = TURN_FRAMES;
		current_object->handler = character_chooser_turn;
	}
	right_portrait = slide_chooser_portraits();
	draw_character_chooser_labels(right_portrait);
}

/* After the choice: until character_select_timer runs out (then removed with its parts) draws the chosen
   portrait, the chosen character's name, the player label and the panel; the side portraits are no
   longer drawn. */
void character_chooser_chosen(void)
{
	struct object *name_label = NULL, *player_label = NULL, *panel = NULL;

	if (game->character_select_timer <= 0)
	{
		delete_object_and_children();
		return;
	}
	queue_sprite(current_object);
	name_label = current_object->child->child->child;    /* past the two side portraits */
	name_label->sprite_frame = character_name_sprites[current_object->character_chooser.character];
	queue_sprite(name_label);
	player_label = name_label->child;
	queue_sprite(player_label);
	panel = player_label->child;
	queue_sprite(panel);
}

/* The PLAYER SELECT countdown: counts character_select_timer down, never below 0, its seconds shown as a
   digit (ranking_letter_sprites from 32) growing from a speck to 1.25 times its size; the heading's
   palette bounces through player_select_title_palettes. Removed with the heading once nobody is choosing
   and the timer is out. */
void character_select_countdown_update(void)
{
	struct object *heading = NULL;
	int seconds = 0;

	if (game->players_choosing_character == 0 && game->character_select_timer <= 0)
	{
		delete_object_and_children();
		return;
	}
	if (game->character_select_timer-- == 0)
		game->character_select_timer = 1;
	seconds = game->character_select_timer / 60;
	if (current_object->character_select_countdown.shown_seconds != seconds)
	{
		current_object->character_select_countdown.shown_seconds = seconds;
		current_object->sprite_frame = ranking_letter_sprites[seconds + 32];
		current_object->sprite_scale = SCALE_FULL / 16;
	}
	if (current_object->sprite_scale < BIG_TEXT_SCALE)
		current_object->sprite_scale += 8;
	queue_sprite(current_object);
	heading = current_object->child;
	if (heading->select_heading.palette_delay-- != 0)
	{
		queue_sprite(heading);
		return;
	}
	heading->select_heading.palette_delay = 2;
	heading->sprite_palette = player_select_title_palettes[heading->select_heading.palette];
	heading->select_heading.palette += heading->select_heading.palette_step;
	if (heading->select_heading.palette > LAST_TITLE_PALETTE)
	{
		heading->select_heading.palette_delay = 8;    /* stays 8 more frames at each end */
		heading->select_heading.palette = LAST_TITLE_PALETTE;
		heading->select_heading.palette_step = -1;
	}
	if (heading->select_heading.palette < 0)
	{
		heading->select_heading.palette_delay = 8;
		heading->select_heading.palette = 0;
		heading->select_heading.palette_step = 1;
	}
	queue_sprite(heading);
}

/* A joining player's chooser (player_select_character), when a character is free: a small portrait of the
   first free character from the player object's kind, 540 frames to choose, a name under it; the player's
   bit set in players_in_join_chooser. */
void start_join_character_chooser(void)
{
	struct object *chooser = NULL, *name = NULL;
	uint8_t character = 0, player = 0;
	uint16_t chooser_x = 0;

	count_free_characters();
	if (game->free_character_count == 0)
		return;
	character = current_object->kind;
	player = current_object->player;
	chooser = &game->join_choosers[player].chooser;
	init_object(chooser);
	character = first_free_character(character);
	chooser->join_character_chooser.player_number = player;
	game->players_in_join_chooser |= 1u << player;
	chooser_x = chooser_x_of(player);
	chooser->screen_x = chooser_x;
	chooser->screen_y = 204;
	chooser->join_character_chooser.countdown = 540;
	chooser->sprite_flags |= SPRITE_OPAQUE;
	chooser->sprite_frame = join_chooser_portraits[character];
	chooser->sprite_palette = join_chooser_palettes[character];
	chooser->join_character_chooser.character = character;
	chooser->handler = join_character_chooser_update;
	chooser->join_character_chooser.turn_direction = 1;
	chooser->child = &game->join_choosers[player].pieces;
	name = chooser->child;
	init_piece(name);
	name->screen_x = chooser_x;
	name->screen_y = 221;
	name->sprite_frame = character_name_sprites[character];
	name->sprite_palette = PALETTE_CHARACTER_NAME;
	name->character_portrait.character = character;
}

/* Turns a joining player's chooser with the trackball's movement. */
static void steer_join_chooser(struct object *chooser, int16_t movement)
{
	const int8_t turns = chooser_turns(&chooser->join_character_chooser.right_count,
	                                   &chooser->join_character_chooser.left_count, movement);

	if (turns == 0)
		return;
	chooser->join_character_chooser.turn_direction = turns;
	chooser->join_character_chooser.portrait_changed = 1;
	chooser->join_character_chooser.character = wrap_character(chooser->join_character_chooser.character, turns);
}

/* A joining player's chooser, while its bit in players_in_join_chooser is set: shows the countdown's
   seconds on both sides of the portrait; the trackball steps through the free characters (taken ones
   skipped), and the button, joining_closed or the end of the countdown takes the one shown
   (join_character_chooser_take_character). Drawn on top. */
void join_character_chooser_update(void)
{
	struct object *chooser = NULL, *name_label = NULL;
	const uint8_t *seconds_text = NULL;
	const uint8_t player = current_object->player;
	int16_t movement = 0;
	uint8_t character = 0, chooser_player = 0;

	if ((game->players_in_join_chooser & (1u << player)) == 0)
		return;
	chooser = &game->join_choosers[player].chooser;
	if (chooser->join_character_chooser.countdown-- == 0)
	{
		join_character_chooser_take_character(chooser);
		return;
	}
	seconds_text = countdown_second_texts[chooser->join_character_chooser.countdown / 60];
	queue_string_at(chooser->screen_x - 37, chooser->screen_y - 19, PALETTE_COUNTDOWN, BIG_TEXT_SCALE, seconds_text);
	queue_string_at(chooser->screen_x + 9, chooser->screen_y - 19, PALETTE_COUNTDOWN, BIG_TEXT_SCALE, seconds_text);
	if (game->joining_closed)
	{
		join_character_chooser_take_character(chooser);
		return;
	}
	chooser_player = chooser->join_character_chooser.player_number;
	if ((game->inputs_pressed & (1u << chooser_button_bits[chooser_player])) != 0)
	{
		join_character_chooser_take_character(chooser);
		return;
	}
	movement = player_trackball_x(chooser_player);
	if (movement != 0)
		steer_join_chooser(chooser, movement);
	while (character_taken(chooser->join_character_chooser.character))
	{
		chooser->join_character_chooser.portrait_changed = 1;
		chooser->join_character_chooser.character = wrap_character(chooser->join_character_chooser.character,
		                                                           chooser->join_character_chooser.turn_direction);
	}
	character = chooser->join_character_chooser.character;
	if (chooser->join_character_chooser.portrait_changed != 0)
	{
		chooser->sprite_frame = join_chooser_portraits[character];
		chooser->sprite_palette = join_chooser_palettes[character];
	}
	queue_sprite_on_top(chooser);
	chooser->join_character_chooser.portrait_changed = 0;
	name_label = chooser->child;
	if (name_label->character_portrait.character != chooser->join_character_chooser.character)
	{
		name_label->character_portrait.character = chooser->join_character_chooser.character;
		name_label->sprite_frame = character_name_sprites[name_label->character_portrait.character];
	}
	queue_sprite_on_top(name_label);
}

/* Ends a join chooser: the first free character from the one shown becomes the kind of the player's
   object, the one running, and gets its characters_taken bit; the player's bit in players_in_join_chooser
   is cleared. */
void join_character_chooser_take_character(struct object *chooser)
{
	uint8_t character = 0;

	chooser->join_character_chooser.character = first_free_character(chooser->join_character_chooser.character);
	character = chooser->join_character_chooser.character;
	current_object->kind = character;
	game->characters_taken |= character_bit(character);
	game->players_in_join_chooser &= ~(1u << chooser->join_character_chooser.player_number);
}

/* free_character_count = how many of the three characters have their characters_taken bit
   (character_taken_bits) clear. */
void count_free_characters(void)
{
	uint8_t free_characters = 0;
	int character;

	for (character = 0; character < CHARACTERS; character++)
	{
		if (!character_taken(character))
			free_characters++;
	}
	game->free_character_count = free_characters;
}
