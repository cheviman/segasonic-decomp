/**
 *    Name:        objects/stage_10.c
 *    Description: stage 10's objects, the river: the mines and the bubble column, the lid trap, the turtle, the eel and its den, the rafts, the geysers, the waterfall and the river water, the propeller machine that chases the players, the barred gate, the rope bridge
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

/* flags, as the objects of this file use them */
#define FRONT_STARTED       (1u << 21)     /* the geyser front: the same */
#define FRONT_ROW_SPAWNED   0x1u           /* the geyser front: a row this frame */
#define GEYSER_LISTED       0x80000000u    /* a geyser of the front's list, not of its rows */

/* an animation speed or timer of -1: it moves no further */
#define ANIMATION_STOPPED   (-1)

/* how far down a surfacing turtle's speed goes before its bob starts over */
#define TURTLE_BOB_SPEEDS   (FIXED(4) - 1)

#define TURTLE_STROKE_STEPS 16
#define TURTLE_HEAD_STEPS   16
#define TURTLE_HEAD_STROKE_STEP 4u    /* the step of the swim cycle a waiting turtle would need to show its head */

/* the eel: its speed at rest and stretched out, what is added to it each frame, and the headings it starts with */
#define EEL_REST_SPEED          1152
#define EEL_STRETCHED_SPEED     4369
#define EEL_STRETCH_STEP        16
#define EEL_SEGMENT_OBJECTS     4    /* one piece of the eel: the segment, its two inner parts and its shadow */
#define EEL_WAVE_PHASE_STEP     48    /* how far along its wave each piece starts from the one before */
#define EEL_DRAW_BACK_STEP      (-24)
#define EEL_STRETCH_AGAIN_STEP  40
#define EEL_HEADING             842
#define EEL_HEADING_FACING      330

/* what a plank's slot says once a heavy rider has been on it: which half the rider stood on */
#define PLANK_RIDER_NEAR_HALF   0xFFu
#define PLANK_RIDER_FAR_HALF    0x80u

/* what the geyser line's travel loses a frame while it is above the screen's top (a bug of the original, kept) */
#define GEYSER_LINE_SHORTFALL   65536
#define GEYSER_ROW_RISE         48    /* rise of the geyser front from one row of geysers to the next */

/* sprite_flags under the kind of entry: in a clip entry, the line it cuts at */
#define SPRITE_UNDER_KIND   0xFFFu

/* the colour sets of what this file draws */
#define PALETTE_SHADOW_OVAL         0x7A0u    /* the shadow of a mine, the turtle and the eel */
#define PALETTE_TURTLE_SHELL        0x1040u
#define PALETTE_TURTLE_HEAD         0x1050u
#define PALETTE_BUBBLES             0x1060u    /* the bubble column and a mine's bubbles */
#define PALETTE_UNDERWATER_BLAST    0x1070u    /* an exploding mine or eel piece */
#define PALETTE_MINE_SPLASH_SPRAY   0x1080u
#define PALETTE_LID_TRAP_PAD        0x10F0u
#define PALETTE_LID_TRAP_LID        0x1100u
#define PALETTE_LID_TRAP_LID_SPRUNG 0x1110u
#define PALETTE_EEL_INNER_PART_1    0x1200u    /* an eel piece's parts 2 and 3, never drawn */
#define PALETTE_EEL_INNER_PART_2    0x12E0u
#define PALETTE_EEL                 0x1210u
#define PALETTE_EEL_DEN             0x1300u
#define PALETTE_CLIPPED_SPRITE      0x5050u    /* the unused clipped sprite */
#define PALETTE_GEYSER              0x8280u
#define PALETTE_PLANK_ROPE          0x8290u
#define PALETTE_MINE_SPLASH         0x90A0u
#define PALETTE_STONE_BLOCK         0x9120u
#define PALETTE_GEYSER_BURST        0x9130u
#define PALETTE_BARRED_GATE         0x92F0u
#define PALETTE_RAFT_FOAM           0xB190u
#define PALETTE_RAFT                0xB1A0u

/* Unused: makes one bubble column, as bubble_column_init sets one up, on the first run of bubble frames. */
void spawn_bubble_column(void)
{
	game->spawn_count = 1u;
	struct object *column = spawn_object_with_pieces(NULL);
	if (column != NULL)
	{
		column->sprite_palette = PALETTE_BUBBLES;
		column->bubble_column.frame_set = 0u;
		column->handler = bubble_column_animate;
		play_sound(SOUND_UNDERWATER_EXPLOSION);
	}
}

/* Sets up a bubble column, which no stage places: its palette, a sound, and it rises. */
void bubble_column_init(void)
{
	current_object->bubble_column.frame_set = current_object->spawn_arg_1;
	current_object->sprite_palette = PALETTE_BUBBLES;
	current_object->handler = bubble_column_animate;
	play_sound(SOUND_UNDERWATER_EXPLOSION);
}

/* A bubble column: every 3 frames the next of 20 frames of its run of mine_bubble_frames (the runs start 19
   apart), looping; queued at its screen_y and never removed. */
void bubble_column_animate(void)
{
	unproject_object(current_object);
	if (current_object->bubble_column.frame_timer-- == 0u)
	{
		current_object->bubble_column.frame_timer = 2u;
		current_object->sprite_frame = mine_bubble_frames[current_object->bubble_column.frame_index + current_object->bubble_column.frame_set * 19u];
		current_object->bubble_column.frame_index++;
		if (current_object->bubble_column.frame_index > 19)
			current_object->bubble_column.frame_index = 0;
	}
	queue_sprite(current_object);
}

/* Turns a piece's every-other-frame switch over: whether it is now on. */
static bool toggle_piece_timer(struct object *piece)
{
	piece->piece_step_timer = !piece->piece_step_timer;
	return piece->piece_step_timer != 0u;
}

/* Sets up a mine, at half size when its place in the stage says so, with its pieces: a shadow and three bubbles, each
   from its own frame, the last mirrored. */
void mine_init(void)
{
	struct object *const shadow = current_object->child;
	struct object *const front_bubble = shadow->child;
	struct object *const back_bubble = front_bubble->child;
	struct object *const mirrored_bubble = back_bubble->child;
	const bool half_size = current_object->spawn_arg_2 != 0u;

	current_object->mine.water_z = current_object->spawn_arg_1;
	if (half_size)
		current_object->sprite_scale = SCALE_FULL / 2;
	current_object->sprite_frame = PICTURE_STAGE_10_MINE_SINK;
	current_object->hitbox_size_x = 8u;
	current_object->hitbox_height = 30u;
	current_object->kind = CONTACT_HURT_IN_PLACE;
	current_object->handler = mine_float;
	shadow->sprite_scale = current_object->sprite_scale;
	shadow->sprite_frame = PICTURE_EFFECTS_SHADOW_OVALS_2;
	shadow->sprite_palette = PALETTE_SHADOW_OVAL | PALETTE_GROUP_2;
	front_bubble->sprite_palette = PALETTE_BUBBLES | PALETTE_GROUP_2;
	back_bubble->piece_frame = 1;
	back_bubble->sprite_palette = PALETTE_BUBBLES | PALETTE_GROUP_2;
	mirrored_bubble->piece_frame = 2;
	mirrored_bubble->sprite_palette = PALETTE_BUBBLES | PALETTE_GROUP_2;
	mirrored_bubble->sprite_flags |= SPRITE_FLIP_X;
}

/* A mine bobbing above the water until the nearest player comes close; then it falls. It moves as a
   falling one does. */
void mine_float(void)
{
	face_nearest_player(current_object);
	if (game->nearest_player_distance < 128)
		current_object->handler = mine_fall;
	current_object->mine.timer = (current_object->mine.timer + 16u) & DIRECTION_WRAP;
	current_object->speed_z = sine_table[current_object->mine.timer];
	mine_fall();
}

/* A mine falling, or bobbing: removed off screen. Above the water it flashes, is drawn over
   its floor and can be touched, its shadow every other frame; reaching the water it splashes and sinks. */
void mine_fall(void)
{
	move_object_projected(current_object);
	if (delete_if_off_screen())
		return;
	fall_to_floor(current_object);
	if (current_object->z_int < current_object->mine.water_z)
	{
		flash_mine_palette(current_object, false);
		queue_sprite_at_floor(current_object);
		add_to_touchable_list(current_object);
		struct object *const shadow = current_object->child;

		if (!toggle_piece_timer(shadow))
			queue_sprite_in_bucket(shadow, place_sprite_at_current_floor(shadow));
		return;
	}
	spawn_mine_splash();
	current_object->mine.timer = 0u;
	current_object->speed_z = 0;
	current_object->z_int += 4u;
	current_object->handler = mine_sink;
	play_sound(SOUND_SLIP);
	animate_sinking_mine();
}

/* A mine sinking to the bottom; there it loses its shadow and explodes. */
void mine_sink(void)
{
	move_object_projected(current_object);
	/* in the water it gains only 1/32 of a pixel a frame: most of what fall_to_floor adds is taken off first */
	current_object->speed_z -= GRAVITY - FIXED(1) / 32;
	if (fall_to_floor(current_object) != 0u)
	{
		animate_sinking_mine();
		return;
	}
	play_sound(SOUND_LANDING);
	current_object->mine.timer = 0u;
	current_object->mine.frame_index = 0;
	current_object->sprite_palette = PALETTE_UNDERWATER_BLAST;
	current_object->handler = mine_explode;
	struct object *const shadow = current_object->child;

	shadow->piece_value = 1u;
	mine_explode();
}

/* A mine exploding on the bottom: each frame of the explosion for its duration, then it is removed with its
   pieces (the last step reads one past both tables, never shown). */
void mine_explode(void)
{
	unproject_object(current_object);
	if (current_object->mine.timer-- != 0u)
	{
		draw_mine_with_bubbles();
		return;
	}
	uint8_t frame_index = current_object->mine.frame_index; /* the table's entry this frame */
	current_object->sprite_frame = underwater_explosion_frames[frame_index];
	current_object->mine.timer = underwater_explosion_durations[frame_index];
	current_object->mine.frame_index++;
	current_object->mine.frame_index %= 23;
	if (current_object->mine.frame_index == 0)
	{
		play_sound(SOUND_UNDERWATER_EXPLOSION);
		delete_object_and_children();
		return;
	}
	draw_mine_with_bubbles();
}

/* Draws a sinking mine: it flashes darkened, turns to the next of its 8 sinking pictures every frame, and is
   drawn with its bubbles. */
void animate_sinking_mine(void)
{
	flash_mine_palette(current_object, true);
	current_object->sprite_frame = mine_frames[mine_sink_steps[current_object->mine.sink_step]];
	current_object->mine.sink_step++;
	current_object->mine.sink_step %= 8u;
	draw_mine_with_bubbles();
}

/* A mine's bubble part: a new frame of 'frames' every other frame, its 20 looping. */
static void animate_mine_bubble(struct object *object, const uint16_t *frames)
{
	if (toggle_piece_timer(object))
	{
		object->sprite_frame = frames[object->piece_frame];
		object->piece_frame++;
		if (object->piece_frame > 19)
			object->piece_frame = 0;
	}
}

/* Draws a mine under water: itself, its shadow every other frame unless switched off (the shadow's
   piece_value), and its three bubbles, one just in front and two just behind the depth of the shadow, drawn
   or not. */
void draw_mine_with_bubbles(void)
{
	struct object *const shadow = current_object->child;
	struct object *const front_bubble = shadow->child;
	struct object *const back_bubble = front_bubble->child;
	struct object *const mirrored_bubble = back_bubble->child;
	uint16_t bubble_depth = 0;
	uint8_t shadow_bucket = 0;

	add_to_touchable_list(current_object);
	queue_sprite_at_floor(current_object);
	shadow_bucket = place_sprite_at_current_floor(shadow);
	bubble_depth = shadow->screen_y;
	if (shadow->piece_value == 0u)
	{
		if (!toggle_piece_timer(shadow))
			queue_sprite_in_bucket(shadow, shadow_bucket);
	}
	place_sprite_near_current(front_bubble, 0, -10);
	animate_mine_bubble(front_bubble, mine_bubble_frames);
	bubble_depth++;
	queue_sprite_at_depth(front_bubble, bubble_depth);
	place_sprite_near_current(back_bubble, 5, -20);
	animate_mine_bubble(back_bubble, mine_bubble_frames_middle);
	bubble_depth -= 2u;
	queue_sprite_at_depth(back_bubble, bubble_depth);
	place_sprite_near_current(mirrored_bubble, 10, -20);
	animate_mine_bubble(mirrored_bubble, mine_bubble_frames);
	queue_sprite_at_depth(mirrored_bubble, bubble_depth);
}

/* Flashes a mine: a new palette every 5 frames; a sinking one is darkened under the water. */
void flash_mine_palette(struct object *object, bool sinking)
{
	if (object->mine.flash_timer-- != 0u)
		return;
	object->mine.flash_timer = 4u;
	object->sprite_palette = mine_flash_palettes[mine_flash_steps[object->mine.flash_step]];
	if (sinking)
	{
		object->sprite_palette ^= PALETTE_MARK;
		object->sprite_palette |= PALETTE_GROUP_2;
	}
	object->mine.flash_step++;
	object->mine.flash_step %= 12u;
}

/* A mine hits the water: its palette changes and a splash is made there, a water column and its spray. */
void spawn_mine_splash(void)
{
	current_object->sprite_palette = PALETTE_UNDERWATER_BLAST;
	game->spawn_count = 2u;
	struct object *splash = spawn_object_with_pieces(NULL);
	if (splash != NULL)
	{
		copy_position_to(splash);
		splash->projected_y_int++;
		splash->sprite_palette = PALETTE_MINE_SPLASH;
		splash->handler = mine_splash_animate;
		struct object *const spray = splash->child;

		spray->sprite_frame = PICTURE_STAGE_10_MINE_SPLASH_SPRAY;
		spray->sprite_palette = PALETTE_MINE_SPLASH_SPRAY | PALETTE_GROUP_2;
	}
}

/* A mine's splash: the water column takes the next of mine_splash_frames every 3 frames, at its floor
   depth, and is removed with the spray after 26; the spray, 7 below it, steps through
   mine_splash_spray_frames every 3 frames until 20, just in front of the column. */
void mine_splash_animate(void)
{
	struct object *spray = NULL;
	uint16_t column_depth = 0;

	unproject_object(current_object);
	if (current_object->mine_splash.frame_index > 25)
	{
		delete_object_and_children();
		return;
	}
	if (current_object->mine_splash.frame_timer-- == 0u)
	{
		current_object->mine_splash.frame_timer = 2u;
		current_object->sprite_frame = mine_splash_frames[current_object->mine_splash.frame_index];
		current_object->mine_splash.frame_index++;
	}
	queue_sprite_at_floor(current_object);
	spray = current_object->child;
	if (spray->piece_frame >= 20)
		return;
	if (spray->piece_step_timer-- == 0u)
	{
		spray->piece_step_timer = 2u;
		spray->sprite_frame = mine_splash_spray_frames[spray->piece_frame];
		spray->piece_frame++;
	}
	spray->screen_x = current_object->screen_x;
	spray->screen_y = current_object->screen_y;
	column_depth = current_floor_screen_y(spray);
	spray->screen_y += 7u;
	queue_sprite_at_depth(spray, column_depth + 2u);
}

/* Sets up a lid trap: a pad a player gets stuck on, and its open lid. */
void lid_trap_init(void)
{
	struct object *const lid = current_object->child;

	current_object->sprite_frame = PICTURE_STAGE_10_LID_TRAP_PAD;
	current_object->sprite_palette = PALETTE_LID_TRAP_PAD | PALETTE_GROUP_2;
	current_object->flags |= FLAG_BOX;
	current_object->hitbox_size_x = 38u;
	current_object->hitbox_size_y = 38u;
	current_object->hitbox_offset_x = 26;
	current_object->hitbox_offset_y = -68;
	current_object->hitbox_height = 0u;
	current_object->kind = CONTACT_LID_TRAP;
	current_object->handler = lid_trap_update;
	lid->sprite_frame = PICTURE_STAGE_10_LID_TRAP_LID_OPEN;
	lid->sprite_palette = PALETTE_LID_TRAP_LID | PALETTE_GROUP_2;
}

/* A lid trap, removed off screen. Once touched the pad is solid, the lid changes colour, a sound plays and
   the lid snaps shut over it. */
void lid_trap_update(void)
{
	struct object *lid = NULL;

	unproject_object(current_object);
	if (delete_if_off_screen())
		return;
	lid = current_object->child;
	if ((current_object->flags & FLAG_TOUCHED) != 0u)
	{
		current_object->kind = CONTACT_SOLID;
		current_object->sprite_frame = PICTURE_STAGE_10_LID_TRAP_PAD_1;
		current_object->lid_trap.sprung = 1u;
		lid->sprite_palette = PALETTE_LID_TRAP_LID_SPRUNG;
		play_sound(SOUND_SAND_BREAKS);
	}
	queue_sprite_at_depth(current_object, current_object->screen_y - 88u);
	add_to_touchable_list(current_object);
	if (current_object->lid_trap.sprung != 0u && lid->piece_frame < 4)
	{
		if (lid->piece_step_timer-- == 0u)
		{
			lid->piece_step_timer = 3u;
			lid->sprite_frame = lid_trap_lid_frames[lid_trap_close_steps[lid->piece_frame]];
			lid->piece_frame++;
		}
	}
	place_sprite_near_current(lid, 0, -16);
	queue_sprite_at_depth(lid, current_object->screen_y - 32u);
}

/* Sets up a sea turtle: its shell, solid, its head and its shadow. */
void turtle_init(void)
{
	struct object *const head = current_object->child;
	struct object *const shadow = head->child;

	current_object->sprite_frame = PICTURE_STAGE_10_TURTLE_SHELL;
	current_object->sprite_palette = PALETTE_TURTLE_SHELL | PALETTE_GROUP_2;
	current_object->flags |= FLAG_BOX;
	current_object->hitbox_size_x = 38u;
	current_object->hitbox_size_y = 38u;
	current_object->hitbox_offset_x = 26;
	current_object->hitbox_offset_y = -68;
	current_object->hitbox_height = 0u;
	current_object->kind = CONTACT_SOLID_STURDY;
	current_object->handler = turtle_wait;
	head->sprite_frame = PICTURE_STAGE_10_TURTLE_HEAD;
	head->sprite_palette = PALETTE_TURTLE_HEAD | PALETTE_GROUP_2;
	shadow->sprite_frame = PICTURE_EFFECTS_SHADOW_OVALS_1;
	shadow->sprite_palette = PALETTE_SHADOW_OVAL | PALETTE_GROUP_2;
}

/* The turtle's shadow, the piece after its head, on the floor under it. */
static void draw_turtle_shadow(struct object *head)
{
	struct object *const shadow = head->child;

	place_sprite_near_current(shadow, 0u, current_object->floor_z_int - current_object->z_int);
	queue_sprite_in_bucket(shadow, BUCKET_BACK);
}

/* A turtle waiting under the water until something touches it; then it surfaces. Its head and shadow are
   drawn only at a stroke step it never has here. */
void turtle_wait(void)
{
	struct object *head = NULL;

	if ((current_object->flags & FLAG_TOUCHED) != 0u)
	{
		current_object->turtle.stroke_timer = 0u;
		current_object->turtle.stroke_step = 1u;
		current_object->handler = turtle_surface;
		turtle_surface();
		return;
	}
	unproject_object(current_object);
	queue_sprite_at_depth(current_object, current_object->screen_y - 32u);
	add_to_touchable_list(current_object);
	head = current_object->child;
	if (current_object->turtle.stroke_step != TURTLE_HEAD_STROKE_STEP)
		return;
	if (head->piece_step_timer-- == 0u)
	{
		head->piece_step_timer = 4u;
		head->sprite_frame = turtle_head_frames[turtle_head_steps[head->piece_frame]];
		head->piece_frame++;
		head->piece_frame %= TURTLE_HEAD_STEPS;
		if (head->piece_frame == 0)
		{
			head->piece_step_timer = 480u;
			draw_turtle_shadow(head);
			return;
		}
	}
	place_sprite_near_current(head, 11, -19);
	queue_sprite_at_depth(head, current_object->screen_y - 31u);
	draw_turtle_shadow(head);
}

/* A touched turtle rising until it floats just above its floor; then it drops rings. */
void turtle_surface(void)
{
	/* its speed up grows as it nears zero and starts over: the turtle bobs */
	current_object->speed_z = -((current_object->speed_z + FIXED(1) / 2) & TURTLE_BOB_SPEEDS);
	if (current_object->floor_z_int - 32 < current_object->z_int)
	{
		turtle_swim();
		return;
	}
	current_object->speed_z = 0;
	current_object->handler = turtle_drop_rings;
	turtle_drop_rings();
}

/* The surfaced turtle swims and drops a ring every 48 frames, five times; then it only swims. */
void turtle_drop_rings(void)
{
	if (current_object->turtle_ring_timer-- != 0u)
	{
		turtle_swim();
		return;
	}
	current_object->turtle_ring_timer = 48u;
	current_object->turtle_rings_dropped++;
	if (current_object->turtle_rings_dropped > 4)
		current_object->handler = turtle_swim;
	game->released_ring_flip = 2u;
	game->released_rings_random = 0u;
	game->released_ring_angle = 340u;
	game->rings_to_release = 1u;
	drop_rings();
	turtle_swim();
}

/* A swimming turtle: a stroke every 3 frames and a glide of 60 after the last, slowing down between
   strokes; removed off screen. Its head moves beside it; over a floor its shadow shrinks with its
   height. */
void turtle_swim(void)
{
	struct object *head = NULL;

	if (current_object->turtle.stroke_timer-- == 0u)
	{
		current_object->turtle.stroke_timer = 2u;
		current_object->sprite_frame = turtle_swim_frames[current_object->turtle.stroke_step];
		current_object->speed = turtle_swim_speeds[current_object->turtle.stroke_step];
		current_object->turtle.stroke_step++;
		current_object->turtle.stroke_step %= TURTLE_STROKE_STEPS;
		if (current_object->turtle.stroke_step == 0u)
			current_object->turtle.stroke_timer = 60u;
	}
	current_object->speed -= 3u;
	direction_to_speed(current_object->speed + 224u, 332u, &current_object->speed_x, &current_object->speed_y);
	move_object_projected(current_object);
	if (delete_if_off_screen())
		return;
	head = current_object->child;
	if (head->piece_step_timer-- == 0u)
	{
		head->piece_step_timer = 1u;
		head->sprite_frame = turtle_head_frames[turtle_head_steps[head->piece_frame]];
		head->piece_frame++;
		head->piece_frame %= TURTLE_HEAD_STEPS;
		if (head->piece_frame == 0)
			head->piece_step_timer = 120u;
	}
	place_sprite_near_current(head, 11, -19);
	const uint16_t height_above_floor = current_object->floor_z_int - current_object->z_int;

	queue_sprite_at_depth(head, height_above_floor + head->screen_y + 20);
	if (current_object->floor_z_int < PIT_FLOOR_Z)
	{
		struct object *const shadow = head->child;

		place_sprite_near_current(shadow, 0u, height_above_floor);
		shadow->sprite_frame = current_object->sprite_frame;
		shadow->sprite_scale = SCALE_FULL - height_above_floor;
		queue_sprite_in_bucket(shadow, BUCKET_BACK);
	}
	queue_sprite_at_floor(current_object);
	add_to_touchable_list(current_object);
}

/* The piece 'steps' children down from an object. */
static struct object *child_down(struct object *object, int steps)
{
	for (; steps > 0; steps--)
		object = object->child;
	return object;
}

/* The rest of an eel piece: its two inner parts, the second starting at a frame of its own, and its shadow,
   which is returned. */
static struct object *init_eel_segment_parts(struct object *part, uint16_t wave_amplitude)
{
	part = part->child;
	part->sprite_flags = 0u;
	part->sprite_palette = PALETTE_EEL_INNER_PART_1 | PALETTE_GROUP_2;
	part = part->child;
	part->sprite_flags = 0u;
	part->sprite_palette = PALETTE_EEL_INNER_PART_2 | PALETTE_GROUP_2;
	part->piece_frame = (uint8_t)wave_amplitude % 31u; /* cut: only the width's low byte sets the first frame */
	part = part->child;
	part->sprite_flags = 0u;
	part->sprite_frame = PICTURE_STAGE_10_EEL_SEGMENT;
	part->sprite_palette = PALETTE_SHADOW_OVAL | PALETTE_GROUP_2;
	return part;
}

/* Sets up an eel at its den: the ball it stretches from, facing either way, then its pieces, each waving a
   step behind and wider than the one before; the last is the head. */
void eel_init(void)
{
	struct object *last_piece = NULL;
	struct object *spawned = NULL;
	uint16_t wave_angle = EEL_WAVE_PHASE_STEP;
	struct object *head = NULL;
	struct object *const inner_part_1 = current_object->child;
	struct object *const inner_part_2 = inner_part_1->child;
	struct object *const shadow = inner_part_2->child;

	current_object->handler = eel_anchor_update;
	current_object->sprite_flags = 0u;
	current_object->sprite_frame = PICTURE_STAGE_10_EEL_SEGMENT;
	current_object->sprite_palette = PALETTE_EEL | PALETTE_GROUP_2;
	current_object->hitbox_size_x = 8u;
	current_object->hitbox_height = 10u;
	current_object->kind = CONTACT_HURT_IN_PLACE;
	current_object->eel_anchor.stretch_step = EEL_STRETCH_STEP;
	current_object->speed = EEL_REST_SPEED;
	current_object->direction = EEL_HEADING;
	if (current_object->eel_init_facing != 0u)
		current_object->direction = EEL_HEADING_FACING;
	inner_part_1->sprite_flags = 0u;
	inner_part_1->sprite_palette = PALETTE_EEL_INNER_PART_1 | PALETTE_GROUP_2;
	inner_part_2->sprite_flags = 0u;
	inner_part_2->sprite_palette = PALETTE_EEL_INNER_PART_2 | PALETTE_GROUP_2;
	shadow->sprite_flags = 0u;
	shadow->sprite_frame = PICTURE_STAGE_10_EEL_SEGMENT;
	shadow->sprite_palette = PALETTE_SHADOW_OVAL | PALETTE_GROUP_2;
	uint32_t segments_left = current_object->eel_init_piece_count;
	uint16_t segment_amplitude = current_object->wave_step;
	struct object *tail = shadow;
	game->spawn_count = EEL_SEGMENT_OBJECTS;
	struct object *piece = spawn_object_with_pieces(&last_piece);
	for (;;)
	{
		tail->child = piece;
		copy_position_to(piece);
		piece->sprite_flags = 0u;
		piece->sprite_frame = PICTURE_STAGE_10_EEL_SEGMENT;
		piece->sprite_palette = PALETTE_EEL | PALETTE_GROUP_2;
		piece->eel.explode_delay = wave_angle;
		piece->hitbox_size_x = 16u;
		piece->hitbox_height = 16u;
		piece->kind = CONTACT_HURT_IN_PLACE;
		piece->wave_amplitude = segment_amplitude;
		/* the head looks the way the anchor started; every piece lives in the anchor's den */
		piece->eel_head_facing = current_object->eel_init_facing;
		piece->eel_segment_den_number = current_object->eel_anchor_den_number;
		piece->eel.height_offset = FIXED(1) / 4 * segment_amplitude;
		piece->handler = eel_segment_move;
		head = piece;
		tail = init_eel_segment_parts(piece, segment_amplitude);
		wave_angle += EEL_WAVE_PHASE_STEP;
		segment_amplitude += current_object->wave_step;
		segments_left--;
		if (segments_left == 0u)
			break;
		game->spawn_count = EEL_SEGMENT_OBJECTS;
		spawned = spawn_object_with_pieces(&last_piece);
		piece = object_or_held(spawned, tail);
	}
	head->sprite_frame = PICTURE_STAGE_10_EEL_HEAD;
	head->sprite_palette = PALETTE_EEL | PALETTE_GROUP_2;
	head->handler = eel_head_move;
	struct object *const head_shadow = head->child;

	head_shadow->sprite_flags = 0u;
	head_shadow->sprite_frame = PICTURE_STAGE_10_EEL_HEAD;
	head_shadow->sprite_palette = PALETTE_SHADOW_OVAL | PALETTE_GROUP_2;
}

/* An eel's anchor at its den: once the den has set its bit of stage_trigger_bits it waits
   for the pieces to explode (eel_anchor_wait_explode). Otherwise removed off screen, drawn at its floor
   and touchable, and the eel stretches out and back (eel_anchor_stretch), resting pause_timer frames at
   each end. */
void eel_anchor_update(void)
{
	if ((game->stage_trigger_bits & (1u << (current_object->eel_anchor_den_number & 31u))) != 0u)
	{
		current_object->handler = eel_anchor_wait_explode;
		eel_anchor_wait_explode();
		return;
	}
	unproject_object(current_object);
	if (delete_if_off_screen())
		return;
	queue_sprite_at_floor(current_object);
	add_to_touchable_list(current_object);
	if (current_object->eel_anchor.pausing != 0u)
	{
		if (current_object->eel_anchor.pause_timer-- != 0u)
		{
			eel_anchor_draw_shadow();
			return;
		}
		current_object->eel_anchor.pausing = 0u;
	}
	eel_anchor_stretch();
}

/* An eel whose den has collapsed is removed once all its pieces have exploded. (Its test for the chaser
   only sets again the den's bit that brought it here.) */
void eel_anchor_wait_explode(void)
{
	if (current_object->eel_anchor_piece_count <= 0)
		delete_object_and_children();
	if (current_object->eel_anchor_den_kept == 0u)
	{
		if (distance_xy_to_object(current_object, object_or_first(game->chaser_object)).y <= 16)
			game->stage_trigger_bits |= 1u << (current_object->eel_anchor_den_number & 31u);
	}
}

/* Stretches the eel out and back, resting 60 frames at each end; every piece down the chain follows at a
   multiple of the anchor's speed. */
void eel_anchor_stretch(void)
{
	const int8_t stretch_step = current_object->eel_anchor.stretch_step;

	current_object->speed += stretch_step;
	if (stretch_step >= 0)
	{
		if (current_object->speed > EEL_STRETCHED_SPEED)
		{
			current_object->eel_anchor.pause_timer = 60u;
			current_object->eel_anchor.pausing = 1u;
			current_object->eel_anchor.stretch_step = EEL_DRAW_BACK_STEP;
		}
	}
	else if (current_object->speed < EEL_REST_SPEED)
	{
		current_object->eel_anchor.pause_timer = 60u;
		current_object->eel_anchor.pausing = 1u;
		current_object->eel_anchor.stretch_step = EEL_STRETCH_AGAIN_STEP;
	}
	int32_t anchor_speed = current_object->speed;
	int32_t piece_speed = anchor_speed;
	struct object *part = child_down(current_object, 3);
	for (;;)
	{
		struct object *const piece = part->child;

		piece->direction = current_object->direction;
		piece->speed = piece_speed;
		piece->eel.stretch_step = current_object->eel_anchor.stretch_step;
		part = child_down(piece, 3);
		if (part->child == NULL)
			break;
		piece_speed += anchor_speed;
	}
	eel_anchor_draw_shadow();
}

/* Draws the eel anchor's shadow, its third piece, on its floor. */
void eel_anchor_draw_shadow(void)
{
	struct object *const shadow = child_down(current_object, 3);

	queue_sprite_in_bucket(shadow, place_sprite_at_current_floor(shadow));
}

/* Unused: an empty function. */
void eel_anchor_wait_explode_spare_return(void)
{
}

/* The shadow 'steps' children down from 'part' of an eel, on the current piece's floor. */
static void draw_eel_shadow(struct object *part, int steps)
{
	struct object *const shadow = child_down(part, steps);

	queue_sprite_in_bucket(shadow, place_sprite_at_current_floor(shadow));
}

/* An eel's head, moved along from where place_eel_piece put it by offset_x, offset_y and drawn at its
   floor with its shadow. */
static void draw_eel_head(int16_t offset_x, int16_t offset_y)
{
	current_object->projected_x += offset_x;
	current_object->projected_y_int += offset_y;
	move_object_projected(current_object);
	queue_sprite_at_floor(current_object);
	draw_eel_shadow(current_object, 1);
}

/* The next frame of 'frames' for an eel's head; after the last of 'frame_count', it rests 60 frames. */
static void next_eel_head_frame(const uint16_t *frames, int8_t frame_count)
{
	current_object->sprite_frame = frames[current_object->eel.frame_index];
	current_object->eel.frame_index++;
	if (current_object->eel.frame_index >= frame_count)
	{
		current_object->eel.frame_index = 0;
		current_object->eel.head_frame_timer = 60u;
	}
}

/* The frames after which an eel piece explodes: (speed / the anchor's speed) * 11. */
static uint16_t eel_explosion_delay(void)
{
	const struct object *const anchor = current_object->parent;

	uint16_t delay = divide_s32(current_object->speed, anchor->speed) * 11u;

	return delay;
}

/* An eel piece whose den has collapsed: it waits its turn to explode, running 'wait_handler' from now on. */
static void start_explosion_wait(handler_function wait_handler)
{
	const uint16_t delay = eel_explosion_delay();

	current_object->eel.explode_delay = delay;
	current_object->handler = wait_handler;
	wait_handler();
}

/* An eel's head, placed along the eel (place_eel_piece) and drawn at its floor with its shadow, but not
   touchable: every 4 frames its next frame (eel_head_frames, or with facing set the extend or retract
   frames as stretch_step goes out or in), resting 60 frames after each run. Once its den's bit is set
   it explodes after (speed / the anchor's speed) * 11 frames. */
void eel_head_move(void)
{
	if ((game->stage_trigger_bits & (1u << (current_object->eel_head_den_number & 31u))) != 0u)
	{
		start_explosion_wait(eel_head_explode_delay);
		return;
	}
	place_eel_piece();
	if (current_object->eel_head_facing == 0u)
	{
		if (current_object->eel.head_frame_timer-- == 0u)
		{
			current_object->eel.head_frame_timer = 3u;
			next_eel_head_frame(eel_head_frames, 3);
		}
		draw_eel_head(-12, 3);
		return;
	}
	if (current_object->eel.head_frame_timer-- == 0u)
	{
		current_object->eel.head_frame_timer = 3u;
		if (current_object->eel.stretch_step < 0)
			next_eel_head_frame(eel_head_retract_frames, 4);
		else
		{
			current_object->eel.frame_index %= 3;
			next_eel_head_frame(eel_head_extend_frames, 3);
		}
	}
	draw_eel_head(11, 0);
}

/* A body piece of an eel: placed along the eel (place_eel_piece), drawn at its floor and touchable, its
   shadow (its fourth part) at its floor; parts 2 and 3 are not drawn. Once its den's bit is set it
   explodes after (speed / the anchor's speed) * 11 frames (eel_segment_explode_delay). */
void eel_segment_move(void)
{
	if ((game->stage_trigger_bits & (1u << (current_object->eel_segment_den_number & 31u))) == 0u)
	{
		place_eel_piece();
		move_object_projected(current_object);
		queue_sprite_at_floor(current_object);
		add_to_touchable_list(current_object);
		draw_eel_shadow(current_object, 3);
		return;
	}
	start_explosion_wait(eel_segment_explode_delay);
}

/* Unused: an ending for eel_segment_move that also draws a piece's parts 2 and 3: every 3 frames each
   takes its next frame (eel_inner_part_frames by eel_part_steps, eel_part_frames), both at the piece's
   screen position and floor depth + 1; then the shadow at its floor. The live code skips parts 2 and 3,
   so they are never drawn. */
void draw_eel_piece_parts(void)
{
	struct object *const inner_part_1 = current_object->child;
	struct object *const inner_part_2 = inner_part_1->child;

	if (inner_part_1->piece_step_timer-- == 0u)
	{
		inner_part_1->piece_step_timer = 2u;
		inner_part_1->sprite_frame = eel_inner_part_frames[eel_part_steps[inner_part_1->piece_frame]];
		inner_part_1->piece_frame++;
		inner_part_1->piece_frame %= 24;
	}
	inner_part_1->screen_x = current_object->screen_x;
	inner_part_1->screen_y = current_object->screen_y;
	const uint16_t eel_depth = current_object->projected_y_int + current_object->floor_z_int - game->view_y + 1;
	queue_sprite_at_depth(inner_part_1, eel_depth);
	if (inner_part_2->piece_step_timer-- == 0u)
	{
		inner_part_2->piece_step_timer = 2u;
		inner_part_2->sprite_frame = eel_part_frames[inner_part_2->piece_frame];
		inner_part_2->piece_frame++;
		inner_part_2->piece_frame %= 31;
	}
	copy_screen_position_to(inner_part_2);
	queue_sprite_at_depth(inner_part_2, eel_depth);
	draw_eel_shadow(inner_part_2, 1);
}

/* Puts an eel piece on its anchor (projected position, z and floor_z, z raised by height_offset) with
   speed_x/speed_y from direction and speed, so the next move carries it out along the eel; wave_angle
   steps by 8 a frame and sine_table[wave_angle] x wave_amplitude is added to z and, twice, to speed_y. */
void place_eel_piece(void)
{
	const struct object *const anchor = current_object->parent;

	current_object->projected_x = anchor->projected_x;
	current_object->projected_y = anchor->projected_y;
	current_object->z = anchor->z;
	current_object->floor_z = anchor->floor_z;
	current_object->z -= current_object->eel.height_offset;
	uint32_t direction = current_object->direction;
	uint32_t speed = current_object->speed;
	current_object->speed_x = (int32_t)(sine_table[direction] * speed) >> 6; /* cut: the product wraps to 32 bits and is shifted with its sign */
	current_object->speed_y = -((int32_t)(cosine_table[direction] * speed) >> 6); /* cut: the same */
	current_object->eel.wave_angle += 8u;
	current_object->eel.wave_angle &= DIRECTION_WRAP;
	uint32_t wave_offset = sine_table[current_object->eel.wave_angle] * current_object->wave_amplitude;
	current_object->z += wave_offset;
	current_object->speed_y += wave_offset * 2u;
}

/* An eel piece waiting its turn to explode: still drawn at its floor, with the shadow
   'shadow_steps' children down; with no frame left it starts exploding. */
static void wait_eel_explosion(uint16_t explode_delay, int shadow_steps)
{
	if (explode_delay == 0u)
	{
		eel_piece_start_explosion();
		return;
	}
	unproject_object(current_object);
	queue_sprite_at_floor(current_object);
	draw_eel_shadow(current_object, shadow_steps);
}

/* An eel's head waiting its turn to explode: counts explode_delay down, still drawn at its floor with
   its shadow; then eel_piece_start_explosion. */
void eel_head_explode_delay(void)
{
	wait_eel_explosion(current_object->eel.explode_delay--, 1);
}

/* A body piece of an eel waiting its turn to explode: counts explode_delay down, still drawn at its
   floor with its shadow; then eel_piece_start_explosion. */
void eel_segment_explode_delay(void)
{
	wait_eel_explosion(current_object->eel.explode_delay--, 3);
}

/* Starts an eel piece's explosion. */
void eel_piece_start_explosion(void)
{
	current_object->projected_y_int += 24;
	current_object->eel.piece_frame_timer = 0u;
	current_object->eel.frame_index = 2;
	current_object->sprite_palette = PALETTE_UNDERWATER_BLAST | PALETTE_GROUP_2;
	current_object->sprite_flags = SPRITE_ANCHOR_FEET;
	current_object->handler = eel_piece_explode;
	play_sound(SOUND_UNDERWATER_EXPLOSION);
	eel_piece_explode();
}

/* An exploding eel piece; at the end of it the anchor has one piece less and this one is no longer
   drawn. */
void eel_piece_explode(void)
{
	if (current_object->eel.piece_frame_timer-- == 0u)
	{
		current_object->eel.piece_frame_timer = 2u;
		current_object->sprite_frame = underwater_explosion_frames[current_object->eel.frame_index];
		current_object->eel.frame_index++;
		if (current_object->eel.frame_index > 21)
		{
			struct object *const anchor = current_object->parent;

			anchor->eel_anchor_piece_count--;
			current_object->handler = eel_piece_gone;
			play_sound(SOUND_UNDERWATER_EXPLOSION);
		}
	}
	unproject_object(current_object);
	queue_sprite_at_depth(current_object, current_object->screen_y - 16u);
	eel_piece_gone();
}

/* An exploded eel piece: an empty function, so it is no longer drawn; its anchor removes it with the
   rest of the eel (eel_anchor_wait_explode). */
void eel_piece_gone(void)
{

}

/* Sets an object up as an eel den, a solid stone arch. */
static void set_up_eel_den(struct object *den)
{
	den->flags |= FLAG_BOX;
	den->hitbox_size_x = 71u;
	den->hitbox_size_y = 66u;
	den->hitbox_offset_x = -3;
	den->hitbox_offset_y = -67;
	den->hitbox_height = 40u;
	den->kind = CONTACT_SOLID_STURDY;
	den->sprite_frame = PICTURE_STAGE_10_EEL_DEN_COLLAPSE;
	den->sprite_palette = PALETTE_EEL_DEN | PALETTE_GROUP_2;
	den->health = 1;
	den->eel_den.number = den->spawn_arg_1;
	den->handler = eel_den_wait;
}

/* Unused: spawns one object (spawn_object_with_pieces) and sets it up as an eel den (set_up_eel_den). */
void spawn_eel_den(void)
{
	game->spawn_count = 1u;
	struct object *den = spawn_object_with_pieces(NULL);
	if (den == NULL)
		return;
	set_up_eel_den(den);
}

/* Sets up an eel den (set_up_eel_den). */
void eel_den_init(void)
{
	set_up_eel_den(current_object);
}

/* An eel den waiting: it collapses when chaser_object comes within 53 in y, when it is hit with no
   health left, or when its bit of stage_trigger_bits is already set: it sets that bit,
   which makes its eel explode, drops 3 rings from 24 up and crumbles (eel_den_collapse). Else drawn
   (eel_den_draw). */
void eel_den_wait(void)
{
	if ((game->stage_trigger_bits & (1u << (current_object->eel_den.number & 31u))) == 0u)
	{
		if (distance_xy_to_object(current_object, object_or_first(game->chaser_object)).y > 53 && ((current_object->flags & FLAG_TOUCHED) == 0u || current_object->health > 0))
		{
			eel_den_draw();
			return;
		}
	}
	game->stage_trigger_bits |= 1u << (current_object->eel_den.number & 31u);
	current_object->handler = eel_den_collapse;
	current_object->projected_y_int -= 24;
	game->released_ring_angle = 324u;
	game->rings_to_release = 3u;
	game->released_ring_flip = 2u;
	game->released_rings_random = 1u;
	drop_rings();
	current_object->projected_y_int += 24;
	eel_den_collapse();
}

/* A collapsing eel den: the next frame of eel_den_collapse_frames every 3 frames, then (after frame
   44) only eel_den_draw; drawn every frame. */
void eel_den_collapse(void)
{
	if (current_object->eel_den.frame_timer-- == 0u)
	{
		current_object->eel_den.frame_timer = 2u;
		current_object->sprite_frame = eel_den_collapse_frames[current_object->eel_den.frame_index];
		current_object->eel_den.frame_index++;
		if (current_object->eel_den.frame_index > 44)
			current_object->handler = eel_den_draw;
	}
	eel_den_draw();
}

/* Draws an eel den, removed off screen; it can be touched. */
void eel_den_draw(void)
{
	unproject_object(current_object);
	if (!delete_if_off_screen())
	{
		queue_sprite_at_depth(current_object, current_object->screen_y - 24u);
		add_to_touchable_list(current_object);
	}
}

/* Sets up the raft spawner of the spawn record's index: its place and floor height, the scroll position
   where it goes, and its list of rafts. No raft is on the river yet, so the last one counts as standing
   still at the spawner. */
void river_raft_spawner_init(void)
{
	const struct river_raft_spawner_record *record = river_raft_spawners[current_object->sprite_frame];

	current_object->x = FIXED(record->x);
	current_object->y = FIXED(record->y);
	current_object->floor_z = FIXED(record->floor_z);
	current_object->river_raft_spawner.end_position = record->end_position;
	current_object->river_raft_spawner.entry = record->rafts;
	current_object->river_raft_spawner.list_start = current_object->river_raft_spawner.entry;
	current_object->river_raft_spawner.last_raft_y = current_object->y;
	current_object->river_raft_spawner.last_raft_speed = 0u;
	current_object->z = current_object->floor_z;
	current_object->handler = river_raft_spawner_update;
}

/* On screen, the raft spawner moves upstream with the camera. */
static void river_raft_spawner_follow_camera(void)
{
	project_object(current_object);
	if (current_object->screen_x >= -16)
	{
		compute_camera_ground_speed();
		current_object->y -= game->camera_ground_speed >> 7;
	}
}

/* Launches the spawner's next raft (entry), with its foam, and remembers where it is and how fast. */
static void launch_river_raft(void)
{
	struct object *raft = allocate_object();
	raft->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_HANGING;
	raft->sprite_frame = PICTURE_STAGE_10_RIVER_RAFT_RAFT;
	raft->sprite_palette = PALETTE_RAFT;
	raft->hitbox_size_x = 48u;
	raft->hitbox_size_y = 136u;
	raft->direction = 0u;
	raft->river_raft.state = 0u;
	raft->sprite_offset_x = -8;
	raft->sprite_offset_y = -16;
	raft->flags = 0u;
	raft->handler = river_raft_update;
	const struct river_raft_entry *raft_entry = current_object->river_raft_spawner.entry;
	raft->y = current_object->y;
	raft->y -= FIXED(raft_entry->distance);
	raft->speed = FIXED(raft_entry->speed); /* the entry's speed is in 256ths of a pixel a frame: river_raft_update shifts it down to what y gains */
	raft->floor_block = raft_entry->floor_block;
	current_object->river_raft_spawner.entry = raft_entry + 1;
	const struct floor_block *block = floor_block_numbered(raft->floor_block);
	raft->floor_z = FIXED(block->height);
	raft->z = raft->floor_z;
	raft->x = block->x_min;
	raft->x -= FIXED(1);
	current_object->river_raft_spawner.last_raft_y = raft->y;
	current_object->river_raft_spawner.last_raft_speed = raft->speed;
	struct object *foam = object_or_held(allocate_object(), raft);
	foam->sprite_flags = raft->sprite_flags;
	foam->sprite_offset_x = raft->sprite_offset_x;
	foam->sprite_offset_y = raft->sprite_offset_y;
	foam->flags = 0u;
	foam->sprite_palette = PALETTE_RAFT_FOAM;
	foam->handler = river_raft_foam_update;
	foam->animation = river_raft_foam_animation;
	foam->animation_frame = FRAME_NONE;
	foam->animation_timer = 0;
	foam->animation_speed = 4;
	foam->parent = raft;
	raft->child = foam;
}

/* A raft spawner, removed at end_position; far enough on it unlocks the goal. When its last raft has
   drifted down to it and the waterfall is downstream, it launches its list of rafts, over again if the list
   says so. It moves upstream with the camera. */
void river_raft_spawner_update(void)
{
	if (current_object->river_raft_spawner.end_position <= game->scroll_position)
	{
		delete_current_object();
		return;
	}
	if (game->scroll_position >= 39936u)
		game->goal_unlocked = GOAL_UNLOCKED;
	current_object->river_raft_spawner.last_raft_y += current_object->river_raft_spawner.last_raft_speed >> 8;
	if (current_object->river_raft_spawner.last_raft_y >= FIXED(current_object->y_int) && object_or_first(game->group_leaders[0u])->y_int >= current_object->y_int)
	{
		while (current_object->river_raft_spawner.entry->distance >= 0 && game->free_object_count >= 2)
			launch_river_raft();
		if (current_object->river_raft_spawner.entry->distance == -32768)
			current_object->river_raft_spawner.entry = current_object->river_raft_spawner.list_start;
	}
	river_raft_spawner_follow_camera();
}

/* Removes a raft that has left the screen, and its foam. */
static void delete_river_raft(void)
{
	struct object *const foam = current_object->child;

	foam->flags |= FLAG_OUT_OF_PLAY;
	delete_current_object();
}

/* river_raft.state */
enum raft_state
{
	RAFT_START,
	RAFT_DRIFTING,
	RAFT_AT_THE_EDGE,    /* the waterfall at its far end */
	RAFT_FALLING,
	RAFT_START_AGAIN,
};

/* The raft rides 2 higher than its floor while something stands on it. */
static void float_river_raft(void)
{
	current_object->y += current_object->speed_y;
	current_object->z_int = current_object->floor_z_int;
	if ((current_object->flags & FLAG_ON_PLATFORM) != 0u)
		current_object->z_int += 2;
}

/* A raft drifting with its foam, until the waterfall is at its far end. */
static void drift_river_raft(void)
{
	float_river_raft();
	project_object(current_object);
	add_to_platform_list(current_object);
	if (object_or_first(game->group_leaders[0u])->y_int <= current_object->y_int + current_object->hitbox_size_y)
		current_object->river_raft.state++;

	int16_t draw_depth = current_object->screen_y - current_object->sprite_offset_y - 16u;

	if (draw_depth <= -16)
		draw_depth = -15;
	current_object->draw_depth = draw_depth;
	struct object *const foam = current_object->child;

	queue_sprite_at_depth(foam, current_object->draw_depth);
	queue_sprite_at_depth(current_object, current_object->draw_depth);
}

/* A raft at the edge: with the waterfall at its middle it loses its foam and tips over. */
static void ride_river_raft_to_the_edge(void)
{
	float_river_raft();
	add_to_platform_list(current_object);
	if (object_or_first(game->group_leaders[0u])->y_int <= current_object->y_int + current_object->hitbox_size_y / 2)
	{
		current_object->river_raft.state++;
		current_object->animation = river_raft_fall_animation;
		current_object->animation_frame = FRAME_NONE;
		current_object->animation_speed = 4;
		current_object->animation_timer = 0;
		current_object->sprite_frame = current_object->animation->frames[0];
		current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED;
		current_object->sprite_offset_x = 0;
		current_object->sprite_offset_y = 0;
		current_object->x_int += 22u;
		current_object->y_int += 68u;
		current_object->speed_z = 0;
		current_object->child->flags |= FLAG_OUT_OF_PLAY;
	}
	project_object(current_object);
	current_object->draw_depth = current_object->screen_y - current_object->sprite_offset_y - 16u;
	struct object *const foam = current_object->child;

	if ((foam->flags & FLAG_OUT_OF_PLAY) == 0u)
		queue_sprite_at_depth(foam, current_object->draw_depth);
	queue_sprite_at_depth(current_object, current_object->draw_depth);
}

/* A raft going over the waterfall, until it is below the screen. */
static void drop_river_raft(void)
{
	if (current_object->screen_y >= 232 || check_left_screen(current_object))
	{
		delete_current_object();
		return;
	}
	current_object->y += current_object->speed_y;
	current_object->speed_z += FIXED(1) / 8;
	current_object->z += current_object->speed_z;
	if (current_object->animation_speed >= 0 && animate(current_object).at_last_step)
		current_object->animation_speed = ANIMATION_STOPPED;
	current_object->sprite_palette = river_raft_fall_palettes[current_object->animation_frame];
	project_object(current_object);
	queue_sprite_at_depth(current_object, current_object->screen_y - current_object->sprite_offset_y - 16u);
}

/* A raft drifting down the river, a platform with its foam, sitting lower while something stands on it;
   removed off screen. When the waterfall reaches its far end and then its middle, it loses the foam and
   tips over the edge. */
void river_raft_update(void)
{
	switch (current_object->river_raft.state)
	{
	case RAFT_START:
	case RAFT_START_AGAIN:
		current_object->river_raft.state++;
		current_object->speed_y = current_object->speed >> 8;
		current_object->speed_x = 0;
		project_object(current_object);
		return;
	case RAFT_DRIFTING:
		if (check_left_screen(current_object))
		{
			delete_river_raft();
			return;
		}
		drift_river_raft();
		return;
	case RAFT_AT_THE_EDGE:
		if (check_left_screen(current_object))
		{
			delete_river_raft();
			return;
		}
		ride_river_raft_to_the_edge();
		return;
	case RAFT_FALLING:
		drop_river_raft();
		return;
	}
}

/* A raft's foam: stays on its raft and animates; the raft draws it, and takes it out of play when it leaves
   the screen or tips over. */
void river_raft_foam_update(void)
{
	if ((current_object->flags & FLAG_OUT_OF_PLAY) != 0u)
	{
		delete_current_object();
		return;
	}
	const struct object *raft = current_object->parent;
	current_object->screen_x = raft->screen_x;
	current_object->screen_y = raft->screen_y;
	animate(current_object);
}

/* Unused: sets up a sprite that stands on its floor with a recoloured copy of itself and two clip
   entries. */
void clipped_copy_sprite_start(void)
{
	current_object->sprite_flags = SPRITE_ANCHOR_FEET;
	current_object->sprite_scale = SCALE_FULL;
	current_object->sprite_frame = PICTURE_STAGE_05_CAGE_BAR_BREAK;
	current_object->sprite_palette = PALETTE_CLIPPED_SPRITE;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 0;
	current_object->flags = 0u;
	find_floor(current_object);
	current_object->z = current_object->floor_z;
	project_object(current_object);
	if (game->free_object_count <= 0 || game->free_piece_count < 2)
		return;
	struct object *copy = take_free_object();
	copy_object(copy, current_object);
	copy->sprite_palette |= PALETTE_MARK;
	copy->sprite_palette &= PALETTE_MARK | PALETTE_COLOURS;
	current_object->clipped_copy_sprite.copy_object = copy;
	add_clip_entry(add_clip_entry(current_object));
	current_object->handler = clipped_copy_sprite_update;
}

/* Unused: draws that sprite, cut a little above its floor, and its copy, until it leaves the screen. */
void clipped_copy_sprite_update(void)
{
	if (!check_left_screen(current_object))
	{
		update_screen_position(current_object);
		current_object->draw_depth = point_to_screen(current_object->floor_z, current_object->projected_y);

		struct object *const second_clip = current_object->child->child;
		struct object *const first_clip = current_object->child;
		struct object *const copy = current_object->clipped_copy_sprite.copy_object;
		const uint16_t depth = current_object->draw_depth;

		queue_sprite_at_depth(second_clip, depth);
		queue_sprite_at_depth(current_object, current_object->draw_depth);
		const uint32_t cut_line = point_to_screen(current_object->floor_z - FIXED(96), current_object->projected_y);
		first_clip->sprite_flags &= ~SPRITE_UNDER_KIND;
		first_clip->sprite_flags |= cut_line & SPRITE_UNDER_KIND;
		queue_sprite_at_depth(first_clip, current_object->draw_depth);
		copy->screen_x = current_object->screen_x;
		copy->screen_y = current_object->screen_y;
		queue_sprite_at_depth(copy, current_object->draw_depth);
		return;
	}
	push_free_object(current_object->clipped_copy_sprite.copy_object);
	struct object *const first_clip = current_object->child;
	free_piece(first_clip->child);
	free_piece(first_clip);
	delete_current_object();
}

/* Sets up the invisible front of geysers of the spawn's index, with its list of single geysers, its path
   and its pattern of rows; with an object free, its box that hurts. */
void geyser_front_init(void)
{
	const struct geyser_front_record *record = geyser_fronts[current_object->sprite_frame];

	current_object->z = FIXED(record->start_z);
	current_object->geyser_front.top_height = record->top_height;
	current_object->geyser_front.next_listed_geyser = record->geysers;
	current_object->geyser_front.path = record->path;
	find_floor(current_object);
	current_object->geyser_row_z = current_object->z_int + GEYSER_ROW_RISE;
	project_object(current_object);
	current_object->geyser_front.fixed_projected_x = FIXED(current_object->projected_x);
	current_object->geyser_front.row_pattern = geyser_row_patterns[current_object->sprite_frame];
	current_object->chaser.holding_back = false;
	current_object->chaser.wait_timer = 0;
	game->geyser_front_start = false;
	current_object->geyser_front.sound_timer = 0;
	struct object *hazard_box = take_free_object();
	if (hazard_box != NULL)
	{
		hazard_box->hitbox_height = 64u;
		hazard_box->hitbox_size_x = 48u;
		hazard_box->hitbox_size_y = 192u;
		hazard_box->flags = FLAG_BOX;
		hazard_box->hitbox_offset_x = 0;
		hazard_box->hitbox_offset_y = 0;
		hazard_box->direction = DIRECTION_MINUS_X;
		hazard_box->kind = CONTACT_GEYSER_FRONT;
		current_object->child = hazard_box;
		current_object->handler = geyser_front_wait;
	}
}

/* The geyser front before it rises: it makes its listed geysers as the scroll reaches them, and starts once
   geyser_front_start is set or the scroll is far enough. */
void geyser_front_wait(void)
{
	spawn_listed_geyser(current_object);
	if (!game->geyser_front_start)
	{
		const uint16_t start_position = current_object->sprite_frame != 0u ? 33792u : 25856u;

		if (game->scroll_position < start_position)
			return;
	}
	current_object->handler = geyser_front_rise;
}

/* A chaser keeps its base speed while it is 'close'; left behind, it stops waiting and holding back, and
   catches up. */
static int16_t speed_to_keep_up(struct object *chaser, bool close)
{
	if (close)
		return chaser->chaser.base_speed;
	chaser_stop_waiting(chaser);
	return chaser_catch_up_speed(chaser);
}

/* The rising geyser front, a chaser: it follows its path while play goes on, and holds back while a player
   is in trouble, is dropping in, or none is in play. */
void geyser_front_rise(void)
{
	if (chaser_reads_path(FRONT_STARTED, 304))
		geyser_front_read_script();
	else
		geyser_front_rise_step();
}

/* The geyser front's path: with no wait left, once scroll_position reaches the entry's position or the
   front has risen to its z limit, it loads the entry's screen_threshold, catch_up_factor, base_speed and
   wait_timer, or at the path's end frees its hazard box and is removed; then geyser_front_rise_step. */
void geyser_front_read_script(void)
{
	if (current_object->chaser.wait_timer == 0)
	{
		const struct chase_step_with_limit *step = current_object->geyser_front.path;

		if (game->scroll_position >= step->position || step->limit >= current_object->z_int)
		{
			if (step->catch_up_factor < 0)
			{
				push_free_object(current_object->child);
				delete_current_object();
				return;
			}
			load_chaser_step(current_object, step->screen_threshold, step->catch_up_factor, step->base_speed, step->wait);
			current_object->geyser_front.path = step + 1;
		}
	}
	geyser_front_rise_step();
}

/* base_speed while within screen_threshold of the screen's top; further down it catches up. */
static int16_t geyser_front_chase_speed(struct object *front)
{
	update_screen_position(front);
	return speed_to_keep_up(front, front->screen_y <= front->chaser.screen_threshold);
}

/* A step of the geyser front: it keeps its speed while close and catches up with the camera when left
   behind; then it climbs the floor's slope with its box below it, makes a row of geysers every 48 of rise,
   and at its top the line of geysers. */
void geyser_front_rise_step(void)
{
	int16_t speed = 0;

	if (chaser_hold_ends(current_object, game->no_player_in_play))
		speed = chaser_catch_up_speed(current_object);
	else
		speed = geyser_front_chase_speed(current_object);
	game->chaser_speed = speed;
	if (current_object->chaser.wait_timer-- <= 1)
	{
		const struct climb_wall *wall = climb_wall_under(current_object);
		const uint32_t slope_step = ((uint32_t)wall->x_per_rise * game->chaser_speed) >> 4; /* cut: shifted without sign */
		current_object->chaser.wait_timer = 0;
		current_object->z -= chaser_step();
		if (wall->axis != 0u)
			current_object->geyser_front.fixed_projected_x -= slope_step;
		else
			current_object->geyser_front.fixed_projected_x += slope_step;
		current_object->projected_x = current_object->geyser_front.projected_x_whole;
		current_object->projected_y -= slope_step >> 1;
		uint32_t point_x = current_object->geyser_front.fixed_projected_x;
		uint32_t point_y = current_object->projected_y * 2u;

		unproject_point(&point_x, &point_y);
		current_object->x = point_x;
		current_object->y = point_y;
	}
	struct object *const hazard_box = current_object->child;

	hazard_box->x = current_object->x;
	hazard_box->x_int -= 16u;
	hazard_box->y = current_object->y;
	hazard_box->z = current_object->z;
	hazard_box->z_int += hazard_box->hitbox_height;
	hazard_box->z_int += 96u;
	add_to_touchable_list(hazard_box);
	spawn_listed_geyser(current_object);
	current_object->flags &= ~FRONT_ROW_SPAWNED;
	if (current_object->z_int <= current_object->geyser_front.top_height)
	{
		current_object->geyser_front.top_height = 0;
		spawn_geyser_line(current_object);
		geyser_front_spawn_geyser_row(current_object);
		return;
	}
	if (current_object->geyser_row_z - current_object->z_int < GEYSER_ROW_RISE)
	{
		geyser_front_rise_sound(current_object);
		return;
	}
	geyser_front_spawn_geyser_row(current_object);
}

/* A row of five geysers across the front, each with its own delay; the geysers of earlier rows then go one
   depth back. */
void geyser_front_spawn_geyser_row(struct object *front)
{
	front->flags |= FRONT_ROW_SPAWNED;
	front->geyser_row_z = front->z_int;
	game->geysers_left = 5;
	if (game->free_object_count < game->geysers_left)
		return;
	game->geyser_y = front->y;
	game->geyser_y_int += 16;
	const uint8_t *row_pattern = front->geyser_front.row_pattern;
	game->geyser_delay_cursor = &geyser_row_delays[row_pattern[0] * 5u];
	front->geyser_front.row_pattern = row_pattern + 1;
	for (; game->geysers_left > 0; game->geysers_left--)
	{
		const uint32_t y = game->geyser_y;
		const uint16_t wait = *game->geyser_delay_cursor;

		game->geyser_y_int += 46;
		game->geyser_delay_cursor++;
		spawn_geyser(front, front->x, y, front->z, wait);
	}
	geyser_front_rise_sound(front);
}

/* The geyser front's rumble, while it is on screen. */
void geyser_front_rise_sound(struct object *front)
{
	if (front->screen_y <= 304 && front->geyser_front.sound_timer-- <= 1)
	{
		front->geyser_front.sound_timer = 50;
		play_sound(SOUND_WIND);
	}
}

/* Makes the front's next listed geyser once the scroll reaches it; it waits for its own place in the
   scroll. */
void spawn_listed_geyser(struct object *front)
{
	const struct listed_geyser *record = front->geyser_front.next_listed_geyser;

	if (record->position > game->scroll_position)
		return;
	front->geyser_front.next_listed_geyser = record + 1;
	struct object *geyser = spawn_geyser(front, FIXED(record->x), FIXED(record->y), FIXED(record->z), record->erupt_position);
	if (geyser != NULL)
	{
		geyser->flags |= GEYSER_LISTED;
		geyser->animation_speed = 32;
	}
}

/* Makes a geyser that hurts, waiting 'wait' under the front; NULL with no free object. */
struct object *spawn_geyser(struct object *front, uint32_t x, uint32_t y, uint32_t z, uint16_t wait)
{
	struct object *geyser = allocate_object();

	if (geyser != NULL)
	{
		geyser->x = x;
		geyser->y = y;
		geyser->z = z;
		geyser->geyser.erupt_position = wait; /* for one of a row, its erupt_delay */
		geyser->sprite_flags = VIDEO_SPRITE_UNZOOMED;
		geyser->sprite_frame = PICTURE_STAGE_10_GEYSER_BURST;
		geyser->sprite_palette = PALETTE_GEYSER;
		geyser->hitbox_size_x = 32u;
		geyser->hitbox_size_y = 48u;
		geyser->hitbox_height = 32u;
		geyser->kind = CONTACT_GEYSER;
		geyser->geyser.draw_depth = 239u;
		geyser->handler = geyser_wait;
		geyser->direction = DIRECTION_MINUS_X;
		geyser->sprite_offset_x = 0;
		geyser->sprite_offset_y = -16;
		geyser->flags = FLAG_BOX;
		geyser->hitbox_offset_x = -5;
		geyser->hitbox_offset_y = -24;
		geyser->parent = front;
		geyser->animation_speed = 8;
		geyser->animation_timer = 0;
		geyser->animation_frame = FRAME_NONE;
		geyser->animation = geyser_animation;
	}
	return geyser;
}

/* A geyser waiting to erupt: a listed one is drawn and waits for the scroll; one of a row counts down
   unseen, a depth back with every new row. Neither does while the front holds back. */
void geyser_wait(void)
{
	project_object(current_object);
	current_object->anchor_x = current_object->projected_x;
	current_object->anchor_y = current_object->projected_y_int;
	if ((current_object->flags & GEYSER_LISTED) != 0u)
	{
		if (!current_object->parent->chaser.holding_back && current_object->geyser.erupt_position <= game->scroll_position)
			current_object->handler = geyser_erupt;
		queue_sprite(current_object);
		return;
	}
	if ((current_object->parent->flags & FRONT_ROW_SPAWNED) != 0u)
		current_object->geyser.draw_depth--;
	if (!current_object->parent->chaser.holding_back && current_object->geyser.erupt_delay-- <= 1)
		current_object->handler = geyser_erupt;
}

/* Whether a geyser's eruption has got to its frame 'frame'; FRAME_NONE, before the first, has not. */
static bool geyser_reached_frame(uint8_t frame)
{
	return current_object->animation_frame != FRAME_NONE && current_object->animation_frame >= frame;
}

/* An erupting geyser: the ground cracks, then the jet of water, which can be touched; removed below the
   screen. */
void geyser_erupt(void)
{
	if (geyser_reached_frame(3u))
		current_object->animation_speed = 2;
	if (animate_around_anchor(current_object))
		current_object->animation = geyser_jet_animation;
	if (current_object->animation_frame == 3u && current_object->animation_timer == current_object->animation_speed)
		play_sound(SOUND_BLAST);
	update_screen_position(current_object);
	if (current_object->screen_y > 384)
	{
		delete_current_object();
		return;
	}
	if (current_object->animation == geyser_jet_animation || geyser_reached_frame(4u))
		add_to_touchable_list(current_object);
	if ((current_object->parent->flags & FRONT_ROW_SPAWNED) != 0u)
		current_object->geyser.draw_depth--;
	if ((current_object->flags & GEYSER_LISTED) != 0u || (current_object->animation != geyser_jet_animation && !geyser_reached_frame(4u)))
	{
		queue_sprite(current_object);
		return;
	}
	queue_sprite_at_depth(current_object, current_object->geyser.draw_depth);
}

/* Spawns the waterfall as a group leader from its record, a sprite of many parts. With no piece free for
   the parts it is left unset. False with no object free. */
bool spawn_waterfall(const struct leader_spawn *record)
{
	struct object *waterfall = allocate_object_outside_loop();
	if (waterfall == NULL)
		return false;
	if (game->free_piece_count == 0)
		return true;
	game->group_leaders[record->leader & 3u] = waterfall;
	waterfall->x = FIXED(record->x);
	waterfall->y = FIXED(record->y);
	waterfall->z = FIXED(record->z);
	waterfall->floor_z = waterfall->z;
	waterfall->direction = record->direction;
	waterfall->waterfall.path = record->path;
	waterfall->handler = waterfall_move;
	waterfall->sprite_flags = VIDEO_SPRITE_PARTS_UNZOOMED | SPRITE_ANCHOR_HANGING;
	waterfall->flags = 0u;
	waterfall->sprite_offset_x = 0;
	waterfall->sprite_offset_y = 0;
	waterfall->chaser.holding_back = false;
	waterfall->waterfall.sound_timer = 0u;
	waterfall->chaser.wait_timer = 1;
	waterfall->animation = waterfall_animation;
	waterfall->animation_frame = 0u;
	waterfall->animation_speed = 3;
	waterfall->animation_timer = 0;
	struct object *parts = allocate_piece();
	waterfall->part_list = hold_part_list(parts, waterfall_parts);
	return true;
}

/* The waterfall, a chaser moving up the river: it follows its path while play goes on, and holds back while
   a player is in trouble, is dropping in, or none is in play. */
void waterfall_move(void)
{
	if (chaser_reads_path(FLAG_CHASE_STARTED, 352))
		waterfall_read_script();
	else
		waterfall_move_step();
}

/* The waterfall's path: once wait_timer has run out and scroll_position reaches the entry's position it
   loads the entry's screen_threshold, catch_up_factor, base_speed and wait_timer, or at the path's end
   frees its part list and is removed; then waterfall_move_step. */
void waterfall_read_script(void)
{
	if (current_object->chaser.wait_timer-- <= 1)
	{
		const struct chase_step_at_scroll *step = current_object->waterfall.path;

		current_object->chaser.wait_timer = 0;
		if (game->scroll_position >= step->position)
		{
			if (step->catch_up_factor < 0)
			{
				free_piece(part_list_holder(current_object->part_list));
				delete_current_object();
				return;
			}
			load_chaser_step(current_object, step->screen_threshold, step->catch_up_factor, step->base_speed, step->wait);
			current_object->waterfall.path = step + 1;
		}
	}
	waterfall_move_step();
}

/* The waterfall keeps its speed while on screen; left behind, it catches up. */
static int16_t waterfall_chase_speed(void)
{
	const bool on_screen = current_object->screen_x <= current_object->chaser.screen_threshold && current_object->screen_y <= 224;

	return speed_to_keep_up(current_object, on_screen);
}

/* A step of the waterfall: it moves up the river, starts the geyser front from far enough, roars every
   second unless the map is shown, and is drawn. */
void waterfall_move_step(void)
{
	int16_t speed = 0;

	find_floor(current_object);
	project_object(current_object);
	if (chaser_hold_ends(current_object, game->no_player_in_play))
		speed = chaser_catch_up_speed(current_object);
	else
		speed = waterfall_chase_speed();
	game->chaser_speed = speed;
	if (current_object->chaser.wait_timer <= 0)
		current_object->y -= chaser_step();
	if (current_object->y_int <= 5248)
		game->geyser_front_start = true;
	if (!game->map_screen_active && current_object->waterfall.sound_timer-- <= 1)
	{
		current_object->waterfall.sound_timer = 60u;
		play_sound(SOUND_FLOW);
	}
	animate_all_parts(current_object);
	queue_sprite_at_depth(current_object, current_object->screen_y - 96u);
}

/* the river's state */
enum water_state
{
	WATER_PLACE,
	WATER_AHEAD_OF_THE_FALL,
	WATER_REACHED,    /* takes its clip entries */
	WATER_CUT,        /* cut at the waterfall's line */
	WATER_PLACE_AGAIN,
};

/* A row of river water drawn whole, in step with the waterfall; removed below the screen. */
static void draw_river_water_row(void)
{
	if (current_object->screen_y > 232)
	{
		delete_current_object();
		return;
	}
	current_object->sprite_frame = current_object->animation->frames[current_object->parent->animation_frame];
	update_screen_position(current_object);
	if (current_object->screen_x < -16 || current_object->screen_x >= 401 || current_object->screen_y <= -176)
		return;
	queue_sprite_at_depth(current_object, current_object->screen_y + current_object->group_member.depth_offset);
}

/* The row moves on once the waterfall reaches it. */
static void check_waterfall_reached_row(void)
{
	if (current_object->parent->y_int <= current_object->y_int)
		current_object->member_state++;
}

/* A row of the river's water. Once the waterfall reaches it, two clip entries cut it at the waterfall's
   line; with the waterfall well past, it goes. */
void river_water_update(void)
{
	const struct object *waterfall = NULL;

	switch (current_object->member_state)
	{
	case WATER_PLACE:
	case WATER_PLACE_AGAIN:
		project_object(current_object);
		current_object->member_state++;
		check_waterfall_reached_row();
		draw_river_water_row();
		return;
	case WATER_AHEAD_OF_THE_FALL:
		check_waterfall_reached_row();
		draw_river_water_row();
		return;
	case WATER_REACHED:
		if (game->free_piece_count < 2)
		{
			draw_river_water_row();
			return;
		}
		current_object->member_state++;
		add_clip_entry(add_clip_entry(current_object));
		/* fall through */
	case WATER_CUT:
		current_object->sprite_frame = current_object->animation->frames[current_object->parent->animation_frame];
		update_screen_position(current_object);
		waterfall = current_object->parent;
		if (current_object->y_int - 92 < waterfall->y_int)
		{
			uint32_t clip_x = current_object->x;
			uint32_t clip_y = waterfall->y;

			project_point(current_object->floor_z, &clip_x, &clip_y);
			current_object->child->clip_right = clip_x;
			if (current_object->screen_x >= -16 && current_object->screen_x < 401)
			{
				/* the second clip entry, the row, then the first clip entry */
				current_object->draw_depth = current_object->screen_y + current_object->group_member.depth_offset;
				struct object *const second_clip = current_object->child->child;
				struct object *const first_clip = current_object->child;

				queue_sprite_at_depth(second_clip, current_object->draw_depth);
				queue_sprite_at_depth(current_object, current_object->draw_depth);
				queue_sprite_at_depth(first_clip, current_object->draw_depth);
			}
			return;
		}
		free_piece(current_object->child);
		free_piece(current_object->child->child);
		delete_current_object();
		return;
	}
}

/* Sets up a stone block at the place of the spawn's index. */
void stone_block_init(void)
{
	const struct stone_block_position *record = &stone_block_positions[current_object->sprite_frame];

	current_object->x = FIXED(record->x);
	current_object->y = FIXED(record->y);
	current_object->z = FIXED(record->z);
	current_object->stone_block.depth_offset = record->depth_offset;
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED;
	current_object->sprite_frame = PICTURE_STAGE_10_STONE_BLOCK_BLOCK;
	current_object->sprite_palette = PALETTE_STONE_BLOCK;
	current_object->flags = 0u;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 0;
	project_object(current_object);
	current_object->handler = stone_block_draw;
}

/* A stone block, drawn until it leaves the screen. */
void stone_block_draw(void)
{
	if (check_left_screen(current_object))
	{
		delete_current_object();
		return;
	}
	update_screen_position(current_object);
	queue_sprite_at_depth(current_object, current_object->screen_y + current_object->stone_block.depth_offset);
}

/* When the geyser front reaches its top: makes the invisible geyser line of the front's index, at its
   starting place and on its path. */
void spawn_geyser_line(struct object *front)
{
	struct object *line = allocate_object();

	if (line == NULL)
		return;
	const struct geyser_line_start *start = &geyser_line_starts[front->sprite_frame];
	line->x = FIXED(start->x);
	line->y = FIXED(start->y);
	line->z = FIXED(start->z);
	line->floor_z = line->z;
	line->geyser_line.path = start->path;
	line->chaser.holding_back = false;
	line->chaser.wait_timer = 0;
	line->flags = 0u;
	line->handler = geyser_line_move;
	line->geyser_line.travel = 0;
}

/* Moves the geyser line up, a burst every 768 of travel. While it is above the screen's top the distance comes out
   GEYSER_LINE_SHORTFALL short (kept bug). */
static void advance_geyser_line(bool above_screen)
{
	const int32_t distance = current_object->geyser_line.speed - (above_screen ? GEYSER_LINE_SHORTFALL : 0);

	current_object->geyser_line.travel += distance;
	current_object->y -= distance * CHASER_SPEED_UNIT;
	if (current_object->geyser_line.travel >= 768)
	{
		spawn_geyser_burst();
		current_object->geyser_line.travel = 0;
	}
}

/* The invisible geyser line: it follows its script, bursting as it goes and once more at the end. After a
   player mishap it stands still for a while. */
void geyser_line_move(void)
{
	if (!current_object->chaser.holding_back)
	{
		if (chase_held_back())
		{
			current_object->chaser.holding_back = true;
			current_object->chaser.hold_start_position = game->scroll_position;
			current_object->chaser.hold_timer = 255u;
		}
		else if (current_object->chaser.wait_timer-- <= 1)
		{
			const struct geyser_line_step *step = current_object->geyser_line.path;

			current_object->chaser.wait_timer = 0;
			if (game->scroll_position >= step->position || current_object->y_int <= step->y_limit)
			{
				if (step->wait < 0)
				{
					spawn_geyser_burst();
					delete_current_object();
					return;
				}
				current_object->geyser_line.speed = step->speed;
				current_object->chaser.wait_timer = step->wait;
				current_object->geyser_line.path = step + 1;
			}
		}
	}
	project_object(current_object);
	const bool above_screen = current_object->projected_y + current_object->z < 0;

	if (current_object->chaser.holding_back)
	{
		if (!chaser_hold_over(current_object, game->no_player_in_play))
			return;
		current_object->chaser.holding_back = false;
	}
	advance_geyser_line(above_screen);
}

/* Makes a geyser burst, which hurts, at the line's place. */
void spawn_geyser_burst(void)
{
	struct object *burst = allocate_object();

	if (burst == NULL)
		return;
	burst->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
	burst->sprite_palette = PALETTE_GEYSER_BURST;
	burst->handler = geyser_burst_start;
	burst->hitbox_size_x = 48u;
	burst->hitbox_size_y = 48u;
	burst->hitbox_offset_x = 0;
	burst->hitbox_offset_y = 0;
	burst->sprite_offset_x = 20;
	burst->sprite_offset_y = 8;
	burst->hitbox_height = 160u;
	burst->flags = FLAG_BOX;
	burst->kind = CONTACT_GEYSER_FRONT;
	burst->direction = DIRECTION_PLUS_X;
	burst->animation = geyser_burst_animation;
	burst->animation_frame = FRAME_NONE;
	burst->animation_speed = 6;
	burst->animation_timer = 0;
	burst->x = current_object->x;
	burst->y = current_object->y;
	burst->z = current_object->z;
}

/* Places a geyser burst on screen; it erupts from the next frame on. */
void geyser_burst_start(void)
{
	project_object(current_object);
	current_object->handler = geyser_burst_erupt;
}

/* A geyser burst: the ground cracks and bursts, then it sprays, and only then can it be touched; removed
   off screen. */
void geyser_burst_erupt(void)
{
	if (is_off_screen(current_object))
	{
		delete_current_object();
		return;
	}
	const bool at_last_step = animate(current_object).at_last_step;
	if (current_object->animation != geyser_burst_spray_animation)
	{
		if (current_object->animation_frame == 4u)
			current_object->animation_speed = 2;
		else if (at_last_step)
			current_object->animation = geyser_burst_spray_animation;
	}
	if (current_object->animation != geyser_burst_spray_animation && current_object->animation_frame == 4u && current_object->animation_speed == current_object->animation_timer)
		play_sound(SOUND_BLAST);
	update_screen_position(current_object);
	if (current_object->animation == geyser_burst_spray_animation)
		add_to_touchable_list(current_object);
	queue_sprite_at_depth(current_object, current_object->screen_y - 16u);
}

/* Sets up the propeller machine as the chaser, a sprite of many parts with a zone behind it; with no object
   free for its parts it tries again next frame. */
void propeller_machine_init(void)
{
	current_object->propeller_machine.path = propeller_machine_path;
	current_object->sprite_flags = VIDEO_SPRITE_PARTS_UNZOOMED | SPRITE_ANCHOR_FEET;
	current_object->kind = CONTACT_ROLLER;
	current_object->flags = FLAG_SENDS_ITS_WAY | FLAG_BOX;
	current_object->hitbox_size_x = 242u;
	current_object->hitbox_size_y = 128u;
	current_object->direction = DIRECTION_PLUS_Y;
	current_object->hitbox_height = 240u;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = -8;
	current_object->hitbox_offset_x = -8;
	current_object->hitbox_offset_y = -112;
	game->chaser_object = current_object;
	current_object->propeller_machine.sound_timer = 0u;
	current_object->propeller_animation = propeller_machine_animation;
	current_object->animation_frame = 0u;
	current_object->animation_speed = 5;
	current_object->animation_timer = 0;
	current_object->chaser.holding_back = false;
	current_object->chaser.wait_timer = 0;
	find_floor(current_object);
	current_object->z = current_object->floor_z;
	project_object(current_object);
	current_object->handler = propeller_machine_init;
	struct object *parts = take_free_object();
	if (parts != NULL)
	{
		current_object->part_list = hold_part_list(parts, propeller_machine_parts);
		spawn_chaser_back_zone(0u);
		current_object->handler = propeller_machine_chase;
	}
}

/* The propeller machine, a chaser moving down the river: it follows its path while play goes on, and holds
   back while a player is in trouble, is dropping in, or none is in play. */
void propeller_machine_chase(void)
{
	if (chaser_reads_path(FLAG_CHASE_STARTED, -80))
		propeller_machine_read_script();
	else
		propeller_machine_chase_step(current_object);
}

/* The propeller machine's path: the next entry once its wait is over and the scroll or the machine has
   reached it; at the path's end it is removed with its parts. */
void propeller_machine_read_script(void)
{
	if (current_object->chaser.wait_timer-- <= 1)
	{
		const struct chase_step_with_limit *step = current_object->propeller_machine.path;

		current_object->chaser.wait_timer = 0;
		if (step->position <= game->scroll_position || current_object->y_int >= step->limit)
		{
			if (step->catch_up_factor < 0)
			{
				struct object *const parts = part_list_holder(current_object->part_list);

				push_free_object(parts);
				delete_current_object();
				return;
			}
			load_chaser_step(current_object, step->screen_threshold, step->catch_up_factor, step->base_speed, step->wait);
			current_object->propeller_machine.path = step + 1;
		}
	}
	propeller_machine_chase_step(current_object);
}

/* The next step of the machine's animation: the frame of part 4 and of parts 6 and 9, in its part list. */
static void turn_propellers(struct object *object)
{
	const struct propeller_machine_animation *animation = object->propeller_animation;
	uint16_t next_frame = object->animation_frame + 1u;

	if (animation->last_frame < next_frame)
		next_frame = 0u;
	object->animation_frame = next_frame;
	const struct propeller_machine_animation_step *frame_entry = &animation->steps[next_frame];
	struct sprite_part *parts = part_list_of(object)->parts;
	parts[4].frame = frame_entry->part_4_frame;
	parts[6].frame = frame_entry->parts_6_9_frame;
	parts[9].frame = frame_entry->parts_6_9_frame;
}

/* A step of the propeller machine: it moves at its speed, catching up when left behind, and turns its
   propellers. Far down the river its box is lower and then the geyser front starts. */
void propeller_machine_chase_step(struct object *object)
{
	chaser_hold_ends(object, game->no_player_in_play);
	if (object->chaser.wait_timer <= 0)
	{
		int16_t move_speed = 0;

		if (object->chaser.screen_threshold <= object->screen_x)
			move_speed = object->chaser.base_speed;
		else
		{
			compute_camera_slope_speed(0);
			move_speed = chaser_speed_behind(object, game->camera_slope_speed_int);
		}
		game->chaser_speed = move_speed;
		object->y += chaser_step();
	}
	if (object->animation_timer-- <= 1)
	{
		object->animation_timer = object->animation_speed;
		turn_propellers(object);
	}
	if (object->y_int >= 7088)
		game->geyser_front_start = true;
	if (object->y_int >= 6912)
		object->hitbox_height = 104u;
	if (object->screen_y < 304)
	{
		if (object->screen_x < -128)
			object->propeller_machine.sound_timer = 0u;
		else if (object->propeller_machine.sound_timer-- <= 1)
		{
			object->propeller_machine.sound_timer = 60u;
			play_sound(SOUND_RUMBLE);
		}
	}
	find_floor(object);
	object->z = object->floor_z;
	project_object(object);
	add_to_zone_list(object);
	/* who stands on it goes by this for its depth */
	object->draw_depth = object->screen_y - 64u;
	queue_sprite_at_depth(object, object->draw_depth);
}

/* Sets up the barred gate. */
void barred_gate_init(void)
{
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_FROM_TOP;
	current_object->sprite_frame = PICTURE_STAGE_10_BARRED_GATE_CLOSE;
	current_object->sprite_palette = PALETTE_BARRED_GATE;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = -73;
	current_object->flags = 0u;
	current_object->animation = barred_gate_animation;
	current_object->animation_frame = 0u;
	current_object->animation_speed = 2;
	current_object->animation_timer = 0;
	current_object->z = FIXED(344);
	project_object(current_object);
	current_object->anchor_x = current_object->projected_x;
	current_object->anchor_y = current_object->projected_y_int;
	current_object->handler = barred_gate_update;
}

/* The barred gate: it closes once barred_gate_closing is set, with a sound; removed off screen. */
void barred_gate_update(void)
{
	if (check_left_screen_margin(current_object, 80u))
	{
		delete_current_object();
		return;
	}
	if (current_object->animation_frame != FRAME_NONE && game->barred_gate_closing && animate(current_object).at_last_step)
	{
		current_object->animation_frame = FRAME_NONE;
		play_sound(SOUND_STAB);
	}
	update_screen_position(current_object);
	queue_sprite_at_depth(current_object, current_object->screen_y - 64u);
}

/* Sets up the scene anchor at the place of the spawn's index, as scene_object. */
void scene_anchor_init(void)
{
	const struct object_start_place *record = &scene_anchor_positions[current_object->sprite_frame];

	current_object->x = FIXED(record->x);
	current_object->y = FIXED(record->y);
	current_object->floor_z = FIXED(record->floor_z);
	current_object->scene_anchor.end_position = record->end_position;
	current_object->handler = scene_anchor_update;
	game->scene_object = current_object;
}

/* The scene anchor, removed at end_position: it stays at one height on screen, and the players caught on
   the rope bridge drift toward it. */
void scene_anchor_update(void)
{
	if (current_object->scene_anchor.end_position <= game->scroll_position)
	{
		delete_current_object();
		return;
	}
	uint32_t point_x = current_object->x;
	uint32_t point_y = current_object->y;
	project_point(current_object->floor_z, &point_x, &point_y);
	current_object->z = FIXED(current_object->floor_z_int + 160 - point_y);
}

/* Sets up the railing spawner. */
void railing_spawner_init(void)
{
	current_object->railing_spawner.last_spawn_position = 0u;
	current_object->z = FIXED(1312);
	current_object->handler = railing_spawner_update;
}

/* The railing spawner: every 2048 of scroll it lays ten more railing segments, each after the last ones. */
void railing_spawner_update(void)
{
	struct object *segment = NULL;

	if (game->scroll_position >= 20480u)
	{
		delete_current_object();
		return;
	}
	if (scrolled_since(current_object->railing_spawner.last_spawn_position) < 2048 || game->free_object_count < 10)
		return;
	current_object->railing_spawner.last_spawn_position = game->scroll_position;
	game->railing_segments_left = 10;
	current_object->y_int += game->railing_segments_left * 184;
	game->railing_segment_y = current_object->y;
	for (; game->railing_segments_left > 0; game->railing_segments_left--)
	{
		segment = object_or_held(allocate_object(), segment);
		segment->sprite_flags = VIDEO_SPRITE_PARTS_UNZOOMED | SPRITE_FROM_LEFT;
		segment->part_list = railing_parts;
		segment->flags = 0u;
		segment->sprite_offset_x = 0;
		segment->sprite_offset_y = 4;
		segment->handler = railing_segment_start;
		game->railing_segment_y_int -= 184;
		segment->x = current_object->x;
		segment->y = game->railing_segment_y;
		segment->z = current_object->z;
	}
}

/* Places a railing segment on screen; it is drawn from the next frame on. */
void railing_segment_start(void)
{
	project_object(current_object);
	current_object->handler = railing_segment_draw;
}

/* A railing segment, drawn while on screen; removed off screen or far enough on. */
void railing_segment_draw(void)
{
	if (game->scroll_position >= 26368u || check_left_screen_margin(current_object, 136u))
	{
		delete_current_object();
		return;
	}
	update_screen_position(current_object);
	if (current_object->screen_x < -136 || current_object->screen_x >= 320)
		return;
	queue_sprite_at_depth(current_object, current_object->screen_y + 64u);
}

/* a rope bridge plank's state */
enum plank_state
{
	PLANK_PLACE,
	PLANK_STANDING,
	PLANK_FALLING,
	PLANK_PLACE_AGAIN,
};

/* The plank's kind that says its bridge is the wide one */
#define WIDE_PLANK_KIND 2u

/* Gives a plank its two ropes, placed for its bridge's width. */
static void spawn_plank_ropes(void)
{
	const struct rope_bridge_rope_offset *rope_offset = current_object->kind == WIDE_PLANK_KIND ? wide_rope_bridge_rope_offsets : rope_bridge_rope_offsets;
	struct object *above = current_object, *rope = NULL;
	uint32_t i = 0;

	for (i = 0; i < 2u; i++, rope_offset++)
	{
		rope = object_or_held(allocate_piece(), rope);
		rope->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
		rope->sprite_palette = PALETTE_PLANK_ROPE;
		rope->sprite_frame = PICTURE_STAGE_10_ROPE_BRIDGE_ROPE;
		rope->plank_rope.offset_x = rope_offset->dx;
		rope->plank_rope.offset_y = rope_offset->dy;
		above->child = rope;
		rope->parent = above;
		above = rope;
	}
}

/* A standing plank eases to its sag, and starts falling once the leader has passed it along its bridge's
   heading (direction 0 and 4, 1, 2, 3: the four ways a bridge runs) or the bridge collapses. */
static void stand_rope_bridge_plank(void)
{
	current_object->bridge_plank_sag_height = current_object->floor_z;

	const uint16_t *sags = current_object->bridge != 0u ? game->bridge_1_sags : game->bridge_0_sags;
	uint32_t sag = sags[current_object->member_number];

	if (sag < 256u) /* under a pixel: the sags are in 256ths of one */
		sag = 0u;
	current_object->bridge_plank_sag_height += sag * (FIXED(1) / 256);
	current_object->bridge_plank_height += (current_object->bridge_plank_sag_height - current_object->bridge_plank_height) >> 2;
	current_object->z_int = current_object->bridge_plank_height_int;
	update_screen_position(current_object);
	if (game->rope_bridge_collapsing)
	{
		rope_bridge_plank_start_falling();
		return;
	}

	struct object *leader = current_object->parent;

	if (current_object->direction > HEADING_PLUS_Y_TOO)
		return;
	if (is_passed_by(current_object, leader, current_object->direction, 0))
		rope_bridge_plank_start_falling();
	else
		rope_bridge_plank_check_rider_and_draw();
}

/* Whether the part list the object holds is one built in an object piece and not one of the program's data */
static bool part_list_is_built(const struct object *object)
{
	const uint8_t *list = (const uint8_t *)object->part_list;

	return list >= (const uint8_t *)game && list < (const uint8_t *)(game + 1);
}

/* A falling plank tumbles down; below the screen it frees its ropes and goes. */
static void fall_rope_bridge_plank(void)
{
	current_object->speed_z += GRAVITY;
	current_object->z += current_object->speed_z;
	if (current_object->animation_timer >= 0)
	{
		if ((current_object->sprite_flags & ~SPRITE_UNDER_KIND) != VIDEO_SPRITE_PARTS_UNZOOMED)
		{
			if (animate(current_object).at_last_step)
				current_object->animation_timer = ANIMATION_STOPPED;
		}
		else if (part_list_is_built(current_object))
		{
			if (animate_all_parts(current_object))
				current_object->animation_timer = ANIMATION_STOPPED;
		}
	}
	update_screen_position(current_object);
	if (current_object->screen_y <= 448)
	{
		draw_rope_bridge_ropes();
		queue_sprite_at_floor(current_object);
		return;
	}
	if (current_object->child != NULL)
	{
		free_piece(current_object->child);
		free_piece(current_object->child->child);
	}
	delete_current_object();
}

/* A rope bridge plank, every fourth with ropes. It eases down to its sag; once the group leader has passed
   it, or the bridge collapses, it falls and is gone below the screen. */
void rope_bridge_plank_update(void)
{
	switch (current_object->member_state)
	{
	case PLANK_PLACE:
	case PLANK_PLACE_AGAIN:
		project_object(current_object);
		current_object->child = NULL;
		if ((current_object->member_number & 3u) == 0u && game->free_piece_count >= 2)
			spawn_plank_ropes();
		current_object->member_state++;
		/* fall through */
	case PLANK_STANDING:
		stand_rope_bridge_plank();
		return;
	case PLANK_FALLING:
		fall_rope_bridge_plank();
		return;
	}
}

/* A plank starts falling; the fall of a bridge's last plank ends its sag. */
void rope_bridge_plank_start_falling(void)
{
	current_object->member_state++;
	const struct object *last_plank = game->bridge_0_last_plank;
	uint16_t *plank_count = &game->bridge_0_plank_count;
	if (current_object->bridge != 0u)
	{
		last_plank = game->bridge_1_last_plank;
		plank_count = &game->bridge_1_plank_count;
	}
	if (last_plank == current_object)
		*plank_count = 0u;
	current_object->speed_z = 0;
	current_object->animation_speed = 2;
	current_object->animation_timer = 0;
	current_object->animation_frame = 0u;
	if (current_object->screen_x >= 0 && current_object->screen_x < 512)
		play_sound(SOUND_BREAK_OFF);
	rope_bridge_plank_check_rider_and_draw();
}

/* A standing plank on screen: platform list, its ropes, and queued at its floor's screen y + depth_offset
   (kept in draw_depth). */
static void draw_rope_bridge_plank(void)
{
	if (current_object->screen_x < -80 || current_object->screen_x >= 352)
		return;
	add_to_platform_list(current_object);
	draw_rope_bridge_ropes();
	uint16_t depth = point_to_screen(current_object->floor_z, current_object->projected_y) + current_object->group_member.depth_offset;
	current_object->draw_depth = depth;
	queue_sprite_at_depth(current_object, depth);
}

/* Notes in the plank's slot which half of it a heavy rider stands on. */
static void mark_plank_half_under_rider(const struct object *rider)
{
	uint8_t slot_mark = 0;

	switch (current_object->direction)
	{
	case HEADING_PLUS_Y:
	case HEADING_MINUS_Y:
	case HEADING_PLUS_Y_TOO:
		slot_mark = PLANK_RIDER_NEAR_HALF;
		if (current_object->hitbox_size_x / 2 + current_object->x_int <= rider->x_int)
			slot_mark = PLANK_RIDER_FAR_HALF;
		break;
	case HEADING_PLUS_X:
	case HEADING_MINUS_X:
		slot_mark = PLANK_RIDER_NEAR_HALF;
		if (current_object->hitbox_size_y / 2 + current_object->y_int <= rider->y_int)
			slot_mark = PLANK_RIDER_FAR_HALF;
		break;
	}
	game->bridge_slots[current_object->group_member.group_slot] = slot_mark;
}

/* Makes a marked plank a plain one of the noted half, with its ropes on the plain plank's places. */
static void become_half_plank(uint8_t slot_mark)
{
	switch (current_object->direction)
	{
	case HEADING_PLUS_Y:
	case HEADING_MINUS_Y:
	case HEADING_PLUS_Y_TOO:
		current_object->x_int += current_object->hitbox_size_x / 2;
		current_object->floor_block++;
		if (slot_mark != PLANK_RIDER_NEAR_HALF)
		{
			current_object->group_member.depth_offset *= 2;
			current_object->floor_block++;
		}
		break;
	case HEADING_PLUS_X:
	case HEADING_MINUS_X:
		current_object->floor_block++;
		if (slot_mark == PLANK_RIDER_NEAR_HALF)
		{
			current_object->y_int += current_object->hitbox_size_y / 2;
			current_object->floor_block++;
			current_object->group_member.depth_offset -= 40;
		}
		break;
	}

	const struct bridge_plank_record *plain = bridge_plank_records;

	set_sprite_of_record(current_object, &plain->sprite);
	current_object->animation = (current_object->member_number & 1u) != 0u ? plain->odd_member_animation : plain->animation;
	current_object->hitbox_size_x = plain->hitbox_size_x;
	current_object->hitbox_size_y = plain->hitbox_size_y;
	current_object->group_member.takes_slot = 1;
	if (current_object->child != NULL)
	{
		struct object *rope = current_object->child;

		rope->plank_rope.offset_x = rope_bridge_rope_offsets[0].dx;
		rope->plank_rope.offset_y = rope_bridge_rope_offsets[0].dy;
		rope = rope->child;
		rope->plank_rope.offset_x = rope_bridge_rope_offsets[1].dx;
		rope->plank_rope.offset_y = rope_bridge_rope_offsets[1].dy;
	}
}

/* Draws a plank. One with takes_slot negative (this stage has none) first notes which half of it a heavy
   rider stands on, and a noted plank becomes a plain one of that half. */
void rope_bridge_plank_check_rider_and_draw(void)
{
	if (current_object->group_member.takes_slot >= 0)
	{
		draw_rope_bridge_plank();
		return;
	}
	if ((current_object->flags & FLAG_ON_PLATFORM) != 0u)
	{
		const struct object *rider = current_object->platform;

		if (rider->kind == CONTACT_HAZARD_2)
			mark_plank_half_under_rider(rider);
	}

	const uint8_t slot_mark = game->bridge_slots[current_object->group_member.group_slot];

	if (slot_mark != PLANK_RIDER_NEAR_HALF && slot_mark != PLANK_RIDER_FAR_HALF)
	{
		draw_rope_bridge_plank();
		return;
	}
	become_half_plank(slot_mark);
	project_object(current_object);
	draw_rope_bridge_plank();
}

/* A rope at its offsets from its plank, slack while the plank falls. */
static void draw_plank_rope(struct object *rope)
{
	if (current_object->member_state == PLANK_FALLING)
		rope->sprite_frame = PICTURE_STAGE_10_ROPE_BRIDGE_SLACK_ROPE;
	rope->screen_x = current_object->screen_x + rope->plank_rope.offset_x;
	rope->screen_y = current_object->screen_y + rope->plank_rope.offset_y;
	queue_sprite(rope);
}

/* Draws a plank's two ropes, if it has them; on a plank that takes a slot, the slot's mark hides one. */
void draw_rope_bridge_ropes(void)
{
	struct object *rope = current_object;
	int side = 0;

	if (current_object->child == NULL)
		return;
	for (side = 0; side < 2; side++)
	{
		rope = rope->child;
		if (current_object->group_member.takes_slot == 0 || game->bridge_slots[current_object->group_member.group_slot] != (side == 0 ? PLANK_RIDER_NEAR_HALF : PLANK_RIDER_FAR_HALF))
			draw_plank_rope(rope);
	}
}

/* The rope bridge's frame: past a point the scroll stops and, with a player in play, the bridge collapses
   after 120 frames, the scroll running on. Far enough, play goes on as usual.
   speed: what a scroll mode that sets no speed of its own moves the camera at. */
void rope_bridge_frame(uint32_t speed)
{
	if (game->rope_bridge_collapsing)
	{
		game->scroll_mode = SCROLL_AT_SPEED;
		game->scroll_speed = 30;
	}
	else if (game->scroll_position >= 3488u)
	{
		if (!game->no_player_in_play)
		{
			game->scene_timer++;
			if (game->scene_timer >= 120)
				game->rope_bridge_collapsing = true;
		}
		game->scroll_mode = SCROLL_STOPPED;
	}
	run_stage_frame(speed);
	if (game->scroll_position >= 6656u)
	{
		game->game_mode = GAME_MODE_PLAY;
		game->scroll_speed = 5;
	}
}

/* The speed of event 12's frame, the number of players in play on top: what a scroll mode that sets no speed of its
   own moves the camera at. */
#define EVENT_12_FRAME_SPEED 0xF000u

/* The frame of stage 9's drift and wipe: with no player left the game is over at once; with
   stage_09_drift_fast the camera stops following the players and runs at its own speed. */
void stage_09_drift_frame(void)
{
	uint32_t in_play = 36u; /* what it stays at when the summary is skipped */

	game->next_stage_slot_request = 0u;
	update_player_summary(&in_play);
	if ((game->player_statuses[0] | game->player_statuses[1] | game->player_statuses[2] | game->player_status_spare) == 0u)
	{
		game->saved_game_mode = game->game_mode;
		game->game_mode = GAME_MODE_GAME_OVER;
		game->game_mode_timer = 0;
		run_game_mode();
		return;
	}
	if (game->scroll_mode == SCROLL_FOLLOW_PLAYERS && game->stage_09_drift_fast != 0u)
	{
		game->scroll_mode = SCROLL_AT_SPEED;
		game->scroll_speed = 32u;
	}
	run_stage_frame(EVENT_12_FRAME_SPEED + in_play);
}
