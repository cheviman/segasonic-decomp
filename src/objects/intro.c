/**
 *    Name:        objects/intro.c
 *    Description: the scenes that start a game: stage 6's opening (the rushing ground, the giant machine head) and stage 7's how to play (the panel, the hands on the button and the trackball, the metal wall that rises and breaks)
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

/* the colours of the metal wall's pieces and of the two opening stages */
#define PALETTE_METAL_WALL          0x8310u
#define PALETTE_WALL_SHADOW         0x89B0u
#define PALETTE_FLOOR_CRACKS        0x89C0u
#define PALETTE_WALL_DUST           0x8260u
#define PALETTE_TRACKBALL_HAND      0x8530u
#define PALETTE_TRACKBALL_HAND_LIT  0x8760u
#define PALETTE_TRACKBALL           0x8550u
#define PALETTE_TRACKBALL_LIT       0x8750u
#define PALETTE_PANEL               0x8780u
#define PALETTE_OPENING_GROUND      0x9120u
#define PALETTE_MACHINE_SHADOW      0x87A0u
#define PALETTE_MACHINE_MOUTH       0x8510u
#define PALETTE_SWALLOWED           0x87A0u    /* the black the open jaws end in */

/* opening_machine.scene_step_seen: no scene_step seen yet, so the first frame sets the machine up */
#define SCENE_STEP_NONE             0xFFu

#define METAL_WALL_HEALTH           4

/* stage_06_shake is in 1/256 of a pixel: what the machine's landing gives it, and what it loses a frame */
#define LANDING_SHAKE               (8 * 256)
#define SHAKE_FADE                  128

/* how far above its row on the screen the metal wall, and its dust, are sorted */
#define METAL_WALL_DEPTH_LIFT       20

/* the how to play hands' sort depth */
#define HOW_TO_PLAY_HAND_DEPTH      238

/* A piece of the metal wall takes its colours, and is mirrored as the wall is. */
static void set_up_wall_piece(struct object *piece, uint16_t palette)
{
	piece->sprite_palette = palette;
	piece->sprite_flags = current_object->sprite_flags;
}

/* Sets up stage 7's metal wall and its seven pieces (left half, shadow, floor cracks, four dust puffs, the
   last two a few frames on in the dust's cycle): a solid box, health 4, and with flipped set a mirrored sprite with
   another box; handler metal_wall_wait. */
void metal_wall_init(void)
{
	current_object->handler = metal_wall_wait;
	current_object->metal_wall.rise_limit = 3;
	current_object->sprite_palette = PALETTE_METAL_WALL;
	current_object->hitbox_size_x = 108;
	current_object->hitbox_size_y = 56;
	current_object->hitbox_offset_x = -16;
	current_object->hitbox_offset_y = -48;
	current_object->hitbox_height = 76;
	current_object->kind = CONTACT_SOLID;
	current_object->health = METAL_WALL_HEALTH;
	current_object->last_health = current_object->health;
	current_object->flags |= FLAG_BOX;
	if (current_object->flipped != 0u)
	{
		current_object->sprite_flags |= SPRITE_FLIP_X;
		current_object->hitbox_size_x = 53;
		current_object->hitbox_size_y = 111;
		current_object->hitbox_offset_x = -13;
		current_object->hitbox_offset_y = -96;
		current_object->hitbox_height = 76;
	}

	struct object *left_half = current_object->child;

	set_up_wall_piece(left_half, PALETTE_METAL_WALL);

	struct object *shadow = left_half->child;

	set_up_wall_piece(shadow, PALETTE_WALL_SHADOW);

	struct object *floor_cracks = shadow->child;

	set_up_wall_piece(floor_cracks, PALETTE_FLOOR_CRACKS);

	struct object *dust_puff = floor_cracks->child;

	set_up_wall_piece(dust_puff, PALETTE_WALL_DUST);
	dust_puff = dust_puff->child;
	set_up_wall_piece(dust_puff, PALETTE_WALL_DUST);
	dust_puff = dust_puff->child;
	set_up_wall_piece(dust_puff, PALETTE_WALL_DUST);
	dust_puff->metal_wall_dust_puff.frame = 3u;
	dust_puff = dust_puff->child;
	set_up_wall_piece(dust_puff, PALETTE_WALL_DUST);
	dust_puff->metal_wall_dust_puff.frame = 3u;
}

/* The metal wall waiting in the floor: measures the nearest player from 16 right of and below its place;
   within 128 it starts the dust (20 frames) and rises (metal_wall_rise), else it runs metal_wall_update as
   it is. */
void metal_wall_wait(void)
{
	current_object->projected_x += 16;
	current_object->projected_y_int += 16;
	face_nearest_player(current_object);
	current_object->projected_x -= 16;
	current_object->projected_y_int -= 16;
	if (game->nearest_player_distance > 128)
	{
		metal_wall_update();
		return;
	}
	current_object->metal_wall.dust_timer = 20;
	current_object->handler = metal_wall_rise;
	metal_wall_rise();
}

/* Raises the metal wall out of the floor: frame_index takes a step every 4 frames until it passes
   rise_limit; then rise_limit is 7 and the handler becomes metal_wall_update. Runs metal_wall_update every
   frame. */
void metal_wall_rise(void)
{
	if (current_object->metal_wall.frame_count++ > 2)
	{
		current_object->metal_wall.frame_count = 0;
		current_object->metal_wall.frame_index++;
		if (current_object->metal_wall.rise_limit < current_object->metal_wall.frame_index)
		{
			current_object->metal_wall.rise_limit = 7;
			current_object->handler = metal_wall_update;
		}
	}
	metal_wall_update();
}

/* The risen metal wall. When health drops: frame_index from metal_wall_damage_frames, a hop if it lost more
   than 1, debris by the health lost in all and a 2-pixel nudge in x that move_object_projected undoes; at 0
   it scatters ring_count rings and becomes metal_wall_broken. Moves, lands, touchable while health remains;
   drawn. */
void metal_wall_update(void)
{
	if (current_object->health <= 0)
	{
		current_object->health = 0;
		current_object->handler = metal_wall_broken;
		if (current_object->wall_ring_count != 0u)
			scatter_rings_random(current_object->wall_ring_count);
	}
	const uint8_t health = current_object->health;
	const uint8_t last_health = current_object->last_health;
	if (health != last_health)
	{
		current_object->last_health = current_object->health;
		current_object->metal_wall.frame_index = metal_wall_damage_frames[health];
		if (last_health - health > 1)
			current_object->z -= FIXED(11) / 8;
		current_object->screen_x += 2u;
		const int32_t debris_count = (METAL_WALL_HEALTH - current_object->last_health) * 2;
		if (debris_count > 0)
			spawn_debris(debris_count);
	}
	if (delete_if_off_screen())
		return;
	move_object_projected(current_object);
	fall_to_floor(current_object);
	if (current_object->health != 0)
		add_to_touchable_list(current_object);
	metal_wall_draw();
}

/* The broken metal wall: removed once off screen, else placed on screen
   (update_screen_position_no_offset) and drawn (metal_wall_draw). */
void metal_wall_broken(void)
{
	if (delete_if_off_screen())
		return;
	update_screen_position_no_offset(current_object);
	metal_wall_draw();
}

/* Draws the metal wall: its sprite by frame_index (metal_wall_sprites) just behind its floor point (under
   everything once broken); the left half, shadow and floor cracks from metal_wall_parts (mirrored
   offsets when flipped); and while dust_timer counts down, every other frame, four dust puffs, two at its
   base and two above them. */
void metal_wall_draw(void)
{
	current_object->sprite_frame = metal_wall_sprites[current_object->metal_wall.frame_index];
	if (current_object->health == 0)
		queue_sprite_in_bucket(current_object, BUCKET_BACK - 1);
	else
		queue_sprite_at_depth(current_object, current_object->screen_y - METAL_WALL_DEPTH_LIFT);

	/* the left half, the shadow and the floor cracks, each the child of the one before */
	const uint32_t first_offset = current_object->flipped * 8u;
	struct object *wall_part = current_object;

	for (int part = 2; part >= 0; part--)
	{
		wall_part = wall_part->child;
		const int32_t frame_index = current_object->metal_wall.frame_index;
		const struct metal_wall_part_offset *offset = &metal_wall_parts->offsets[part][first_offset + frame_index];
		wall_part->screen_x = current_object->screen_x + offset->dx;
		wall_part->screen_y = current_object->screen_y + offset->dy;
		wall_part->sprite_frame = metal_wall_parts->sprites[part][frame_index];
		if (part == 1)
			queue_sprite_in_bucket(wall_part, BUCKET_BACK - 1);
		else if (part == 0)
			queue_sprite_in_bucket(wall_part, BUCKET_BACK);
		else if (current_object->health == 0)
			queue_sprite_in_bucket(wall_part, BUCKET_BACK - 1);
		else
			queue_sprite_at_depth(wall_part, wall_part->screen_y - 32u);
	}

	if (current_object->metal_wall.dust_timer == 0u)
		return;
	current_object->metal_wall.dust_timer--;
	if ((current_object->metal_wall.dust_timer & 1u) == 0u)
		return;
	/* four dust puffs, left and right: two at the base, then two that start higher and sink as they age */
	struct object *dust_puff = wall_part;

	for (int puff = 0; puff < 4; puff++)
	{
		const bool right = (puff & 1) != 0;

		dust_puff = dust_puff->child;
		int16_t dust_frame = dust_puff->metal_wall_dust_puff.frame + 1u;
		if (dust_frame > 7)
			dust_frame = 0;
		dust_puff->metal_wall_dust_puff.frame = dust_frame;
		dust_puff->sprite_frame = metal_wall_dust_sprites[(right ? 8u : 0u) + dust_puff->metal_wall_dust_puff.frame];
		const uint16_t lift = puff >= 2 ? 32u - (dust_puff->metal_wall_dust_puff.frame << 2) : 0u;
		dust_puff->screen_x = current_object->screen_x + (right ? 44 : -8);
		dust_puff->screen_y = current_object->screen_y + 6 - lift;
		queue_sprite_at_depth(dust_puff, dust_puff->screen_y + lift - METAL_WALL_DEPTH_LIFT);
	}
}

/* Sets up stage 7's how-to-play hand over the button: a multi-part sprite on the screen, with next_press at
   the first pair of how_to_play_button_presses; handler how_to_play_button_hand_update. */
void how_to_play_button_hand_start(void)
{
	current_object->sprite_flags = VIDEO_SPRITE_PARTS_UNZOOMED;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 0;
	current_object->flags = 0u;
	current_object->handler = how_to_play_button_hand_update;
	current_object->part_list = how_to_play_button_hand_parts;
	current_object->part_animation = how_to_play_button_hand_animation;
	current_object->animation_frame = 0u;
	current_object->how_to_play_button_hand.next_press = how_to_play_button_presses;
	current_object->screen_x = 66;
	current_object->screen_y = 181;
}

/* Stage 7's hand on the button, removed once stage is not 7. When game_mode_timer reaches the time of
   next_press's pair it sets that animation frame and steps it, then moves to the next pair; at 200 it opens
   a message box. */
void how_to_play_button_hand_update(void)
{
	if (game->stage != STAGE_HOW_TO_PLAY)
	{
		delete_current_object();
		return;
	}
	if (game->game_mode_timer == 200)
		spawn_message_box(160, 124, 12, 300);
	const struct how_to_play_button_press *press = current_object->how_to_play_button_hand.next_press;
	if (game->game_mode_timer == press->press_time)
	{
		current_object->animation_frame = press->frame;
		current_object->how_to_play_button_hand.next_press = press + 1;
		animate_part_list_step(current_object);
	}
	queue_sprite_at_depth(current_object, HOW_TO_PLAY_HAND_DEPTH);
}

/* how_to_play_trackball_hand.step */
enum
{
	HAND_RUB = 0,
	HAND_REST = 1,
	HAND_RETURN = 2,
	HAND_RUB_AGAIN = 3
};

/* Sets up stage 7's hand on the trackball (projected_x keeps its x, the hand's rest point), and as its child
   a piece for the ball, 56 left of and 8 above it, which turns every 4 frames. */
void how_to_play_trackball_hand_start(void)
{
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED;
	current_object->sprite_frame = PICTURE_INTRO_HOW_TO_PLAY_TRACKBALL_HAND;
	current_object->sprite_palette = PALETTE_TRACKBALL_HAND;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 0;
	current_object->flags = 0u;
	current_object->handler = how_to_play_trackball_hand_update;
	current_object->how_to_play_trackball_hand.step = 0u;
	current_object->screen_x = 251;
	current_object->screen_y = 179;
	current_object->how_to_play_trackball_hand.rest_x = current_object->screen_x;
	start_animation(how_to_play_trackball_animation, 4, 0u);
	current_object->child = NULL;
	struct object *ball = allocate_piece();
	if (ball != NULL)
	{
		ball->sprite_flags = VIDEO_SPRITE_UNZOOMED;
		ball->sprite_frame = PICTURE_INTRO_HOW_TO_PLAY_TRACKBALL_3;
		ball->sprite_palette = PALETTE_TRACKBALL;
		ball->screen_x = current_object->screen_x - 56;
		ball->screen_y = current_object->screen_y - 8;
		current_object->child = ball;
	}
}

/* Stage 7's hand on the trackball, removed with the ball once stage is not 7. From game_mode_timer 50 it
   rubs the ball (down-left to 32 left of its rest, 8 frames' rest, back) while the ball turns. At timer 10
   it lights up until 190 and opens two message boxes; from 32 the scroll runs at speed 16. */
void how_to_play_trackball_hand_update(void)
{
	if (game->stage != STAGE_HOW_TO_PLAY)
	{
		struct object *ball = current_object->child;

		if (ball != NULL)
			free_piece(ball);
		delete_current_object();
		return;
	}
	if (game->game_mode_timer >= 50)
	{
		switch (current_object->how_to_play_trackball_hand.step)
		{
		case HAND_RUB:
		case HAND_RUB_AGAIN:
			current_object->screen_x -= 10;
			current_object->screen_y += 10;
			if (current_object->screen_x - current_object->how_to_play_trackball_hand.rest_x <= -32)
			{
				current_object->how_to_play_trackball_hand.step++;
				current_object->how_to_play_trackball_hand.pause_timer = 8;
			}
			break;
		case HAND_REST:
			if (current_object->how_to_play_trackball_hand.pause_timer-- <= 1)
				current_object->how_to_play_trackball_hand.step++;
			break;
		case HAND_RETURN:
			current_object->screen_x += 4u;
			current_object->screen_y -= 4u;
			if (current_object->how_to_play_trackball_hand.rest_x <= current_object->screen_x)
				current_object->how_to_play_trackball_hand.step = HAND_RUB;
			break;
		}
	}
	if (game->game_mode_timer == 10)
	{
		current_object->sprite_palette = PALETTE_TRACKBALL_HAND_LIT;
		spawn_message_box(64, 48, 13, 480);
		spawn_message_box(160, 124, 11, 180);
	}
	else if (game->game_mode_timer == 190)
		current_object->sprite_palette = PALETTE_TRACKBALL_HAND;
	if (game->game_mode_timer >= 32)
	{
		game->scroll_mode = SCROLL_AT_SPEED;
		game->scroll_speed = 16;
	}
	queue_sprite_at_depth(current_object, HOW_TO_PLAY_HAND_DEPTH);

	/* the ball: it turns while the hand rubs it, and lights up with the hand */
	struct object *ball = current_object->child;

	if (ball == NULL)
		return;
	if (game->game_mode_timer >= 50 && current_object->animation_timer-- <= 1)
	{
		current_object->animation_timer = current_object->animation_speed;
		const struct frame_animation *animation = current_object->animation;
		uint8_t next_frame = current_object->animation_frame + 1u;
		if (animation->last_frame < next_frame)
			next_frame = 0u;
		current_object->animation_frame = next_frame;
		ball->sprite_frame = animation->frames[next_frame];
	}
	ball->sprite_palette = current_object->sprite_palette == PALETTE_TRACKBALL_HAND_LIT ? PALETTE_TRACKBALL_LIT : PALETTE_TRACKBALL;
	queue_sprite_at_depth(ball, 237);
}

/* Sets up stage 7's control panel strip at screen 0, 136 and shows it: handler how_to_play_panel_show. */
void how_to_play_panel_start(void)
{
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_HANGING;
	current_object->sprite_frame = PICTURE_INTRO_HOW_TO_PLAY_PANEL;
	current_object->sprite_palette = PALETTE_PANEL;
	current_object->screen_x = 0;
	current_object->screen_y = 136;
	current_object->handler = how_to_play_panel_show;
	how_to_play_panel_show();
}

/* Stage 7's control panel strip: shown while stage is 7, removed otherwise. */
void how_to_play_panel_show(void)
{
	if (game->stage == STAGE_HOW_TO_PLAY)
	{
		queue_sprite_at_depth(current_object, 236);
		return;
	}
	delete_current_object();
}

/* How far the ground of stage 6's opening is shaken this frame: stage_06_shake, up
   (stage_06_shake_sign negative) or down. */
static int16_t stage_06_shake_offset(void)
{
	const uint16_t offset = game->stage_06_shake >> 8;

	return game->stage_06_shake_sign < 0 ? -offset : offset;
}

/* Sets up stage 6's opening ground rushing toward the viewer: opening_ground_animation, a step every frame,
   at screen 160, 184; handler opening_ground_run. */
void opening_ground_start(void)
{
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED;
	current_object->sprite_palette = PALETTE_OPENING_GROUND;
	current_object->flags = 0u;
	current_object->speed_y = 0;
	current_object->handler = opening_ground_run;
	current_object->x = FIXED(160);
	current_object->y = FIXED(184);
	start_animation(opening_ground_animation, 1, 0u);
}

/* Stage 6's rushing ground: removed once scene_step reaches the lightning; moves by speed_y, shows at its x/y shaken up
   or down by stage_06_shake, and animates. */
void opening_ground_run(void)
{
	if (game->scene_step >= OPENING_LIGHTNING_START)
	{
		delete_current_object();
		return;
	}
	current_object->y += current_object->speed_y;
	current_object->screen_x = current_object->x_int;
	current_object->screen_y = current_object->y_int;
	current_object->screen_y += stage_06_shake_offset();
	animate(current_object);
	queue_sprite_at_depth(current_object, 32);
}

/* opening_machine.phase */
enum
{
	MACHINE_LEAP_IN = 0,
	MACHINE_APPROACH = 1,
	MACHINE_LUNGE = 2,
	MACHINE_SHOW_MOUTH = 3,
	MACHINE_ENGULF = 4,
	MACHINE_HOLD = 5,
	MACHINE_LEAP_IN_AGAIN = 6
};

/* Sets up stage 6's opening machine: its handler, opening_machine_update (run at once), sets it up for the
   current scene_step. */
void opening_machine_start(void)
{
	current_object->opening_machine.scene_step_seen = SCENE_STEP_NONE;
	current_object->handler = opening_machine_update;
	opening_machine_update();
}

/* Starts the machine's multi-part animation from its first step, 2 frames a step. */
static void start_machine_animation(const struct part_list_animation *animation)
{
	current_object->animation_frame = 0u;
	current_object->part_animation = animation;
	current_object->animation_timer = 0;
	current_object->animation_speed = 2;
}

/* The giant head, as OPENING_START, OPENING_SCENE and OPENING_START_2 begin: at full size, below the screen,
   leaping in. */
static void opening_machine_set_up_head(void)
{
	current_object->sprite_flags = VIDEO_SPRITE_PARTS;
	current_object->opening_machine.zoom = FIXED(192);
	current_object->sprite_scale = current_object->opening_machine.zoom >> 16u;
	current_object->opening_machine.zoom_speed = FIXED(1) / 2;
	current_object->flags = 0u;
	current_object->opening_machine.phase = MACHINE_LEAP_IN;
	current_object->speed_y = -FIXED(12);
	current_object->x = FIXED(160);
	current_object->y = FIXED(248);
	start_machine_animation(opening_machine_leap_animation);
	game->opening_machine_object = current_object;
}

/* The head's frame: its phase, then drawn, shaken with the ground. */
static void opening_machine_run_head(void)
{
	current_object->opening_machine.draw_depth = current_object->screen_y;
	switch (current_object->opening_machine.phase)
	{
	case MACHINE_LEAP_IN:
	case MACHINE_LEAP_IN_AGAIN:
		opening_machine_leap_in();
		break;
	case MACHINE_APPROACH:
		opening_machine_approach();
		break;
	case MACHINE_LUNGE:
		opening_machine_lunge();
		break;
	case MACHINE_SHOW_MOUTH:
		opening_machine_show_mouth();
		break;
	case MACHINE_ENGULF:
		opening_machine_engulf();
		break;
	}
	current_object->screen_x = current_object->x_int;
	current_object->screen_y = current_object->y_int;
	current_object->screen_y += stage_06_shake_offset();
	if (current_object->opening_machine.phase < MACHINE_SHOW_MOUTH)
		animate_part_list(current_object);
	queue_sprite_at_depth(current_object, current_object->opening_machine.draw_depth);
}

/* The machine far off, as OPENING_LIGHTNING_START begins, with its shadow when a piece is free. */
static void opening_machine_set_up_fly_away(void)
{
	current_object->sprite_flags = VIDEO_SPRITE_PARTS;
	current_object->opening_machine.distance = 0;
	current_object->flags = 0u;
	current_object->y = -FIXED(96);
	start_machine_animation(opening_machine_fly_away_animation);
	current_object->child = NULL;
	struct object *shadow = allocate_piece();
	if (shadow != NULL)
	{
		shadow->sprite_flags = 0u;
		shadow->sprite_frame = PICTURE_INTRO_OPENING_MACHINE_SHADOW;
		shadow->sprite_palette = PALETTE_MACHINE_SHADOW;
		shadow->opening_machine_shadow.offset_x = 0;
		shadow->opening_machine_shadow.offset_y = 24;
		current_object->child = shadow;
	}
}

/* The machine flying away into the distance, smaller every frame, with its shadow. */
static void opening_machine_fly_away(void)
{
	current_object->opening_machine.distance += 2u;
	current_object->sprite_scale = divide_s32(16384u, current_object->opening_machine.distance + 16u);
	current_object->y += FIXED(1);
	current_object->screen_y = ((current_object->y_int * current_object->sprite_scale) >> 10) + 184;
	animate_part_list(current_object);
	queue_sprite(current_object);
	draw_opening_machine_shadow();
}

/* Stage 6's opening machine, set up again on entering a new scene_step. From OPENING_START, in
   OPENING_SCENE and OPENING_START_2 it is the giant head, whose phase runs (leap in, approach, lunge,
   mouth, engulf, hold); in the two lightning steps it flies off into the distance. */
void opening_machine_update(void)
{
	switch (game->scene_step)
	{
	case OPENING_START:
	case OPENING_SCENE:
	case OPENING_START_2:
		if (current_object->opening_machine.scene_step_seen != game->scene_step)
		{
			current_object->opening_machine.scene_step_seen = game->scene_step;
			opening_machine_set_up_head();
		}
		opening_machine_run_head();
		return;
	case OPENING_LIGHTNING_START:
	case OPENING_LIGHTNING:
		if (current_object->opening_machine.scene_step_seen != game->scene_step)
		{
			current_object->opening_machine.scene_step_seen = game->scene_step;
			if (current_object->opening_machine.scene_step_seen == OPENING_LIGHTNING_START)
				opening_machine_set_up_fly_away();
		}
		opening_machine_fly_away();
		return;
	}
}

/* The opening machine leaps in from below: from scene_timer 60 it moves by speed_y under gravity (drawn
   behind while going up); landing at y 99 it starts the shake, the landed animation and SOUND_BLAST,
   and moves to the next phase. */
void opening_machine_leap_in(void)
{
	if (current_object->speed_y_int < 0)
		current_object->opening_machine.draw_depth = 16;
	if (game->scene_timer >= 60)
	{
		current_object->speed_y += GRAVITY;
		current_object->y += current_object->speed_y;
		if (current_object->speed_y_int >= 0 && current_object->y_int >= 99)
		{
			current_object->y = FIXED(99);
			game->stage_06_shake = LANDING_SHAKE;
			game->stage_06_shake_sign = 0;
			start_machine_animation(opening_machine_landed_animation);
			play_sound(SOUND_BLAST);
			current_object->opening_machine.phase++;
		}
	}
}

/* The landed opening machine comes closer: it grows by zoom_speed a frame while the landing shake dies out,
   flipping up and down every frame; the next phase once scene_timer passes 192. */
void opening_machine_approach(void)
{
	if (game->stage_06_shake != 0u)
	{
		if (game->stage_06_shake < SHAKE_FADE)
			game->stage_06_shake = 0u;
		else
			game->stage_06_shake -= SHAKE_FADE;
		game->stage_06_shake_sign = game->stage_06_shake_sign < 0 ? 0 : -1;
	}
	current_object->opening_machine.zoom += current_object->opening_machine.zoom_speed;
	current_object->sprite_scale = current_object->opening_machine.zoom >> 16u;
	if (game->scene_timer > 192)
		current_object->opening_machine.phase++;
}

/* The opening machine lunges at the viewer: it grows faster every frame, moves up once it is big, and goes
   to the next phase when it is bigger still. */
void opening_machine_lunge(void)
{
	current_object->opening_machine.zoom_speed += FIXED(1) / 16;
	current_object->opening_machine.zoom += current_object->opening_machine.zoom_speed;
	current_object->sprite_scale = current_object->opening_machine.zoom >> 16u;
	if (current_object->sprite_scale >= 435)
		current_object->y -= FIXED(7) / 8;
	if ((current_object->opening_machine.zoom >> 16u) >= 811)
		current_object->opening_machine.phase++;
}

/* Turns the machine's multi-part sprite into the single sprite of its open jaws, moved down by 30 pixels
   times the zoom, and goes straight on to the next phase, opening_machine_engulf. */
void opening_machine_show_mouth(void)
{
	current_object->opening_machine.phase++;
	current_object->sprite_flags = 0u;
	current_object->sprite_frame = PICTURE_INTRO_OPENING_MACHINE_MOUTH;
	current_object->sprite_palette = PALETTE_MACHINE_MOUTH;
	current_object->y += current_object->sprite_scale * (FIXED(30) / SCALE_FULL);
	opening_machine_engulf();
}

/* The machine's open jaws swallow the screen: it grows ever faster; at zoom 1456 the next phase
   (MACHINE_HOLD, when it stays as this leaves it) and a black palette. */
void opening_machine_engulf(void)
{
	current_object->opening_machine.zoom_speed += FIXED(1);
	current_object->opening_machine.zoom += current_object->opening_machine.zoom_speed;
	current_object->sprite_scale = current_object->opening_machine.zoom >> 16u;
	if ((current_object->opening_machine.zoom >> 16u) >= 1456)
	{
		current_object->opening_machine.phase++;
		current_object->sprite_palette = PALETTE_SWALLOWED;
	}
}

/* Places the opening machine's shadow, its child, as the machine flies away: its offsets from the machine
   are scaled by the machine's sprite_scale, it is zoomed by the same, and it is sorted 16 behind it. */
void draw_opening_machine_shadow(void)
{
	struct object *shadow = current_object->child;
	const int32_t sprite_scale = current_object->sprite_scale;

	shadow->screen_x = ((shadow->opening_machine_shadow.offset_x * sprite_scale) >> 8) + current_object->screen_x;
	const int16_t scaled_dy = (shadow->opening_machine_shadow.offset_y * sprite_scale) >> 8;
	shadow->screen_y = current_object->screen_y;
	shadow->screen_y += scaled_dy;
	shadow->sprite_scale = current_object->sprite_scale;
	queue_sprite_at_depth(shadow, current_object->screen_y - 16u);
}
