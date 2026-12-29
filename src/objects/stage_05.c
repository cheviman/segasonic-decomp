/**
 *    Name:        objects/stage_05.c
 *    Description: stage 5's objects: the exit door, the floor patch, the bubbles, the spiked press, the cage
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

/* the colour sets of what this file draws */
#define PALETTE_EXIT_DOOR_FRAME     0x91A0u
#define PALETTE_EXIT_DOOR_PANEL     0x9140u
#define PALETTE_FLOOR_PATCH         0xB0E0u
#define PALETTE_BUBBLE_VOLCANIC     0xD000u
#define PALETTE_BUBBLE_CAGE         0x9000u
#define PALETTE_BUBBLE_TOWER        0x10B0u
#define PALETTE_SPIKED_PRESS        0x9100u
#define PALETTE_CAGE_BAR            0x90F0u

/* bubble.variant: this one pops where it is; the others move a little at each pop */
#define BUBBLE_VARIANT_STILL        6u

/* the message box of each caged character */
#define MESSAGE_SONIC_CAGED         15u
#define MESSAGE_RAY_CAGED           26u
#define MESSAGE_MIGHTY_CAGED        27u

/* a lava bubble pops while it is this far along y from the column it came from, and sorts under everything */
#define BUBBLE_REACH                176
#define BUBBLE_UNDER_ALL            65520u
/* how far a bubble moves from its place after a pop, either way */
#define BUBBLE_JITTER               15u
/* the frames the press waits after nobody was in play */
#define PRESS_WAIT                  255u

/* a bubble's animation speed is 1 and up to this much more */
#define BUBBLE_SPEED_SPREAD         7u
/* the frame of play at which the press sets off */
#define PRESS_START_FRAME           200
/* what a cage bar's health is put back to every frame */
#define CAGE_BAR_HEALTH             5
/* The cage stage's exit door, on the ground: the frame first, waiting for the stage's switch. */
void exit_door_start(void)
{
	current_object->sprite_frame = PICTURE_STAGE_05_EXIT_DOOR_DOOR_FRAME;
	current_object->sprite_palette = PALETTE_EXIT_DOOR_FRAME;
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 0;
	current_object->flags = 0u;
	current_object->handler = exit_door_wait_for_switch;
	current_object->z = 0;
	project_object(current_object);
}

/* The door frame, until the stage's switch builds the other view; then it takes the door panel's picture,
   moved to its other place, and is only shown from then on. */
void exit_door_wait_for_switch(void)
{
	if (game->stage_05_switch_step != SWITCH_BUILD)
	{
		exit_door_show();
		return;
	}
	current_object->sprite_frame = PICTURE_STAGE_05_EXIT_DOOR_DOOR_PANEL;
	current_object->sprite_palette = PALETTE_EXIT_DOOR_PANEL;
	current_object->x = FIXED(482);
	current_object->y = FIXED(5452);
	current_object->handler = exit_door_show;
	project_object(current_object);
}

/* The exit door is drawn until it is below the screen, then removed. */
void exit_door_show(void)
{
	update_screen_position(current_object);
	if (current_object->screen_y < 304)
	{
		queue_sprite(current_object);
		return;
	}
	delete_current_object();
}

/* A patch of stone floor tiles of the cage stage, on the ground. */
void stage_05_floor_patch_start(void)
{
	current_object->sprite_frame = PICTURE_STAGE_05_FLOOR_PATCH_TILES;
	current_object->sprite_palette = PALETTE_FLOOR_PATCH;
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_FROM_TOP;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 0;
	current_object->flags = 0u;
	current_object->handler = stage_05_floor_patch_show;
	current_object->z = 0;
	project_object(current_object);
}

/* The floor patch is drawn while the stage is the cage's, else removed. */
void stage_05_floor_patch_show(void)
{
	update_screen_position(current_object);
	if (game->stage == STAGE_CAGE)
	{
		queue_sprite(current_object);
		return;
	}
	delete_current_object();
}

/* Stage list object of the cage, the vault and both tower stages: a bubble that swells and pops. The record's
   sprite_frame is its variant, which gives its height; its palette goes by the stage. */
void bubble_start(void)
{
	current_object->z = FIXED(bubble_heights[current_object->sprite_frame]);
	current_object->bubble.variant = current_object->sprite_frame;
	current_object->bubble.pop_base_x = current_object->x_int;
	current_object->bubble.pop_base_y = current_object->y_int;
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
	if (game->stage == STAGE_VOLCANIC_VAULT)
		current_object->sprite_palette = PALETTE_BUBBLE_VOLCANIC;
	else
		current_object->sprite_palette = game->stage == STAGE_CAGE ? PALETTE_BUBBLE_CAGE : PALETTE_BUBBLE_TOWER;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 0;
	current_object->flags = 0u;
	current_object->handler = bubble_update;
	current_object->animation_frame = 0u;
	current_object->animation = bubble_animation;
	current_object->animation_timer = 0;
	current_object->animation_speed = 4;
	project_object(current_object);
}

/* A bubble of those stages, drawn by its screen y; removed in any other stage or at YOU FAILED. */
void bubble_update(void)
{
	if ((game->stage == STAGE_EGGMANS_TOWER_2 || game->stage == STAGE_VOLCANIC_VAULT || game->stage == STAGE_EGGMANS_TOWER_1 || game->stage == STAGE_CAGE) && game->running_game_mode != GAME_MODE_YOU_FAILED)
	{
		current_object->bubble.draw_depth = current_object->screen_y;
		bubble_pop();
		return;
	}
	delete_current_object();
}

/* A lava column turned bubble (lava_column_become_bubble): it pops under everything while it is far enough
   along y from its parent, and is removed once it is not. */
void bubble_near_parent_update(void)
{
	if (current_object->parent->y_int + BUBBLE_REACH < current_object->y_int)
	{
		current_object->bubble.draw_depth = BUBBLE_UNDER_ALL;
		bubble_pop();
		return;
	}
	delete_current_object();
}

/* Animates and draws a bubble; removed with the map screen up or off the screen. After each pop it takes a
   new animation speed: the still variant at random; the others first move a little from their base place,
   by the same random offset on x and y, and take the speed from the new x. */
void bubble_pop(void)
{
	if (game->map_screen_active || check_left_screen(current_object))
	{
		delete_current_object();
		return;
	}
	update_screen_position(current_object);
	if (animate(current_object).wrapped)
	{
		const uint32_t random_value = next_random();

		if (current_object->bubble.variant == BUBBLE_VARIANT_STILL)
			current_object->animation_speed = (random_value & BUBBLE_SPEED_SPREAD) + 1u;
		else
		{
			int16_t jitter = random_value & BUBBLE_JITTER;

			if (random_value > INT32_MAX)
				jitter = -jitter;
			const uint16_t pop_x = jitter + current_object->bubble.pop_base_x;
			current_object->x_int = pop_x;
			current_object->y_int = jitter + current_object->bubble.pop_base_y;
			project_object(current_object);
			current_object->animation_speed = (pop_x & BUBBLE_SPEED_SPREAD) + 1u;
		}
	}
	queue_sprite_at_depth(current_object, current_object->bubble.draw_depth);
}

/* Stage list object of the cage stage: the spiked press, on its floor. It stops the scroll, freezes the
   players and brings in Eggman's booth. */
void spiked_press_start(void)
{
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_OPAQUE | SPRITE_FROM_BOTTOM;
	current_object->sprite_frame = PICTURE_STAGE_05_SPIKED_PRESS_PRESS;
	current_object->sprite_palette = PALETTE_SPIKED_PRESS;
	current_object->sprite_offset_x = 56;
	current_object->sprite_offset_y = 0;
	current_object->kind = CONTACT_HEAVY;
	current_object->flags = FLAG_BOX;
	current_object->hitbox_size_x = 224u;
	current_object->hitbox_size_y = 32u;
	current_object->hitbox_offset_x = 0;
	current_object->hitbox_offset_y = -16;
	current_object->hitbox_height = 224u;
	current_object->spiked_press.sound_timer = 0;
	current_object->spiked_press.frame_count = 0;
	current_object->spiked_press.stopped_frames = 0;
	current_object->spiked_press.holding_back = false;
	current_object->handler = spiked_press_update;
	current_object->speed_x = 0;
	current_object->speed_y = FIXED(1) / 8;
	current_object->direction = DIRECTION_PLUS_Y;
	find_floor(current_object);
	current_object->z = current_object->floor_z;
	game->spiked_press_object = current_object;
	game->scroll_mode = SCROLL_STOPPED;
	game->players_frozen = true;
	spawn_eggman_booth();
}

/* what the caged character calls out, by character */
static const enum sound_id caged_voices[] = { SOUND_SONIC_CAGED, SOUND_RAY_CAGED, SOUND_MIGHTY_CAGED };

/* The caged character is the one the first player in play plays (the third's with none in play): its cry for
   help in a message box. */
static void spiked_press_ask_for_help(void)
{
	uint16_t player = 0;

	while (player < 2u && game->player_statuses[player] != STATUS_PLAYING)
		player++;
	game->caged_character = game->players[player].object->kind;
	spawn_message_box(160u, 64u, game->caged_character == CHARACTER_SONIC ? MESSAGE_SONIC_CAGED : game->caged_character == CHARACTER_RAY ? MESSAGE_RAY_CAGED : MESSAGE_MIGHTY_CAGED, 120u);
	play_sound(SOUND_VOICE_34);
}

/* The press counts the frames of play: first the caged character asks for help, in a message and then
   aloud; then the "BREAK!!" sign and arrow come up and the players are freed, and later a third sign. From
   the signs on it creeps along y, crumbling aloud, and waits a while when no one is in play or one drops in.
   At the end of its way it stops and the scroll goes on. */
void spiked_press_update(void)
{
	if (game->running_game_mode == GAME_MODE_PLAY || game->running_game_mode == GAME_MODE_STAGE_05_SWITCH)
		current_object->spiked_press.frame_count++;
	if (current_object->spiked_press.frame_count >= PRESS_START_FRAME && !current_object->spiked_press.holding_back)
	{
		if (game->no_player_in_play || game->player_dropping_in)
		{
			current_object->spiked_press.holding_back = true;
			current_object->spiked_press.hold_timer = PRESS_WAIT;
		}
		else
			current_object->y += current_object->speed_y;
	}
	if (current_object->spiked_press.holding_back)
	{
		if (game->running_game_mode != GAME_MODE_PLAY && game->running_game_mode != GAME_MODE_STAGE_05_SWITCH)
			current_object->spiked_press.hold_timer = PRESS_WAIT;
		if (current_object->spiked_press.hold_timer-- == 0u)
			current_object->spiked_press.holding_back = false;
	}
	if (current_object->spiked_press.frame_count == PRESS_START_FRAME)
	{
		spawn_listed_sign(-499, 992u, 1u, -80);
		spawn_listed_sign(-499, 992u, 2u, -62);
		game->players_frozen = false;
	}
	if (current_object->spiked_press.frame_count == 360)
		spawn_listed_sign(-400, 1152u, 3u, -80);
	if (current_object->spiked_press.frame_count == 20)
		spiked_press_ask_for_help();
	if (current_object->spiked_press.frame_count == 80)
		play_sound(caged_voices[game->caged_character < CHARACTER_MIGHTY ? game->caged_character : CHARACTER_MIGHTY]);
	if (current_object->y_int >= 976)
	{
		current_object->speed_y = 0;
		current_object->spiked_press.stopped_frames++;
		game->scroll_mode = SCROLL_AT_SPEED;
		game->scroll_speed = 5u;
	}
	if (game->stage != STAGE_CAGE)
	{
		delete_current_object();
		return;
	}
	if (current_object->speed_y != 0 && current_object->spiked_press.frame_count >= PRESS_START_FRAME && !current_object->spiked_press.holding_back)
	{
		if (current_object->spiked_press.sound_timer-- <= 1)
		{
			current_object->spiked_press.sound_timer = 60;
			play_sound(SOUND_CRUMBLE);
		}
	}
	current_object->health = HEALTH_UNBREAKABLE;
	project_object(current_object);
	add_to_touchable_list(current_object);
	queue_sprite_at_depth(current_object, current_object->screen_y - 80);
}

/* Once enough objects are free, puts the cage's bars in a row along x from its place, none of them hit;
   then goes. */
void cage_start(void)
{
	struct object *bar = NULL;

	game->cage_bars_left = 10;
	if (game->free_object_count < game->cage_bars_left)
		return;
	game->cage_bar_x = current_object->x_int;
	game->cage_bar_y = current_object->y_int;
	game->cage_bar_hit = false;
	for (; game->cage_bars_left > 0; game->cage_bars_left--)
	{
		bar = object_or_held(allocate_object(), bar);
		bar->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_FROM_BOTTOM | SPRITE_FROM_LEFT;
		bar->sprite_frame = PICTURE_STAGE_05_CAGE_BAR_BREAK;
		bar->sprite_palette = PALETTE_CAGE_BAR;
		bar->sprite_offset_x = -8;
		bar->sprite_offset_y = 8;
		bar->kind = CONTACT_SOLID_STURDY;
		bar->flags = FLAG_BOX;
		bar->hitbox_size_x = 32u;
		bar->hitbox_size_y = 16u;
		bar->hitbox_offset_x = -16;
		bar->hitbox_offset_y = -12;
		bar->hitbox_height = 224u;
		bar->animation = cage_bar_animation;
		bar->animation_frame = 0u;
		bar->animation_timer = -1;
		bar->health = CAGE_BAR_HEALTH;
		bar->handler = cage_bar_start;
		bar->x = FIXED(game->cage_bar_x);
		bar->y = FIXED(game->cage_bar_y);
		bar->z = 0;
		game->cage_bar_x += 24u;
	}
	delete_current_object();
}

/* Projects the bar, then cage_bar_update from this frame on. */
void cage_bar_start(void)
{
	project_object(current_object);
	current_object->handler = cage_bar_update;
	cage_bar_update();
}

/* The broken bar's step of cage_bar_animation */
#define CAGE_BAR_BROKEN 2u

/* A broken bar is past its animation: animation_frame is FRAME_NONE. */
static bool cage_bar_is_broken(const struct object *bar)
{
	return bar->animation_frame == FRAME_NONE;
}

/* A bar of the cage. Once the press is on its way, a hit by an attacking player bends it, and the next
   breaks it: shortly after it shows broken, a pixel to the right, and is no longer touchable. Removed off
   screen or outside the cage stage. */
void cage_bar_update(void)
{
	current_object->health = CAGE_BAR_HEALTH;
	if (game->spiked_press_object->spiked_press.frame_count >= PRESS_START_FRAME && !cage_bar_is_broken(current_object) && (current_object->flags & FLAG_TOUCHED) != 0u && (current_object->flags & FLAG_ATTACKING) != 0u)
	{
		const struct frame_animation *bend = current_object->animation;

		current_object->animation_frame++;
		if (current_object->animation_frame < bend->last_frame)
		{
			current_object->sprite_frame = bend->frames[current_object->animation_frame];
			current_object->health = 1;
			game->cage_bar_hit = true;
		}
		else
		{
			current_object->animation_timer = 8;
			current_object->animation_frame = FRAME_NONE;
		}
		play_sound(SOUND_HIT);
	}
	if (cage_bar_is_broken(current_object) && current_object->animation_timer >= 0)
	{
		if (current_object->animation_timer-- < 1)
		{
			current_object->sprite_frame = current_object->animation->frames[CAGE_BAR_BROKEN];
			current_object->projected_x++;
		}
	}
	update_screen_position(current_object);
	if (game->stage != STAGE_CAGE || check_left_screen(current_object))
	{
		delete_current_object();
		return;
	}
	if (!cage_bar_is_broken(current_object))
		add_to_touchable_list(current_object);
	queue_sprite_at_depth(current_object, current_object->screen_y - 8);
}
