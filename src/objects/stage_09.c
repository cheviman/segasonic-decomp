/**
 *    Name:        objects/stage_09.c
 *    Description: stage 9's objects, the ice: the handle rod between two posts, the spear traps, the ice cube launcher, the padded wall, the snow mound, the ice blocks and the moving ice platform, the crumbling ice floor, the icicles
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

/* the colour sets of what this file draws */
#define PALETTE_HANDLE_ROD      0x9170u    /* the pivot and its handles */
#define PALETTE_ROD_POSTS       0x9060u
#define PALETTE_ROD_POSTS_AT_ADD 0x1060u   /* until handle_rod_post_init */
#define PALETTE_SPEARS          0x9050u
#define PALETTE_SPEARS_BEHIND   0x3050u    /* the spears drawn behind the others */
#define PALETTE_SPEAR_SOCKET    0x3030u
#define PALETTE_SPEAR_RIM       0x9040u
#define PALETTE_ICE_LAUNCHER    0x9110u    /* and its ice cubes */
#define PALETTE_ICE_CUBE_SHADOW 0x31D0u
#define PALETTE_PADDED_WALL     0x91A0u
#define PALETTE_WALL_PAD        0x9180u
#define PALETTE_SNOW_MOUND      0x91B0u
#define PALETTE_SNOW_REFLECTION 0x31C0u
#define PALETTE_ICE_BLOCK       0x9130u
#define PALETTE_ICE_FLOOR       0x9120u
#define PALETTE_ICICLE          0x9140u
#define PALETTE_ICICLE_CRACKS   0x9150u
#define PALETTE_ICICLE_SHADOW   0x1FFEu


/* ice_launcher.step */
#define ICE_LAUNCHER_THROW_STEP 12         /* an ice cube leaves */
#define ICE_LAUNCHER_LAST_STEP  15         /* then the cycle starts over */

/* a handle sits this far from the one before it */
#define HANDLE_SPACING 18u
/* the rod's angle, 1024 to a turn, 0 hanging straight down: the one its handles are made with, the one it is
   then raised to, and the one opposite to hanging, which the swing is measured against */
#define ROD_MADE_ANGLE   802u
#define ROD_RAISED_ANGLE 768u
#define ROD_TOP_ANGLE    (DIRECTION_TURN / 2)
/* handle_rod.angle_speed is in 256ths of an angle step: one step a frame */
#define ROD_SPEED_STEP  256
/* the heading an ice cube slides along */
#define ICE_CUBE_HEADING 694u
/* what the spears gain each frame as they shoot up: 1 and 15/256 pixels */
#define SPEAR_RISE_ACCEL 69376
/* handle_rod.end_position once the rod is being removed */
#define ROD_REMOVED 0xFFFFu

/* the part of a 16.16 speed under a pixel */
#define SPEED_PART_OF_PIXEL 65535
/* the row of ice blocks ends here along x, and they fall */
#define ICE_ROW_END (-698)
/* a piece of the ice platform is this long along x */
#define ICE_PIECE_LENGTH 45u
/* the dropper's place in game->group_leaders */
#define DROPPER_LEADER 2
/* the dropper's travel is in 16ths of a pixel; it drops a row this far apart, closer over the ice platform */
#define ROW_SPACING          1024
#define ROW_SPACING_PLATFORM 768
/* the dropper's speed once every player has finished */
#define ALL_FINISHED_SPEED 1024
/* the icicles that count towards the goal, and the frames the last dropper waits after them */
#define GOAL_ICICLES 3
#define FINISH_WAIT  3u
/* a sinking icicle stops this far under its floor */
#define ICICLE_DEPTH 112
/* an icicle waits its least and up to this many frames more */
#define ICICLE_WAIT_SPREAD 31u
/* the size an icicle's shadow grows to */
#define SHADOW_FULL_SCALE 540

/* the spear trap on screen: the spears start this far below the trap, the sockets this far below its floor line,
   and the rims sort this far above their own place */
#define SPEAR_BELOW_TRAP         57u
#define SPEAR_SOCKET_BELOW_FLOOR 32u
#define SPEAR_RIM_DEPTH          15u
/* the frames of the snow mound's burst: its last one, and the one the third piece counts from */
#define SNOW_BURST_LAST        14u
#define SNOW_THIRD_PIECE_FRAME 4u
/* the snow's reflection on the ice, below what it mirrors */
#define SNOW_REFLECTION_BELOW 21u
/* an ice block sorts this far below its screen y */
#define ICE_BLOCK_DEPTH 32u
/* from one cube of the ice floor to the next, along x and along y */
#define ICE_FLOOR_CUBE_SPACING 46u
/* an icicle this near the end of a leg lines up, this far short of it */
#define ICICLE_LINE_UP_REACH 64
#define ICICLE_WALL_SHORT    32u
/* the first and last sort depth of a sunk icicle */
#define ICICLE_DEPTH_FIRST (-16)
#define ICICLE_DEPTH_LAST  238
/* how far off the screen an icicle with its clip entries is removed */
#define CLIPPED_ICICLE_MARGIN_X 40u
#define CLIPPED_ICICLE_MARGIN_Y 160u

/* The first handle becomes the near post, a rod's length from the pivot; one more object is the far post. */
static void handle_rod_add_posts(void)
{
	uint32_t post_height = 0;
	int32_t offset_x = 0;
	struct object *near_post = NULL, *far_post = NULL, *grip_handle = NULL;

	near_post = current_object->child;
	current_object->child = NULL;
	current_object->handle_rod.angle = ROD_RAISED_ANGLE;
	grip_handle = near_post->child;
	near_post->child = NULL;
	near_post->sprite_frame = PICTURE_STAGE_09_HANDLE_ROD_POSTS;
	near_post->sprite_palette = PALETTE_ROD_POSTS_AT_ADD;
	near_post->projected_x = grip_handle->projected_x;
	near_post->projected_y = grip_handle->projected_y;
	near_post->projected_x -= 17u;
	near_post->projected_y_int += 3u;
	near_post->z = current_object->z;
	near_post->handler = handle_rod_post_init;
	near_post->sprite_scale = SCALE_FULL;
	post_height = near_post->handle_rod_handle.index * HANDLE_SPACING;
	/* up the slope of the rod's posts: whole pixels across, half as much up the screen */
	offset_x = sine_of_300[0] * 4u * post_height;
	near_post->projected_x += offset_x >> 16;
	near_post->projected_y -= offset_x >> 1;
	near_post->z += cosine_of_300[0] * 4u * post_height;
	game->spawn_count = 1u;
	spawn_objects(&far_post);
	copy_position_to(far_post);
	far_post->projected_x -= 18u;
	far_post->projected_y_int -= 6u;
	far_post->handle_rod_handle.fallen = 1u;
	far_post->handler = handle_rod_post_init;
}

/* The pivot of a handle rod and its handles, each higher than the one before: the first becomes the near
   post, the second is the grip a player holds. Then the two posts. */
void handle_rod_init(void)
{
	uint32_t index = 0;
	struct object *near_post = NULL, *grip_handle = NULL, *handle = NULL;

	current_object->sprite_scale = SCALE_FULL;
	current_object->sprite_frame = PICTURE_STAGE_09_HANDLE_ROD_HANDLE;
	current_object->sprite_palette = PALETTE_HANDLE_ROD;
	current_object->handle_rod.angle = ROD_MADE_ANGLE;
	current_object->handle_rod.swing_accel = 96;
	game->spawn_count = current_object->handle_count;
	current_object->z_int -= current_object->handle_count * HANDLE_SPACING;
	if (!spawn_objects(&near_post))
		return;
	current_object->child = near_post;
	current_object->parent = near_post;
	grip_handle = near_post->child;
	current_object->handler = handle_rod_wait;
	handle = current_object;
	for (index = current_object->handle_count; index != 0u; index--)
	{
		handle = handle->child;
		copy_position_to(handle);
		handle->sprite_frame = current_object->sprite_frame;
		handle->sprite_palette = current_object->sprite_palette;
		handle->handler = handle_rod_handle_init;
		handle->handle_rod_handle.start_angle = current_object->handle_rod.angle;
		handle->sprite_scale = current_object->sprite_scale;
		handle->handle_rod_handle.index = index;
		handle->z_int += index * HANDLE_SPACING;
	}
	grip_handle->handle_rod_handle.grip = 1u;
	grip_handle->rod_climb = current_object->x_int;
	grip_handle->hitbox_size_x = 16u;
	grip_handle->kind = CONTACT_ROD_HANDLE;
	handle_rod_add_posts();
	current_object->z_int -= 24u;
}

/* Gives the handle its shadow, then handle_rod_handle_update. */
void handle_rod_handle_init(void)
{
	struct object *shadow = NULL;

	game->spawn_count = 1u;
	shadow = add_pieces_to_current_object();
	if (shadow != NULL)
	{
		current_object->handler = handle_rod_handle_update;
		shadow->sprite_frame = PICTURE_EFFECTS_SHADOW_OVALS;
		shadow->sprite_palette = PALETTE_SHADOW_PLAIN;
		shadow->sprite_scale = SCALE_FULL / 2;
	}
}

/* Draws the rod's pivot, keeps its screen y for the handles' depth and lets players ride
   it. */
static void handle_rod_draw(void)
{
	current_object->handle_rod.draw_depth = current_object->screen_y;
	queue_sprite_at_depth(current_object, current_object->handle_rod.draw_depth);
	add_to_rider_list(current_object);
}

/* The rod stays up until the near post (its parent) falls. Then it either drops the players who hold it or
   pulls them along and speeds the scroll, and starts to swing. */
void handle_rod_wait(void)
{
	unproject_object(current_object);
	if (current_object->parent->handle_rod_handle.fallen != 0u)
	{
		current_object->handler = handle_rod_start_swing;
		if (current_object->drops_players == 0u)
		{
			game->players_pulled = 1u;
			game->stage_09_drift_fast = 1u;
		}
		else
			game->handle_rod_drop_players = 1u;
	}
	handle_rod_draw();
}

/* The flags set for the players last one frame: clears them and swings. */
void handle_rod_start_swing(void)
{
	game->handle_rod_drop_players = 0u;
	game->players_pulled = 0u;
	current_object->handler = handle_rod_swing;
	handle_rod_swing();
}

/* Once the scroll is past the rod's end position, starts removing it. */
static bool handle_rod_past_end(void)
{
	if (current_object->end_position >= game->scroll_position)
		return false;
	current_object->end_position = ROD_REMOVED;
	current_object->handler = handle_rod_remove;
	return true;
}

/* The pendulum: speeds up to the bottom, then slows, losing speed on every swing (a rod that drops players
   bounces back instead). Once slow it hangs still; past end_position it goes. */
void handle_rod_swing(void)
{
	if (handle_rod_past_end())
		return;
	unproject_object(current_object);
	if (current_object->handle_rod.swing_side != 0u)
	{
		if (current_object->drops_players != 0u)
		{
			current_object->handle_rod.angle = 0u;
			current_object->handle_rod.angle_speed = -(current_object->handle_rod.angle_speed >> 1);
			current_object->handle_rod.swing_accel = -current_object->handle_rod.swing_accel;
			current_object->handle_rod.swing_side = 0u;
		}
		else if (current_object->handle_rod.angle >= ROD_TOP_ANGLE)
		{
			if (current_object->handle_rod.angle_speed < -ROD_SPEED_STEP)
				current_object->handle_rod.angle_speed += ROD_SPEED_STEP;
			current_object->handle_rod.angle_speed++;
			current_object->handle_rod.swing_accel = -current_object->handle_rod.swing_accel;
			current_object->handle_rod.swing_side = 0u;
		}
	}
	else if (current_object->handle_rod.angle == 0u && current_object->handle_rod.angle_speed <= ROD_SPEED_STEP)
	{
		current_object->handle_rod.angle = 0u;
		current_object->handler = handle_rod_hang;
		handle_rod_draw();
		return;
	}
	else if (current_object->handle_rod.angle <= ROD_TOP_ANGLE)
	{
		if (current_object->handle_rod.angle_speed > ROD_SPEED_STEP)
			current_object->handle_rod.angle_speed -= ROD_SPEED_STEP;
		current_object->handle_rod.angle_speed--;
		current_object->handle_rod.swing_accel = -current_object->handle_rod.swing_accel;
		current_object->handle_rod.swing_side = 1u;
	}
	current_object->handle_rod.angle_speed += current_object->handle_rod.swing_accel;
	current_object->handle_rod.angle += current_object->handle_rod.angle_speed >> 8;
	current_object->handle_rod.angle &= DIRECTION_WRAP;
	handle_rod_draw();
}

/* The rod hangs straight down, falling when there is no floor under it, until end_position. */
void handle_rod_hang(void)
{
	if ((current_object->flags & FLAG_ON_PLATFORM) == 0u && current_object->floor_z_int >= PIT_FLOOR_Z)
		fall_to_floor(current_object);
	move_object_projected(current_object);
	if (!handle_rod_past_end())
		handle_rod_draw();
}

/* Removes the rod's pivot and its handles. */
void handle_rod_remove(void)
{
	delete_object_and_children();
}

/* A handle sits at its distance from the pivot along the rod's angle, and goes with the rod. The grip is
   touched and ridden. Its shadow is drawn unless the rod drops its players. */
void handle_rod_handle_update(void)
{
	uint32_t distance = 0, rod_angle = 0, offset_z = 0;
	int32_t offset_x = 0;
	struct object *rod = NULL, *shadow = NULL;

	rod = current_object->parent;
	if (rod->end_position == ROD_REMOVED)
	{
		delete_object_and_children();
		return;
	}
	if (current_object->handle_rod_handle.grip == 0u)
		move_object_projected_no_floor(current_object);
	else
	{
		move_object_projected(current_object);
		add_to_touchable_list(current_object);
		add_to_rider_list(current_object);
	}
	if (current_object->handle_rod_handle.start_angle == ROD_RAISED_ANGLE || rod->handle_rod.angle != 0u)
	{
		rod_angle = rod->handle_rod.angle;
		distance = current_object->handle_rod_handle.index * HANDLE_SPACING;
		offset_x = sine_table[rod_angle] * 4u * distance;
		offset_z = cosine_table[rod_angle] * 4u * distance;
		current_object->speed_x = offset_x;
		current_object->speed_y = -(offset_x >> 1);
		current_object->speed_z = offset_z;
	}
	else
	{
		current_object->speed_x = 0;
		current_object->speed_y = 0;
		current_object->speed_z = FIXED(1) * (current_object->handle_rod_handle.index * HANDLE_SPACING);
	}
	current_object->projected_x = rod->projected_x;
	current_object->projected_y = rod->projected_y;
	current_object->z = rod->z;
	current_object->floor_z = rod->floor_z;
	if (current_object->screen_x <= 325 && current_object->screen_y >= 0)
	{
		queue_sprite_at_depth(current_object, current_object->handle_rod_handle.index * 4u + rod->handle_rod.draw_depth);
		if (rod->drops_players == 0u)
		{
			shadow = current_object->child;
			place_sprite_at_current_floor(shadow);
			queue_sprite(shadow);
		}
	}
}

/* A post of the rod: the near one with its arm, or the far one when fallen is already set. */
void handle_rod_post_init(void)
{
	struct object *arm = NULL;

	unproject_object(current_object);
	add_to_rider_list(current_object);
	current_object->sprite_frame = PICTURE_STAGE_09_HANDLE_ROD_POSTS;
	if (current_object->handle_rod_handle.fallen != 0u)
		current_object->sprite_frame = PICTURE_STAGE_09_HANDLE_ROD_POSTS_2;
	current_object->sprite_palette = PALETTE_ROD_POSTS;
	current_object->handler = handle_rod_post_update;
	if (current_object->handle_rod_handle.fallen == 0u)
	{
		game->spawn_count = 1u;
		/* bug kept: with no piece free, the post itself takes the arm's picture */
		arm = object_or_held(add_pieces_to_current_object(), current_object);
		arm->sprite_frame = PICTURE_STAGE_09_HANDLE_ROD_POSTS_1;
		arm->sprite_palette = current_object->sprite_palette;
	}
}

/* A post falls once it has no floor under it. The near post's arm is drawn over it. */
void handle_rod_post_update(void)
{
	struct object *arm = NULL;

	unproject_object(current_object);
	if ((current_object->flags & FLAG_ON_PLATFORM) == 0u && current_object->floor_z_int >= PIT_FLOOR_Z)
	{
		current_object->handle_rod_handle.fallen = 1u;
		current_object->handler = handle_rod_post_fall;
	}
	add_to_rider_list(current_object);
	if (current_object->handle_rod_handle.fallen == 0u)
	{
		queue_sprite(current_object);
		arm = current_object->child;
		place_sprite_near_current(arm, 19, -42);
		queue_sprite_on_top(arm);
	}
	else
		queue_sprite_at_depth(current_object, current_object->parent->handle_rod.draw_depth);
}

/* The post falls to its floor until it leaves the screen. */
void handle_rod_post_fall(void)
{
	move_object_projected(current_object);
	if (!delete_if_off_screen())
	{
		fall_to_floor(current_object);
		queue_sprite_at_floor(current_object);
	}
}

/* A spear trap facing plus x. */
void spear_trap_init_facing_plus_x(void)
{
	current_object->direction = DIRECTION_PLUS_X;
	spear_trap_init();
}

/* A spear trap facing minus x. */
void spear_trap_init_facing_minus_x(void)
{
	current_object->direction = DIRECTION_MINUS_X;
	spear_trap_init();
}

/* The spear trap: two spears with the clip entries that cut them off at the floor line, then the sockets and
   the rims. */
void spear_trap_init(void)
{
	struct object *front_spear = NULL, *front_cut = NULL, *front_uncut = NULL, *back_spear = NULL, *back_cut = NULL;
	struct object *socket = NULL, *second_socket = NULL, *back_rim = NULL, *front_rim = NULL;

	current_object->sprite_flags = VIDEO_SPRITE_CLIP_INSIDE;
	current_object->clip_bottom = CLIP_EDGE_OPEN;
	current_object->clip_left = 0u;
	current_object->clip_right = CLIP_EDGE_OPEN;
	current_object->flags |= FLAG_BOX;
	current_object->hitbox_size_x = 24u;
	current_object->hitbox_size_y = 24u;
	current_object->hitbox_offset_x = -4;
	current_object->hitbox_offset_y = -19;
	current_object->hitbox_height = 256u;
	current_object->spear_trap.phase_timer = current_object->spear_first_wait;
	current_object->spear_trap.spear_z = current_object->z;
	current_object->handler = spear_trap_wait;
	front_spear = current_object->child;
	front_spear->sprite_frame = PICTURE_STAGE_09_SPEAR_TRAP_SPEAR;
	front_spear->sprite_palette = PALETTE_SPEARS;
	front_spear->sprite_flags = 0u;
	front_cut = front_spear->child;
	front_cut->sprite_flags = VIDEO_SPRITE_CLIP_INSIDE;
	front_cut->clip_left = 0u;
	front_cut->clip_right = CLIP_EDGE_OPEN;
	front_uncut = front_cut->child;
	front_uncut->sprite_flags = VIDEO_SPRITE_CLIP_INSIDE;
	front_uncut->clip_bottom = CLIP_EDGE_OPEN;
	front_uncut->clip_left = 0u;
	front_uncut->clip_right = CLIP_EDGE_OPEN;
	back_spear = front_uncut->child;
	back_spear->sprite_frame = PICTURE_STAGE_09_SPEAR_TRAP_SPEAR;
	back_spear->sprite_palette = PALETTE_SPEARS_BEHIND;
	back_spear->sprite_flags = 0u;
	back_cut = back_spear->child;
	back_cut->sprite_flags = VIDEO_SPRITE_CLIP_INSIDE;
	back_cut->clip_left = 0u;
	back_cut->clip_right = CLIP_EDGE_OPEN;
	socket = back_cut->child;
	socket->sprite_frame = PICTURE_STAGE_09_SPEAR_TRAP_SOCKET_1;
	socket->sprite_palette = PALETTE_SPEAR_SOCKET;
	second_socket = socket->child;
	second_socket->sprite_frame = PICTURE_STAGE_09_SPEAR_TRAP_SOCKET;
	second_socket->sprite_palette = PALETTE_SPEAR_SOCKET;
	back_rim = second_socket->child;
	back_rim->sprite_frame = PICTURE_STAGE_09_SPEAR_TRAP_RIM_BACK;
	back_rim->sprite_palette = PALETTE_SPEAR_RIM;
	front_rim = back_rim->child;
	front_rim->sprite_frame = PICTURE_STAGE_09_SPEAR_TRAP_RIM_FRONT;
	front_rim->sprite_palette = PALETTE_SPEAR_RIM;
}

/* The spears rest, out of reach, until phase_timer runs out; then they rise. */
void spear_trap_wait(void)
{
	current_object->health = HEALTH_UNBREAKABLE;
	if (delete_if_off_screen())
		return;
	if (current_object->spear_trap.phase_timer-- != 0u)
	{
		spear_trap_draw();
		return;
	}
	current_object->spear_trap.phase_timer = 12;
	current_object->kind = CONTACT_CRAWLER;
	current_object->handler = spear_trap_rise;
	spear_trap_rise();
}

/* The spears shoot up, hurting what they touch; then they stay up, solid. */
void spear_trap_rise(void)
{
	current_object->speed_z -= SPEAR_RISE_ACCEL;
	if (current_object->spear_trap.phase_timer-- != 0u)
	{
		spear_trap_draw_touchable();
		return;
	}
	play_sound(SOUND_SPEARS);
	current_object->speed_z = 0;
	current_object->spear_trap.phase_timer = 60;
	current_object->kind = CONTACT_SOLID_STURDY;
	current_object->handler = spear_trap_stay_up;
	spear_trap_stay_up();
}

/* The spears stay up for phase_timer frames, then fall back. */
void spear_trap_stay_up(void)
{
	if (current_object->spear_trap.phase_timer-- != 0u)
	{
		spear_trap_draw_touchable();
		return;
	}
	current_object->handler = spear_trap_retract;
	spear_trap_retract();
}

/* The spears fall back to the floor, then wait again. */
void spear_trap_retract(void)
{
	current_object->z = current_object->spear_trap.spear_z;
	if (fall_to_floor(current_object) == 0)
	{
		current_object->spear_trap.phase_timer = current_object->spear_rest_frames;
		current_object->handler = spear_trap_wait;
	}
	spear_trap_draw_touchable();
}

/* The spears drawn and touchable. */
void spear_trap_draw_touchable(void)
{
	add_to_touchable_list(current_object);
	spear_trap_draw();
}

/* A piece of the spear trap goes under the trap's screen x, at screen_y. */
static void place_under_trap(struct object *piece, uint16_t screen_y)
{
	piece->screen_x = current_object->screen_x;
	piece->screen_y = screen_y;
}

/* Draws the spear trap's pieces by the floor's screen y, the clip entries cutting the spears at the floor
   line. The spears' height is kept in spear_z, apart from z. */
void spear_trap_draw(void)
{
	uint16_t floor_y = 0;
	struct object *front_spear = NULL, *front_cut = NULL, *front_uncut = NULL, *back_spear = NULL, *back_cut = NULL;
	struct object *socket = NULL, *second_socket = NULL, *back_rim = NULL, *front_rim = NULL;

	current_object->z = current_object->spear_trap.spear_z;
	move_object_projected(current_object);
	floor_y = current_floor_screen_y(current_object);
	queue_sprite_at_depth(current_object, floor_y);
	front_spear = current_object->child;
	place_sprite_near_current(front_spear, 0u, SPEAR_BELOW_TRAP);
	queue_sprite_at_depth(front_spear, floor_y);
	front_cut = front_spear->child;
	front_cut->clip_bottom = floor_y - 5u;
	queue_sprite_at_depth(front_cut, floor_y);
	front_uncut = front_cut->child;
	queue_sprite_in_bucket(front_uncut, BUCKET_BACK);
	back_spear = front_uncut->child;
	place_sprite_near_current(back_spear, 0u, SPEAR_BELOW_TRAP);
	queue_sprite_in_bucket(back_spear, BUCKET_BACK);
	back_cut = back_spear->child;
	back_cut->clip_bottom = floor_y + SPEAR_SOCKET_BELOW_FLOOR;
	queue_sprite_in_bucket(back_cut, BUCKET_BACK);
	socket = back_cut->child;
	place_under_trap(socket, floor_y + SPEAR_SOCKET_BELOW_FLOOR);
	queue_sprite_in_bucket(socket, BUCKET_BACK - 1);
	second_socket = socket->child;
	place_under_trap(second_socket, floor_y + SPEAR_SOCKET_BELOW_FLOOR);
	queue_sprite_in_bucket(second_socket, BUCKET_BACK);
	back_rim = second_socket->child;
	place_under_trap(back_rim, floor_y);
	queue_sprite_at_depth(back_rim, back_rim->screen_y - SPEAR_RIM_DEPTH);
	front_rim = back_rim->child;
	place_under_trap(front_rim, floor_y);
	queue_sprite_at_depth(front_rim, front_rim->screen_y - SPEAR_RIM_DEPTH);
	current_object->spear_trap.spear_z = current_object->z;
	current_object->z = current_object->floor_z;
}

/* The ice cube launcher: solid, stepping through its frames. */
void ice_launcher_init(void)
{
	current_object->sprite_frame = PICTURE_STAGE_09_ICE_LAUNCHER_LAUNCH;
	current_object->sprite_palette = PALETTE_ICE_LAUNCHER;
	current_object->ice_launcher.last_step = ICE_LAUNCHER_LAST_STEP;
	current_object->sprite_flags = SPRITE_FROM_RIGHT | SPRITE_FROM_TOP;
	current_object->flags |= FLAG_BOX;
	current_object->hitbox_height = 40u;
	current_object->kind = CONTACT_SOLID;
	current_object->handler = ice_launcher_update;
}

/* The ice cube and its shadow. */
static void ice_launcher_launch(void)
{
	struct object *cube = NULL, *shadow = NULL;

	game->spawn_count = 2u;
	cube = spawn_object_with_pieces(NULL);
	if (cube == NULL)
		return;
	current_object->ice_launcher.step_timer += 3u;
	copy_position_to(cube);
	cube->projected_x -= 43u;
	cube->projected_y_int += 79u;
	cube->sprite_frame = PICTURE_STAGE_09_ICE_LAUNCHER_ICE_CUBE;
	cube->sprite_palette = current_object->sprite_palette;
	cube->flags |= FLAG_BOX;
	cube->hitbox_size_x = 34u;
	cube->hitbox_size_y = 66u;
	cube->hitbox_offset_x = -11;
	cube->hitbox_offset_y = -60;
	cube->hitbox_height = 40u;
	cube->kind = CONTACT_MOVING_BOX;
	cube->handler = ice_cube_slide;
	cube->speed = ice_cube_speeds[current_object->cube_speed_index];
	shadow = cube->child;
	shadow->sprite_frame = PICTURE_STAGE_09_ICE_LAUNCHER_ICE_CUBE;
	shadow->sprite_palette = PALETTE_ICE_CUBE_SHADOW;
}

/* Steps through the launcher's frames, each with its hitbox, and launches an ice cube on one of them. Goes
   once scroll_position reaches its end position. */
void ice_launcher_update(void)
{
	uint32_t frame = 0;
	const struct hitbox_offset_pair *offset = NULL;
	const struct hitbox_size_pair *size = NULL;

	unproject_object(current_object);
	if (current_object->end_position <= game->scroll_position)
	{
		delete_object_and_children();
		return;
	}
	if (current_object->ice_launcher.step_timer-- == 0u)
	{
		current_object->ice_launcher.step++;
		if (current_object->ice_launcher.last_step < current_object->ice_launcher.step)
		{
			current_object->ice_launcher.step = 0;
			current_object->sprite_frame = PICTURE_STAGE_09_ICE_LAUNCHER_LAUNCH;
			current_object->ice_launcher.step_timer = 0u;
		}
		else
		{
			frame = ice_launcher_frames[current_object->ice_launcher.step];
			current_object->sprite_frame = ice_launcher_sprites[frame];
			size = &ice_launcher_hitbox_sizes[frame];
			current_object->hitbox_size_x = size->size_x;
			current_object->hitbox_size_y = size->size_y;
			offset = ice_launcher_hitbox_offsets + frame;
			current_object->hitbox_offset_x = offset->x;
			current_object->hitbox_offset_y = offset->y;
			current_object->ice_launcher.step_timer = ice_launcher_frame_durations[current_object->step_duration_index];
			if (current_object->ice_launcher.step == ICE_LAUNCHER_THROW_STEP)
				ice_launcher_launch();
		}
	}
	add_to_touchable_list(current_object);
	queue_sprite_at_depth(current_object, current_object->screen_y + 48u);
}

/* The launched ice cube slides over the floor, hitting what is in its way, until it leaves the screen. */
void ice_cube_slide(void)
{
	struct object *shadow = NULL;

	current_object->health = HEALTH_UNBREAKABLE;
	move_object_projected(current_object);
	fall_to_floor(current_object);
	if (!delete_if_off_screen())
	{
		direction_to_speed(current_object->speed, ICE_CUBE_HEADING, &current_object->speed_x, &current_object->speed_y);
		queue_sprite_at_depth(current_object, current_object->screen_y - 16u);
		shadow = current_object->child;
		place_sprite_near_current(shadow, 0u, 30u);
		queue_sprite_in_bucket(shadow, BUCKET_BACK);
		add_to_hitter_list(current_object);
	}
}

/* The handler of the objects that do nothing. */
void inert_object_update(void)
{
}

/* The padded wall and the four pads along it, each on its own; all go at its end position. */
void padded_wall_init(void)
{
	uint32_t i = 0;
	struct object *pad = NULL, *next = NULL;

	game->spawn_count = 4u;
	if (!spawn_objects(&pad))
		return;
	current_object->sprite_frame = PICTURE_STAGE_09_PADDED_WALL_WALL;
	current_object->sprite_palette = PALETTE_PADDED_WALL;
	current_object->handler = padded_wall_update;
	current_object->sprite_flags = SPRITE_ANCHOR_HANGING;
	for (i = 0; i < 4; i++)
	{
		copy_position_to(pad);
		pad->direction = DIRECTION_MINUS_X;
		pad->projected_x += 7u + (i + 1u) * 38u;
		pad->projected_y_int += (i + 1u) * 19u - 10u;
		pad->sprite_frame = PICTURE_STAGE_09_PADDED_WALL_PAD;
		pad->sprite_palette = PALETTE_WALL_PAD;
		pad->wall_end_position = current_object->wall_end_position;
		pad->sprite_flags = SPRITE_FROM_RIGHT | SPRITE_FROM_TOP;
		pad->flags |= FLAG_BOX;
		pad->hitbox_size_x = 23u;
		pad->hitbox_size_y = 53u;
		pad->hitbox_offset_x = -110;
		pad->hitbox_offset_y = 21;
		pad->hitbox_height = 32u;
		pad->kind = CONTACT_PADDED_WALL;
		pad->handler = wall_pad_update;
		next = pad->child;
		pad->child = NULL;
		pad = next;
	}
}

/* The wall is drawn until scroll_position passes its end position. */
void padded_wall_update(void)
{
	unproject_object(current_object);
	if (game->scroll_position <= current_object->wall_end_position)
	{
		queue_sprite(current_object);
		return;
	}
	delete_object_and_children();
}

/* A pad of the padded wall: once touched it gives, playing its frames once. */
void wall_pad_update(void)
{
	uint32_t step = 0;

	unproject_object(current_object);
	if (current_object->wall_end_position < game->scroll_position)
	{
		delete_object_and_children();
		return;
	}
	if (current_object->wall_pad.frame_step != 0u || (current_object->flags & FLAG_TOUCHED) != 0u)
	{
		if (current_object->wall_pad.frame_timer-- == 0u)
		{
			current_object->wall_pad.frame_step++;
			current_object->wall_pad.frame_step %= 11;
			step = current_object->wall_pad.frame_step;
			current_object->sprite_frame = wall_pad_sprites[wall_pad_frames[step]];
			current_object->wall_pad.frame_timer = wall_pad_frame_durations[step];
		}
	}
	queue_sprite(current_object);
	add_to_touchable_list(current_object);
}

/* The snow mound: solid and ridden, with the two pieces of its burst and its reflection on the ice. */
void snow_mound_init(void)
{
	struct object *second_piece = NULL, *third_piece = NULL, *reflection = NULL;

	current_object->projected_y_int += 32u;
	add_to_rider_list(current_object);
	current_object->sprite_flags = 0u;
	current_object->sprite_frame = PICTURE_STAGE_09_SNOW_MOUND_MOUND;
	current_object->sprite_palette = PALETTE_SNOW_MOUND;
	current_object->flags |= FLAG_BOX;
	current_object->hitbox_size_x = 34u;
	current_object->hitbox_size_y = 33u;
	current_object->hitbox_offset_x = -33;
	current_object->hitbox_offset_y = 3;
	current_object->hitbox_height = 32u;
	current_object->kind = CONTACT_SOLID;
	current_object->snow_mound.third_piece_frame = SNOW_THIRD_PIECE_FRAME;
	current_object->handler = snow_mound_update;
	second_piece = current_object->child;
	second_piece->sprite_flags = 0u;
	second_piece->sprite_palette = PALETTE_SNOW_MOUND;
	third_piece = second_piece->child;
	third_piece->sprite_flags = SPRITE_FLIP_X;
	third_piece->sprite_palette = PALETTE_SNOW_MOUND;
	reflection = third_piece->child;
	reflection->sprite_flags = SPRITE_FLIP_Y;
	reflection->sprite_palette = PALETTE_SNOW_REFLECTION;
}

/* At the first touch the mound bursts, giving out its rings first. */
void snow_mound_update(void)
{
	move_object_projected(current_object);
	fall_to_floor(current_object);
	if (delete_if_off_screen())
		return;
	if (current_object->snow_mound.bursting == 0u)
	{
		if ((current_object->flags & FLAG_TOUCHED) == 0u)
		{
			snow_mound_draw();
			return;
		}
		current_object->snow_mound.bursting = 1u;
		if (current_object->snow_mound_ring_count != 0u)
		{
			game->released_ring_flip = 0u;
			game->rings_to_release = current_object->snow_mound_ring_count;
			game->released_ring_angle = current_object->snow_mound_ring_angle;
			game->released_rings_random = current_object->random_scatter;
			drop_rings();
		}
	}
	snow_mound_burst();
}

/* The mound and its pieces step through the burst's frames at their own pace, then go. */
void snow_mound_burst(void)
{
	uint32_t frame = 0;
	struct object *second_piece = NULL, *third_piece = NULL;

	current_object->snow_mound.frame_count++;
	current_object->snow_mound.third_piece_count++;
	if (current_object->snow_mound.frame_count <= 1)
	{
		snow_mound_draw();
		return;
	}
	if (current_object->snow_mound.burst_frame <= SNOW_BURST_LAST)
	{
		frame = current_object->snow_mound.burst_frame;
		current_object->sprite_frame = snow_mound_burst_frames[frame];
		current_object->snow_mound.frame_count = 0;
		current_object->snow_mound.burst_frame++;
		frame += 2u;
		if (frame <= SNOW_BURST_LAST)
		{
			second_piece = current_object->child;
			second_piece->sprite_frame = snow_mound_burst_frames[frame];
			if (current_object->snow_mound.third_piece_count > 2)
			{
				third_piece = current_object->child->child;
				current_object->snow_mound.third_piece_count = 0;
				current_object->snow_mound.third_piece_frame++;
				third_piece->sprite_frame = snow_mound_burst_frames[current_object->snow_mound.third_piece_frame];
			}
		}
		snow_mound_draw();
		return;
	}
	current_object->snow_mound.frame_count = 0;
	current_object->snow_mound.third_piece_count = 0;
	current_object->snow_mound.burst_frame = 0;
	current_object->snow_mound.bursting = 0u;
	current_object->snow_mound.third_piece_frame = SNOW_THIRD_PIECE_FRAME;
	current_object->sprite_frame = snow_mound_burst_frames[0];
	delete_object_and_children();
}

/* The whole mound with its reflection below, or the pieces of the burst with the second one's reflection. */
void snow_mound_draw(void)
{
	struct object *second_piece = NULL, *third_piece = NULL, *reflection = NULL;

	queue_sprite_at_depth(current_object, current_object->screen_y + 18u);
	if (current_object->snow_mound.burst_frame == 0)
	{
		add_to_touchable_list(current_object);
		add_to_rider_list(current_object);
		reflection = current_object->child->child->child;
		reflection->sprite_frame = current_object->sprite_frame;
		place_sprite_near_current(reflection, 0u, SNOW_REFLECTION_BELOW);
		queue_sprite_in_bucket(reflection, BUCKET_BACK);
		return;
	}
	second_piece = current_object->child;
	place_sprite_near_current(second_piece, 0u, 0u);
	queue_sprite_at_depth(second_piece, second_piece->screen_y + 17u);
	third_piece = current_object->child->child;
	place_sprite_near_current(third_piece, 0u, -22);
	queue_sprite(third_piece);
	reflection = second_piece->child->child;
	reflection->sprite_frame = second_piece->sprite_frame;
	place_sprite_near_current(reflection, 0u, SNOW_REFLECTION_BELOW);
	queue_sprite_in_bucket(reflection, BUCKET_BACK);
}

/* ice_block.state; an ..._AGAIN state, here and below, does what the start does */
enum { ICE_BLOCK_START, ICE_BLOCK_STILL, ICE_BLOCK_SLIDING, ICE_BLOCK_START_AGAIN };

/* Once enough objects are free, lays a row of ice blocks along y, then goes. */
void ice_block_row_start(void)
{
	struct object *block = NULL;

	current_object->ice_block_row.blocks_left = 14;
	current_object->handler = ice_block_row_start;
	if (game->free_object_count < current_object->ice_block_row.blocks_left)
		return;
	for (; current_object->ice_block_row.blocks_left > 0; current_object->ice_block_row.blocks_left--)
	{
		block = object_or_held(allocate_object(), block);
		block->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_FROM_LEFT;
		block->sprite_frame = PICTURE_STAGE_09_ICE_BLOCK_BLOCK;
		block->sprite_palette = PALETTE_ICE_BLOCK;
		block->handler = ice_block_update;
		block->flags = FLAG_BOX;
		block->hitbox_size_x = 32u;
		block->hitbox_size_y = 92u;
		block->hitbox_height = 80u;
		block->sprite_offset_x = 0;
		block->sprite_offset_y = 0;
		block->hitbox_offset_x = 0;
		block->hitbox_offset_y = 0;
		block->kind = CONTACT_SOLID_STURDY;
		block->speed_z = 0;
		block->ice_block.state = ICE_BLOCK_START;
		block->x = -FIXED(690);
		block->y = current_object->y;
		block->z = FIXED(120);
		current_object->y_int -= 92u;
	}
	delete_current_object();
}

/* An ice block rests until touched, then slides towards minus x (at the speed of what pushed it, when that
   is no player) and falls off the end. */
void ice_block_update(void)
{
	uint32_t push_speed = 0;
	struct object *pusher = NULL;

	switch (current_object->ice_block.state)
	{
	case ICE_BLOCK_START:
	case ICE_BLOCK_START_AGAIN:
		current_object->ice_block.state++;
		project_object(current_object);
		return;
	case ICE_BLOCK_STILL:
		if (check_left_screen_margin(current_object, 80u))
		{
			delete_current_object();
			return;
		}
		if ((current_object->flags & FLAG_TOUCHED) != 0u)
		{
			current_object->ice_block.state++;
			pusher = object_or_first(current_object->touched_by);
			push_speed = FIXED(1);
			/* the players' kinds are the characters, the lowest ones */
			if (pusher->kind > CHARACTER_MIGHTY)
				push_speed = (pusher->speed & SPEED_PART_OF_PIXEL) * 256;
			current_object->speed_x = push_speed;
		}
		add_to_touchable_list(current_object);
		update_screen_position(current_object);
		queue_sprite_at_depth(current_object, current_object->screen_y + ICE_BLOCK_DEPTH);
		return;
	case ICE_BLOCK_SLIDING:
		current_object->x -= current_object->speed_x;
		if (current_object->x_int <= ICE_ROW_END)
		{
			current_object->speed_z += GRAVITY;
			current_object->z += current_object->speed_z;
		}
		project_object(current_object);
		if (current_object->screen_y < 288)
		{
			queue_sprite_at_depth(current_object, current_object->screen_y + ICE_BLOCK_DEPTH);
			return;
		}
		delete_current_object();
		return;
	}
}

/* how far the ice platform's leader travels to each side */
#define ICE_PLATFORM_REACH 135

/* a state of the ice platform's piece */
enum { ICE_PIECE_START, ICE_PIECE_CARRIED, ICE_PIECE_FALLING, ICE_PIECE_START_AGAIN };

/* The unseen leader of the moving ice platform, from its stage record. NULL with no object free. */
struct object *spawn_ice_platform_leader(const struct ice_leader_spawn *record)
{
	struct object *leader = NULL;

	leader = allocate_object_outside_loop();
	if (leader == NULL)
		return NULL;
	game->group_leaders[record->leader & 3u] = leader;
	leader->ice_platform_leader.end_position = record->end_position;
	leader->ice_platform_leader.travel = record->x - record->reference_x;
	leader->x = FIXED(record->x);
	leader->y = FIXED(record->y);
	leader->z = FIXED(record->z);
	leader->floor_z = leader->z;
	leader->handler = ice_platform_leader_move;
	leader->speed_x = FIXED(1);
	leader->speed_y = 0;
	leader->flags = 0u;
	leader->sprite_offset_x = 0;
	leader->sprite_offset_y = 0;
	game->moving_floor_object = leader;
	return leader;
}

/* Moves the ice platform to and fro, turning back at the end of its travel. */
void ice_platform_leader_move(void)
{
	project_object(current_object);
	if (current_object->ice_platform_leader.end_position <= game->scroll_position)
	{
		delete_current_object();
		return;
	}
	current_object->x += current_object->speed_x;
	current_object->ice_platform_leader.travel += current_object->speed_x_int;
	if (current_object->ice_platform_leader.travel < -ICE_PLATFORM_REACH || current_object->ice_platform_leader.travel > ICE_PLATFORM_REACH)
	{
		current_object->ice_platform_leader.travel = 0;
		current_object->speed_x = -current_object->speed_x;
		play_sound(SOUND_EARTHQUAKE);
	}
}

/* A piece of the ice platform follows its leader and is stood on until an icicle lands on it: then it
   falls. The last piece and the falling ones are drawn at another priority. */
void ice_platform_piece_update(void)
{
	struct object *leader = NULL;

	switch (current_object->member_state)
	{
	case ICE_PIECE_START:
	case ICE_PIECE_START_AGAIN:
		current_object->member_state++;
		current_object->speed_z = 0;
		project_object(current_object);
		if (current_object->member_number == 3u)
			current_object->part_list = ice_platform_falling_piece_parts;
		return;
	default: /* every other value too, so the one after ICE_PIECE_START_AGAIN is carried */
	case ICE_PIECE_CARRIED:
		if (check_left_screen_margin(current_object, 96u))
		{
			delete_current_object();
			return;
		}
		if (current_object->icicle_landed)
		{
			current_object->member_state++;
			current_object->part_list = ice_platform_falling_piece_parts;
		}
		leader = current_object->parent;
		current_object->x = leader->x;
		current_object->y = leader->y;
		current_object->x_int -= current_object->member_number * ICE_PIECE_LENGTH;
		add_to_platform_list(current_object);
		project_object(current_object);
		current_object->draw_depth = current_object->screen_y + current_object->group_member.depth_offset - current_object->sprite_offset_y;
		queue_sprite_at_depth(current_object, current_object->draw_depth);
		return;
	case ICE_PIECE_FALLING:
		if (!is_off_screen(current_object))
		{
			current_object->speed_z += GRAVITY;
			current_object->z += current_object->speed_z;
			update_screen_position(current_object);
			queue_sprite_at_depth(current_object, current_object->draw_depth);
			return;
		}
		delete_current_object();
		return;
	}
}

/* ice_floor_block.state */
enum { ICE_FLOOR_START, ICE_FLOOR_STILL, ICE_FLOOR_SHAKING, ICE_FLOOR_FALLING, ICE_FLOOR_START_AGAIN };

/* Once enough objects are free, lays a floor of ice cubes, 5 rows of 7, on its floor block. */
void ice_floor_start(void)
{
	uint32_t column = 0, row = 0;
	const struct floor_block *floor = NULL;
	struct object *cube = NULL;

	if (game->free_object_count < 9)
		return;
	game->ice_row_start_x = current_object->x;
	game->ice_cube_floor_block = ice_floors[current_object->sprite_frame].floor_block;
	for (row = 0; row < 5; row++)
	{
		for (column = 0; column < 7; column++)
		{
			cube = object_or_held(allocate_object(), cube);
			cube->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_HANGING;
			cube->sprite_frame = PICTURE_STAGE_09_ICE_FLOOR_CUBE;
			cube->sprite_palette = PALETTE_ICE_FLOOR;
			cube->handler = ice_floor_block_update;
			cube->flags = 0u;
			cube->hitbox_size_x = 48u;
			cube->hitbox_size_y = 48u;
			cube->hitbox_height = 48u;
			cube->sprite_offset_x = 2;
			cube->sprite_offset_y = -16;
			cube->hitbox_offset_x = 0;
			cube->hitbox_offset_y = 0;
			cube->speed_z = 0;
			cube->ice_floor_block.state = ICE_FLOOR_START;
			cube->floor_block = game->ice_cube_floor_block;
			if (column == 0u)
				cube->sprite_palette |= PALETTE_GROUP_1;
			cube->x = current_object->x;
			cube->y = current_object->y;
			current_object->x_int += ICE_FLOOR_CUBE_SPACING;
			floor = floor_block_numbered(cube->floor_block);
			cube->floor_z = FIXED(floor->height);
			cube->z = cube->floor_z;
		}
		current_object->y_int += ICE_FLOOR_CUBE_SPACING;
		current_object->x = game->ice_row_start_x;
	}
	delete_current_object();
}

/* The screen y of the floor under an object. */
static int32_t floor_screen_y(const struct object *object)
{
	return ((object->projected_y + object->floor_z) >> 16) - game->view_y;
}

/* A cube of the floor that still stands: stood on, at its screen y. */
static void ice_floor_block_draw(void)
{
	add_to_platform_list(current_object);
	update_screen_position(current_object);
	current_object->draw_depth = current_object->screen_y;
	queue_sprite_at_depth(current_object, current_object->draw_depth);
}

/* A cube of the ice floor holds until a player stands on it, shakes (much longer for an invulnerable one)
   and then falls. */
void ice_floor_block_update(void)
{
	struct object *rider = NULL;

	switch (current_object->ice_floor_block.state)
	{
	case ICE_FLOOR_START:
	case ICE_FLOOR_START_AGAIN:
		current_object->ice_floor_block.state++;
		project_object(current_object);
		return;
	case ICE_FLOOR_STILL:
		if (check_left_screen(current_object))
		{
			delete_current_object();
			return;
		}
		if ((current_object->flags & FLAG_ON_PLATFORM) != 0u)
		{
			rider = current_object->platform;
			/* the players' kinds are the characters, the lowest ones */
			if (rider->kind <= CHARACTER_MIGHTY)
			{
				current_object->ice_floor_block.state++;
				current_object->ice_floor_block.shake_offset = 1;
				current_object->ice_floor_block.shake_timer = 0u;
				current_object->ice_floor_block.shake_duration = 30;
				play_sound(SOUND_ICE_SHAKE);
				if (game->players[rider->player].invulnerable_timer > 0)
					current_object->ice_floor_block.shake_duration = 300;
			}
		}
		ice_floor_block_draw();
		return;
	case ICE_FLOOR_SHAKING:
		if (current_object->ice_floor_block.shake_duration-- <= 1)
		{
			current_object->ice_floor_block.state++;
			current_object->sprite_palette |= PALETTE_GROUP_1;
			play_sound(SOUND_ICE_FALL);
		}
		if (current_object->ice_floor_block.shake_timer-- <= 1)
		{
			current_object->ice_floor_block.shake_timer = 2u;
			current_object->z_int += current_object->ice_floor_block.shake_offset;
			current_object->ice_floor_block.shake_offset = -current_object->ice_floor_block.shake_offset;
		}
		ice_floor_block_draw();
		return;
	case ICE_FLOOR_FALLING:
		if (is_off_screen(current_object))
		{
			delete_current_object();
			return;
		}
		current_object->speed_z += GRAVITY;
		current_object->z += current_object->speed_z;
		update_screen_position(current_object);
		current_object->draw_depth = floor_screen_y(current_object) + current_object->sprite_offset_y;
		queue_sprite_at_depth(current_object, current_object->draw_depth);
		return;
	}
}

/* a dropper's way (and its icicles') is its direction in quarter turns (enum quarter); a full turn moves as
   QUARTER_Y_UP */

/* one more quarter than a full turn: an icicle placed so is offset as one going along y */
#define QUARTER_PAST_FULL_TURN (QUARTER_FULL_TURN + 1)

/* icicle.state */
enum
{
	ICICLE_START,
	ICICLE_FALLING,
	ICICLE_STABBING,
	ICICLE_SINKING,
	ICICLE_AIM,
	ICICLE_DROPPING,
	ICICLE_WITH_PIECE,
	ICICLE_SINKING_LINED_UP,
	ICICLE_START_AGAIN,
};

/* marks a dropper, an icicle and its cracks keep in their own flags */
#define ROW_LINED_UP 0x1u
#define CRACKS_STARTED 0x1u

/* Waits until the dropper before it is done, then takes its place, direction and path from
   icicle_dropper_records. */
void icicle_dropper_start(void)
{
	const struct icicle_dropper_record *dropper_record = NULL;

	if (!game->icicle_dropper_ready)
		return;
	game->icicle_dropper_ready = false;
	dropper_record = icicle_dropper_records[current_object->sprite_frame];
	current_object->x = FIXED(dropper_record->x);
	current_object->y = FIXED(dropper_record->y);
	current_object->z = FIXED(dropper_record->z);
	current_object->floor_z = current_object->z;
	current_object->direction = dropper_record->direction;
	current_object->icicle_dropper.record_flags = dropper_record->flags;
	current_object->icicle_dropper.path = dropper_record->path;
	current_object->handler = icicle_dropper_move;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 0;
	current_object->chaser.holding_back = false;
	current_object->icicle_dropper.platform_offset = 0;
	current_object->icicle_dropper.travel = 384;
	current_object->chaser.wait_timer = 1;
	current_object->flags = 0u;
	game->group_leaders[DROPPER_LEADER] = current_object;
}

/* The path is over: the next dropper may start. The last dropper goes on to the stage's goal. */
static void icicle_dropper_end_path(void)
{
	game->icicle_dropper_ready = true;
	if (current_object->icicle_dropper.last_dropper != 0u)
	{
		current_object->icicle_dropper.finish_timer = FINISH_WAIT;
		current_object->handler = icicle_dropper_finish;
		icicle_dropper_finish();
		return;
	}
	delete_current_object();
}

/* The coordinate where the leg of the path it is on ends: it comes with the step loaded last. */
static int16_t leg_end(void)
{
	return current_object->icicle_dropper.path[-1].end_coordinate;
}

/* The unseen chaser that drops rows of icicles: holds back after a player's mishap, and takes the next step
   of its path once the scroll or its own place reaches it. */
void icicle_dropper_move(void)
{
	uint32_t quarter = 0;
	const bool goes_minus = current_object->direction < DIRECTION_PLUS_X || current_object->direction > DIRECTION_PLUS_Y;
	const struct icicle_dropper_step *path = NULL;

	if (!chaser_reads_path(FLAG_CHASE_STARTED, goes_minus ? 352 : -32) || current_object->chaser.wait_timer-- > 1)
	{
		icicle_dropper_move_step();
		return;
	}
	current_object->chaser.wait_timer = 0;
	path = current_object->icicle_dropper.path;
	if (current_object->icicle_dropper.rides_platform)
	{
		if (current_object->icicle_dropper.platform_offset_int < leg_end())
			icicle_dropper_check_scroll_position(path);
		else
			icicle_dropper_end_path();
		return;
	}
	quarter = current_object->direction / DIRECTION_QUARTER;
	if (quarter > QUARTER_FULL_TURN)
		return;
	/* (a full turn is taken as QUARTER_Y_UP here) */
	if (has_reached(current_object, quarter == QUARTER_FULL_TURN ? QUARTER_Y_UP : quarter, leg_end()))
		icicle_dropper_load_record(path);
	else
		icicle_dropper_check_scroll_position(path);
}

/* Takes the next step of the path once scroll_position reaches it. */
void icicle_dropper_check_scroll_position(const struct icicle_dropper_step *step)
{
	if (game->scroll_position < step->position)
		icicle_dropper_move_step();
	else
		icicle_dropper_load_record(step);
}

/* Loads a step of the path; a negative catch_up_factor ends it. */
void icicle_dropper_load_record(const struct icicle_dropper_step *step)
{
	if (step->catch_up_factor < 0)
	{
		icicle_dropper_end_path();
		return;
	}
	load_chaser_step(current_object, step->screen_threshold, step->catch_up_factor, step->base_speed, step->wait);
	current_object->icicle_dropper.path = step + 1;
	icicle_dropper_move_step();
}

/* The last dropper once every player has finished, before the goal opens. */
static bool last_dropper_after_all_finished(void)
{
	return current_object->icicle_dropper.last_dropper != 0u && game->players_finished[0] && game->players_finished[1] && game->players_finished[2] && game->goal_unlocked == 0u;
}

/* The dropper stays on its floor, or rides the ice platform, and moves unless it is holding back. */
void icicle_dropper_move_step(void)
{
	if (!current_object->icicle_dropper.rides_platform)
	{
		find_floor(current_object);
		current_object->z = current_object->floor_z;
	}
	else
	{
		current_object->x = game->moving_floor_object->x;
		current_object->x -= current_object->icicle_dropper.platform_offset;
		current_object->x_int += 45u;
	}
	project_object(current_object);
	if (current_object->chaser.holding_back
	    && (chaser_hold_over(current_object, game->no_player_in_play) || last_dropper_after_all_finished()))
	{
		release_chaser(current_object);
		icicle_dropper_catch_up_speed();
		return;
	}
	icicle_dropper_choose_speed();
}

/* base_speed once the dropper is past screen_threshold; else it stops waiting and catches up. */
void icicle_dropper_choose_speed(void)
{
	if (current_object->direction / DIRECTION_QUARTER > QUARTER_FULL_TURN)
		return;
	if (chaser_past_threshold(current_object))
	{
		icicle_dropper_move_at_speed(current_object->chaser.base_speed);
		return;
	}
	chaser_stop_waiting(current_object);
	icicle_dropper_catch_up_speed();
}

/* The catching-up speed, from the camera's speed on this slope; at least base_speed. */
void icicle_dropper_catch_up_speed(void)
{
	icicle_dropper_move_at_speed(chaser_slope_catch_up_speed(current_object));
}

/* Moves the dropper at move_speed once its wait is over, and drops a row of icicles every so far unless the
   last row lined up. */
void icicle_dropper_move_at_speed(uint16_t move_speed)
{
	int16_t row_spacing = 0;
	uint32_t quarter = 0, step = 0;

	game->chaser_speed = move_speed;
	if (current_object->chaser.wait_timer <= 0)
	{
		if (last_dropper_after_all_finished())
			game->chaser_speed = ALL_FINISHED_SPEED;
		quarter = current_object->direction / DIRECTION_QUARTER;
		if (quarter <= QUARTER_FULL_TURN)
		{
			step = game->chaser_speed;
			current_object->icicle_dropper.travel += step;
			step *= CHASER_SPEED_UNIT;
			current_object->icicle_dropper.platform_offset += step;
			if (!current_object->icicle_dropper.rides_platform)
			{
				switch (quarter)
				{
				case QUARTER_Y_DOWN:
					current_object->y -= step;
					break;
				case QUARTER_X_UP:
					current_object->x += step;
					break;
				case QUARTER_Y_UP:
				case QUARTER_FULL_TURN:
					current_object->y += step;
					break;
				case QUARTER_X_DOWN:
					current_object->x -= step;
					break;
				}
			}
		}
	}
	if ((current_object->flags & ROW_LINED_UP) != 0u)
		return;
	row_spacing = ROW_SPACING;
	if (current_object->icicle_dropper.rides_platform)
		row_spacing = ROW_SPACING_PLATFORM;
	if (row_spacing <= current_object->icicle_dropper.travel)
	{
		current_object->icicle_dropper.travel -= row_spacing;
		drop_icicle_row();
	}
}

/* The last dropper waits for its icicles to open the goal, then goes. */
void icicle_dropper_finish(void)
{
	if (game->goal_unlocked >= GOAL_ICICLES)
	{
		if (current_object->icicle_dropper.finish_timer-- <= 1)
		{
			game->goal_unlocked = GOAL_UNLOCKED;
			delete_current_object();
		}
	}
}

/* A new icicle of the row, above the dropper and icicle_row_offset across its way. */
static void icicle_place(struct object *icicle)
{
	icicle->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
	icicle->sprite_frame = PICTURE_STAGE_09_ICICLE;
	icicle->sprite_palette = PALETTE_ICICLE;
	icicle->handler = icicle_update;
	icicle->hitbox_size_x = 40u;
	icicle->hitbox_centre_x = 0;
	icicle->hitbox_centre_y = -16;
	icicle->sprite_offset_x = 0;
	icicle->sprite_offset_y = 0;
	icicle->hitbox_height = 160u;
	icicle->flags = FLAG_SENDS_ITS_WAY;
	icicle->kind = CONTACT_ICICLE;
	icicle->speed_z = 1;
	icicle->direction = current_object->direction;
	icicle->speed = 0;
	icicle->icicle.dropper_flags = current_object->icicle_dropper.record_flags;
	icicle->icicle.state = ICICLE_START;
	if (icicle->icicle.rides_platform)
		icicle->icicle.state = ICICLE_AIM;
	icicle->x = current_object->x;
	icicle->y = current_object->y;
	icicle->z = current_object->z;
	icicle->z_int -= 224u;
	icicle->floor_z = current_object->z;
	switch (current_object->direction / DIRECTION_QUARTER)
	{
	case QUARTER_Y_DOWN:
	case QUARTER_Y_UP:
	case QUARTER_FULL_TURN:
	case QUARTER_PAST_FULL_TURN:
		icicle->x_int += game->icicle_row_offset;
		break;
	case QUARTER_X_UP:
	case QUARTER_X_DOWN:
		icicle->y_int += game->icicle_row_offset;
		break;
	}
}

/* How far end is past place along the floor. */
static int16_t short_of(int16_t end, int16_t place)
{
	return end - place;
}

/* Near the end of a leg of the path an icicle lines up short of it, to make a wall there. */
static void icicle_line_up(struct object *icicle)
{
	const int16_t end_coordinate = leg_end();

	switch (current_object->direction / DIRECTION_QUARTER)
	{
	case QUARTER_Y_DOWN:
		if (short_of(end_coordinate, current_object->y_int) < -ICICLE_LINE_UP_REACH)
			return;
		icicle->y_int = end_coordinate + ICICLE_WALL_SHORT;
		break;
	case QUARTER_X_UP:
		if (short_of(end_coordinate, current_object->x_int) > ICICLE_LINE_UP_REACH)
			return;
		icicle->x_int = end_coordinate - ICICLE_WALL_SHORT;
		break;
	case QUARTER_Y_UP:
	case QUARTER_FULL_TURN:
		if (short_of(end_coordinate, current_object->y_int) > ICICLE_LINE_UP_REACH)
			return;
		icicle->y_int = end_coordinate - ICICLE_WALL_SHORT;
		break;
	case QUARTER_X_DOWN:
		if (short_of(end_coordinate, current_object->x_int) < -ICICLE_LINE_UP_REACH)
			return;
		icicle->x_int = end_coordinate + ICICLE_WALL_SHORT;
		break;
	default:
		return;
	}
	icicle->flags |= ROW_LINED_UP;
	current_object->flags |= ROW_LINED_UP;
	icicle->icicle.line_coordinate = end_coordinate;
}

/* The shadow that follows an icicle on the floor. */
static void icicle_add_shadow(struct object *icicle)
{
	struct object *shadow = allocate_object();

	shadow->sprite_flags = 0u;
	shadow->sprite_palette = PALETTE_ICICLE_SHADOW;
	shadow->sprite_frame = PICTURE_EFFECTS_SHADOW_OVALS_2;
	shadow->sprite_scale = 1;
	shadow->handler = icicle_shadow_follow;
	shadow->sprite_offset_x = 0;
	shadow->sprite_offset_y = 0;
	shadow->flags = 0u;
	shadow->speed_z = 0;
	shadow->icicle_shadow.blink_timer = 0;
	shadow->parent = icicle;
	shadow->x = icicle->x;
	shadow->y = icicle->y;
	shadow->z = current_object->z;
	shadow->floor_z = current_object->z;
	/* bug kept: the palette goes to the dropper, not to the shadow */
	if (current_object->icicle_dropper.rides_platform)
		current_object->sprite_palette = PALETTE_SHADOW_PLAIN;
}

/* Drops a row of three icicles, each with its shadow, after a short random wait. */
void drop_icicle_row(void)
{
	uint32_t i = 0;
	struct object *icicle = NULL;

	game->icicle_row_offset = 32u;
	for (i = 0; i < 3; i++)
	{
		if (game->free_object_count == 0)
			break;
		icicle = allocate_object();
		icicle_place(icicle);
		game->icicle_row_offset += 72u;
		if (!icicle->icicle.rides_platform)
			icicle_line_up(icicle);
		icicle->icicle.timer = (next_random() & ICICLE_WAIT_SPREAD) + 60;
		if (game->free_object_count == 0)
			break;
		icicle_add_shadow(icicle);
	}
}

/* How far under its floor an object is. */
static int16_t depth_under_floor(const struct object *object)
{
	return object->z_int - object->floor_z_int;
}

/* The stabbed icicle, heard while on screen, touchable and drawn at its floor. */
static void icicle_draw_stabbed(void)
{
	if (current_object->screen_x >= -8 && current_object->screen_x < SCREEN_WIDTH + 8)
		play_sound(SOUND_STAB);
	update_screen_position(current_object);
	add_to_touchable_list(current_object);
	current_object->draw_depth = floor_screen_y(current_object);
	queue_sprite_at_depth(current_object, current_object->draw_depth);
}

/* The icicle stabs into its floor: a copy draws the part below (a lined-up one draws itself), clip entries
   cut it off, and cracks spread round it. */
static void icicle_stab(void)
{
	uint32_t i = 0;
	struct object *buried_part = NULL, *cracks = NULL, *last = NULL;

	if ((current_object->flags & ROW_LINED_UP) == 0u)
	{
		buried_part = allocate_object();
		buried_part->sprite_flags = current_object->sprite_flags;
		buried_part->sprite_frame = current_object->sprite_frame;
		buried_part->sprite_palette = current_object->sprite_palette;
		buried_part->sprite_palette &= PALETTE_COLOURS;
		buried_part->sprite_palette |= PALETTE_GROUP_1;
		buried_part->handler = icicle_buried_part_draw;
		buried_part->x = current_object->x;
		buried_part->y = current_object->y;
		buried_part->floor_z = current_object->floor_z;
		buried_part->parent = current_object;
		current_object->child = buried_part;
		last = buried_part;
	}
	else
		last = current_object;
	for (i = 0; i < 2; i++)
		last = add_clip_entry(last);
	cracks = object_or_held(allocate_object(), last);
	cracks->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
	cracks->sprite_palette = PALETTE_ICICLE_CRACKS;
	cracks->handler = icicle_cracks_spread;
	cracks->x = current_object->x;
	cracks->y = current_object->y;
	cracks->floor_z = current_object->floor_z;
	cracks->z = cracks->floor_z;
	cracks->flags = 0u;
	cracks->sprite_offset_x = 0;
	cracks->sprite_offset_y = 0;
	cracks->parent = current_object;
	cracks->animation = icicle_crack_animation;
	cracks->animation_frame = FRAME_NONE;
	cracks->animation_speed = 0;
	cracks->animation_timer = 0;
	current_object->icicle.state++;
	if ((current_object->flags & ROW_LINED_UP) != 0u)
		current_object->icicle.state = ICICLE_SINKING_LINED_UP;
}

/* Removes a stabbed icicle with its clip entries. */
static void icicle_remove_with_clips(void)
{
	free_piece(current_object->child);
	free_piece(current_object->child->child);
	delete_current_object();
}

/* A stabbed icicle sinks on until it is ICICLE_DEPTH under its floor: true on the frame it stops there. */
static bool icicle_sinks_to_rest(void)
{
	if (current_object->speed_z == 0)
		return false;
	current_object->z += current_object->speed_z;
	if (depth_under_floor(current_object) < ICICLE_DEPTH)
		return false;
	current_object->speed_z = 0;
	return true;
}

/* The stabbed icicle sinks further, then becomes a wall. */
static void icicle_sink(void)
{
	int16_t depth = 0;

	if (icicle_sinks_to_rest())
		set_icicle_wall_box();
	if (game->map_screen_active || is_off_screen_margin(current_object, 48u, 160u))
	{
		delete_current_object();
		return;
	}
	update_screen_position(current_object);
	add_to_touchable_list(current_object);
	depth = floor_screen_y(current_object) - 16;
	if (depth < ICICLE_DEPTH_FIRST)
		depth = ICICLE_DEPTH_FIRST;
	if (depth > ICICLE_DEPTH_LAST)
		depth = ICICLE_DEPTH_LAST;
	current_object->draw_depth = depth;
	queue_sprite_at_depth(current_object, depth);
}

/* The icicle aimed at the ice platform falls; where it meets a piece it sticks in it and the piece falls. */
static void icicle_fall_on_platform(void)
{
	struct object *piece = NULL;

	if (current_object->z_int >= 800)
	{
		delete_current_object();
		return;
	}
	if (current_object->icicle.timer-- <= 1)
	{
		current_object->icicle.timer = 0;
		current_object->speed_z += GRAVITY;
		current_object->z += current_object->speed_z;
		if ((current_object->flags & FLAG_ON_PLATFORM) != 0u)
		{
			piece = current_object->platform;
			if (piece->z_int <= current_object->z_int)
			{
				current_object->icicle.state++;
				current_object->speed_z = 0;
				current_object->sprite_palette |= PALETTE_GROUP_1;
				current_object->draw_depth = piece->draw_depth + 1u;
				piece->icicle_landed = true;
			}
		}
	}
	update_screen_position(current_object);
	add_to_rider_list(current_object);
	queue_sprite_at_floor(current_object);
}

/* The wall a lined-up icicle makes stands on its line. */
static void icicle_snap_to_line(void)
{
	switch (current_object->direction / DIRECTION_QUARTER)
	{
	case QUARTER_Y_DOWN:
	case QUARTER_FULL_TURN:
		current_object->y_int = current_object->icicle.line_coordinate;
		current_object->hitbox_offset_y = 0;
		break;
	case QUARTER_X_UP:
		current_object->x_int = current_object->icicle.line_coordinate;
		break;
	case QUARTER_Y_UP:
		current_object->y_int = current_object->icicle.line_coordinate;
		break;
	case QUARTER_X_DOWN:
		current_object->x_int = current_object->icicle.line_coordinate;
		current_object->hitbox_offset_x = 0;
		break;
	}
}

/* A lined-up icicle, drawing its own clip entries: sinks, and once down it counts towards the goal (when it
   counts_goal), becomes a wall and snaps to the line. */
static void icicle_sink_lined_up(void)
{
	uint16_t floor_y = 0;
	struct object *floor_cut = NULL, *uncut = NULL;

	if (icicle_sinks_to_rest())
	{
		if (current_object->icicle.counts_goal != 0u)
			game->goal_unlocked++;
		set_icicle_wall_box();
		icicle_snap_to_line();
	}
	if (game->map_screen_active || is_off_screen_margin(current_object, CLIPPED_ICICLE_MARGIN_X, CLIPPED_ICICLE_MARGIN_Y))
	{
		icicle_remove_with_clips();
		return;
	}
	update_screen_position(current_object);
	add_to_touchable_list(current_object);
	current_object->draw_depth = floor_screen_y(current_object);
	/* the clip entries round itself: the one that ends the clip, the icicle, the one cut at the floor */
	uncut = current_object->child->child;
	queue_sprite_at_depth(uncut, current_object->draw_depth);
	queue_sprite_at_depth(current_object, current_object->draw_depth);
	floor_y = point_to_screen(current_object->floor_z, current_object->projected_y);
	floor_cut = current_object->child;
	floor_cut->clip_bottom = floor_y;
	queue_sprite_at_depth(floor_cut, current_object->draw_depth);
}

/* The icicle aimed at the ice platform moves to where the platform will be when it gets down. */
static void icicle_aim_at_platform(void)
{
	int16_t overshoot = 0, travel = 0;
	int32_t platform_move = 0;
	const struct object *leader = game->moving_floor_object;

	platform_move = leader->speed_x * (current_object->icicle.timer + 25);
	/* past an end of its travel the leader will have turned back */
	travel = (platform_move >> 16) + leader->ice_platform_leader.travel;
	if (travel > ICE_PLATFORM_REACH)
		overshoot = travel - ICE_PLATFORM_REACH;
	else if (travel < -ICE_PLATFORM_REACH)
		overshoot = travel + ICE_PLATFORM_REACH;
	current_object->x += platform_move - FIXED(overshoot * 2);
	project_object(current_object);
}

/* An icicle: waits and falls; stabs into its floor, sinks and becomes a wall. Over the ice platform it aims
   where the platform will be and brings a piece down. */
void icicle_update(void)
{
	switch (current_object->icicle.state)
	{
	case ICICLE_START:
	case ICICLE_START_AGAIN:
		current_object->icicle.state++;
		project_object(current_object);
		return;
	case ICICLE_FALLING:
		if (is_off_screen_margin(current_object, 80u, 320u))
		{
			delete_current_object();
			return;
		}
		if (current_object->icicle.timer-- <= 1)
		{
			current_object->icicle.timer = 0;
			current_object->speed_z += GRAVITY;
			current_object->z += current_object->speed_z;
			if (current_object->floor_z_int <= current_object->z_int)
				current_object->icicle.state++;
		}
		update_screen_position(current_object);
		queue_sprite(current_object);
		return;
	case ICICLE_STABBING:
		if (game->free_object_count >= 2 && game->free_piece_count >= 2)
			icicle_stab();
		icicle_draw_stabbed();
		return;
	case ICICLE_SINKING:
		icicle_sink();
		return;
	case ICICLE_AIM:
		current_object->icicle.state++;
		icicle_aim_at_platform();
		return;
	case ICICLE_DROPPING:
		icicle_fall_on_platform();
		return;
	case ICICLE_WITH_PIECE:
		if (is_off_screen(current_object))
		{
			delete_current_object();
			return;
		}
		current_object->speed_z += GRAVITY;
		current_object->z += current_object->speed_z;
		update_screen_position(current_object);
		/* (it keeps its depth once the piece is gone) */
		if (current_object->platform->handler == ice_platform_piece_update)
			current_object->draw_depth = current_object->platform->draw_depth + 1u;
		queue_sprite_at_depth(current_object, current_object->draw_depth);
		return;
	case ICICLE_SINKING_LINED_UP:
		icicle_sink_lined_up();
		return;
	}
}

/* Draws the part of a stabbed icicle below the floor, between a clip entry cut at the floor and one that
   ends the clip. */
void icicle_buried_part_draw(void)
{
	uint32_t point_x = 0, point_y = 0;
	struct object *icicle = NULL, *floor_cut = NULL, *uncut = NULL;

	icicle = current_object->parent;
	current_object->screen_x = icicle->screen_x;
	current_object->screen_y = icicle->screen_y;
	if (game->map_screen_active || is_off_screen_margin(current_object, CLIPPED_ICICLE_MARGIN_X, CLIPPED_ICICLE_MARGIN_Y))
	{
		icicle_remove_with_clips();
		return;
	}
	game->buried_part_depth = current_object->parent->draw_depth + 1u;
	uncut = current_object->child->child;
	queue_sprite_at_depth(uncut, game->buried_part_depth);
	queue_sprite_at_depth(current_object, game->buried_part_depth);
	point_x = current_object->x;
	point_y = current_object->y;
	project_point(current_object->floor_z, &point_x, &point_y);
	floor_cut = current_object->child;
	floor_cut->sprite_flags = (floor_cut->sprite_flags & CLIP_COMMAND_BITS) | (point_y & CLIP_TOP_BITS);
	queue_sprite_at_depth(floor_cut, game->buried_part_depth);
}

/* The cracks round a stabbed icicle spread a step each time it sinks further. */
void icicle_cracks_spread(void)
{
	uint32_t old_flags = 0;
	struct object *icicle = NULL;

	old_flags = current_object->flags;
	current_object->flags = old_flags | CRACKS_STARTED;
	if ((old_flags & CRACKS_STARTED) == 0u)
	{
		current_object->icicle_cracks.next_depth = 0;
		project_object(current_object);
		current_object->anchor_x = current_object->projected_x;
		current_object->anchor_y = current_object->projected_y_int;
		return;
	}
	if (game->map_screen_active || is_off_screen(current_object))
	{
		delete_current_object();
		return;
	}
	icicle = current_object->parent;
	if (current_object->icicle_cracks.next_depth <= depth_under_floor(icicle))
	{
		animate_around_anchor(current_object);
		current_object->icicle_cracks.next_depth += 28u;
	}
	update_screen_position(current_object);
	queue_sprite_at_depth(current_object, current_object->parent->draw_depth + 2u);
}

/* An icicle's shadow grows as its fall gets near; over the ice platform it moves with it, blinks, and falls
   with a falling piece. */
void icicle_shadow_follow(void)
{
	struct object *icicle = NULL;

	project_object(current_object);
	if (is_off_screen(current_object))
	{
		delete_current_object();
		return;
	}
	icicle = current_object->parent;
	if (icicle->handler == icicle_update)
	{
		current_object->icicle_shadow.rides_platform = icicle->icicle.rides_platform;
		current_object->icicle_shadow.icicle_state = icicle->icicle.state;
		current_object->icicle_shadow.icicle_timer = icicle->icicle.timer;
	}
	if ((current_object->icicle_shadow.icicle_state == ICICLE_SINKING || current_object->icicle_shadow.icicle_state == ICICLE_SINKING_LINED_UP) && icicle->speed_z == 0)
	{
		delete_current_object();
		return;
	}
	if (current_object->icicle_shadow.rides_platform)
	{
		current_object->x += game->moving_floor_object->speed_x;
		if (current_object->icicle_shadow.icicle_state == ICICLE_WITH_PIECE)
		{
			current_object->speed_z += GRAVITY;
			current_object->z += current_object->speed_z;
			current_object->sprite_palette |= PALETTE_GROUP_1;
		}
		current_object->flags &= ~FLAG_HIDDEN;
		if (current_object->icicle_shadow.blink_timer-- <= 1)
		{
			current_object->icicle_shadow.blink_timer = 2;
			current_object->flags |= FLAG_HIDDEN;
		}
	}
	if (current_object->icicle_shadow.icicle_timer <= 50 && current_object->sprite_scale < SHADOW_FULL_SCALE)
		current_object->sprite_scale += 9u;
	if ((current_object->flags & FLAG_HIDDEN) != 0u)
		return;
	if (current_object->icicle_shadow.icicle_state == ICICLE_WITH_PIECE)
		queue_sprite_at_depth(current_object, icicle->draw_depth);
	else
		queue_sprite_at_depth(current_object, floor_screen_y(current_object) - 32u);
}

/* The sunk icicle becomes a wall: a box across its way. */
void set_icicle_wall_box(void)
{
	current_object->flags |= FLAG_BOX;
	switch (current_object->direction / DIRECTION_QUARTER)
	{
	case QUARTER_Y_DOWN:
		current_object->hitbox_size_x = 112u;
		current_object->hitbox_size_y = 128u;
		current_object->hitbox_offset_x = -32;
		current_object->hitbox_offset_y = -64;
		break;
	case QUARTER_X_UP:
		current_object->hitbox_size_x = 128u;
		current_object->hitbox_size_y = 112u;
		current_object->hitbox_offset_x = -64;
		current_object->hitbox_offset_y = -64;
		break;
	case QUARTER_Y_UP:
	case QUARTER_FULL_TURN:
		current_object->hitbox_size_x = 112u;
		current_object->hitbox_size_y = 128u;
		current_object->hitbox_offset_x = -32;
		current_object->hitbox_offset_y = -127;
		break;
	case QUARTER_X_DOWN:
		current_object->hitbox_size_x = 128u;
		current_object->hitbox_size_y = 112u;
		current_object->hitbox_offset_x = 0;
		current_object->hitbox_offset_y = -32;
		break;
	}
}
