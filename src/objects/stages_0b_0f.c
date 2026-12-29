/**
 *    Name:        objects/stages_0b_0f.c
 *    Description: the objects of stages B to F: the chasers (the brick wall that bursts, the biting head, the fire front) and the flames that spread ahead of it, the spike gate, the falling grates, the rising saws and the steps they cut, the puffs, the checkered pad, the static triangle, the railing
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

/* flags of a chaser of this file: its path has had its first frame */

/* the colour sets of what this file draws */
#define PALETTE_WHITE_PUFF          0x2000u
#define PALETTE_CHECKER_PAD         0x9040u
#define PALETTE_STATIC_TRIANGLE     0x9050u
#define PALETTE_RED_TRIANGLE        0x9060u
#define PALETTE_RAILING             0x9080u
#define PALETTE_SPIKE_GATE_PILLARS  0x91F0u
#define PALETTE_SPIKE_GATE_BEAM     0x91E0u
#define PALETTE_SPREADING_FLAME     0x10C0u
#define PALETTE_BRICK_WALL          0x10D0u
#define PALETTE_BRICK_DUST          0x10E0u
#define PALETTE_SAW_BLADE           0x1190u
#define PALETTE_SAW_SHAFT           0x11A0u
#define PALETTE_SAW_SPARKS          0x1200u
#define PALETTE_GRATE_STEP          0x11B0u
#define PALETTE_GRATE_DEBRIS        0x11C0u

/* biting_head_view.bite_step: the step of the bite that starts the head's shake */
#define BITE_STEP_SHAKE             5u
/* the entry of biting_head_bounce that ends the shake */
#define BOUNCE_END                  127

/* the height a piece of the rising saws' shaft covers */
#define SAW_SHAFT_HEIGHT            29
/* the frames of the shaft's base: a middle piece and an end, which flipped is the other end */
#define SAW_SHAFT_BASE_MIDDLE_FRAME PICTURE_STAGES_0B_0F_RISING_SAW_SHAFT
#define SAW_SHAFT_BASE_END_FRAME    PICTURE_STAGES_0B_0F_RISING_SAW_SHAFT_6

/* how far above their row on the screen these are sorted */
#define SPIKE_BEAM_DEPTH_LIFT    16    /* the beam's two ends */
#define BITING_HEAD_DEPTH_LIFT   80

/* How much higher or lower one height is than another: 'from' - 'to'. */
static int16_t height_between(int16_t from, int16_t to)
{
	return from - to;
}

/* The place 'reach' past 'place' along a map axis. */
static int16_t place_beyond(int16_t place, int16_t reach)
{
	return place + reach;
}

/* Sets up the white puff. */
void white_puff_init(void)
{
	current_object->sprite_palette = PALETTE_WHITE_PUFF;
	current_object->handler = white_puff_animate;
}

/* Animates the white puff: the ten white_puff_frames, four frames each, holding the last one 90 frames
   before starting over; placed from its projected position, deleted far off screen. */
void white_puff_animate(void)
{
	unproject_object(current_object);
	if (delete_if_off_screen())
		return;
	if (current_object->white_puff.frame_timer-- == 0u)
	{
		current_object->sprite_frame = white_puff_frames[current_object->white_puff.frame_index];
		current_object->white_puff.frame_timer = 3u;
		current_object->white_puff.frame_index++;
		current_object->white_puff.frame_index %= 10u;
		if (current_object->white_puff.frame_index == 0u)
			current_object->white_puff.frame_timer = 90u;
	}
	queue_sprite(current_object);
}

/* Sets up the checkered pad. */
void checker_pad_init(void)
{
	current_object->sprite_palette = PALETTE_CHECKER_PAD;
	current_object->handler = checker_pad_animate;
}

/* Animates the checkered pad: the five checker_pad_frames in turn, nine frames each, at its projected
   position; deleted far off screen. */
void checker_pad_animate(void)
{
	update_screen_position_no_offset(current_object);
	if (delete_if_off_screen())
		return;
	if (current_object->checker_pad.frame_timer-- == 0u)
	{
		current_object->sprite_frame = checker_pad_frames[current_object->checker_pad.frame_index];
		current_object->checker_pad.frame_timer = 8u;
		current_object->checker_pad.frame_index++;
		if (current_object->checker_pad.frame_index > 4)
			current_object->checker_pad.frame_index = 0;
	}
	queue_sprite(current_object);
}

/* Sets up the static triangle and its child. */
void static_triangle_init(void)
{
	current_object->sprite_palette = PALETTE_STATIC_TRIANGLE;
	current_object->handler = static_triangle_animate;

	struct object *red_triangle = current_object->child;

	red_triangle->sprite_frame = PICTURE_STAGES_0B_0F_STATIC_TRIANGLE_RED_TRIANGLE;
	red_triangle->sprite_palette = PALETTE_RED_TRIANGLE;
}

/* Animates the static triangle, three frames each, with the red triangle, its child, beside it every other
   frame (counted in the child's piece_step_timer); removed far off screen. */
void static_triangle_animate(void)
{
	update_screen_position_no_offset(current_object);
	if (delete_if_off_screen())
		return;
	if (current_object->static_triangle.frame_timer-- == 0u)
	{
		current_object->sprite_frame = static_triangle_frames[current_object->static_triangle.frame_index];
		current_object->static_triangle.frame_timer = 2u;
		current_object->static_triangle.frame_index++;
		if (current_object->static_triangle.frame_index > 2)
			current_object->static_triangle.frame_index = 0;
	}
	queue_sprite(current_object);

	struct object *red_triangle = current_object->child;

	if (red_triangle->piece_step_timer-- == 0u)
	{
		red_triangle->piece_step_timer = 1u;
		place_sprite_near_current(red_triangle, 104, 0);
		queue_sprite(red_triangle);
	}
}

/* Sets up the railing: a solid box, and a second unseen one at the same place as its child
   (railing_side_update). */
void railing_init(void)
{
	struct object *side = NULL; /* the second box */

	current_object->sprite_frame = PICTURE_STAGES_0B_0F_RAILING_CORNER;
	current_object->sprite_palette = PALETTE_RAILING;
	current_object->flags |= FLAG_BOX;
	current_object->hitbox_size_x = 15u;
	current_object->hitbox_size_y = 87u;
	current_object->hitbox_offset_x = 3;
	current_object->hitbox_offset_y = -103;
	current_object->hitbox_height = 256u;
	current_object->kind = CONTACT_SOLID_STURDY;
	current_object->handler = railing_draw;
	game->spawn_count = 1u;
	spawn_objects(&side);
	current_object->child = side;
	copy_position_to(side);
	side->flags |= FLAG_BOX;
	side->hitbox_size_x = 86u;
	side->hitbox_size_y = 17u;
	side->hitbox_offset_x = 18;
	side->hitbox_offset_y = -17;
	side->hitbox_height = 256u;
	side->kind = CONTACT_SOLID_STURDY;
	side->handler = railing_side_update;
}

/* The railing's handler: placed from its projected position (unproject_object) and, unless deleted far
   off screen with its second box, drawn and put in the touchable list. */
void railing_draw(void)
{
	unproject_object(current_object);
	if (delete_if_off_screen())
		return;
	queue_sprite(current_object);
	add_to_touchable_list(current_object);
}

/* The railing's second box: placed from its projected position and put in the touchable list each frame;
   it is deleted with the railing, its parent. */
void railing_side_update(void)
{
	unproject_object(current_object);
	add_to_touchable_list(current_object);
}

/* Sets up the spike gate, all of it solid: this object is the left pillar, then the right pillar and the
   beam, with the beam's three sections and its shadow; the beam waits (spike_gate_beam_wait). */
void spike_gate_init(void)
{
	struct object *last = NULL;

	current_object->sprite_frame = PICTURE_STAGES_0B_0F_SPIKE_GATE_PILLARS;
	current_object->sprite_palette = PALETTE_SPIKE_GATE_PILLARS;
	current_object->flags |= FLAG_BOX;
	current_object->hitbox_size_x = 45u;
	current_object->hitbox_size_y = 33u;
	current_object->hitbox_offset_x = -14;
	current_object->hitbox_offset_y = -26;
	current_object->hitbox_height = 256u;
	current_object->kind = CONTACT_SOLID_STURDY;
	current_object->handler = spike_gate_pillar_update;

	const uint16_t break_scroll_position = current_object->spawn_arg_2;

	current_object->spike_gate.break_scroll_position = break_scroll_position;
	game->spawn_count = 1u;
	struct object *pillar = spawn_object_with_pieces(&last);

	copy_position_to(pillar);
	pillar->projected_x += 148;
	pillar->projected_y_int += 74;
	pillar->sprite_frame = PICTURE_STAGES_0B_0F_SPIKE_GATE_PILLARS_1;
	pillar->sprite_palette = PALETTE_SPIKE_GATE_PILLARS;
	pillar->flags |= FLAG_BOX;
	pillar->hitbox_size_x = 44u;
	pillar->hitbox_size_y = 41u;
	pillar->hitbox_offset_x = -9;
	pillar->hitbox_offset_y = -32;
	pillar->hitbox_height = 256u;
	pillar->kind = CONTACT_SOLID_STURDY;
	pillar->spike_gate.break_scroll_position = break_scroll_position;
	pillar->handler = spike_gate_pillar_update;
	game->spawn_count = 4u;

	struct object *spawned_beam = spawn_object_with_pieces(&last);
	struct object *beam = object_or_held(spawned_beam, pillar);

	copy_position_to(beam);
	beam->direction = DIRECTION_MINUS_X;
	beam->projected_x += 26;
	beam->projected_y_int += 20;
	beam->sprite_frame = PICTURE_STAGES_0B_0F_SPIKE_GATE_BEAM;
	beam->sprite_palette = PALETTE_SPIKE_GATE_BEAM;
	beam->flags |= FLAG_BOX;
	beam->hitbox_size_x = 45u;
	beam->hitbox_size_y = 218u;
	beam->hitbox_offset_x = 3;
	beam->hitbox_offset_y = -56;
	beam->hitbox_height = 40u;
	beam->kind = CONTACT_SOLID_STURDY;
	beam->spike_gate.break_scroll_position = break_scroll_position;
	beam->handler = spike_gate_beam_wait;

	struct object *beam_middle = beam->child;

	beam_middle->sprite_frame = PICTURE_STAGES_0B_0F_SPIKE_GATE_BEAM_1;
	beam_middle->sprite_palette = PALETTE_SPIKE_GATE_BEAM;

	struct object *beam_end = beam_middle->child;

	beam_end->sprite_frame = PICTURE_STAGES_0B_0F_SPIKE_GATE_BEAM_2;
	beam_end->sprite_palette = PALETTE_SPIKE_GATE_BEAM;

	struct object *shadow = beam_end->child;

	shadow->sprite_scale = SCALE_FULL * 3 / 2;
	shadow->sprite_frame = PICTURE_STAGE_08_COLLAPSING_BRIDGE_PLANK_ROLL;
	shadow->sprite_palette = PALETTE_SHADOW_PLAIN;
}

/* Breaks up the spike gate piece once the biting head is close to it, or the scroll has passed its
   break_scroll_position: five pieces of debris, and the piece deleted with its children. True when it broke. */
static bool break_spike_gate_if_reached(void)
{
	struct object *head = game->biting_head;

	if (distance_xy_to_object(current_object, head).x > 32 && scrolled_since(current_object->spike_gate.break_scroll_position) <= 0)
		return false;
	current_object->projected_x -= 144;
	current_object->projected_y_int -= 64;
	spawn_debris(5u);
	delete_object_and_children();
	return true;
}

/* A spike gate pillar: drawn and solid until it breaks up. */
void spike_gate_pillar_update(void)
{
	unproject_object(current_object);
	if (break_spike_gate_if_reached())
		return;
	queue_sprite_at_depth(current_object, current_object->screen_y - 8);
	add_to_touchable_list(current_object);
}

/* The beam rises; some way up it hurts, and higher still it holds (spike_gate_beam_hold). */
void spike_gate_beam_rise(void)
{
	current_object->z_int -= 3;

	const int16_t height_above_floor = current_object->floor_z_int - current_object->z_int;

	if (height_above_floor > 32)
		current_object->kind = CONTACT_HURT_IN_PLACE;
	if (height_above_floor <= 80)
	{
		spike_gate_beam_update();
		return;
	}
	current_object->spike_gate.pause_timer = 8u;
	current_object->handler = spike_gate_beam_hold;
	spike_gate_beam_hold();
}

/* Keeps the beam at the top until pause_timer runs out (8 frames from spike_gate_beam_rise), then
   spike_gate_beam_drop. */
void spike_gate_beam_hold(void)
{
	if (current_object->spike_gate.pause_timer-- != 0u)
	{
		spike_gate_beam_update();
		return;
	}
	current_object->handler = spike_gate_beam_drop;
	spike_gate_beam_drop();
}

/* The spike gate's beam drops, bouncing twice as it lands, solid again; then it waits
   (spike_gate_beam_wait). */
void spike_gate_beam_drop(void)
{
	current_object->speed_z += FIXED(1) / 8;
	if (fall_to_floor(current_object) < 1)
	{
		current_object->kind = CONTACT_SOLID_STURDY;
		current_object->z_int -= 6;
		current_object->spike_gate.bounce_count++;
		if (current_object->spike_gate.bounce_count > 2)
		{
			current_object->spike_gate.bounce_count = 0;
			current_object->z_int += 3;
			current_object->spike_gate.pause_timer = 10u;
			play_sound(SOUND_EXPLOSION);
			current_object->handler = spike_gate_beam_wait;
			spike_gate_beam_wait();
			return;
		}
	}
	spike_gate_beam_update();
}

/* Keeps the beam on the ground until pause_timer runs out (10 frames after a drop), then
   spike_gate_beam_rise; spike_gate_init starts it here. */
void spike_gate_beam_wait(void)
{
	if (current_object->spike_gate.pause_timer-- == 0u)
		current_object->handler = spike_gate_beam_rise;
	spike_gate_beam_update();
}

/* Moves the beam, which breaks up as the pillars do; else draws its three sections over the floor and its
   shadow, and can be touched. */
void spike_gate_beam_update(void)
{
	move_object_projected(current_object);
	if (break_spike_gate_if_reached())
		return;
	queue_sprite_at_depth(current_object, current_floor_screen_y(current_object) - SPIKE_BEAM_DEPTH_LIFT);
	add_to_touchable_list(current_object);

	struct object *beam_middle = current_object->child;

	place_sprite_near_current(beam_middle, 48, 25);
	queue_sprite_at_depth(beam_middle, current_floor_screen_y(beam_middle) - 20);

	struct object *beam_end = beam_middle->child;

	place_sprite_near_current(beam_end, 96, 45);
	queue_sprite_at_depth(beam_end, current_floor_screen_y(beam_end) - SPIKE_BEAM_DEPTH_LIFT);

	struct object *shadow = beam_end->child;
	const uint8_t bucket = place_sprite_at_current_floor(shadow);

	shadow->screen_x += 48;
	shadow->screen_y += 72;
	queue_sprite_in_bucket(shadow, bucket);
}

/* Starts a flame of the spreading fire on its floor. The fire front starts four, and each fireball a flame
   throws becomes one. */
void spreading_flame_start(void)
{
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_FLIP_X | SPRITE_ANCHOR_FEET;
	current_object->sprite_palette = PALETTE_SPREADING_FLAME;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 0;
	current_object->flags = 0u;
	start_animation(flame_animation, 2, 0u);
	current_object->handler = spreading_flame_burn;
	find_floor(current_object);
	current_object->z = current_object->floor_z;
	project_object(current_object);
}

/* Draws a flame of the spreading fire. */
static void draw_spreading_flame(struct object *flame)
{
	update_screen_position(flame);
	animate(flame);
	queue_sprite_at_depth(flame, flame->screen_y + 48u);
}

/* A flame of the spreading fire. Once the chaser is level with it, it throws a fireball further up the
   stage, which lands as a new flame; then, or with no chaser, it burns until off screen. */
void spreading_flame_burn(void)
{
	if (game->chaser_object == NULL)
		current_object->flags |= FLAG_OUT_OF_PLAY;
	if ((current_object->flags & FLAG_OUT_OF_PLAY) != 0u)
	{
		if (is_off_screen(current_object))
			delete_current_object();
		else
			draw_spreading_flame(current_object);
		return;
	}
	const struct object *chaser = object_or_first(game->chaser_object);

	if (current_object->y_int < chaser->y_int)
	{
		draw_spreading_flame(current_object);
		return;
	}

	uint16_t chaser_gap = current_object->y_int - chaser->y_int;

	if (game->stage == STAGE_EGGMANS_TOWER_2 && game->chaser_speed > 8)
		chaser_gap += 64;
	game->flame_chaser_gap = chaser_gap;
	if (game->free_object_count == 0)
	{
		draw_spreading_flame(current_object);
		return;
	}
	struct object *fireball = allocate_object();

	fireball->x = current_object->x;
	fireball->y = current_object->y;
	fireball->fireball.target_x = fireball->x_int;
	fireball->fireball.target_y = fireball->y_int;
	int16_t throw_distance = next_random() % 64u;

	if (throw_distance < game->flame_chaser_gap)
		throw_distance = game->flame_chaser_gap;
	fireball->fireball.target_y -= throw_distance;
	fireball->z = current_object->z;
	fireball->fireball.state = 0u;
	fireball->fireball.next_handler = spreading_flame_start;
	start_fireball_flipped(fireball);
	current_object->flags |= FLAG_OUT_OF_PLAY;
	draw_spreading_flame(current_object);
}

/* Sets up the brick wall, standing until the chaser stops (brick_wall_wait). */
void brick_wall_init(void)
{
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_FROM_LEFT;
	current_object->sprite_frame = PICTURE_STAGES_0B_0F_BRICK_WALL_WALL;
	current_object->sprite_palette = PALETTE_BRICK_WALL;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 8;
	current_object->flags = 0u;
	current_object->floor_z = FIXED(472);
	current_object->z = current_object->floor_z;
	current_object->handler = brick_wall_wait;
	project_object(current_object);
}

/* Draws the brick wall until chaser_stopped is set, then bursts it: brick_wall_bricks bricks from
   brick_wall_brick_records (screen offsets, speeds, animations) fly off as rock_debris_fly,
   brick_wall_dust dust puffs start from brick_wall_dust_records (brick_dust_animate), and the wall is
   deleted. */
void brick_wall_wait(void)
{
	if (!game->chaser_stopped)
	{
		update_screen_position(current_object);
		queue_sprite_at_depth(current_object, current_object->screen_y - 16);
		return;
	}

	const uint16_t screen_x = current_object->screen_x;
	const uint16_t screen_y = current_object->screen_y;
	const struct brick_wall_brick *brick = brick_wall_brick_records;
	const struct brick_dust_puff *puff = brick_wall_dust_records;
	struct object *piece = NULL;
	uint32_t pieces_left = 0;

	for (pieces_left = brick_wall_bricks[0]; pieces_left != 0u; pieces_left--, brick++)
	{
		if (game->free_object_count == 0)
		{
			delete_current_object();
			return;
		}
		piece = object_or_held(allocate_object(), piece);
		piece->sprite_flags = brick->sprite_flags;
		piece->screen_x = screen_x + brick->offset_x;
		piece->screen_y = screen_y + brick->offset_y;
		piece->rock_debris.speed_x_16 = brick->speed_x;
		piece->rock_debris.speed_y_16 = brick->speed_y;

		const struct brick_look *look = brick->look;

		piece->sprite_palette = look->palette;
		piece->animation = look->animation;
		throw_debris(piece);
	}
	for (pieces_left = brick_wall_dust[0]; pieces_left != 0u; pieces_left--, puff++)
	{
		if (game->free_object_count == 0)
			break;
		piece = allocate_object();
		piece->sprite_flags = puff->sprite_flags;
		piece->screen_x = screen_x + puff->offset_x;
		piece->screen_y = screen_y + puff->offset_y;
		piece->brick_dust.wait_timer = puff->delay;
		piece->animation = brick_dust_animation;
		piece->sprite_palette = PALETTE_BRICK_DUST;
		piece->animation_frame = 0u;
		piece->animation_speed = 4;
		piece->animation_timer = 0;
		piece->flags = 0u;
		piece->sprite_scale = SCALE_FULL;
		piece->handler = brick_dust_animate;
	}
	delete_current_object();
}

/* A dust puff of the bursting brick wall: hidden while its wait_timer runs, then plays
   brick_dust_animation once and is deleted. */
void brick_dust_animate(void)
{
	if (current_object->brick_dust.wait_timer-- > 1)
		return;
	current_object->brick_dust.wait_timer = 0;
	if (!animate(current_object).at_last_step)
	{
		queue_sprite(current_object);
		return;
	}
	delete_current_object();
}

/* Sets up the biting head of the spawn's index, a chaser that hurts, with its parts and two clip entries
   and a second box as its child; then it waits (biting_head_wait). */
void biting_head_init(void)
{
	const struct biting_head_path_start *start = biting_head_paths[current_object->sprite_frame];

	current_object->x = FIXED(start->x);
	current_object->y = FIXED(start->y);
	current_object->biting_head_view.path = start->path;
	current_object->sprite_flags = VIDEO_SPRITE_PARTS_UNZOOMED | SPRITE_ANCHOR_FEET;
	current_object->flags = FLAG_SENDS_ITS_WAY;
	current_object->chaser.holding_back = false;
	current_object->kind = CONTACT_HEAVY;
	current_object->direction = DIRECTION_MINUS_X;
	current_object->chaser.wait_timer = 1;
	current_object->hitbox_height = 240u;
	current_object->hitbox_size_x = 128u;
	current_object->hitbox_size_y = 64u;
	current_object->hitbox_offset_x = 32;
	current_object->hitbox_offset_y = -32;
	current_object->biting_head_view.bounce_index = -1;
	current_object->floor_z = FIXED(472);
	current_object->z = FIXED(472);
	current_object->spawn_arg_2_low = 0u;
	game->biting_head = current_object;
	game->biting_head_done = false;
	current_object->animation_frame = 0u;
	current_object->animation_timer = 0;
	current_object->biting_head_view.bite_step = 0u;
	current_object->biting_head_view.bite_timer = 0;
	struct object *part_block = take_free_object();

	if (part_block == NULL)
		return;
	current_object->part_list = hold_part_list(part_block, biting_head_parts);
	set_clip_entry(&game->biting_head_clips[0]);
	set_clip_entry(&game->biting_head_clips[1]);

	struct object *second_box = take_free_object();

	if (second_box == NULL)
		return;
	second_box->hitbox_size_x = 512u;
	second_box->hitbox_size_y = 304u;
	second_box->direction = DIRECTION_MINUS_X;
	second_box->hitbox_height = 240u;
	second_box->hitbox_offset_x = 0;
	second_box->hitbox_offset_y = -128;
	second_box->flags = FLAG_SENDS_ITS_WAY;
	second_box->kind = CONTACT_HEAVY;
	current_object->child = second_box;
	current_object->handler = biting_head_wait;
}

/* The biting head waits until chaser_stopped is set, or sets it itself far enough into the stage; then it
   chases. */
void biting_head_wait(void)
{
	if (!game->chaser_stopped)
	{
		if (game->scroll_position < 4608u)
			return;
		game->chaser_stopped = true;
	}
	current_object->handler = biting_head_chase;
}

/* The biting head's chase: it follows its path while play goes on, and from its second frame holds back
   while a player is in trouble, is dropping in, or none is in play. */
void biting_head_chase(void)
{
	const bool goes_minus = current_object->direction < DIRECTION_PLUS_X || current_object->direction > DIRECTION_PLUS_Y;

	if (chaser_reads_path(FLAG_CHASE_STARTED, goes_minus ? 352 : -32))
		biting_head_read_script();
	else
		biting_head_chase_step();
}

/* Once its wait is over, loads the next path record when the scroll or the head, along its direction, has
   reached it; then a step of the chase. */
void biting_head_read_script(void)
{
	if (current_object->chaser.wait_timer-- > 1)
	{
		biting_head_chase_step();
		return;
	}
	current_object->chaser.wait_timer = 0;

	const struct biting_head_path_entry *entry = current_object->biting_head_view.path;

	if (entry->position > game->scroll_position)
	{
		bool reached = false;

		switch (current_object->direction >> 8)
		{
		case QUARTER_Y_DOWN:
		case QUARTER_FULL_TURN:
			reached = current_object->y_int <= entry->limit;
			break;
		case QUARTER_X_UP:
			reached = current_object->x_int >= entry->limit;
			break;
		case QUARTER_Y_UP:
			reached = current_object->y_int >= entry->limit;
			break;
		case QUARTER_X_DOWN:
			reached = current_object->x_int <= entry->limit;
			break;
		default:
			return;
		}
		if (!reached)
		{
			biting_head_chase_step();
			return;
		}
	}
	biting_head_load_record(entry);
}

/* Loads the biting head's next path record. A negative factor ends the chase: its parts and second box
   are freed and the head deleted. */
void biting_head_load_record(const struct biting_head_path_entry *entry)
{
	if (entry->catch_up_factor < 0)
	{
		struct object *part_block = part_list_holder(current_object->part_list);

		push_free_object(part_block);
		push_free_object(current_object->child);
		delete_current_object();
		return;
	}
	load_chaser_step(current_object, entry->screen_threshold, entry->catch_up_factor, entry->base_speed, entry->wait);
	current_object->direction = entry->direction;
	current_object->biting_head_view.path = entry + 1;
	biting_head_chase_step();
}

/* Puts the second box beside the head and both in the zone list. A hold-back ends after a stretch of
   scroll or when hold_timer runs out (counting only in play), and the head catches up. */
void biting_head_chase_step(void)
{
	project_object(current_object);

	struct object *second_box = current_object->child;

	second_box->x = current_object->x;
	second_box->x_int += 64;
	second_box->y = current_object->y;
	second_box->z = current_object->z;
	add_to_zone_list(second_box);
	add_to_zone_list(current_object);
	if (chaser_hold_ends(current_object, game->game_mode != GAME_MODE_PLAY))
		biting_head_catch_up_speed();
	else
		biting_head_choose_speed();
}

/* Moves the biting head at base_speed while it is past its screen threshold (chaser_past_threshold);
   otherwise, or above the screen (screen_y below 0), it drops its wait and any hold-back and catches up
   (biting_head_catch_up_speed). */
void biting_head_choose_speed(void)
{
	if (current_object->screen_y >= 0 && chaser_past_threshold(current_object))
	{
		biting_head_move_at_speed(current_object->chaser.base_speed);
		return;
	}
	chaser_stop_waiting(current_object);
	biting_head_catch_up_speed();
}

/* Moves the biting head at the camera's speed on its slope times catch_up_factor, at least base_speed. */
void biting_head_catch_up_speed(void)
{
	biting_head_move_at_speed(chaser_slope_catch_up_speed(current_object));
}

/* While the head moves: parts 0 and 4 take the next of biting_head_move_frames every other frame, and it bobs
   up 1 every fourth. */
static void cycle_biting_head_frames(struct object *head)
{
	if (head->animation_timer-- <= 1)
	{
		const uint16_t *move_frames = biting_head_move_frames;
		struct sprite_part_list *part_list = part_list_of(head);
		uint8_t next_frame = head->animation_frame + 1u;

		head->animation_timer = 2;
		if (biting_head_frames[0] < next_frame)
			next_frame = 0u;
		head->animation_frame = next_frame;
		part_list->parts[0].frame = move_frames[next_frame];
		part_list->parts[4].frame = move_frames[next_frame];
	}
	head->biting_head_view.bob_counter = (head->biting_head_view.bob_counter + 1u) & 3u;
	if (head->biting_head_view.bob_counter == 0u)
		head->screen_y--;
}

/* The jaw, part 3: the next bite step once its hold runs out; BITE_STEP_SHAKE starts the shake. */
static void bite_with_biting_head(struct object *head)
{
	if (head->biting_head_view.bite_timer-- > 1)
		return;

	const struct biting_head_bite_step *bite_steps = biting_head_bite_step_records;
	uint8_t next_step = head->biting_head_view.bite_step + 1u;

	if (biting_head_bite_steps[0] < next_step)
		next_step = 0u;
	head->biting_head_view.bite_step = next_step;
	part_list_of(head)->parts[3].frame = bite_steps[next_step].jaw_frame;
	head->biting_head_view.bite_timer = bite_steps[next_step].hold;
	if (head->biting_head_view.bite_step == BITE_STEP_SHAKE)
		head->biting_head_view.bounce_index = 0;
}

/* The head shakes: screen_y moves by biting_head_bounce's entries up to their end mark. */
static void shake_biting_head(struct object *head)
{
	if (head->biting_head_view.bounce_index < 0)
		return;
	head->biting_head_view.bounce_index++;

	const int8_t bounce_dy = biting_head_bounce[head->biting_head_view.bounce_index];

	if (bounce_dy != BOUNCE_END)
		head->screen_y += bounce_dy;
	else
		head->biting_head_view.bounce_index = -1;
}

/* Queues the head a little above its screen_y; early in the stage its two clip entries with it, the first
   cut at a fixed point of the map. */
static void draw_biting_head(void)
{
	if (game->scroll_position >= 5376u)
	{
		queue_sprite_at_depth(current_object, current_object->screen_y - BITING_HEAD_DEPTH_LIFT);
		return;
	}

	uint32_t point_x = FIXED(2081), point_y = FIXED(1516);

	project_point(FIXED(472), &point_x, &point_y);
	game->biting_head_clips[0].clip_right = point_x;
	game->biting_head_depth = current_object->screen_y - BITING_HEAD_DEPTH_LIFT;
	queue_sprite_at_depth(&game->biting_head_clips[1], game->biting_head_depth);
	queue_sprite_at_depth(current_object, game->biting_head_depth);
	queue_sprite_at_depth(&game->biting_head_clips[0], game->biting_head_depth);
}

/* A step of the head at move_speed: after its wait it moves along its direction, cycling its frames while
   it moves, biting and shaking. Far down the stage its box is lower, then it is done. */
void biting_head_move_at_speed(int16_t move_speed)
{
	game->chaser_speed = move_speed;
	if (current_object->chaser.wait_timer <= 0)
		move_chaser_ahead();
	if (!current_object->chaser.holding_back && game->chaser_speed != 0)
		cycle_biting_head_frames(current_object);
	bite_with_biting_head(current_object);
	shake_biting_head(current_object);
	if (current_object->x_int <= -853)
	{
		current_object->child->hitbox_height = 80u;
		current_object->hitbox_height = 80u;
	}
	if (current_object->x_int <= -1073)
		game->biting_head_done = true;
	draw_biting_head();
}

/* Sets up the fire front, an unseen chaser of the spawn's index that tumbles the players, as chaser_object;
   with objects free, four flames across it. */
void fire_front_init(void)
{
	const struct fire_front_path_start *start = fire_front_paths[current_object->sprite_frame];

	current_object->x = FIXED(start->x);
	current_object->y = FIXED(start->y);
	current_object->floor_z = FIXED(start->floor_z);
	current_object->z = current_object->floor_z;
	current_object->direction = start->direction;
	current_object->fire_front.path = start->path;
	current_object->flags = FLAG_SENDS_ITS_WAY;
	current_object->chaser.holding_back = false;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 0;
	current_object->kind = CONTACT_FLAME;
	current_object->chaser.wait_timer = 1;
	current_object->hitbox_height = 240u;
	current_object->handler = fire_front_chase;
	current_object->hitbox_size_x = 306u;
	current_object->hitbox_size_y = 512u;
	current_object->hitbox_offset_x = -64;
	current_object->hitbox_offset_y = 0;
	current_object->speed_x = 0;
	current_object->speed_y = 0;
	game->chaser_object = current_object;
	if (game->free_object_count < 3)
		return;
	struct object *flame = NULL;
	uint16_t flame_offset_x = 40u;
	uint32_t i = 0;

	for (i = 0; i < 4; i++, flame_offset_x += 56u)
	{
		flame = object_or_held(allocate_object(), flame);
		flame->handler = spreading_flame_start;
		flame->x = current_object->x;
		flame->y = current_object->y;
		flame->x_int += flame_offset_x;
	}
}

/* The screen threshold the fire front holds back at, by the way it goes. */
static int16_t fire_front_hold_threshold(uint16_t direction)
{
	switch (direction >> 8)
	{
	case QUARTER_X_UP:
		return 384;
	case QUARTER_Y_UP:
		return 768;
	case QUARTER_X_DOWN:
		return 640;
	case QUARTER_FULL_TURN:
		return 1536;
	default:
		return 352;
	}
}

/* The fire front's chase, as the biting head's. While it holds back it stands still, and its screen
   threshold is fire_front_hold_threshold. */
void fire_front_chase(void)
{
	const uint32_t flags = current_object->flags;

	current_object->flags = flags | FLAG_CHASE_STARTED;
	if ((flags & FLAG_CHASE_STARTED) == 0u)
	{
		fire_front_read_script();
		return;
	}
	if (current_object->chaser.holding_back)
	{
		fire_front_chase_step();
		return;
	}
	if (!chase_held_back())
	{
		fire_front_read_script();
		return;
	}
	current_object->speed_x = 0;
	current_object->speed_y = 0;
	chaser_hold_back(current_object, fire_front_hold_threshold(current_object->direction));
	fire_front_chase_step();
}

/* As biting_head_read_script, for the fire front; an entry without a coordinate waits for the scroll
   only. */
void fire_front_read_script(void)
{
	if (current_object->chaser.wait_timer-- > 1)
	{
		fire_front_chase_step();
		return;
	}
	current_object->chaser.wait_timer = 0;

	const struct chase_step_with_limit *step = current_object->fire_front.path;

	if (step->position > game->scroll_position)
	{
		bool reached = false;

		if (step->limit == 0)
		{
			fire_front_chase_step();
			return;
		}
		switch (current_object->direction >> 8)
		{
		case QUARTER_Y_DOWN:
		case QUARTER_FULL_TURN:
			reached = step->limit >= current_object->y_int + current_object->hitbox_offset_y;
			break;
		case QUARTER_X_UP:
			reached = current_object->x_int >= step->limit;
			break;
		case QUARTER_Y_UP:
			reached = current_object->y_int >= step->limit;
			break;
		case QUARTER_X_DOWN:
			reached = current_object->x_int <= step->limit;
			break;
		default:
			return;
		}
		if (!reached)
		{
			fire_front_chase_step();
			return;
		}
	}
	fire_front_load_record(step);
}

/* Loads the fire front's next path record, 'step': screen_threshold, catch_up_factor, base_speed and
   wait_timer (a wait stops its speeds), path moving past it. A negative factor ends the chase:
   chaser_object is cleared and the front deleted. */
void fire_front_load_record(const struct chase_step_with_limit *step)
{
	if (step->catch_up_factor < 0)
	{
		game->chaser_object = NULL;
		delete_current_object();
		return;
	}
	load_chaser_step(current_object, step->screen_threshold, step->catch_up_factor, step->base_speed, step->wait);
	if (current_object->chaser.wait_timer != 0)
	{
		current_object->speed_x = 0;
		current_object->speed_y = 0;
	}
	current_object->fire_front.path = step + 1;
	fire_front_chase_step();
}

/* The fire front's speed: base_speed while it is past its screen threshold (chaser_past_threshold);
   otherwise it drops its wait and any hold-back and catches up. */
static int16_t fire_front_choose_speed(void)
{
	if (chaser_past_threshold(current_object))
		return current_object->chaser.base_speed;
	chaser_stop_waiting(current_object);
	return chaser_catch_up_speed(current_object);
}

/* Once the last record read has catch_up_factor 0, the box narrows and chaser_stopped is set. */
static void fire_front_stop_after_last_step(void)
{
	if (current_object->fire_front.path[-1].catch_up_factor == 0)
	{
		current_object->hitbox_size_x = 242u;
		current_object->hitbox_offset_x = 0;
		game->chaser_stopped = true;
	}
}

/* Puts the fire front in the zone list and picks its speed as the biting head does; after its wait it
   moves along its direction. A record with factor 0 narrows its box and sets chaser_stopped. */
void fire_front_chase_step(void)
{
	int16_t speed = 0;

	project_object(current_object);
	add_to_zone_list(current_object);
	if (chaser_hold_ends(current_object, game->game_mode != GAME_MODE_PLAY))
		speed = chaser_catch_up_speed(current_object);
	else
		speed = fire_front_choose_speed();
	game->chaser_speed = speed;
	if (current_object->chaser.wait_timer <= 0)
	{
		const int32_t distance = chaser_step();

		switch (current_object->direction >> 8)
		{
		case QUARTER_Y_DOWN:
			current_object->y -= distance;
			current_object->speed_y = -distance;
			current_object->speed_x = 0;
			break;
		case QUARTER_X_UP:
			current_object->x += distance;
			current_object->speed_x = distance;
			current_object->speed_y = 0;
			break;
		case QUARTER_Y_UP:
		case QUARTER_FULL_TURN:
			current_object->y += distance;
			current_object->speed_y = distance;
			current_object->speed_x = 0;
			break;
		case QUARTER_X_DOWN:
			current_object->x -= distance;
			current_object->speed_x = -distance;
			current_object->speed_y = 0;
			break;
		default:
			return;
		}
	}
	fire_front_stop_after_last_step();
}

/* Starts the grate's fall. */
static void start_falling_grate(void)
{
	current_object->member_state++;
	current_object->speed_z = 0;
	start_animation(falling_grate_animation, 6, FRAME_NONE);
	play_sound(SOUND_CRUMBLE);
}

/* Moves the grate up or down 1, every animation_speed frames, before it falls. */
static void rattle_falling_grate(void)
{
	if (current_object->animation_timer-- <= 1)
	{
		current_object->animation_timer = current_object->animation_speed;
		current_object->floor_z_int += current_object->falling_grate.rattle_step;
		current_object->z_int += current_object->falling_grate.rattle_step;
		current_object->falling_grate.rattle_step = -current_object->falling_grate.rattle_step;
	}
}

/* Draws the grate at screen_y + depth_offset while it is near the screen in x. */
static void draw_falling_grate(void)
{
	if (current_object->screen_x < -160 || current_object->screen_x > 480)
		return;

	const uint16_t depth = current_object->screen_y + current_object->group_member.depth_offset - current_object->sprite_offset_y;

	current_object->draw_depth = depth;
	queue_sprite_at_depth(current_object, depth);
}

/* a falling grate's member_state */
enum grate_state
{
	GRATE_PLACE,
	GRATE_WAITING,    /* for the leader */
	GRATE_FALLING,
	GRATE_PLACE_AGAIN,
};

/* A grate in a row led by its parent: a platform that rattles when the leader is near and falls when the
   leader reaches it along its direction, until off the bottom. */
void falling_grate_update(void)
{
	switch (current_object->member_state)
	{
	case GRATE_PLACE:
	case GRATE_PLACE_AGAIN:
		current_object->member_state++;
		current_object->falling_grate.rattle_step = 1;
		project_object(current_object);
		/* fall through */
	case GRATE_WAITING:
	{
		update_screen_position(current_object);

		struct object *leader = current_object->parent;
		bool reached = false, close_by = false;

		switch (current_object->direction)
		{
		case HEADING_PLUS_Y:
		case HEADING_PLUS_Y_TOO:
			reached = current_object->y_int <= leader->y_int;
			close_by = current_object->y_int <= place_beyond(leader->y_int, 96);
			break;
		case HEADING_MINUS_Y:
			reached = leader->y_int <= current_object->y_int;
			close_by = place_beyond(leader->y_int, -96) <= current_object->y_int;
			break;
		case HEADING_PLUS_X:
			reached = current_object->x_int <= leader->x_int;
			close_by = current_object->x_int <= place_beyond(leader->x_int, 96);
			break;
		case HEADING_MINUS_X:
			reached = leader->x_int <= current_object->x_int;
			close_by = place_beyond(leader->x_int, -96) <= current_object->x_int;
			break;
		}
		if (reached)
			start_falling_grate();
		else if (close_by)
			rattle_falling_grate();
		add_to_platform_list(current_object);
		draw_falling_grate();
		return;
	}
	case GRATE_FALLING:
		current_object->speed_z += FIXED(1) / 8;
		current_object->z += current_object->speed_z;
		project_object(current_object);
		if (current_object->animation_timer >= 0 && animate(current_object).at_last_step)
			current_object->animation_timer = -1;
		if (current_object->screen_y > 448)
		{
			delete_current_object();
			return;
		}
		if (current_object->animation_frame == FRAME_NONE || current_object->animation_frame <= 2)
			add_to_platform_list(current_object);
		queue_sprite_at_depth(current_object, point_to_screen(current_object->floor_z, current_object->projected_y) + current_object->group_member.depth_offset);
		return;
	}
}

/* Waits until the scroll has come far enough or the biting head is done; then sets up the rising saw of
   the spawn's index, which knocks players off, with its blade and sparks when objects are free. */
void rising_saw_init(void)
{
	current_object->handler = rising_saw_init;
	if (game->scroll_position < 14208u && !game->biting_head_done)
		return;

	const uint16_t saw_number = current_object->sprite_frame; /* the spawn's index */
	const struct rising_saw_path_start *start = rising_saw_paths[saw_number];

	current_object->x = FIXED(start->x);
	current_object->y = FIXED(start->y);
	current_object->z = FIXED(start->z);
	current_object->rising_saw.path = start->path;
	game->rising_saws[saw_number] = current_object;
	find_floor(current_object);
	current_object->previous_floor_z_int = current_object->z_int;
	project_object(current_object);
	current_object->rising_saw.fixed_projected_x = FIXED(current_object->projected_x);
	current_object->flags = FLAG_BOX;
	current_object->hitbox_offset_x = -16;
	current_object->hitbox_offset_y = -32;
	current_object->hitbox_size_x = 80u;
	current_object->hitbox_size_y = 64u;
	current_object->hitbox_height = 32u;
	current_object->kind = CONTACT_RISING_SAW;
	current_object->direction = DIRECTION_PLUS_Y;
	current_object->chaser.holding_back = false;
	current_object->chaser.wait_timer = 0;
	if (game->free_object_count < 4)
		return;
	struct object *blade = allocate_object();

	blade->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_FROM_LEFT;
	blade->sprite_frame = PICTURE_STAGES_0B_0F_RISING_SAW_BLADE;
	blade->sprite_palette = PALETTE_SAW_BLADE;
	game->saw_blade_offset_x = 8u;
	blade->sprite_offset_x = game->saw_blade_offset_x;
	game->saw_blade_offset_x += 16u;
	blade->sprite_offset_y = 0;
	blade->flags = 0u;
	blade->saw_blade.next_shaft_z = current_object->z_int + SAW_SHAFT_HEIGHT;
	blade->saw_blade.state = 0u;
	blade->saw_blade.sound_timer = 0;
	blade->handler = saw_blade_update;
	blade->animation = saw_blade_animation;
	blade->animation_frame = 0u;
	blade->animation_speed = 1;
	blade->animation_timer = 0;
	blade->parent = current_object;

	struct object *sparks = object_or_held(allocate_object(), blade);

	sparks->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_FROM_LEFT | SPRITE_FROM_TOP;
	sparks->sprite_frame = PICTURE_STAGES_0B_0F_RISING_SAW_SPARKS;
	sparks->sprite_palette = PALETTE_SAW_SPARKS;
	sparks->sprite_offset_x = -4;
	sparks->sprite_offset_y = -48;
	sparks->flags = 0u;
	sparks->handler = saw_sparks_update;
	sparks->animation = saw_sparks_animation;
	sparks->animation_frame = 0u;
	sparks->animation_speed = 2;
	sparks->animation_timer = 0;
	sparks->parent = blade;
	blade->child = sparks;
	current_object->handler = rising_saw_rise;
}

/* Loads the rising saw's next path record once the scroll or the saw's height has reached it; false when a
   negative factor has deleted the saw. */
static bool rising_saw_read_path(void)
{
	const struct chase_step_with_limit *step = current_object->rising_saw.path;

	if (step->position > game->scroll_position && current_object->z_int > step->limit)
		return true;
	if (step->catch_up_factor < 0)
	{
		delete_current_object();
		return false;
	}
	load_chaser_step(current_object, step->screen_threshold, step->catch_up_factor, step->base_speed, step->wait);
	current_object->rising_saw.path = step + 1;
	return true;
}

/* The saw climbs its floor's slope by its speed. */
static void climb_rising_saw(void)
{
	current_object->z -= current_object->chase_speed * CHASER_SPEED_UNIT;

	const struct climb_wall *wall = climb_wall_under(current_object);
	const uint32_t slope_step = ((uint32_t)wall->x_per_rise * current_object->chase_speed) >> 4; /* cut: shifted without sign */

	if (wall->axis != 0u)
		current_object->rising_saw.fixed_projected_x -= slope_step;
	else
		current_object->rising_saw.fixed_projected_x += slope_step;
	current_object->projected_x = current_object->rising_saw.projected_x_whole;
	current_object->projected_y -= slope_step >> 1;

	uint32_t point_x = current_object->rising_saw.fixed_projected_x;
	uint32_t point_y = current_object->projected_y * 2u;

	unproject_point(&point_x, &point_y);
	current_object->x = point_x;
	current_object->y = point_y;
}

/* The rising saw: it follows its path and holds back as the chasers do; after its wait it rises along its
   floor's slope, at its own speed or with the camera when left behind. */
void rising_saw_rise(void)
{
	int16_t speed = 0;

	if (chaser_reads_path(FLAG_CHASE_STARTED, 304) && current_object->chaser.wait_timer == 0 && !rising_saw_read_path())
		return;
	chaser_hold_ends(current_object, game->no_player_in_play);
	update_screen_position(current_object);
	if (current_object->screen_y <= current_object->chaser.screen_threshold)
		speed = current_object->chaser.base_speed;
	else
	{
		current_object->chaser.wait_timer = 0;
		speed = chaser_catch_up_speed(current_object);
	}
	current_object->chase_speed = speed;
	if (current_object->chaser.wait_timer-- > 1)
	{
		add_to_touchable_list(current_object);
		return;
	}
	current_object->chaser.wait_timer = 0;
	climb_rising_saw();
	add_to_touchable_list(current_object);
}

/* A piece of shaft left where the blade is (given a free object): it steps its animation as the blade rises
   on (saw_shaft_update). */
static void leave_saw_shaft_piece(struct object *blade)
{
	if (game->free_object_count == 0)
		return;

	struct object *shaft = allocate_object();

	shaft->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_FROM_BOTTOM;
	shaft->sprite_frame = PICTURE_STAGES_0B_0F_RISING_SAW_SHAFT_1;
	shaft->sprite_palette = PALETTE_SAW_SHAFT;
	shaft->sprite_offset_x = 8;
	shaft->sprite_offset_y = -28;
	shaft->flags = 0u;
	shaft->saw_shaft_piece.state = 0u;
	shaft->animation = saw_shaft_animation;
	shaft->animation_frame = 1u;
	shaft->projected_x = blade->projected_x;
	shaft->projected_y = blade->projected_y;
	shaft->z = blade->z;
	shaft->saw_shaft_piece.next_step_z = shaft->z_int;
	shaft->handler = saw_shaft_update;
	shaft->parent = blade;
}

/* saw_blade.state */
enum blade_state
{
	BLADE_PLACE,
	BLADE_SLIDING,       /* to the saw */
	BLADE_FREE_CLIPS,
	BLADE_CUTTING,       /* following the saw */
	BLADE_PLACE_AGAIN,
};

/* The blade slides in to the saw, cut at the saw's line. */
static void slide_saw_blade(void)
{
	current_object->y += FIXED(2);

	const struct object *saw = current_object->parent;

	if (saw->y_int <= current_object->y_int)
	{
		current_object->saw_blade.state++;
		current_object->y = saw->y;
	}
	animate(current_object);
	project_object(current_object);
	current_object->draw_depth = current_object->screen_y;
	/* the second clip entry, the blade, then the first clip entry with its left edge at the saw's line */
	struct object *first_clip = current_object->child, *second_clip = first_clip->child;

	queue_sprite_at_depth(second_clip, current_object->draw_depth);
	queue_sprite_at_depth(current_object, current_object->draw_depth);

	uint32_t clip_x = current_object->x;
	uint32_t point_y = current_object->parent->y;

	project_point(current_object->z, &clip_x, &point_y);
	clip_x += current_object->sprite_offset_x;
	first_clip->clip_left = clip_x;
	queue_sprite_at_depth(first_clip, current_object->draw_depth);
}

/* The blade on the saw as it rises, a piece of shaft left behind it, heard every second. */
static void follow_rising_saw(struct object *blade)
{
	const struct object *saw = blade->parent;

	blade->x = saw->x;
	blade->y = saw->y;
	blade->z = saw->z;
	project_object(blade);
	if (height_between(blade->saw_blade.next_shaft_z, blade->z_int) >= SAW_SHAFT_HEIGHT)
	{
		blade->saw_blade.next_shaft_z -= SAW_SHAFT_HEIGHT;
		leave_saw_shaft_piece(blade);
	}
	animate(blade);
	if (blade->saw_blade.sound_timer-- <= 1)
	{
		blade->saw_blade.sound_timer = 60;
		play_sound(SOUND_SAW);
	}
	if (blade->screen_y >= 320)
		return;
	blade->draw_depth = blade->screen_y;
	queue_sprite(blade);
}

/* The saw's blade: it slides in to the saw, cut at the saw's line, then follows it, leaving a piece of
   shaft behind as it rises, with the sound of the saw every second. */
void saw_blade_update(void)
{
	struct object *first_clip = NULL;

	switch (current_object->saw_blade.state)
	{
	case BLADE_PLACE:
	case BLADE_PLACE_AGAIN:
	{
		current_object->saw_blade.state++;

		const struct object *saw = current_object->parent;

		current_object->x = saw->x;
		current_object->y = saw->y;
		current_object->y_int -= 48;
		current_object->z = saw->z;
		project_object(current_object);
		add_clip_entry(add_clip_entry(current_object));
		play_sound(SOUND_BLAST);
		return;
	}
	case BLADE_SLIDING:
		slide_saw_blade();
		return;
	case BLADE_FREE_CLIPS:
		current_object->saw_blade.state++;
		first_clip = current_object->child;
		free_piece(first_clip->child);
		free_piece(first_clip);
		/* fall through */
	case BLADE_CUTTING:
		follow_rising_saw(current_object);
		return;
	}
}

/* The blade's sparks, on the blade while the saw moves. */
void saw_sparks_update(void)
{
	struct object *blade = current_object->parent;

	current_object->screen_x = blade->screen_x;
	current_object->screen_y = blade->screen_y;
	current_object->screen_x += current_object->sprite_offset_x;
	current_object->screen_y += current_object->sprite_offset_y;
	animate(current_object);
	if (current_object->screen_y < 360 && blade->parent->chaser.base_speed != 0)
		queue_sprite_at_depth(current_object, blade->draw_depth + 1);
}

/* saw_shaft_piece.state: it steps its animation with the blade, then stays */
enum shaft_state
{
	SHAFT_STEPPING,
	SHAFT_STILL,
	SHAFT_STEPPING_AGAIN,
};

/* A piece of shaft left under the blade: it steps its animation as the blade rises, then stays until off
   screen. */
void saw_shaft_update(void)
{
	switch (current_object->saw_shaft_piece.state)
	{
	case SHAFT_STEPPING:
	case SHAFT_STEPPING_AGAIN:
		if (height_between(current_object->saw_shaft_piece.next_step_z, current_object->parent->z_int) >= 5)
		{
			current_object->saw_shaft_piece.next_step_z -= 5;
			if (animate_step(current_object).wrapped)
				current_object->saw_shaft_piece.state++;
		}
		update_screen_position(current_object);
		queue_sprite_at_depth(current_object, -23);
		return;
	case SHAFT_STILL:
		if (is_off_screen(current_object))
		{
			delete_current_object();
			return;
		}
		update_screen_position(current_object);
		queue_sprite_at_depth(current_object, -9);
		return;
	}
}

/* Sets up the builder of the grating steps, with no saws yet. */
void grate_steps_init(void)
{
	current_object->x = -FIXED(957);
	current_object->y = FIXED(1268);
	current_object->z = FIXED(8);
	project_object(current_object);
	current_object->row_projected_x = FIXED(current_object->projected_x);
	current_object->grate_steps.row_projected_y = current_object->projected_y;
	find_floor(current_object);
	current_object->grate_steps.rows_left = 15;
	game->rising_saws[0u] = NULL;
	game->rising_saws[1u] = NULL;
	game->rising_saws[2u] = NULL;
	current_object->handler = build_grate_steps;
}

/* Builds the grating steps, a row of three a frame while objects are free, each row lower down the floor's
   slope; each step keeps its column and the height it is cut at. Deletes itself after 15 rows. */
void build_grate_steps(void)
{
	struct object *step = NULL;

	if (game->free_object_count < 6)
		return;
	current_object->projected_y = current_object->grate_steps.row_projected_y;
	current_object->projected_x = current_object->row_projected_x >> 16;
	for (game->grate_step_number = 0; game->grate_step_number < 3; game->grate_step_number++)
	{
		step = object_or_held(allocate_object(), step);
		step->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_FROM_RIGHT | SPRITE_FROM_TOP;
		step->sprite_frame = PICTURE_STAGES_0B_0F_GRATE_STEPS_CUT;
		step->sprite_palette = PALETTE_GRATE_STEP;
		step->sprite_offset_x = 0;
		step->sprite_offset_y = 0;
		step->flags = 0u;
		step->screen_y = 0;
		step->grate_step.column = game->grate_step_number;
		step->handler = grate_step_update;
		step->animation = grate_step_cut_animation;
		step->animation_frame = 0u;
		step->projected_x = current_object->projected_x;
		step->projected_y = current_object->projected_y;
		step->z = current_object->z;
		step->grate_step.cut_z = step->z_int + 30;
		current_object->projected_x += 53;
		current_object->projected_y -= FIXED(53) / 2;
	}
	const struct climb_wall *wall = climb_wall_under(current_object);
	const uint32_t slope_shift = wall->x_per_rise * 30u;

	current_object->row_projected_x += slope_shift;
	current_object->grate_steps.row_projected_y += slope_shift >> 1;
	current_object->z_int += 30;
	if (current_object->grate_steps.rows_left-- > 1)
		return;
	delete_current_object();
}

/* A grating step: once the saw of its column reaches it, it is cut, with debris and a sound, its cut going
   up with the saw. Removed below the screen. */
void grate_step_update(void)
{
	if (current_object->screen_y >= 280)
	{
		delete_current_object();
		return;
	}
	if (current_object->animation_frame != FRAME_NONE)
	{
		if (game->rising_saws[current_object->grate_step.column] != NULL)
		{
			const int16_t cut_z = current_object->grate_step.cut_z;
			const int16_t saw_top_z = game->rising_saws[current_object->grate_step.column]->z_int - 32;

			if (cut_z >= saw_top_z)
			{
				if (height_between(saw_top_z, cut_z) >= -32)
				{
					spawn_grate_step_debris();
					play_sound(SOUND_BREAK_OFF);
				}
				current_object->grate_step.cut_z -= 7;
				if (animate_step(current_object).at_last_step)
					current_object->animation_frame = FRAME_NONE;
			}
		}
	}
	update_screen_position(current_object);
	if (current_object->screen_y < -56)
		return;
	queue_sprite_at_depth(current_object, -8);
}

/* Spawns a grate step's debris when enough objects are free, each piece with its offsets, its speeds plus
   a random part, and its animation. */
void spawn_grate_step_debris(void)
{
	const struct grate_step_debris_list *list = grate_step_debris;
	struct object *debris = NULL;

	if (game->free_object_count < list->count)
		return;
	game->grate_debris_left = list->count;
	game->grate_debris_record = list->pieces;
	do
	{
		debris = object_or_held(allocate_object(), debris);
		debris->sprite_flags = VIDEO_SPRITE_UNZOOMED;
		debris->sprite_palette = PALETTE_GRATE_DEBRIS;
		debris->flags = 0u;
		debris->sprite_offset_x = 0;
		debris->sprite_offset_y = 0;
		debris->handler = grate_step_debris_fly;
		debris->grate_step_debris_view.fixed_projected_x = FIXED(current_object->projected_x);
		debris->projected_y = current_object->projected_y;
		debris->z = FIXED(current_object->grate_step.cut_z);
		const struct grate_debris_piece *record = game->grate_debris_record;

		debris->grate_step_debris_view.projected_x_whole += record->dx;
		debris->projected_y_int += record->dy;
		debris->speed_x = record->speed_x * 256;
		debris->speed_z = record->speed_z * 256;

		const uint32_t scatter = next_random();

		const int16_t scatter_x = scatter, scatter_z = scatter >> 16; /* its two halves, each either way */

		debris->speed_x += scatter_x;
		debris->speed_z += scatter_z;
		debris->animation = record->animation;
		debris->animation_frame = FRAME_NONE;
		debris->animation_speed = 3;
		debris->animation_timer = 0;
		game->grate_debris_record = record + 1;
	} while (game->grate_debris_left-- > 1);
}

/* A piece of grate step debris: it falls, animated, and is removed off screen. */
void grate_step_debris_fly(void)
{
	current_object->speed_z += GRAVITY;
	current_object->z += current_object->speed_z;
	current_object->grate_step_debris_view.fixed_projected_x += current_object->speed_x;
	current_object->projected_x = current_object->grate_step_debris_view.projected_x_whole;
	update_screen_position(current_object);
	if (is_off_screen(current_object))
	{
		delete_current_object();
		return;
	}
	animate(current_object);
	queue_sprite_at_depth(current_object, 224u);
}

/* Waits as rising_saw_init does, then builds the base of the saw's shaft, three pieces down the floor's
   slope; then deletes itself. */
void build_saw_shaft_base(void)
{
	struct object *piece = NULL;

	current_object->handler = build_saw_shaft_base;
	if (game->scroll_position < 14208u && !game->biting_head_done)
		return;
	if (game->free_object_count == 0)
		return;
	current_object->flags = 0u;
	find_floor(current_object);
	current_object->z = current_object->floor_z;
	current_object->z_int -= 58;
	project_object(current_object);
	current_object->saw_shaft_base.fixed_projected_x = FIXED(current_object->projected_x);
	for (game->saw_shaft_part = 0; game->saw_shaft_part < 3; game->saw_shaft_part++)
	{
		piece = object_or_held(allocate_object(), piece);
		piece->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_FROM_BOTTOM;
		piece->sprite_palette = PALETTE_SAW_SHAFT;
		piece->sprite_offset_x = 0;
		piece->sprite_offset_y = 0;
		piece->flags = 0u;
		piece->handler = saw_shaft_base_draw;
		uint16_t piece_frame = SAW_SHAFT_BASE_MIDDLE_FRAME;

		if (game->saw_shaft_part == 0)
			piece_frame = SAW_SHAFT_BASE_END_FRAME;
		else if (game->saw_shaft_part == 2)
		{
			piece->sprite_flags |= SPRITE_FLIP_Y;
			piece_frame = SAW_SHAFT_BASE_END_FRAME;
		}
		piece->sprite_frame = piece_frame;
		piece->projected_x = current_object->saw_shaft_base.projected_x_whole;
		piece->projected_y = current_object->projected_y;
		piece->z = current_object->z;
		current_object->z_int += SAW_SHAFT_HEIGHT;

		const struct climb_wall *wall = climb_wall_under(current_object);
		const uint32_t slope_shift = wall->x_per_rise * SAW_SHAFT_HEIGHT;

		current_object->saw_shaft_base.fixed_projected_x += slope_shift;
		current_object->projected_y += slope_shift >> 1;
	}
	delete_current_object();
}

/* Draws a piece of the shaft base until it has left the screen. */
void saw_shaft_base_draw(void)
{
	update_screen_position(current_object);
	if (check_left_screen(current_object))
	{
		delete_current_object();
		return;
	}
	queue_sprite_at_depth(current_object, -9);
}
