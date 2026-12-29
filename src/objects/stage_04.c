/**
 *    Name:        objects/stage_04.c
 *    Description: stage 4's objects: the vines, the catapults, arrow boards, pebbles, the propped board, boulders, the door wall at the start and the rollers behind it, the fireball emitter and the bouncing fireballs, the electric fence and the flame machine at the end
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

/* the colour sets of what this file draws */
#define PALETTE_VINE_BAR_SHADOW  0x7A0u
#define PALETTE_VINE_SEGMENT     0x8350u
#define PALETTE_VINE_BAR         0x10E0u
#define PALETTE_HOUSING          0x91F0u
#define PALETTE_CAPSULE          0x9230u
#define PALETTE_CAPSULE_SPARK    0x9240u
#define PALETTE_BACK_WALL        0x9200u
#define PALETTE_RODS             0x91E0u
#define PALETTE_ARM              0x9220u
#define PALETTE_CANNON           0x91D0u
#define PALETTE_CANNON_FLAME     0x7B0u
#define PALETTE_SPIKED_DISC      0x1210u
#define PALETTE_SCORCHED_GROUND  0x87D0u
#define PALETTE_WRECK_PIECES     0x87E0u
#define PALETTE_FENCE_POST       0x9060u
#define PALETTE_FENCE_ARC        0x9030u
#define PALETTE_CATAPULT         0x9000u
#define PALETTE_ARROW_BOARD      0x9190u
#define PALETTE_ARROW_BOARD_GREY 0x8400u
#define PALETTE_PEBBLE           0x9020u
#define PALETTE_PROPPED_BOARD    0x9100u
#define PALETTE_BOARD_PROP       0x91B0u
#define PALETTE_BOULDER          0x90F0u
#define PALETTE_DOOR_WALL        0x9110u
#define PALETTE_DOOR_FRAGMENT    0x8240u
#define PALETTE_DOOR_ROLLER      0x82F0u

/* game->electric_fence_state: the posts are live, or are to delete themselves; any other value (0 in a new
   game) makes them plain solid posts */
enum
{
	FENCE_ON = 1,
	FENCE_REMOVED = 0xFF,
};

/* where a vine's swing starts, in 1/65536 of an angle step: just past none */
#define VINE_PHASE_START 1023

/* a vine: the length of a segment, and how far off the screen's origin it is removed */
#define VINE_SEGMENT_LENGTH 24
#define VINE_GONE_SCREEN_X  512

/* below this screen y the rolling boulder and the propped board are removed */
#define GONE_SCREEN_Y 384

/* the flame machine: the capsule's x from the machine's, and how far above its z a flame is placed */
#define CAPSULE_DX 45
#define FLAME_LIFT 32

/* frames that act as commands: of flame_machine_arm_frames, flame_machine_flame_frames and the back wall */
#define ARM_FRAME_SWAY         12u
#define ARM_FRAME_DONE         13u
#define FLAME_FRAME_HOT        2    /* from this frame it hurts and casts a shadow */
#define FLAME_FRAME_SHADOW_END 4    /* the last frame with a shadow */
#define FLAME_FRAME_DONE       11u
#define BACK_WALL_FRAME_ARMS   5u
#define BACK_WALL_LAST_FRAME   9

/* game->scene_step of stage 4's quakes at which the door bursts */
#define DOOR_BURST_STEP 3

/* game->flame_machine_flags: a bit named for an arm or a cannon is number 0's, number 1's is the next one up */
#define MACHINE_BUILT 0x2u /* nothing reads it */
#define CANNON_FIRE 0x4u
#define ARM_ACTIVE 0x10u
#define ARM_SWAYING 0x40u
#define ARMS_DROP_DISCS 0x200u
#define ARM_TAKE_DISC 0x400u
#define MACHINE_FLASHING 0x1000u
#define MACHINE_DESTROYED 0x100000u

/* step frame of the current object's animation, placed around its anchor */
static void catapult_show_frame(uint32_t frame)
{
	set_step_around_anchor(current_object, frame, moving_steps(current_object->animation));
}

/* the arm's bit of a pair in flame_machine_flags: arm 0's bit given, arm 1's the next one up */
static uint32_t flame_machine_arm_bit(struct object *object, uint32_t arm_0_bit)
{
	return arm_0_bit << object->flame_machine_arm.arm_index;
}

/* Sets up a vine: segment_count - 1 pieces, then the bar, a two-part object (vine_bar_update, its part
   the shadow) chained after them, the vine itself being the chain's first link; speed = phase_step as a
   whole number of angle steps, base_x = x, depth_offset = segment_count * 8, floor_z = z; then vine_swing. */
void vine_init(void)
{
	struct object *last = NULL;
	struct object *first_piece = NULL, *bar = NULL, *piece = NULL, *last_link = NULL;

	current_object->flags = 0u;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 0;
	current_object->vine.phase = VINE_PHASE_START;
	current_object->vine.base_x = current_object->x;
	current_object->speed = FIXED(current_object->phase_step);
	/* the number of segments and a count of those still to do */
	current_object->vine.segments = current_object->segment_count;
	current_object->vine.segments_left = current_object->vine.segments;
	current_object->vine.depth_offset = current_object->vine.segments * 8;
	game->spawn_count = current_object->vine.segments - 1;
	first_piece = add_pieces_to_current_object();
	if (first_piece == NULL)
		return;
	last = first_piece;
	game->spawn_count = 2u;
	bar = spawn_object_with_pieces(&last);
	if (bar == NULL)
		return;
	first_piece->child = bar;
	bar->parent = first_piece;
	bar->vine_bar.vine = current_object;
	bar->hitbox_size_x = 20u;
	bar->hitbox_height = 8u;
	bar->kind = CONTACT_VINE;
	bar->handler = vine_bar_update;
	bar = bar->child;
	bar->sprite_scale = SCALE_FULL;
	bar->sprite_frame = PICTURE_EFFECTS_SHADOW_OVALS_2;
	bar->sprite_palette = PALETTE_VINE_BAR_SHADOW;
	bar->sprite_flags = SPRITE_FROM_TOP;
	current_object->handler = vine_swing;
	last_link = current_object;
	piece = current_object->child;
	for (current_object->vine.segments_left = current_object->vine.segments; current_object->vine.segments_left != 0u; current_object->vine.segments_left--)
	{
		piece->projected_y = current_object->projected_y;
		piece->sprite_flags = 0u;
		piece->sprite_palette = PALETTE_VINE_SEGMENT;
		piece->sprite_frame = PICTURE_STAGE_04_VINE_SEGMENT;
		last_link->child = piece;
		piece->parent = last_link;
		last_link = piece;
		piece = piece->child;
	}
	last_link->sprite_frame = PICTURE_STAGE_04_VINE_BAR;
	last_link->sprite_palette = PALETTE_VINE_BAR;
	current_object->floor_z = current_object->z;
	project_object(current_object);
}

/* Swings the vine: its phase grows by speed, the curl = sine_table[phase] *
   curl_scale; each segment steps 24 * the sine and cosine of an angle growing by the curl in x and z,
   leaving the vine's x and z at the tip. holding is 0 only at phase 159-272 without
   vines_hold_players. Deleted 512 pixels left or right of the screen's origin, letting held players go. */
void vine_swing(void)
{
	struct object *segment = current_object;

	current_object->vine.holding = 1u;
	if (!game->vines_hold_players && current_object->vine.phase_int >= 159 && current_object->vine.phase_int <= 272)
		current_object->vine.holding = 0u;
	if (current_object->screen_x >= VINE_GONE_SCREEN_X || current_object->screen_x <= -VINE_GONE_SCREEN_X)
	{
		delete_object_and_children();
		game->vines_hold_players = true;
		return;
	}
	current_object->vine.phase += current_object->speed;
	current_object->vine.phase_int &= DIRECTION_WRAP;
	current_object->vine.curl = sine_table[current_object->vine.phase_int] * current_object->curl_scale;
	current_object->z = current_object->floor_z;
	update_screen_position(current_object);
	/* the segments draw in front of everything while the tip's angle of the frame before points this way */
	const bool in_front = current_object->vine.segment_angle_int >= DIRECTION_PLUS_X && current_object->vine.segment_angle_int < DIRECTION_MINUS_X;
	current_object->vine.segment_angle = 0u;
	current_object->x = current_object->vine.base_x;
	current_object->vine.segment_angle += current_object->vine.curl;
	current_object->vine.segments_left = current_object->vine.segments;
	for (; current_object->vine.segments_left != 0u; current_object->vine.segments_left--)
	{
		uint32_t angle = 0, point_x = 0, point_y = 0;

		segment = segment->child;
		current_object->vine.segment_angle += current_object->vine.curl;
		current_object->vine.segment_angle &= FIXED(DIRECTION_TURN) - 1; /* within a turn */
		angle = current_object->vine.segment_angle_int;
		current_object->x += sine_table[angle] * VINE_SEGMENT_LENGTH;
		point_x = current_object->x;
		current_object->z += cosine_table[angle] * VINE_SEGMENT_LENGTH;
		point_y = current_object->y;
		project_point(current_object->z, &point_x, &point_y);
		segment->screen_x = point_x;
		segment->screen_y = point_y;
		if (in_front)
			queue_sprite_on_top(segment);
		else
			queue_sprite_at_depth(segment, current_object->screen_y - (current_object->x_int - current_object->vine.base_x_int) + current_object->vine.depth_offset);
	}
}

/* The bar at the vine's tip: the vine's x, y, z and holding, moved to match where vine_swing drew it;
   touchable and in the rider list (players jumping into it are held until holding is 0), its height
   reaching its floor (up to 80). Its shadow while on a platform; "CATCH!!" while
   holding is 1 over a floor. */
void vine_bar_update(void)
{
	uint8_t height = 0;
	int16_t drawn_x = 0, drawn_y = 0;
	const struct object *vine = NULL;
	struct object *shadow = NULL;

	current_object->vine_bar.holding = current_object->vine_bar.vine->vine.holding;
	if ((current_object->flags & FLAG_ON_PLATFORM) != 0u && current_object->floor_z_int < PIT_FLOOR_Z)
	{
		shadow = current_object->child;
		shadow->screen_x = current_object->screen_x;
		shadow->screen_y = current_object->screen_y + current_object->floor_z_int - current_object->z_int;
		queue_sprite(shadow);
	}
	vine = current_object->vine_bar.vine;
	current_object->x = vine->x;
	current_object->y = vine->y;
	current_object->z = vine->z;
	drawn_x = current_object->screen_x;
	drawn_y = current_object->screen_y;
	project_object(current_object);
	current_object->projected_x += drawn_x - current_object->screen_x;
	current_object->projected_y_int += drawn_y - current_object->screen_y;
	unproject_object(current_object);
	height = (current_object->floor_z_int - current_object->z_int) % 128u; /* cut: the game takes the height modulo 128, below the floor too */
	if (height > 80)
	{
		current_object->hitbox_centre_y = 0;
		current_object->hitbox_height = 8u;
	}
	else
	{
		current_object->hitbox_centre_y = height;
		current_object->hitbox_height = height;
	}
	current_object->health = HEALTH_UNBREAKABLE;
	add_to_touchable_list(current_object);
	add_to_rider_list(current_object);
	if (current_object->floor_z_int < PIT_FLOOR_Z && current_object->vine_bar.vine->vine.holding == 1u)
		spawn_sign(current_object->x_int, current_object->y_int, SIGN_CATCH, current_object->z_int + 20);
}

/* The invisible scroll stop at the vines: sets vines_hold_players, so held players cannot let go of the
   bars, takes its two scroll positions and starts vine_scroll_stop_wait. */
void vine_scroll_stop_init(void)
{
	game->vines_hold_players = true;
	current_object->vine_scroll_stop.stop_position = current_object->spawn_arg_1;
	current_object->vine_scroll_stop.release_position = current_object->spawn_arg_2;
	current_object->handler = vine_scroll_stop_wait;
	vine_scroll_stop_wait();
}

/* Stops the scroll once scroll_position reaches stop_position and goes on to vine_scroll_stop_hold.
   Before that position it already runs vine_scroll_stop_hold every frame, which can restart the scroll
   and skip the stop. */
void vine_scroll_stop_wait(void)
{
	if (game->scroll_position >= current_object->vine_scroll_stop.stop_position)
	{
		game->scroll_mode = SCROLL_STOPPED;
		game->saved_scroll_mode = SCROLL_STOPPED;
		current_object->handler = vine_scroll_stop_hold;
	}
	vine_scroll_stop_hold();
}

/* Restarts the scroll (scroll_speed 8) and goes on to vine_scroll_stop_end once every player's object is
   out of play, held on a bar or at x_int -288 or more; until then it runs vine_scroll_stop_end's check. */
void vine_scroll_stop_hold(void)
{
	int player = 0;

	for (player = 2; player >= 0; player--)
	{
		const struct object *object = game->players[player].object;

		if ((object->flags & FLAG_OUT_OF_PLAY) == 0u && (object->flags & FLAG_HELD) == 0u && object->x_int < -288)
		{
			vine_scroll_stop_end();
			return;
		}
	}
	game->scroll_mode = SCROLL_AT_SPEED;
	game->saved_scroll_mode = SCROLL_AT_SPEED;
	game->scroll_speed = 8u;
	current_object->handler = vine_scroll_stop_end;
	vine_scroll_stop_end();
}

/* Once scroll_position passes release_position: the camera follows the players, held players can let go of the
   vines and the stop object deletes itself. */
void vine_scroll_stop_end(void)
{
	if (current_object->vine_scroll_stop.release_position < game->scroll_position)
	{
		game->scroll_mode = SCROLL_FOLLOW_PLAYERS;
		game->saved_scroll_mode = SCROLL_FOLLOW_PLAYERS;
		game->vines_hold_players = false;
		delete_object_and_children();
	}
}

/* the box's own parts: its floor piece, the capsule's spark, the capsule and the shadow; returns the shadow,
   the chain's end */
static struct object *flame_machine_set_box_parts(void)
{
	struct object *floor_piece = NULL, *capsule_spark = NULL, *capsule = NULL, *shadow = NULL;

	floor_piece = current_object->child;
	floor_piece->sprite_frame = PICTURE_STAGE_04_FLAME_MACHINE_HOUSING_1;
	floor_piece->sprite_flags = SPRITE_FROM_TOP;
	capsule_spark = floor_piece->child;
	capsule_spark->sprite_frame = PICTURE_STAGE_04_FLAME_MACHINE_CAPSULE_SPARK;
	capsule_spark->sprite_palette = PALETTE_CAPSULE_SPARK;
	capsule = capsule_spark->child;
	capsule->sprite_frame = PICTURE_STAGE_04_FLAME_MACHINE_CAPSULE;
	capsule->sprite_palette = PALETTE_CAPSULE;
	shadow = capsule->child;
	shadow->sprite_frame = PICTURE_STAGE_04_FLAME_MACHINE_SHADOWS;
	shadow->sprite_palette = PALETTE_SHADOW;
	return shadow;
}

/* an arm of two pieces after chain_end, hung from the back wall at (x, y); returns its second piece */
static struct object *flame_machine_add_arm(struct object *chain_end, struct object **last, struct object *back_wall,
	int16_t x, int16_t y, int8_t side, uint8_t arm_index)
{
	struct object *arm = NULL;

	game->spawn_count = 2u;
	arm = object_or_held(spawn_object_with_pieces(last), chain_end);
	copy_position_to(arm);
	chain_end->child = arm;
	arm->parent = back_wall;
	arm->flame_machine_arm.offset_x = x;
	arm->flame_machine_arm.offset_y = y;
	arm->sprite_palette = PALETTE_ARM;
	arm->flame_machine_arm.side = side;
	arm->flame_machine_arm.arm_index = arm_index;
	arm->handler = flame_machine_arm_update;
	arm = arm->child;
	arm->sprite_palette = PALETTE_ARM;
	return arm;
}

/* a cannon's picture, number, touch box and handler */
static void flame_machine_set_cannon(struct object *cannon, uint16_t frame, uint8_t number)
{
	cannon->sprite_frame = frame;
	cannon->sprite_palette = PALETTE_CANNON;
	cannon->flame_machine_cannon.number = number;
	cannon->flags |= FLAG_BOX;
	cannon->hitbox_size_x = 286u;
	cannon->hitbox_size_y = 48u;
	cannon->hitbox_offset_x = -51;
	cannon->hitbox_offset_y = 104;
	cannon->hitbox_height = 80u;
	cannon->kind = CONTACT_SOLID_STURDY;
	cannon->handler = flame_machine_cannon_update;
}

/* the two cannons after chain_end */
static void flame_machine_add_cannons(struct object *chain_end)
{
	struct object *cannon = chain_end;

	game->spawn_count = 2u;
	spawn_objects(&cannon);
	chain_end->child = cannon;
	copy_position_to(cannon);
	cannon->projected_x += 41;
	cannon->projected_y_int -= 126;
	cannon->sprite_flags = SPRITE_FROM_TOP;
	flame_machine_set_cannon(cannon, PICTURE_STAGE_04_FLAME_MACHINE_CANNON, 0u);
	cannon = cannon->child;
	copy_position_to(cannon);
	cannon->projected_x -= 99;
	cannon->projected_y_int += 21;
	cannon->sprite_flags = 0u;
	flame_machine_set_cannon(cannon, PICTURE_STAGE_04_FLAME_MACHINE_CANNON_1, 1u);
}

/* Builds the machine at the end of stage 4 as one chain from the box (health 40, a minute of time_left,
   flame_machine_update): its floor piece, the capsule's spark, the capsule and shadow, the back wall with two rods,
   two arms (arm_index 0 and 1, side 1 and -1) and two cannons (number 0 and 1). */
void flame_machine_init(void)
{
	struct object *last = NULL;
	struct object *shadow = NULL, *back_wall = NULL, *left_rod = NULL, *right_rod = NULL;
	struct object *first_arm_end = NULL, *second_arm_end = NULL;

	game->flame_machine_flags = 0u;
	current_object->sprite_frame = PICTURE_STAGE_04_FLAME_MACHINE_HOUSING;
	current_object->sprite_palette = PALETTE_HOUSING;
	current_object->sprite_flags = 0u;
	current_object->flags |= FLAG_BOX;
	current_object->hitbox_size_x = 278u;
	current_object->hitbox_size_y = 112u;
	current_object->hitbox_offset_x = -127;
	current_object->hitbox_offset_y = 4;
	current_object->hitbox_height = 256u;
	current_object->kind = CONTACT_SOLID_STURDY;
	current_object->health = 40;
	current_object->flame_machine.time_left = 3600u;
	current_object->handler = flame_machine_update;
	shadow = flame_machine_set_box_parts();
	game->spawn_count = 3u;
	back_wall = object_or_held(spawn_object_with_pieces(&last), NULL);
	shadow->child = back_wall;
	copy_position_to(back_wall);
	back_wall->sprite_frame = PICTURE_STAGE_04_FLAME_MACHINE_BACK_WALL;
	back_wall->sprite_palette = PALETTE_BACK_WALL;
	back_wall->sprite_flags = 0u;
	back_wall->handler = flame_machine_back_wall_update;
	left_rod = back_wall->child;
	left_rod->sprite_palette = PALETTE_RODS;
	left_rod->sprite_flags = SPRITE_FROM_BOTTOM | SPRITE_FROM_RIGHT;
	right_rod = left_rod->child;
	right_rod->sprite_palette = PALETTE_RODS;
	right_rod->sprite_flags = SPRITE_FROM_BOTTOM | SPRITE_FROM_RIGHT;
	first_arm_end = flame_machine_add_arm(right_rod, &last, back_wall, -11, 54, 1, 0u);
	second_arm_end = flame_machine_add_arm(first_arm_end, &last, back_wall, 64, 17, -1, 1u);
	flame_machine_add_cannons(second_arm_end);
	game->flame_machine_flags |= MACHINE_BUILT;
}

/* The box: time_left counts down while active_player_count is non-zero, and when it runs out the machine
   breaks (flame_machine_destroyed); otherwise flame_machine_draw. */
void flame_machine_update(void)
{
	if (game->active_player_count != 0u && current_object->flame_machine.time_left-- == 0u)
	{
		flame_machine_destroyed();
		return;
	}
	flame_machine_draw();
}

/* Draws the box, touchable. A hit (health no longer previous_health) starts the flash, with the hit
   sound: flame_machine_flash_step counts 4 steps, each a flame_machine_hit_palettes palette and SOUND_CLANK.
   Then its floor piece, the capsule's spark (animated every other frame), the capsule and the shadow; at
   health 0, flame_machine_destroyed. */
void flame_machine_draw(void)
{
	struct object *floor_piece = NULL, *capsule_spark = NULL, *capsule = NULL, *shadow = NULL;

	unproject_object(current_object);
	queue_sprite(current_object);
	add_to_touchable_list(current_object);
	if (current_object->flame_machine.previous_health != current_object->health)
	{
		current_object->flame_machine.previous_health = current_object->health;
		game->flame_machine_flags |= MACHINE_FLASHING;
		game->flame_machine_flash_step = 4; /* number: the count of the flash's steps */
		play_sound(SOUND_HIT);
	}
	if ((game->flame_machine_flags & MACHINE_FLASHING) != 0u && ++current_object->flame_machine.flash_frame_count != 0u)
	{
		if (game->flame_machine_flash_step-- == 0)
			game->flame_machine_flags &= ~MACHINE_FLASHING;
		else
		{
			current_object->sprite_palette = flame_machine_hit_palettes[game->flame_machine_flash_step];
			play_sound(SOUND_CLANK);
		}
	}
	floor_piece = current_object->child;
	floor_piece->screen_x = current_object->screen_x - 2;
	floor_piece->screen_y = current_object->screen_y - 64;
	floor_piece->sprite_palette = current_object->sprite_palette;
	queue_sprite(floor_piece);
	/* the spark over the capsule: its picture, 0-6, moves on every other frame */
	capsule_spark = floor_piece->child;
	capsule_spark->flicker_toggle = !capsule_spark->flicker_toggle;
	if (capsule_spark->flicker_toggle != 0)
	{
		capsule_spark->flicker_frame++;
		if (capsule_spark->flicker_frame > 6)
			capsule_spark->flicker_frame = 0u;
		capsule_spark->sprite_frame = flame_machine_capsule_sprites[capsule_spark->flicker_frame];
	}
	capsule_spark->screen_x = current_object->screen_x + CAPSULE_DX;
	capsule_spark->screen_y = current_object->screen_y + 31;
	queue_sprite_at_depth(capsule_spark, current_object->screen_y + 2);
	capsule = capsule_spark->child;
	capsule->screen_x = current_object->screen_x + CAPSULE_DX;
	capsule->screen_y = current_object->screen_y + 43;
	queue_sprite_at_depth(capsule, current_object->screen_y + 1);
	shadow = capsule->child;
	queue_sprite_in_bucket(shadow, place_sprite_at_current_floor(shadow));
	if (current_object->health <= 0)
		flame_machine_destroyed();
}

/* The machine breaks: goal_unlocked, MACHINE_DESTROYED, health 0. Every 8th of its destroyed_frames an
   explosion (flame_machine_explosion_start) at a random spot over the box; at 304,
   flame_machine_remove and the wreck (flame_machine_wreck_draw) in its place. */
void flame_machine_destroyed(void)
{
	struct object *explosion = NULL, *wreck = NULL;

	game->goal_unlocked = GOAL_UNLOCKED;
	game->flame_machine_flags |= MACHINE_DESTROYED;
	current_object->health = 0;
	current_object->flame_machine.destroyed_frames++;
	if (current_object->flame_machine.destroyed_frames != 304u)
	{
		uint32_t random_value = 0;

		if ((current_object->flame_machine.destroyed_frames & 7u) != 0u)
			return;
		game->spawn_count = 1u;
		explosion = spawn_object_with_pieces(NULL);
		if (explosion == NULL)
			return;
		copy_position_to(explosion);
		random_value = next_random();
		explosion->sprite_scale += random_value % 1024u;
		explosion->projected_y_int += 19;
		explosion->projected_y_int += random_value % 128u;
		random_value = next_random();
		explosion->projected_x += random_value % 128u;
		explosion->projected_x -= 83;
		explosion->handler = flame_machine_explosion_start;
		return;
	}
	current_object->handler = flame_machine_remove;
	game->spawn_count = 3u;
	wreck = spawn_object_with_pieces(NULL);
	wreck->projected_x = 6959;
	wreck->projected_y_int = 335;
	wreck->z = 0;
	wreck->sprite_frame = PICTURE_STAGE_04_FLAME_MACHINE_WRECK_SCORCHED_GROUND;
	wreck->sprite_palette = PALETTE_SCORCHED_GROUND;
	wreck->handler = flame_machine_wreck_draw;
	wreck = wreck->child;
	wreck->sprite_frame = PICTURE_STAGE_04_FLAME_MACHINE_WRECK_PIECES_1;
	wreck->sprite_palette = PALETTE_WRECK_PIECES;
	wreck = wreck->child;
	wreck->sprite_frame = PICTURE_STAGE_04_FLAME_MACHINE_WRECK_PIECES;
	wreck->sprite_palette = PALETTE_WRECK_PIECES;
}

/* Unused: an empty function between flame_machine_destroyed and flame_machine_remove. */
void flame_machine_update_unused(void)
{

}

/* The broken machine's last frame: electric_fence_state tells the electric fence's posts to delete
   themselves, and the machine is deleted with all its parts. */
void flame_machine_remove(void)
{
	game->electric_fence_state = FENCE_REMOVED;
	delete_object_and_children();
}

/* One of the breaking machine's explosions: 8 debris chunks (spawn_debris), then explode_object. */
void flame_machine_explosion_start(void)
{
	current_object->speed = 32; /* a small raw speed, which its debris take on */
	current_object->direction = DIRECTION_EIGHTH;
	spawn_debris(8u);
	explode_object(current_object);
}

/* The back wall: unless the machine is destroyed or an arm is active, it steps
   flame_machine_back_wall_frames every 3 frames, placed by flame_machine_back_wall_offsets from the box,
   rods by flame_machine_rod_sprites. BACK_WALL_FRAME_ARMS starts both arms; the cycle's end fires both cannons, gives
   both arms a disc to take and pauses 30 frames. */
void flame_machine_back_wall_update(void)
{
	struct object *left_rod = NULL, *right_rod = NULL;

	if ((game->flame_machine_flags & MACHINE_DESTROYED) == 0u)
	{
		move_object_projected(current_object);
		if ((game->flame_machine_flags & (ARM_ACTIVE | ARM_ACTIVE << 1)) == 0u)
		{
			if (current_object->flame_machine_back_wall.pause_timer > 0)
				current_object->flame_machine_back_wall.pause_timer--;
			else
			{
				/* frame_phase goes 1, 2, 3 and round again */
				if (++current_object->flame_machine_back_wall.frame_phase > 3u)
				{
					uint32_t wall_frame = 0;
					uint16_t rod_sprite = 0;
					const struct flame_machine_offset *offset = NULL;
					const struct object *box = NULL;

					current_object->flame_machine_back_wall.frame_phase = 1u;
					current_object->flame_machine_back_wall.frame_index++;
					if (current_object->flame_machine_back_wall.frame_index > BACK_WALL_LAST_FRAME)
					{
						current_object->flame_machine_back_wall.frame_index = 0;
						current_object->flame_machine_back_wall.pause_timer = 30;
						game->flame_machine_flags |= CANNON_FIRE | CANNON_FIRE << 1 | ARM_TAKE_DISC | ARM_TAKE_DISC << 1;
						game->flame_machine_flags &= ~ARMS_DROP_DISCS;
					}
					wall_frame = flame_machine_back_wall_frames[current_object->flame_machine_back_wall.frame_index];
					current_object->flame_machine_back_wall.frame = wall_frame;
					rod_sprite = flame_machine_rod_sprites[wall_frame];
					left_rod = current_object->child;
					left_rod->sprite_frame = rod_sprite;
					right_rod = left_rod->child;
					right_rod->sprite_frame = rod_sprite;
					offset = &flame_machine_back_wall_offsets[wall_frame];
					box = current_object->parent;
					current_object->projected_x = box->projected_x;
					current_object->projected_y = box->projected_y;
					current_object->projected_x += offset->dx;
					current_object->projected_y_int += offset->dy;
					if (wall_frame == BACK_WALL_FRAME_ARMS)
						game->flame_machine_flags |= ARM_ACTIVE | ARM_ACTIVE << 1;
				}
			}
		}
	}
	queue_sprite(current_object);
	if ((game->flame_machine_flags & MACHINE_DESTROYED) == 0u)
	{
		const struct object *box = NULL;

		if (current_object->flame_machine_back_wall.frame == BACK_WALL_FRAME_ARMS)
			return;
		left_rod = current_object->child;
		box = current_object->parent;
		left_rod->screen_x = box->screen_x + 14;
		left_rod->screen_y = box->screen_y + 23;
		right_rod = left_rod->child;
		right_rod->screen_x = box->screen_x + 54;
		right_rod->screen_y = box->screen_y + 3;
	}
	/* the two rods, just in front of the wall */
	left_rod = current_object->child;
	queue_sprite_at_depth(left_rod, current_object->screen_y + 1);
	right_rod = left_rod->child;
	queue_sprite_at_depth(right_rod, current_object->screen_y + 1);
}

/* Arm arm_index, not run once the machine is destroyed: ARM_TAKE_DISC gives it a disc; while ARM_ACTIVE
   it steps flame_machine_arm_frames every other frame; ARM_FRAME_SWAY sets ARM_SWAYING and it sways
   (sway_step) until sway_count passes 38, then drops the discs and rests (flame_machine_arm_rest);
   ARM_FRAME_DONE ends the move. */
void flame_machine_arm_update(void)
{
	struct object *arm_part = NULL;

	if ((game->flame_machine_flags & MACHINE_DESTROYED) != 0u)
		return;
	unproject_object(current_object);
	if ((game->flame_machine_flags & flame_machine_arm_bit(current_object, ARM_TAKE_DISC)) != 0u)
		flame_machine_arm_take_disc();
	if ((game->flame_machine_flags & flame_machine_arm_bit(current_object, ARM_ACTIVE)) == 0u)
	{
		flame_machine_arm_draw();
		return;
	}
	if ((game->flame_machine_flags & flame_machine_arm_bit(current_object, ARM_SWAYING)) == 0u)
	{
		/* reaching out: the next frame of the move every other frame */
		current_object->flame_machine_arm.frame_toggle = !current_object->flame_machine_arm.frame_toggle;
		if (current_object->flame_machine_arm.frame_toggle == 0u)
		{
			uint32_t arm_frame = 0;

			current_object->flame_machine_arm.frame_index++;
			arm_frame = flame_machine_arm_frames[current_object->flame_machine_arm.frame_index];
			if (arm_frame == ARM_FRAME_DONE)
			{
				current_object->flame_machine_arm.frame_index = 0u;
				game->flame_machine_flags &= ~flame_machine_arm_bit(current_object, ARM_ACTIVE);
			}
			else
			{
				if (arm_frame == ARM_FRAME_SWAY)
					game->flame_machine_flags |= flame_machine_arm_bit(current_object, ARM_SWAYING);
				current_object->sprite_frame = flame_machine_arm_sprites[arm_frame];
				arm_part = current_object->child;
				arm_part->sprite_frame = flame_machine_arm_part_sprites[arm_frame];
			}
		}
		flame_machine_arm_draw();
		return;
	}
	current_object->flame_machine_arm.sway_toggle = !current_object->flame_machine_arm.sway_toggle;
	if (current_object->flame_machine_arm.sway_toggle == 0u)
	{
		current_object->flame_machine_arm.sway_count++;
		if (current_object->flame_machine_arm.sway_count > 38)
		{
			game->flame_machine_flags |= ARMS_DROP_DISCS;
			current_object->flame_machine_arm.sway_count = 0;
			current_object->flame_machine_arm.rest_timer = 30;
			current_object->handler = flame_machine_arm_rest;
			flame_machine_arm_rest();
			return;
		}
		current_object->flame_machine_arm.sway_step++;
		current_object->flame_machine_arm.sway_step %= 41;
		current_object->flame_machine_arm.sway_count++;
	}
	flame_machine_arm_draw();
}

/* Holds the arm for rest_timer (30) frames, then clears its ARM_SWAYING bit and goes back to
   flame_machine_arm_update. */
void flame_machine_arm_rest(void)
{
	current_object->flame_machine_arm.rest_timer--;
	if (current_object->flame_machine_arm.rest_timer <= 0)
	{
		game->flame_machine_flags &= ~flame_machine_arm_bit(current_object, ARM_SWAYING);
		current_object->flame_machine_arm.frame_toggle = 1u;
		current_object->handler = flame_machine_arm_update;
	}
	flame_machine_arm_draw();
}

/* Places the arm at the back wall's projected position plus (offset_x, offset_y) and its sway
   offset (flame_machine_arm_sway_offsets[sway_step]) times side; queues it at the depth of the second
   arm's screen_y - 1, and its part at its screen position in bucket arm_index * 4. */
void flame_machine_arm_draw(void)
{
	uint16_t depth = 0;
	const struct flame_machine_arm_sway *sway = NULL;
	const struct object *back_wall = NULL;
	struct object *second_arm = NULL, *arm_part = NULL;
	int piece = 0;

	back_wall = current_object->parent;
	current_object->projected_x = back_wall->projected_x;
	current_object->projected_y = back_wall->projected_y;
	current_object->projected_x += current_object->flame_machine_arm.offset_x;
	current_object->projected_y_int += current_object->flame_machine_arm.offset_y;
	sway = &flame_machine_arm_sway_offsets[current_object->flame_machine_arm.sway_step];
	current_object->projected_x += sway->dx * current_object->flame_machine_arm.side;
	current_object->projected_y_int += sway->dy * current_object->flame_machine_arm.side;
	/* the second arm is the fifth piece after the back wall */
	second_arm = current_object->parent;
	for (piece = 0; piece < 5; piece++)
		second_arm = second_arm->child;
	depth = second_arm->screen_y - 1;
	queue_sprite_at_depth(current_object, depth);
	arm_part = current_object->child;
	arm_part->screen_x = current_object->screen_x;
	arm_part->screen_y = current_object->screen_y;
	queue_sprite_in_bucket(arm_part, current_object->flame_machine_arm.arm_index * 4);
}

/* A cannon (number 0 or 1): drawn, touchable, flashing with the box
   (flame_machine_cannon_hit_palettes[flame_machine_flash_step]). When its CANNON_FIRE bit is set it
   spawns a flame at flame_machine_flame_offsets[number] with flame_machine_flame_burn and clears
   the bit. */
void flame_machine_cannon_update(void)
{
	uint32_t cannon_number = 0;
	const struct flame_machine_offset *offset = NULL;
	struct object *flame = NULL;

	unproject_object(current_object);
	queue_sprite(current_object);
	current_object->health = HEALTH_UNBREAKABLE;
	add_to_touchable_list(current_object);
	if (game->flame_machine_flash_step >= 0)
		current_object->sprite_palette = flame_machine_cannon_hit_palettes[game->flame_machine_flash_step];
	if ((game->flame_machine_flags & (CANNON_FIRE << current_object->flame_machine_cannon.number)) == 0u)
		return;
	game->spawn_count = 2u;
	flame = spawn_object_with_pieces(NULL);
	if (flame == NULL)
		return;
	copy_position_to(flame);
	cannon_number = current_object->flame_machine_cannon.number;
	offset = &flame_machine_flame_offsets[cannon_number];
	flame->direction = flame_machine_flame_directions[cannon_number];
	flame->projected_x += offset->dx;
	flame->projected_y_int += offset->dy;
	flame->sprite_frame = PICTURE_EFFECTS_FLAME_JET_FLICKER;
	flame->sprite_palette = PALETTE_CANNON_FLAME;
	flame->flags |= FLAG_BOX;
	flame->hitbox_size_x = 48u;
	flame->hitbox_size_y = 248u;
	flame->hitbox_offset_x = -8;
	flame->hitbox_offset_y = -5;
	flame->hitbox_height = 40u;
	flame->kind = CONTACT_FIREBALL;
	flame->sprite_flags = SPRITE_ANCHOR_HANGING;
	flame->handler = flame_machine_flame_burn;
	flame = flame->child;
	flame->sprite_palette = PALETTE_SHADOW;
	flame->sprite_flags = SPRITE_ANCHOR_HANGING;
	game->flame_machine_flags &= ~(CANNON_FIRE << cannon_number);
}

/* A cannon's flame: every other frame the next of flame_machine_flame_frames (flame_frame; sprites from
   flame_machine_flame_sprites), touchable on those frames from FLAME_FRAME_HOT, deleted at
   FLAME_FRAME_DONE. Placed 32 above its z, its shadow on the floor from FLAME_FRAME_HOT to
   FLAME_FRAME_SHADOW_END; explodes when the machine is destroyed. */
void flame_machine_flame_burn(void)
{
	struct object *shadow = NULL;

	current_object->z_int -= FLAME_LIFT;
	unproject_object(current_object);
	current_object->flame_machine_flame.frame_toggle = !current_object->flame_machine_flame.frame_toggle;
	if (current_object->flame_machine_flame.frame_toggle != 0u)
	{
		uint32_t flame_frame = 0;

		current_object->flame_machine_flame.frame_index++;
		flame_frame = flame_machine_flame_frames[current_object->flame_machine_flame.frame_index];
		current_object->flame_machine_flame.flame_frame = flame_frame;
		current_object->sprite_frame = flame_machine_flame_sprites[flame_frame];
		if (flame_frame == FLAME_FRAME_DONE)
		{
			delete_object_and_children();
			return;
		}
		if (current_object->flame_machine_flame.flame_frame >= FLAME_FRAME_HOT)
		{
			current_object->health = HEALTH_UNBREAKABLE;
			add_to_touchable_list(current_object);
		}
	}
	queue_sprite_at_depth(current_object, current_object->screen_y + 96);
	if (current_object->flame_machine_flame.flame_frame >= FLAME_FRAME_HOT && current_object->flame_machine_flame.flame_frame <= FLAME_FRAME_SHADOW_END)
	{
		shadow = current_object->child;
		shadow->sprite_frame = flame_machine_flame_shadow_sprites[current_object->flame_machine_flame.flame_frame - FLAME_FRAME_HOT];
		queue_sprite_in_bucket(shadow, place_sprite_at_current_floor(shadow));
	}
	current_object->z_int += FLAME_LIFT;
	if ((game->flame_machine_flags & MACHINE_DESTROYED) != 0u)
		explode_object(current_object);
}

/* Hands the arm a spiked disc: a two-part object at the arm (it hurts players and keeps the arm's number)
   with spiked_disc_hold, its part the shadow; clears the arm's ARM_TAKE_DISC bit. */
void flame_machine_arm_take_disc(void)
{
	struct object *disc = NULL;

	game->spawn_count = 2u;
	disc = spawn_object_with_pieces(NULL);
	copy_position_to(disc);
	disc->direction = DIRECTION_PLUS_Y;
	disc->sprite_scale = SCALE_FULL * 3 / 4;
	disc->sprite_frame = PICTURE_STAGE_04_SPIKED_DISC_SPIN;
	disc->sprite_palette = PALETTE_SPIKED_DISC;
	disc->sprite_flags = 0u;
	disc->flags |= FLAG_BOX;
	disc->hitbox_size_x = 24u;
	disc->hitbox_size_y = 60u;
	disc->hitbox_offset_x = -49;
	disc->hitbox_offset_y = 3;
	disc->hitbox_height = 40u;
	disc->kind = CONTACT_HURT_IN_PLACE;
	disc->handler = spiked_disc_hold;
	disc->spiked_disc.arm_index = current_object->flame_machine_arm.arm_index;
	game->flame_machine_flags &= ~flame_machine_arm_bit(current_object, ARM_TAKE_DISC);
	disc = disc->child;
	disc->sprite_frame = PICTURE_STAGE_04_SPIKED_DISC_SHADOW;
	disc->sprite_palette = PALETTE_SHADOW;
}

/* Holds the disc on its arm (its parent): the arm's projected place (take_projected_position_of) plus
   spiked_disc_hold_offsets[the arm's frame_index] in projected x and z, arm_frame keeping that frame.
   Once the arms drop their discs it goes on to spiked_disc_drop. */
void spiked_disc_hold(void)
{
	uint32_t arm_frame = 0;
	const struct spiked_disc_hold_offset *offset = NULL;
	const struct object *arm = NULL;

	if ((game->flame_machine_flags & ARMS_DROP_DISCS) != 0u)
		current_object->handler = spiked_disc_drop;
	arm = current_object->parent;
	take_projected_position_of(arm);
	arm_frame = arm->flame_machine_arm.frame_index;
	current_object->spiked_disc.arm_frame = arm_frame;
	offset = &spiked_disc_hold_offsets[arm_frame];
	current_object->projected_x += offset->dx;
	current_object->z_int += offset->dz;
	spiked_disc_draw_held();
}

/* Lets the dropped disc fall to its floor (fall_to_floor), then goes on to spiked_disc_roll; drawn by
   spiked_disc_draw_held. */
void spiked_disc_drop(void)
{
	if (fall_to_floor(current_object) == 0)
		current_object->handler = spiked_disc_roll;
	spiked_disc_draw_held();
}

/* Moves the disc (move_object_projected) and queues it in bucket (arm_index + 1) * 2, then its shadow
   and spiked_disc_spin. */
void spiked_disc_draw_held(void)
{
	move_object_projected(current_object);
	queue_sprite_in_bucket(current_object, (current_object->spiked_disc.arm_index + 1) * 2);
	/* bug of the original: meant for arm frames from 8 on, it draws the shadow on every frame once the disc spins */
	if (current_object->spiked_disc.spin_started || current_object->spiked_disc.arm_frame >= 8)
	{
		spiked_disc_draw_shadow();
		return;
	}
	spiked_disc_spin(current_object);
}

#define DISC_ROLL_SPEED   768u    /* 3 pixels a frame, in 1/256 of a pixel */
#define DISC_ROLL_HEADING 340u    /* a third of the way from +x to +y */

/* Rolls toward the players: moves, falls to its floor and is deleted once off screen; else its speed is
   set, the same every frame, along a fixed angle (direction_to_speed) and it is queued at screen_y + 24, with
   its shadow, then spiked_disc_spin. */
void spiked_disc_roll(void)
{
	move_object_projected(current_object);
	fall_to_floor(current_object);
	if (delete_if_off_screen())
		return;
	direction_to_speed(DISC_ROLL_SPEED, DISC_ROLL_HEADING, &current_object->speed_x, &current_object->speed_y);
	queue_sprite_at_depth(current_object, current_object->screen_y + 24);
	spiked_disc_draw_shadow();
}

/* Draws the disc's shadow part at its floor (place_sprite_at_current_floor), 40 lower, then
   spiked_disc_spin. */
void spiked_disc_draw_shadow(void)
{
	struct object *shadow = NULL;
	uint8_t bucket = 0;

	shadow = current_object->child;
	bucket = place_sprite_at_current_floor(shadow);
	shadow->screen_y += 40;
	queue_sprite_in_bucket(shadow, bucket);
	spiked_disc_spin(current_object);
}

/* Explodes the disc once the machine is destroyed. Else, on every frame after its first, steps its spin
   through the four spiked_disc_sprites and makes it touchable and a rider. */
void spiked_disc_spin(struct object *object)
{
	if ((game->flame_machine_flags & MACHINE_DESTROYED) != 0u)
	{
		explode_object(object);
		return;
	}
	if (!object->spiked_disc.spin_started)
	{
		object->spiked_disc.spin_started = 1u;
		return;
	}
	object->spiked_disc.spin_frame = (object->spiked_disc.spin_frame + 1u) % 4u;
	object->sprite_frame = spiked_disc_sprites[object->spiked_disc.spin_frame];
	object->health = HEALTH_UNBREAKABLE;
	add_to_touchable_list(object);
	add_to_rider_list(object);
}

/* Stops the scroll once scroll_position reaches the position its spawn record gives, then
   flame_machine_scroll_stop_hold. No stage list spawns this object, so it never runs. */
void flame_machine_scroll_stop_wait(void)
{
	const uint16_t stop_position = current_object->spawn_arg_1;

	if (game->scroll_position < stop_position)
		return;
	game->scroll_mode = SCROLL_STOPPED;
	current_object->handler = flame_machine_scroll_stop_hold;
	flame_machine_scroll_stop_hold();
}

/* Keeps the camera following the players once the machine is destroyed. No stage list spawns this
   object. */
void flame_machine_scroll_stop_hold(void)
{
	if ((game->flame_machine_flags & MACHINE_DESTROYED) != 0u)
		game->scroll_mode = SCROLL_FOLLOW_PLAYERS;
}

/* The handler the object type table gives type 9: an empty function. No stage list spawns the type. */
void unused_object_idle(void)
{

}

/* The machine's wreck: the scorched ground, queued behind everything, and two wrecked pieces in front of
   it; deleted once map_screen_active is set. */
void flame_machine_wreck_draw(void)
{
	struct object *first_pieces = NULL, *second_pieces = NULL;

	if (game->map_screen_active)
	{
		delete_object_and_children();
		return;
	}
	unproject_object(current_object);
	queue_sprite_in_bucket(current_object, BUCKET_BACK - 1);
	first_pieces = current_object->child;
	place_sprite_near_current(first_pieces, 108, -102);
	queue_sprite_in_bucket(first_pieces, BUCKET_BACK - 2);
	second_pieces = first_pieces->child;
	place_sprite_near_current(second_pieces, -33, -39);
	queue_sprite_in_bucket(second_pieces, BUCKET_BACK - 3);
}

/* Builds the electric fence (FENCE_ON): this post and extra_posts more, each a new
   two-part object fence_post_offsets[row_direction] from the one before. A post: height 100, box by
   row_direction, fence_post_start; its part the arc (fence_arc_flags, arc_phase). */
void fence_post_init(void)
{
	struct object *last = NULL;
	struct object *post = current_object;
	uint16_t arc_phase = 0;
	uint32_t posts_left = 0, row_direction = 0;

	game->electric_fence_state = FENCE_ON;
	posts_left = current_object->extra_posts;
	row_direction = current_object->fence_row_direction;
	arc_phase = current_object->arc_phase;
	for (;; posts_left--)
	{
		const struct fence_offset *offset = NULL;
		const struct fence_post_box *box = NULL;
		const struct fence_post_box_offset *box_offset = NULL;
		struct object *arc = NULL, *next_post = NULL;

		post->sprite_frame = PICTURE_STAGE_04_ELECTRIC_FENCE_POST;
		post->sprite_palette = PALETTE_FENCE_POST;
		post->flags |= FLAG_BOX;
		post->hitbox_height = 100u;
		post->kind = CONTACT_FENCE_POST;
		box = &fence_post_boxes[row_direction];
		post->hitbox_size_x = box->size_x;
		post->hitbox_size_y = box->size_y;
		box_offset = &fence_post_box_offsets[row_direction];
		post->hitbox_offset_x = box_offset->x;
		post->hitbox_offset_y = box_offset->y;
		post->handler = fence_post_start;
		arc = post->child;
		arc->fence_post.arc_frame = arc_phase;
		arc->sprite_frame = PICTURE_STAGE_04_ELECTRIC_FENCE_ARC;
		arc->sprite_palette = PALETTE_FENCE_ARC;
		arc->sprite_flags = fence_arc_flags[row_direction];
		if (posts_left == 0u)
			break;
		game->spawn_count = 2u;
		next_post = spawn_object_with_pieces(&last);
		if (next_post == NULL)
			break;
		next_post->screen_x = post->screen_x;
		next_post->screen_y = post->screen_y;
		next_post->projected_x = post->projected_x;
		next_post->projected_y = post->projected_y;
		next_post->z = post->z;
		next_post->floor_z = post->floor_z;
		next_post->fence_row_direction = post->fence_row_direction;
		next_post->arc_phase = post->arc_phase;
		offset = &fence_post_offsets[row_direction];
		next_post->projected_x += offset->dx;
		next_post->projected_y_int += offset->dy;
		post = next_post;
	}
}

/* Joins the rider list, places the post from its projected position (unproject_object) and goes on to
   fence_post_update. */
void fence_post_start(void)
{
	add_to_rider_list(current_object);
	unproject_object(current_object);
	current_object->handler = fence_post_update;
}

/* While electric_fence_state is FENCE_ON it draws the post's arc toward the next post (fence_arc_offsets, the
   next of fence_arc_frames every other frame, arc_toggle the toggle) and the post; at FENCE_REMOVED it
   deletes the post; any other value makes it a plain solid post left to fence_post_draw, drawn with its
   arc a last time. */
void fence_post_update(void)
{
	const struct fence_offset *arc_offset = NULL;
	struct object *arc = NULL;

	if (game->electric_fence_state != FENCE_ON)
	{
		if (game->electric_fence_state == FENCE_REMOVED)
		{
			delete_object_and_children();
			return;
		}
		current_object->kind = CONTACT_SOLID;
		current_object->hitbox_size_x = 27u;
		current_object->hitbox_size_y = 25u;
		current_object->hitbox_offset_x = -9;
		current_object->hitbox_offset_y = -19;
		current_object->handler = fence_post_draw;
	}
	arc = current_object->child;
	arc_offset = &fence_arc_offsets[current_object->fence_row_direction];
	place_sprite_near_current(arc, arc_offset->dx, arc_offset->dy);
	arc->fence_post.arc_toggle = !arc->fence_post.arc_toggle;
	if (arc->fence_post.arc_toggle == 0u)
	{
		arc->fence_post.arc_frame = (arc->fence_post.arc_frame + 1u) % 4u;
		arc->sprite_frame = fence_arc_frames[arc->fence_post.arc_frame];
	}
	queue_sprite_at_depth(arc, arc->screen_y + 8);
	fence_post_draw();
}

/* Places the post from its projected position, lets it fall to its floor and deletes it once off screen;
   else queues it, touchable and in the rider list. */
void fence_post_draw(void)
{
	unproject_object(current_object);
	fall_to_floor(current_object);
	if (!delete_if_off_screen())
	{
		queue_sprite(current_object);
		current_object->health = HEALTH_UNBREAKABLE;
		add_to_touchable_list(current_object);
		add_to_rider_list(current_object);
	}
}

/* catapult.state once it is set up (before, it holds the template's offset); nothing sets the last one */
enum
{
	CATAPULT_READY,
	CATAPULT_SWING_UP,
	CATAPULT_HOLD,
	CATAPULT_SWING_DOWN,
	CATAPULT_WAIT_SCROLL,
	CATAPULT_READY_UNUSED,
};

/* the two catapults' numbers in object_pair_templates */
#define CATAPULT_X_TEMPLATE 0u
#define CATAPULT_Y_TEMPLATE 1u

/* A catapult of stage 4 that throws players along +x: keeps its template's place in catapult.state and
   waits in the rider list for a platform (catapult_wait_for_platform). */
void catapult_x_start(void)
{
	current_object->catapult.state = CATAPULT_X_TEMPLATE;
	current_object->flags = 0u;
	current_object->handler = catapult_wait_for_platform;
	add_to_rider_list(current_object);
}

/* A catapult of stage 4 that throws players along +y, higher and with a separate base: keeps its
   template's place in catapult.state and waits in the rider list for a platform
   (catapult_wait_for_platform). */
void catapult_y_start(void)
{
	current_object->catapult.state = CATAPULT_Y_TEMPLATE;
	current_object->flags = 0u;
	current_object->handler = catapult_wait_for_platform;
	add_to_rider_list(current_object);
}

/* Stays in the rider list until it stands on a platform, then notes that it rides one and sets itself up
   from the template whose place is in catapult.state (catapult_wait_for_platform_setup). */
void catapult_wait_for_platform(void)
{
	if ((current_object->flags & FLAG_ON_PLATFORM) != 0u)
	{
		const uint32_t template_offset = current_object->catapult.state;

		current_object->catapult.rides_platform = true;
		catapult_wait_for_platform_setup(template_offset);
		return;
	}
	add_to_rider_list(current_object);
}

/* Unused: sets up catapult_y_start's catapult at once, on the floor. */
void catapult_y_start_on_floor(void)
{
	current_object->catapult.rides_platform = false;
	current_object->flags = 0u;
	catapult_wait_for_platform_setup(CATAPULT_Y_TEMPLATE);
}

/* Unused: sets up catapult_x_start's catapult at once, on the floor. */
void catapult_x_start_on_floor(void)
{
	current_object->catapult.rides_platform = false;
	current_object->flags = 0u;
	catapult_wait_for_platform_setup(CATAPULT_X_TEMPLATE);
}

/* The catapult's base part and, while it still waits for its launch position, a dummy part that keeps its
   place on the platform. */
static void catapult_add_parts(const struct object_pair_template *pair)
{
	struct object *base = NULL;

	base = allocate_object();
	base->sprite_flags = VIDEO_SPRITE_UNZOOMED;
	base->sprite_frame = current_object->sprite_frame;
	base->sprite_palette = PALETTE_CATAPULT;
	base->anchor_x = current_object->anchor_x;
	base->anchor_y = current_object->anchor_y;
	base->x = current_object->x;
	base->y = current_object->y;
	base->z = current_object->z;
	base->hitbox_height = current_object->hitbox_height;
	base->hitbox_size_x = pair->base_hitbox_size_x;
	base->hitbox_size_y = pair->base_hitbox_size_y;
	base->hitbox_offset_x = pair->base_hitbox_offset_x;
	base->hitbox_offset_y = pair->base_hitbox_offset_y;
	base->handler = pair->base_handler;
	base->animation = pair->base_animation;
	base->flags = FLAG_BOX;
	base->kind = CONTACT_SOLID;
	base->sprite_offset_x = 0;
	base->sprite_offset_y = 0;
	base->parent = current_object;
	current_object->child = base;
	if (current_object->catapult.state != CATAPULT_READY && game->free_object_count != 0)
	{
		struct object *dummy = allocate_object();

		dummy->handler = catapult_dummy_update;
		dummy->parent = current_object;
		dummy->x = current_object->x;
		dummy->y = current_object->y;
		dummy->flags = 0u;
		if (current_object->catapult.rides_platform)
		{
			dummy->flags |= FLAG_ON_PLATFORM;
			dummy->platform = current_object->platform;
		}
	}
}

/* Sets the catapult up from object_pair_templates[template_number]: handler,
   animation, launch_kind, anchored on its floor; with a catapult_launch_delays[sprite_frame] delay,
   CATAPULT_WAIT_SCROLL, only solid, until launch_position, else CATAPULT_READY as launch_kind. Adds its
   base part (deleting itself when none is free) and, with a delay, a dummy part. */
void catapult_wait_for_platform_setup(uint32_t template_number)
{
	uint16_t launch_delay = 0;
	const struct object_pair_template *pair = &object_pair_templates[template_number];

	current_object->handler = pair->handler;
	current_object->animation = pair->animation;
	current_object->sprite_offset_x = pair->sprite_offset_x;
	current_object->sprite_offset_y = pair->sprite_offset_y;
	current_object->catapult.launch_kind = pair->launch_kind;
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED;
	current_object->hitbox_height = 32u;
	current_object->hitbox_size_x = 16u;
	current_object->hitbox_size_y = 0u;
	current_object->sprite_palette = PALETTE_CATAPULT;
	current_object->animation_frame = 0u;
	find_floor(current_object);
	current_object->z = current_object->floor_z;
	project_object(current_object);
	current_object->anchor_x = current_object->projected_x;
	current_object->anchor_y = current_object->projected_y_int;
	launch_delay = catapult_launch_delays[current_object->sprite_frame];
	current_object->catapult.launch_position = game->scroll_position + launch_delay;
	current_object->kind = CONTACT_SOLID;
	current_object->catapult.state = CATAPULT_WAIT_SCROLL;
	if (launch_delay == 0u)
	{
		current_object->kind = current_object->catapult.launch_kind;
		current_object->catapult.state = CATAPULT_READY;
	}
	catapult_show_frame(0u);
	if (game->free_object_count < 1)
	{
		delete_current_object();
		return;
	}
	catapult_add_parts(pair);
}

/* Deletes the catapult and its base part once it has left the screen. Else runs catapult.state,
   takes its platform's z when rides_platform, is touchable and queued at screen_y - 20 (+ 20 while it swings or holds). */
void catapult_update(void)
{
	int depth_offset = -20;

	if (check_left_screen(current_object))
	{
		delete_object(current_object->child);
		delete_current_object();
		return;
	}
	switch (current_object->catapult.state)
	{
	case CATAPULT_READY:
	case CATAPULT_READY_UNUSED:
		catapult_wait_for_rider();
		break;
	case CATAPULT_SWING_UP:
		catapult_swing_up();
		break;
	case CATAPULT_HOLD:
		catapult_hold_up();
		break;
	case CATAPULT_SWING_DOWN:
		catapult_swing_down();
		break;
	case CATAPULT_WAIT_SCROLL:
		catapult_wait_for_scroll();
		break;
	}
	if (current_object->catapult.rides_platform)
	{
		current_object->floor_z = object_or_first(current_object->platform)->z;
		current_object->z = current_object->floor_z;
	}
	update_screen_position(current_object);
	add_to_touchable_list(current_object);
	if (current_object->catapult.state >= CATAPULT_SWING_UP && current_object->catapult.state <= CATAPULT_SWING_DOWN)
		depth_offset = 20;
	queue_sprite_at_depth(current_object, current_object->screen_y + depth_offset);
}

/* how near its centre a touch has to be to launch: 23 pixels, squared as touch_distance is */
#define CATAPULT_LAUNCH_REACH (23 * 23)

/* Shows frame 1 (pressed) while touched, else frame 0; touched near enough to its centre, it throws
   (catapult_launch). */
void catapult_wait_for_rider(void)
{
	current_object->animation_frame = (current_object->flags & FLAG_TOUCHED) != 0u ? 1u : 0u;
	catapult_show_frame(current_object->animation_frame);
	if ((current_object->flags & FLAG_TOUCHED) == 0u || current_object->touch_distance > CATAPULT_LAUNCH_REACH)
		return;
	catapult_launch();
}

/* Throws: CATAPULT_SWING_UP from frame 1 at animation speed 3, forwards, with its sound. A player
   touching it while it swings up is launched (check_player_contacts). */
void catapult_launch(void)
{
	current_object->catapult.state = CATAPULT_SWING_UP;
	current_object->animation_timer = 0;
	current_object->animation_speed = 3;
	current_object->animation_frame = 1u;
	current_object->flags &= ~FLAG_BACKWARD;
	play_sound(SOUND_KNOCKED_OFF);
}

/* Swings the spoon up around its anchor (animate_around_anchor); after the last step, CATAPULT_HOLD with
   animation_speed 50 and animation_timer 3 for catapult_hold_up. */
void catapult_swing_up(void)
{
	if (animate_around_anchor(current_object))
	{
		current_object->catapult.state++;
		current_object->animation_timer = 3;
		current_object->animation_speed = 50;
	}
}

/* Holds the spoon up for animation_speed (50) frames, wobbling between frames 4 and 5 every 3 frames, the
   last 30 frames on frame 4; then CATAPULT_SWING_DOWN from frame 4 at speed 4, animating backwards. The
   frame 4 it gives the base part in those last frames is overwritten by catapult_base_update. */
void catapult_hold_up(void)
{
	if (current_object->animation_speed-- <= 1)
	{
		current_object->catapult.state++;
		current_object->flags |= FLAG_BACKWARD;
		current_object->animation_timer = 0;
		current_object->animation_speed = 4;
		current_object->animation_frame = 4u;
	}
	if (current_object->animation_speed <= 30)
	{
		current_object->child->animation_frame = 4u;
		catapult_show_frame(4u);
		return;
	}
	if (current_object->animation_timer-- > 1)
		return;
	current_object->animation_timer = 3;
	current_object->animation_frame = current_object->animation_frame != 4u ? 4u : 5u;
	catapult_show_frame(current_object->animation_frame);
}

/* Swings the spoon back down around its anchor; at frame 1 or below it shows frame 0 and goes back to
   CATAPULT_READY, its kind set back to launch_kind. */
void catapult_swing_down(void)
{
	animate_around_anchor(current_object);
	if (current_object->animation_frame <= 1)
	{
		catapult_show_frame(0u);
		current_object->animation_frame = 0u;
		current_object->catapult.state = CATAPULT_READY;
		current_object->kind = current_object->catapult.launch_kind;
	}
}

/* CATAPULT_WAIT_SCROLL, of a catapult with a launch delay: throws by itself (catapult_launch) once scroll_position
   reaches launch_position. No stage list uses a kind with a delay. */
void catapult_wait_for_scroll(void)
{
	if (game->scroll_position < current_object->catapult.launch_position)
		return;
	catapult_launch();
}

/* The catapult's base part: takes its parent's z (and floor_z) and follows its frame (the parent's
   animation_frame - 1, stepped once by animate_around_anchor); queued when it has a sprite_frame. */
void catapult_base_update(void)
{
	const struct object *catapult = current_object->parent;

	current_object->floor_z = catapult->z;
	current_object->z = current_object->floor_z;
	current_object->animation_frame = catapult->animation_frame - 1;
	current_object->animation_timer = 0;
	animate_around_anchor(current_object);
	update_screen_position(current_object);
	if (current_object->sprite_frame == 0u)
		return;
	queue_sprite(current_object);
}

/* The handler of the dummy part catapult_wait_for_platform_setup adds to a catapult with a launch delay:
   an empty function. */
void catapult_dummy_update(void)
{

}

/* Sets goal_unlocked and deletes itself (near the ends of stages 11 to 15). */
void goal_unlocker_start(void)
{
	game->goal_unlocked = GOAL_UNLOCKED;
	delete_current_object();
}

/* An arrow board of stage 4 (a wooden board with a red arrow), projected from its x and y; then
   arrow_board_wait_for_platform, this frame too. */
void arrow_board_start(void)
{
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_FROM_LEFT;
	current_object->sprite_frame = PICTURE_STAGE_04_ARROW_BOARD_BOARD;
	current_object->sprite_palette = PALETTE_ARROW_BOARD;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 0;
	current_object->flags = 0u;
	current_object->handler = arrow_board_wait_for_platform;
	project_object(current_object);
	arrow_board_wait_for_platform();
}

/* Stays in the rider list until it stands on a platform, then takes its height: arrow_board_ride. */
void arrow_board_wait_for_platform(void)
{
	if ((current_object->flags & FLAG_ON_PLATFORM) != 0u)
	{
		current_object->z = object_or_first(current_object->platform)->z;
		update_screen_position(current_object);
		current_object->handler = arrow_board_ride;
	}
	add_to_rider_list(current_object);
}

/* Rides its platform (z and floor_z = the platform's z), queued at screen_y - 32 until check_left_screen
   finds it has left the screen, then deleted. Grey while grey_screen_active is set, its own palette
   again once grey_screen_ended is set. */
void arrow_board_ride(void)
{
	if (game->grey_screen_active)
		current_object->sprite_palette = PALETTE_ARROW_BOARD_GREY;
	else if (game->grey_screen_ended)
		current_object->sprite_palette = PALETTE_ARROW_BOARD;
	current_object->floor_z = object_or_first(current_object->platform)->z;
	current_object->z = current_object->floor_z;
	if (check_left_screen(current_object))
	{
		delete_current_object();
		return;
	}
	update_screen_position(current_object);
	queue_sprite_at_depth(current_object, current_object->screen_y - 32);
}

/* A pebble of stage 4 (a small grey rock) set on its floor and projected; then pebble_update. */
void pebble_start(void)
{
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
	current_object->sprite_frame = PICTURE_STAGE_04_PEBBLE;
	current_object->sprite_palette = PALETTE_PEBBLE;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 0;
	current_object->flags = 0u;
	current_object->handler = pebble_update;
	find_floor(current_object);
	current_object->z = current_object->floor_z;
	project_object(current_object);
}

/* Queued at screen_y - 16 until check_left_screen finds it has left the screen, then deleted. */
void pebble_update(void)
{
	if (check_left_screen(current_object))
	{
		delete_current_object();
		return;
	}
	update_screen_position(current_object);
	queue_sprite_at_depth(current_object, current_object->screen_y - 16);
}

/* the propped board's flags bits: it has been on screen; it has let its rings go */
#define PROPPED_BOARD_SEEN 0x800u
#define PROPPED_BOARD_SHAKEN 1u

/* The big board propped up in stage 4 (z 560), propped_board_object = it; with two objects free it adds
   the two props (board_prop_start) 32 lower in x and 112 either way in y. */
void propped_board_start(void)
{
	struct object *prop = NULL;

	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED;
	current_object->sprite_frame = PICTURE_STAGE_04_PROPPED_BOARD_BOARD;
	current_object->sprite_palette = PALETTE_PROPPED_BOARD;
	current_object->hitbox_size_x = 16u;
	current_object->hitbox_size_y = 299u;
	current_object->hitbox_height = 224u;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = -44;
	current_object->flags = FLAG_BOX;
	current_object->propped_board.shake_strength = 0;
	current_object->propped_board.shake_dx = 0;
	current_object->propped_board.draw_depth = 0u;
	current_object->propped_board.shake_step = 0u;
	current_object->hitbox_offset_x = 0;
	current_object->hitbox_offset_y = -128;
	current_object->speed_z = 0;
	current_object->z = FIXED(560);
	current_object->kind = CONTACT_PROPPED_BOARD;
	current_object->handler = propped_board_update;
	game->propped_board_object = current_object;
	project_object(current_object);
	if (game->free_object_count < 2)
		return;
	for (game->board_props_left = 2; game->board_props_left > 0; game->board_props_left--)
	{
		prop = object_or_held(allocate_object(), prop);
		prop->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_FROM_LEFT | SPRITE_FROM_BOTTOM;
		prop->sprite_frame = PICTURE_STAGE_04_PROPPED_BOARD_PROP;
		prop->sprite_palette = PALETTE_BOARD_PROP;
		prop->sprite_offset_x = 0;
		prop->sprite_offset_y = 6;
		prop->flags = FLAG_BOX;
		prop->hitbox_size_x = 48u;
		prop->hitbox_size_y = 32u;
		prop->hitbox_height = 80u;
		prop->hitbox_offset_x = -2;
		prop->hitbox_offset_y = -12;
		prop->kind = CONTACT_SOLID_STURDY;
		prop->x = current_object->x;
		prop->x_int -= 32;
		prop->y = current_object->y;
		prop->z = current_object->z;
		prop->y_int += game->board_props_left == 2 ? -112 : 112;
		prop->board_prop.draw_depth = 0u;
		prop->handler = board_prop_start;
	}
}

/* Health 10; deleted once it has been on screen and left it, or below screen y 384. When
   group_leaders[1] (the bridge collapse) reaches its x it falls, an eighth of a pixel a frame faster each frame. Touched, it
   shakes (shake_strength 60, screen_x moved +-shake_strength / 16) and the first time releases its
   rings; touchable, queued at draw_depth. */
void propped_board_update(void)
{
	current_object->health = 10;
	if (current_object->screen_x < -136 || current_object->screen_x >= 456)
	{
		if ((current_object->flags & PROPPED_BOARD_SEEN) != 0u)
		{
			delete_current_object();
			return;
		}
	}
	else
		current_object->flags |= PROPPED_BOARD_SEEN;
	if (current_object->x_int <= object_or_first(game->group_leaders[1])->x_int)
		current_object->speed_z += FIXED(1) / 8;
	current_object->z += current_object->speed_z;
	update_screen_position(current_object);
	if (current_object->speed_z == 0)
		current_object->propped_board.draw_depth = current_object->screen_y - 16;
	if (current_object->screen_y >= GONE_SCREEN_Y)
	{
		delete_current_object();
		return;
	}
	if ((current_object->flags & FLAG_TOUCHED) != 0u)
	{
		const bool first_touch = (current_object->flags & PROPPED_BOARD_SHAKEN) == 0u;

		current_object->propped_board.shake_strength = 60;
		current_object->flags |= PROPPED_BOARD_SHAKEN;
		if (first_touch)
			release_board_rings();
	}
	if (current_object->propped_board.shake_strength != 0)
	{
		int16_t shake_dx = current_object->propped_board.shake_strength >> 4;

		current_object->propped_board.shake_step++;
		if ((current_object->propped_board.shake_step & 1u) == 0u)
			shake_dx = -shake_dx;
		current_object->screen_x += shake_dx;
		current_object->propped_board.shake_dx = shake_dx;
		if (current_object->propped_board.shake_strength <= 2)
			current_object->propped_board.shake_strength = 0;
		else
			current_object->propped_board.shake_strength -= 2;
	}
	add_to_touchable_list(current_object);
	queue_sprite_at_depth(current_object, current_object->propped_board.draw_depth);
}

/* Projects the prop from its x and y and goes on to board_prop_update. */
void board_prop_start(void)
{
	project_object(current_object);
	current_object->handler = board_prop_update;
}

/* A prop under the propped board: deleted once it has left the screen; falls with the board (its z moves
   by propped_board_object's speed_z), keeps draw_depth = screen_y - 11 while the board is still, shakes
   with it (shake_dx), is touchable and queued at draw_depth. */
void board_prop_update(void)
{
	const struct object *board = NULL;

	if (check_left_screen(current_object))
	{
		delete_current_object();
		return;
	}
	board = game->propped_board_object;
	current_object->z += board->speed_z;
	update_screen_position(current_object);
	if (board->speed_z == 0)
		current_object->board_prop.draw_depth = current_object->screen_y - 11;
	current_object->screen_x += board->propped_board.shake_dx;
	add_to_touchable_list(current_object);
	queue_sprite_at_depth(current_object, current_object->board_prop.draw_depth);
}

/* Scatters the board's rings: scatter_rings_fixed 8 times, from x - 64, y - 64, z - 144 and 32 further in
   y each time; the board's x, y and z are put back after. */
void release_board_rings(void)
{
	const uint32_t saved_x = current_object->x, saved_y = current_object->y, saved_z = current_object->z;

	current_object->y_int -= 64;
	current_object->x_int -= 64;
	current_object->z_int -= 144;
	for (game->board_rings_left = 8; game->board_rings_left > 0; game->board_rings_left--)
	{
		scatter_rings_fixed();
		current_object->y_int += 32;
	}
	current_object->z = saved_z;
	current_object->y = saved_y;
	current_object->x = saved_x;
}

/* a rolling boulder's flags bit: it has been heard coming */
#define BOULDER_HEARD 1u

/* A rolling boulder of stage 4 (boulder_animation, at double size, a heavy contact), speed 3.0,
   wait_timer 120; sets group_leader_0_held, so new group leaders wait, joins the rider list and goes on
   to boulder_wait. */
void boulder_start(void)
{
	current_object->sprite_flags = SPRITE_ANCHOR_FEET;
	current_object->sprite_palette = PALETTE_BOULDER;
	current_object->sprite_scale = SCALE_FULL * 2;
	current_object->hitbox_size_x = 128u;
	current_object->hitbox_size_y = 192u;
	current_object->hitbox_height = 96u;
	current_object->kind = CONTACT_HEAVY;
	current_object->sprite_offset_x = 32;
	current_object->sprite_offset_y = 16;
	current_object->flags = FLAG_BOX;
	current_object->speed_z = 0;
	current_object->screen_y = 0;
	current_object->hitbox_offset_x = -32;
	current_object->hitbox_offset_y = -96;
	current_object->direction = DIRECTION_MINUS_X;
	start_animation(boulder_animation, 4, 0u);
	current_object->handler = boulder_wait;
	current_object->boulder.wait_timer = 120;
	current_object->speed = FIXED(3);
	game->group_leader_0_held = true;
	add_to_rider_list(current_object);
}

/* scroll positions of the boulder: from the first it counts its wait, at the second it rolls at once */
#define BOULDER_NEAR_POSITION 14336u
#define BOULDER_ROLL_POSITION 15104u

/* Waits in the rider list until scroll_position reaches BOULDER_ROLL_POSITION, or for wait_timer (120)
   frames once it is at BOULDER_NEAR_POSITION, then boulder_roll. */
void boulder_wait(void)
{
	if (game->scroll_position >= BOULDER_ROLL_POSITION || (game->scroll_position >= BOULDER_NEAR_POSITION && current_object->boulder.wait_timer-- <= 1))
	{
		current_object->handler = boulder_roll;
		boulder_roll();
		return;
	}
	add_to_rider_list(current_object);
}

/* Rolls just ahead of the bridge collapse: x = group_leaders[0]'s x - 48, speed_x from chaser_speed,
   group_leader_0_held cleared; the first time x_int is 384 or less, camera shake and the earthquake
   sound. Where its floor block gives no floor (NO_FLOOR_HEIGHT) its z is 560; touchable, a rider, deleted
   below screen y 384. */
void boulder_roll(void)
{
	current_object->health = HEALTH_UNBREAKABLE;
	if ((current_object->flags & BOULDER_HEARD) == 0u && current_object->x_int <= 384)
	{
		current_object->flags |= BOULDER_HEARD;
		game->camera_shake_active = 1u;
		play_sound(SOUND_EARTHQUAKE);
	}
	game->group_leader_0_held = false;
	current_object->x = object_or_first(game->group_leaders[0])->x;
	current_object->x_int -= 48;
	current_object->speed_x = -chaser_step();
	current_object->speed_y = 0;
	find_floor(current_object);
	if (current_object->floor_block < 0)
	{
		current_object->speed_z += GRAVITY;
		current_object->z += current_object->speed_z;
	}
	else
	{
		current_object->z = current_object->floor_z;
		if (current_object->z_int == NO_FLOOR_HEIGHT)
			current_object->z_int = 560;
	}
	animate(current_object);
	project_object(current_object);
	if (current_object->screen_y >= GONE_SCREEN_Y)
	{
		delete_current_object();
		return;
	}
	add_to_touchable_list(current_object);
	add_to_rider_list(current_object);
	queue_sprite_at_previous_floor(current_object);
}

/* The brick wall with a stone doorway at the start of stage 4, on its floor, with 16 pieces to burst
   into (door_fragments); then door_wall_wait_to_burst. */
void door_wall_start(void)
{
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED;
	current_object->sprite_palette = PALETTE_DOOR_WALL;
	current_object->sprite_frame = PICTURE_STAGE_04_DOOR_WALL_WALL;
	current_object->door_wall.fragment = door_fragments;
	current_object->door_wall.pieces_left = 16;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 0;
	current_object->flags = 0u;
	current_object->x = -FIXED(3630);
	current_object->y = FIXED(3889);
	current_object->handler = door_wall_wait_to_burst;
	find_floor(current_object);
	current_object->z = current_object->floor_z;
	project_object(current_object);
}

#define RANDOM_UPWARD (1u << 16)    /* the bit of a random number that throws a fragment up */

/* Drawn until scene_step reaches DOOR_BURST_STEP; then it bursts into pieces_left (16) fragments (rock_debris_fly) at
   random spots up to 63 pixels from its screen position, with random speeds and the animation of each
   door_fragments record, and deletes itself. */
void door_wall_wait_to_burst(void)
{
	if (game->scene_step < DOOR_BURST_STEP || game->scene_step == SCENE_STEP_STARTED)
	{
		update_screen_position(current_object);
		queue_sprite(current_object);
		return;
	}
	while (current_object->door_wall.pieces_left-- >= 1)
	{
		const struct door_fragment *record = NULL;
		struct object *fragment = NULL;
		uint32_t random_value = 0, spread = 0;

		if (game->free_object_count == 0)
			break;
		fragment = allocate_object();
		fragment->screen_x = current_object->screen_x;
		fragment->screen_y = current_object->screen_y;
		random_value = next_random();
		fragment->screen_x += random_value % 64u;
		fragment->screen_y += (random_value >> 16) % 64u;
		fragment->rock_debris.speed_x_16 = random_value % 256u + 4u;
		spread = (random_value >> 17) % 256u;
		if ((random_value & RANDOM_UPWARD) != 0u)
			fragment->rock_debris.speed_y_16 = -spread - 16u;
		else
			fragment->rock_debris.speed_y_16 = spread + 4u;
		record = current_object->door_wall.fragment;
		fragment->animation = record->animation;
		current_object->door_wall.fragment = record + 1;
		fragment->sprite_flags = 0u;
		fragment->sprite_palette = PALETTE_DOOR_FRAGMENT;
		throw_debris(fragment);
	}
	delete_current_object();
}

/* door_roller.state; nothing sets the last one */
enum
{
	DOOR_ROLLER_WAIT,
	DOOR_ROLLER_DROP,
	DOOR_ROLLER_ROLL_OUT,
	DOOR_ROLLER_RIDE,
	DOOR_ROLLER_WAIT_UNUSED,
};

/* Called by stage_04_quakes_start: places four spiked rollers behind the door from door_roller_layout (x, y,
   first frame; spiked_roller_animation, speed_z -8.0, roll_out_timer 8) on their floors, with
   door_roller_update. */
void spawn_door_rollers(void)
{
	for (game->door_rollers_left = 4; game->door_rollers_left > 0; game->door_rollers_left--)
	{
		struct object *roller = allocate_object_outside_loop();
		const struct door_roller_spawn *spawn = NULL;

		if (roller == NULL)
			break;
		spawn = &door_roller_layout[game->door_rollers_left];
		roller->x = FIXED(spawn->x);
		roller->y = FIXED(spawn->y);
		roller->animation_frame = spawn->first_frame;
		roller->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
		roller->sprite_palette = PALETTE_DOOR_ROLLER;
		roller->hitbox_size_x = 16u;
		roller->hitbox_size_y = 16u;
		roller->hitbox_height = 40u;
		roller->kind = CONTACT_CRAWLER;
		roller->handler = door_roller_update;
		roller->sprite_offset_x = 0;
		roller->sprite_offset_y = 5;
		roller->flags = FLAG_BOX;
		roller->speed_z = -FIXED(8);
		roller->door_roller.state = DOOR_ROLLER_WAIT;
		roller->door_roller.roll_out_timer = 8;
		roller->door_roller.off_screen = false;
		roller->animation_speed = 4;
		roller->animation_timer = 0;
		roller->animation = spiked_roller_animation;
		roller->sprite_frame = spiked_roller_frames[roller->animation_frame];
		find_floor(roller);
		roller->z = roller->floor_z;
	}
}

/* A roller behind the door: runs its state (door_roller.state); deleted once off_screen is set; animated,
   projected and, once the door has burst, queued (queue_sprite_at_base). */
void door_roller_update(void)
{
	switch (current_object->door_roller.state)
	{
	case DOOR_ROLLER_WAIT:
	case DOOR_ROLLER_WAIT_UNUSED:
		door_roller_wait();
		break;
	case DOOR_ROLLER_DROP:
		door_roller_drop();
		break;
	case DOOR_ROLLER_ROLL_OUT:
		door_roller_roll_out();
		break;
	case DOOR_ROLLER_RIDE:
		door_roller_ride();
		break;
	}
	if (current_object->door_roller.off_screen)
	{
		delete_current_object();
		return;
	}
	animate(current_object);
	project_object(current_object);
	if (current_object->door_roller.state == DOOR_ROLLER_WAIT)
		return;
	queue_sprite_at_base(current_object);
}

/* Waits for scene_step DOOR_BURST_STEP (the door bursts), then DOOR_ROLLER_DROP. */
void door_roller_wait(void)
{
	current_object->health = HEALTH_UNBREAKABLE;
	if (game->scene_step >= DOOR_BURST_STEP && game->scene_step != SCENE_STEP_STARTED)
		current_object->door_roller.state++;
}

/* Flies out of the doorway (speed_z starts at -8.0) and falls by GRAVITY, moving 5 a frame along y,
   animated, in the rider list. On its floor: DOOR_ROLLER_ROLL_OUT and a camera shake, or deleted when
   there is no floor there (PIT_FLOOR_Z). */
void door_roller_drop(void)
{
	current_object->health = HEALTH_UNBREAKABLE;
	current_object->speed_z += GRAVITY;
	current_object->z += current_object->speed_z;
	current_object->y_int += 5;
	animate(current_object);
	find_floor(current_object);
	if (current_object->z_int < current_object->floor_z_int)
	{
		add_to_rider_list(current_object);
		return;
	}
	current_object->door_roller.state++;
	current_object->z = current_object->floor_z;
	if (current_object->z_int >= PIT_FLOOR_Z)
	{
		delete_current_object();
		return;
	}
	game->camera_shake_active = 1u;
	add_to_rider_list(current_object);
}

/* Rolls 1 along y a frame for roll_out_timer (8) frames, then sets FLAG_GIVING_WAY, which drops
   the crumbling floor under it at once, and goes to DOOR_ROLLER_RIDE. */
void door_roller_roll_out(void)
{
	current_object->y_int++;
	if (current_object->door_roller.roll_out_timer-- <= 1)
	{
		current_object->flags |= FLAG_GIVING_WAY;
		current_object->door_roller.state++;
	}
}

#define ROLLER_GONE_SCREEN_Y 304    /* below this screen y a roller is out of sight */

/* Rides its platform, the bridge planks (z and floor_z = the platform's z), in the rider list until it
   is at ROLLER_GONE_SCREEN_Y or below; then sets off_screen, so door_roller_update deletes it. */
void door_roller_ride(void)
{
	if (current_object->screen_y < ROLLER_GONE_SCREEN_Y)
	{
		current_object->floor_z = object_or_first(current_object->platform)->z;
		current_object->z = current_object->floor_z;
		add_to_rider_list(current_object);
		return;
	}
	current_object->door_roller.off_screen = true;
}

/* The fireball emitter near the end of stage 4: from the list fireball_emitter_lists gives for its
   sprite_frame it takes its x, y and floor height and keeps the rest, its shots, in shot; then
   fireball_emitter_update. It has no sprite. */
void fireball_emitter_start(void)
{
	const struct fireball_emitter_list *list = fireball_emitter_lists[current_object->sprite_frame];

	current_object->x = FIXED(list->x);
	current_object->y = FIXED(list->y);
	current_object->floor_z = FIXED(list->floor_z);
	current_object->fireball_emitter.shot = list->shots;
	current_object->flags = 0u;
	find_floor(current_object);
	current_object->z = current_object->floor_z;
	current_object->handler = fireball_emitter_update;
}

/* Moves with the camera's ground speed for its floor's slope (compute_camera_slope_speed) while screen_y
   is -64 or more, on its floor. When scroll_position reaches the next shot it spawns a fireball
   (bouncing_fireball_update) at the shot's x and dy with its speeds, fireball_types looks and a shadow;
   deleted after the last shot. */
void fireball_emitter_update(void)
{
	const struct fireball_shot *shot = NULL;
	const struct fireball_type *type = NULL;
	struct object *fireball = NULL;

	project_object(current_object);
	if (current_object->screen_y >= -64)
	{
		uint32_t slope_factor = 0;
		int32_t slope_speed = 0;

		if ((current_object->floor_slope | current_object->floor_type) != 0u)
			slope_factor = floor_slopes[current_object->floor_slope].factor;
		compute_camera_slope_speed(slope_factor);
		slope_speed = game->camera_slope_speed >> 14;
		current_object->x += sine_table[game->camera_slope_direction] * slope_speed >> 7;
		current_object->y -= cosine_table[game->camera_slope_direction] * slope_speed >> 7;
	}
	find_floor(current_object);
	current_object->z = current_object->floor_z;
	if (game->scroll_position < current_object->fireball_emitter.shot->position)
	{
		add_to_rider_list(current_object);
		return;
	}
	if (game->free_object_count <= 0 || game->free_piece_count <= 0)
		return;
	fireball = allocate_object();
	fireball->handler = bouncing_fireball_update;
	fireball->flags = 0u;
	fireball->hitbox_size_y = 0u;
	fireball->kind = CONTACT_FIREBALL;
	fireball->z = current_object->floor_z;
	fireball->y = current_object->y;
	shot = current_object->fireball_emitter.shot;
	fireball->x = FIXED(shot->x);
	fireball->y_int += shot->dy;
	fireball->speed_y = shot->speed_y * (FIXED(1) / 256);
	fireball->speed_x = 0;
	fireball->speed_z = shot->speed_z * (FIXED(1) / 256);
	type = shot->type;
	fireball->sprite_flags = type->sprite_flags;
	fireball->sprite_palette = type->sprite_palette;
	fireball->sprite_scale = type->sprite_scale;
	fireball->hitbox_height = type->hitbox_height;
	fireball->hitbox_size_x = type->hitbox_size_x;
	fireball->sprite_offset_x = type->sprite_offset_x;
	fireball->sprite_offset_y = type->sprite_offset_y;
	fireball->hitbox_centre_x = type->hitbox_centre_x;
	fireball->hitbox_centre_y = type->hitbox_centre_y;
	fireball->animation = type->animation;
	fireball->animation_frame = 0u;
	fireball->animation_timer = 0;
	fireball->animation_speed = 4;
	create_child_shadow(fireball, fireball->hitbox_size_x == 0u ? 48u : 384u);
	current_object->fireball_emitter.shot = current_object->fireball_emitter.shot + 1;
	if (current_object->fireball_emitter.shot->type == NULL)
	{
		delete_current_object();
		return;
	}
	add_to_rider_list(current_object);
}

/* A fireball: moves by speed_x and speed_y, falls by GRAVITY and bounces off its floor at half speed
   (the hit sound when it goes back up at 2 or more). Deleted with its shadow once it has left the screen;
   else animated, touchable if it has a hitbox_size_x, a rider, queued, its shadow at its floor, blinking
   while on a platform. */
void bouncing_fireball_update(void)
{
	int16_t shadow_dx = 0;
	struct object *shadow = NULL;

	current_object->x += current_object->speed_x;
	current_object->y += current_object->speed_y;
	find_floor(current_object);
	current_object->speed_z += GRAVITY;
	current_object->z += current_object->speed_z;
	if (current_object->floor_z <= current_object->z)
	{
		current_object->speed_z = -current_object->speed_z >> 1;
		current_object->z = current_object->floor_z;
		if (current_object->speed_z_int <= -2)
			play_sound(SOUND_HIT);
	}
	project_object(current_object);
	if (check_left_screen(current_object))
	{
		if (current_object->child != NULL)
			free_piece(current_object->child);
		delete_current_object();
		return;
	}
	animate(current_object);
	if (current_object->hitbox_size_x != 0u)
		add_to_touchable_list(current_object);
	current_object->flags &= ~FLAG_WAS_ON_PLATFORM;
	if ((current_object->flags & FLAG_ON_PLATFORM) != 0u)
		current_object->flags |= FLAG_WAS_ON_PLATFORM;
	add_to_rider_list(current_object);
	queue_sprite(current_object);
	shadow_dx = current_object->hitbox_size_x == 0u ? 0 : 8;
	if (current_object->floor_block < 0 || current_object->child == NULL)
		return;
	shadow = current_object->child;
	shadow->screen_x = current_object->projected_x - game->view_x + shadow_dx;
	shadow->screen_y = ((current_object->projected_y + current_object->floor_z) >> 16) - game->view_y - 3;
	shadow->sprite_palette = PALETTE_SHADOW;
	if ((current_object->flags & FLAG_WAS_ON_PLATFORM) != 0u)
	{
		/* blinking: drawn every other frame */
		shadow->sprite_palette = PALETTE_SHADOW_PLAIN;
		shadow->shadow_blink = ~shadow->shadow_blink;
		if (shadow->shadow_blink != 0u)
			return;
	}
	queue_sprite_at_depth(shadow, shadow->screen_y - 16);
}

/* Unused: an empty function after bouncing_fireball_update. */
void bouncing_fireball_update_unused(void)
{

}

/* Unused: knocks the object flying: speed_z -8.0, the direction and speed of the object that touched it
   (touched_by), the direction turned one way or the other by bit 0 of speed_int,
   set_speed_from_direction; then knocked_object_fly. */
void bouncing_fireball_knocked_away(void)
{
	const struct object *toucher = object_or_first(current_object->touched_by);

	current_object->speed_z = -FIXED(8);
	current_object->direction = toucher->direction;
	current_object->speed = toucher->speed;
	current_object->direction = (current_object->direction + ((current_object->speed_int & 1) != 0 ? -DIRECTION_EIGHTH : DIRECTION_EIGHTH)) & (DIRECTION_TURN - 1);
	set_speed_from_direction(current_object);
	current_object->handler = knocked_object_fly;
	knocked_object_fly();
}

/* Unused: flies with gravity (GRAVITY added a frame) by speed_x, speed_y and speed_z with no floor
   test, animated and queued until is_off_screen; then frees its child piece and deletes itself. Only
   bouncing_fireball_knocked_away sets it. */
void knocked_object_fly(void)
{
	current_object->speed_z += GRAVITY;
	current_object->z += current_object->speed_z;
	current_object->x += current_object->speed_x;
	current_object->y += current_object->speed_y;
	project_object(current_object);
	if (!is_off_screen(current_object))
	{
		animate(current_object);
		queue_sprite(current_object);
		return;
	}
	if (current_object->child != NULL)
		free_piece(current_object->child);
	delete_current_object();
}
