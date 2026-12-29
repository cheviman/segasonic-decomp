/**
 *    Name:        objects/stage_0a.c
 *    Description: stage A's objects, the sand: the cactus, the centipede, the wall pieces, the shaking blocks, the sand rock, the sand arch, the stepped wall, the tornado and the whirlwinds it throws, quicksand, sinkholes, the collapsing sand blocks
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

/* the colour sets of what this file draws (sprite_palette) */
#define PALETTE_CACTUS               0x9070u
#define PALETTE_WHIRLWIND            0x90F0u
#define PALETTE_CENTIPEDE            0x9270u
#define PALETTE_SAND_PUFF            0x1020u
#define PALETTE_WALL_PIECE           0x9080u
#define PALETTE_SHAKING_BLOCK        0x9050u
#define PALETTE_SHAKING_BLOCK_SHADOW 0x1060u    /* the shadow strip */
#define PALETTE_SAND_ROCK            0x9010u
#define PALETTE_SAND_ARCH_BALL       0x9200u
#define PALETTE_SAND_SPRAY           0x9020u
#define PALETTE_STEPPED_WALL         0x8D60u
#define PALETTE_TORNADO_COLUMN       0x1100u
#define PALETTE_SINKHOLE             0x1020u
#define PALETTE_SAND_PATCH           0x9020u
#define PALETTE_RIMMED_SINKHOLE      0x9020u    /* the hole and its rim */
#define PALETTE_SINK_SWIRL_STREAK    0x1210u
#define PALETTE_SINK_SWIRL_PUFF      0x1230u

/* set in listed_sinkhole: draw the sinkhole or sand patch flipped */
#define SPAWN_FLIPPED 0x8000u

/* tornado_number: which of tornado_records it is */
enum { TORNADO_FIRST = 0, TORNADO_SECOND = 1 };

/* marks objects of this file keep in their own flags */
#define FLAG_REMOVE_ME 0x400u
#define QUICKSAND_UNDRAWN 0x1u

/* the half of flags that holds FLAG_AIM_AT_ONCE to FLAG_WALK_DUE, cleared in a new or reused object */
#define FLAGS_LOWER_HALF 0xFFFFu

/* A cactus with its small shadow, flipped when cactus_flipped is set. */
void cactus_init(void)
{
	struct object *shadow = current_object->child;

	current_object->sprite_frame = PICTURE_STAGE_0A_CACTUS_STANDING;
	current_object->sprite_palette = PALETTE_CACTUS;
	current_object->handler = cactus_update;
	if (current_object->cactus_flipped != 0u)
		current_object->sprite_flags |= SPRITE_FLIP_X;
	shadow->sprite_frame = PICTURE_EFFECTS_SHADOW_OVALS;
	shadow->sprite_palette = PALETTE_SHADOW_PLAIN;
	shadow->sprite_scale = SCALE_FULL * 3 / 8;
}

/* The cactus, sorted by the floor under it, and its shadow on the floor. */
static void cactus_draw(void)
{
	struct object *shadow = current_object->child;
	uint8_t bucket = 0;

	queue_sprite_at_floor(current_object);
	bucket = place_sprite_at_current_floor(shadow);
	queue_sprite_in_bucket(shadow, bucket);
}

/* A frame of a lifted cactus: it circles ever wider and rises ever faster. */
static void cactus_spiral(void)
{
	current_object->cactus.angle -= 16u;
	current_object->cactus.angle &= DIRECTION_WRAP;
	current_object->cactus.spiral_speed += 24u; /* in 256ths of a pixel a frame */
	direction_to_speed(current_object->cactus.spiral_speed, current_object->cactus.angle, &current_object->speed_x, &current_object->speed_y);
	current_object->speed_z -= FIXED(3) / 64;
	cactus_draw();
}

/* A cactus rests on its floor until the tornado comes near; then it spirals up off the screen. */
void cactus_update(void)
{
	struct object *tornado = NULL;
	struct object no_tornado = {0};

	move_object_projected(current_object);
	if (delete_if_off_screen())
		return;
	if (current_object->cactus.lifted != 0u)
	{
		cactus_spiral();
		return;
	}
	tornado = game->tornado_object;
	/* without a tornado the distance is taken to a place far off the stage */
	no_tornado.projected_x = -29984;
	no_tornado.projected_y_int = -1887;
	distance_to_object(current_object, tornado != NULL ? tornado : &no_tornado);
	if (game->nearest_player_distance <= 96)
	{
		current_object->cactus.lifted = 1u;
		current_object->sprite_frame = PICTURE_STAGE_0A_CACTUS_LIFTED;
		current_object->speed_z = -(FIXED(3) / 4 + 1);
		cactus_spiral();
		return;
	}
	fall_to_floor(current_object);
	cactus_draw();
}

/* whirlwind_spin_step goes round this many values */
#define WHIRLWIND_SPIN_STEPS 64u

/* A small whirlwind where the tornado is, each spinning at its own pace. */
void spawn_whirlwind(void)
{
	struct object *whirlwind = NULL;

	game->spawn_count = 1u;
	whirlwind = spawn_object_with_pieces(NULL);
	if (whirlwind != NULL)
	{
		copy_position_to(whirlwind);
		game->whirlwind_spin_step += 11u;
		game->whirlwind_spin_step %= WHIRLWIND_SPIN_STEPS;
		whirlwind->sprite_palette = PALETTE_WHIRLWIND;
		whirlwind->whirlwind.spin_step = game->whirlwind_spin_step;
		whirlwind->hitbox_size_x = 8u;
		whirlwind->hitbox_height = 40u;
		whirlwind->kind = CONTACT_WHIRLWIND;
		whirlwind->handler = whirlwind_aim;
	}
}

/* The whirlwind heads for the farthest player, then moves. */
void whirlwind_aim(void)
{
	int16_t farthest_distance = 0;

	face_nearest_player(current_object);
	game->distance_to_player_1++;
	game->distance_to_player_2++;
	game->distance_to_player_3++;
	farthest_distance = game->distance_to_player_1;
	current_object->direction = game->direction_to_player_1;
	if (farthest_distance < game->distance_to_player_2)
	{
		farthest_distance = game->distance_to_player_2 + 1u;
		current_object->direction = game->direction_to_player_2;
	}
	/* bug kept: with player 3 the farthest it heads for player 2 */
	if (farthest_distance < game->distance_to_player_3)
		current_object->direction = game->direction_to_player_2;
	current_object->speed = game->nearest_player_distance * 3;
	current_object->whirlwind.timer = 240;
	current_object->handler = whirlwind_move;
	whirlwind_move();
}

/* Stops the whirlwind and starts it vanishing. */
static void whirlwind_start_vanish(void)
{
	current_object->speed_x = 0;
	current_object->speed_y = 0;
	current_object->whirlwind.frame_index = 0;
	current_object->handler = whirlwind_vanish;
	whirlwind_vanish();
}

/* The whirlwind circles as it goes, until its time is up or it touches something. */
void whirlwind_move(void)
{
	int32_t forward_x = 0, forward_y = 0;

	if (current_object->whirlwind.timer <= 0)
	{
		whirlwind_start_vanish();
		return;
	}
	current_object->whirlwind.timer--;
	if ((current_object->flags & FLAG_TOUCHED) != 0u)
	{
		whirlwind_start_vanish();
		return;
	}
	move_object_projected(current_object);
	if (delete_if_off_screen())
		return;
	current_object->whirlwind.spin_angle = (current_object->whirlwind.spin_angle + current_object->whirlwind.spin_step) & DIRECTION_WRAP;
	direction_to_speed(256u, current_object->whirlwind.spin_angle, &current_object->speed_x, &current_object->speed_y);
	direction_to_speed(current_object->speed, current_object->direction, &forward_x, &forward_y);
	current_object->speed_x += forward_x;
	current_object->speed_y += forward_y;
	current_object->whirlwind.frame_index = (current_object->whirlwind.frame_index + 1) % 4;
	current_object->sprite_frame = whirlwind_sprites[current_object->whirlwind.frame_index];
	queue_sprite(current_object);
	add_to_touchable_list(current_object);
}

/* The whirlwind fades out frame by frame, still touchable, then goes. */
void whirlwind_vanish(void)
{
	move_object_projected(current_object);
	current_object->whirlwind.timer = (current_object->whirlwind.timer + 1) % 2;
	if (current_object->whirlwind.timer == 0)
	{
		current_object->sprite_frame = whirlwind_vanish_sprites[current_object->whirlwind.frame_index];
		current_object->whirlwind.frame_index++;
		if (current_object->whirlwind.frame_index > 7)
		{
			delete_object_and_children();
			return;
		}
	}
	queue_sprite(current_object);
	add_to_touchable_list(current_object);
}

/* The points of the head's path the body follows (centipede_path_points), a ring. */
#define CENTIPEDE_PATH_LENGTH 51

/* game->centipede_command, what the head tells its body */
enum { CENTIPEDE_CRAWL = 0, CENTIPEDE_HOLD = 1, CENTIPEDE_GONE = 9 };

/* headings to each of the views a centipede's head and tail are drawn from */
#define HEADING_PER_VIEW 146u

/* the head's speed, in 256ths of a pixel a frame: CENTIPEDE_LEAST_SPEED and twice the distance to the player,
   the latter starting over each CENTIPEDE_SPEED_SPAN */
#define CENTIPEDE_LEAST_SPEED 256
#define CENTIPEDE_SPEED_SPAN  1024

/* The picture, of the head's or the tail's eight, for a piece going along 'heading', turned by 'turned' views. */
static uint16_t centipede_view(uint16_t heading, uint16_t turned)
{
	return (heading / HEADING_PER_VIEW + turned) % 8;
}

/* The centipede: its head, nine body segments and a tail, each with a shadow; every piece waits a little
   longer than the one before to follow. */
void centipede_init(void)
{
	struct object *last = NULL;
	uint16_t number = 0;
	struct object *head_shadow = NULL, *segment = NULL, *shadow = NULL, *segment_ahead = NULL;

	current_object->hitbox_size_x = 16u;
	current_object->hitbox_height = 50u;
	current_object->kind = CONTACT_HURT_IN_PLACE;
	current_object->sprite_frame = PICTURE_STAGE_0A_CENTIPEDE_HEAD;
	current_object->sprite_palette = PALETTE_CENTIPEDE;
	head_shadow = current_object->child;
	head_shadow->sprite_frame = PICTURE_EFFECTS_SHADOW_OVALS;
	head_shadow->sprite_palette = PALETTE_SHADOW_PLAIN;
	segment = head_shadow;
	for (number = 1u; number <= 10; number++)
	{
		segment_ahead = segment;
		game->spawn_count = 2u;
		/* a failed spawn goes on with the last shadow (none at first) */
		segment = object_or_held(spawn_object_with_pieces(&last), shadow);
		copy_position_to(segment);
		segment->sprite_frame = PICTURE_STAGE_0A_CENTIPEDE_SEGMENT;
		segment->sprite_palette = PALETTE_CENTIPEDE;
		segment->handler = centipede_segment_wait;
		segment->centipede.path_index = number * 5u;
		shadow = segment->child;
		shadow->sprite_frame = PICTURE_EFFECTS_SHADOW_OVALS;
		shadow->sprite_palette = PALETTE_SHADOW_PLAIN;
		shadow->sprite_scale = SCALE_FULL * 5 / 8;
	}
	/* the last segment made is the tail */
	segment->centipede.segment_ahead = segment_ahead;
	segment->sprite_scale = SCALE_FULL;
	segment->sprite_frame = PICTURE_STAGE_0A_CENTIPEDE_TAIL;
	segment->sprite_palette = PALETTE_CENTIPEDE;
	segment->handler = centipede_tail_wait;
	current_object->handler = centipede_chase;
	game->centipede_command = CENTIPEDE_CRAWL;
	add_to_rider_list(current_object);
}

/* frames a piece's hop lasts from the moment it leaves its floor */
#define CENTIPEDE_HOP_FRAMES 90

/* The puff of a piece that has just landed. */
static void centipede_puff_on_landing(void)
{
	if (current_object->centipede.hop_timer == CENTIPEDE_HOP_FRAMES)
		spawn_centipede_sand_puff();
}

/* A piece's frame once it is in its place: it hops, raises its puff and is drawn. */
static void centipede_hop_and_draw(void)
{
	centipede_hop();
	centipede_puff_on_landing();
	draw_centipede_piece();
}

/* The head turns toward the nearest player, unless it is falling, and moves. */
static void centipede_aim_and_move(void)
{
	game->nearest_player_distance = 0;
	game->centipede_command = CENTIPEDE_CRAWL;
	if (current_object->speed_z <= 0)
	{
		add_to_touchable_list(current_object);
		face_nearest_player(current_object);
		if (game->nearest_player_floor_z >= PIT_FLOOR_Z)
			current_object->anchor_y = 0;
	}
	centipede_move();
}

/* The centipede's head follows the nearest player until scroll_position passes leave_position. With nobody in
   play it stays on its last path point and holds the body. */
void centipede_chase(void)
{
	const struct centipede_path_point *last_point = NULL;
	struct centipede_path_point *point = NULL;
	uint8_t write_index = 0;

	move_object_projected(current_object);
	if (game->scroll_position > current_object->leave_position)
	{
		current_object->handler = centipede_leave;
		centipede_aim_and_move();
		return;
	}
	if (game->active_player_count != 0u)
	{
		centipede_aim_and_move();
		return;
	}
	write_index = current_object->centipede.path_write_index;
	last_point = &game->centipede_path_points[write_index == 0u ? CENTIPEDE_PATH_LENGTH - 1 : write_index - 1];
	current_object->projected_x = last_point->projected_x;
	current_object->projected_y_int = last_point->projected_y;
	point = &game->centipede_path_points[write_index];
	point->projected_x = current_object->projected_x;
	point->projected_y = current_object->projected_y_int;
	current_object->speed_x = 0;
	current_object->speed_y = 0;
	current_object->anchor_y = 640;
	game->centipede_command = CENTIPEDE_HOLD;
	centipede_hop_and_draw();
}

/* The head goes off along leave_direction; once off the screen the body goes too. */
void centipede_leave(void)
{
	move_object_projected(current_object);
	if (delete_if_off_screen())
	{
		game->centipede_command = CENTIPEDE_GONE;
		return;
	}
	game->centipede_command = CENTIPEDE_CRAWL;
	current_object->direction = current_object->leave_direction;
	game->nearest_player_distance = 31;
	centipede_move();
}

/* The head's step: it weaves along its way, its speed growing with the distance to the player and starting
   over every 512 pixels of it, and writes the path the body follows unless it holds. */
void centipede_move(void)
{
	uint32_t speed = 0;
	int32_t wobble_x = 0, wobble_y = 0;
	struct centipede_path_point *point = NULL;

	current_object->sprite_frame = centipede_head_frames[centipede_view(current_object->direction, 1u)];
	speed = game->nearest_player_distance * 2 % CENTIPEDE_SPEED_SPAN + CENTIPEDE_LEAST_SPEED;
	direction_to_speed(speed * 2u, current_object->direction, &current_object->speed_x, &current_object->speed_y);
	current_object->centipede.wobble_angle -= 16u;
	current_object->centipede.wobble_angle &= DIRECTION_WRAP;
	direction_to_speed(speed, current_object->centipede.wobble_angle, &wobble_x, &wobble_y);
	current_object->speed_x += wobble_x;
	current_object->speed_y += wobble_y;
	if (game->centipede_command != CENTIPEDE_HOLD)
	{
		point = &game->centipede_path_points[current_object->centipede.path_write_index];
		point->projected_x = current_object->projected_x;
		point->projected_y = current_object->projected_y_int;
		current_object->centipede.path_write_index++;
		if (current_object->centipede.path_write_index >= CENTIPEDE_PATH_LENGTH)
			current_object->centipede.path_write_index = 0;
	}
	centipede_hop_and_draw();
}

/* A body segment counts its delay down, hopping in place, then follows. */
void centipede_segment_wait(void)
{
	current_object->centipede.path_index--;
	if (current_object->centipede.path_index <= 0)
	{
		current_object->handler = centipede_segment_follow;
		centipede_segment_follow();
		return;
	}
	centipede_hop_and_draw();
}

/* A body segment takes the next path point unless the body is held, hops and is drawn like the head; goes
   when the head has gone. */
void centipede_segment_follow(void)
{
	move_object_projected(current_object);
	if (game->centipede_command == CENTIPEDE_GONE)
	{
		delete_object_and_children();
		return;
	}
	if (game->centipede_command != CENTIPEDE_HOLD)
		centipede_follow_path();
	centipede_hop_and_draw();
}

/* The tail counts its delay down, hopping in place, then follows. */
void centipede_tail_wait(void)
{
	current_object->centipede.path_index--;
	if (current_object->centipede.path_index <= 0)
	{
		current_object->handler = centipede_tail_follow;
		centipede_tail_follow();
		return;
	}
	centipede_hop_and_draw();
}

/* The tail: like a body segment, its sprite turned toward the segment ahead. */
void centipede_tail_follow(void)
{
	struct object *segment_ahead = NULL;

	move_object_projected(current_object);
	if (game->centipede_command == CENTIPEDE_GONE)
	{
		delete_object_and_children();
		return;
	}
	if (game->centipede_command != CENTIPEDE_HOLD)
	{
		segment_ahead = current_object->centipede.segment_ahead;
		direction_to_object(current_object, segment_ahead);
		current_object->sprite_frame = centipede_tail_frames[centipede_view(current_object->direction, 5u)];
		centipede_follow_path();
	}
	centipede_hop_and_draw();
}

/* Puts the piece on its next point of the head's path. */
void centipede_follow_path(void)
{
	const struct centipede_path_point *point = &game->centipede_path_points[current_object->centipede.path_index];

	current_object->projected_x = point->projected_x;
	current_object->projected_y_int = point->projected_y;
	current_object->centipede.path_index++;
	if (current_object->centipede.path_index >= CENTIPEDE_PATH_LENGTH)
		current_object->centipede.path_index = 0;
}

/* A piece hops: up while hop_timer runs, then down to its floor, and again. */
void centipede_hop(void)
{
	if (current_object->centipede.hop_timer == 0u)
	{
		fall_to_floor(current_object);
		current_object->speed_z -= FIXED(1) / 4;
		if (current_object->z >= 8)
		{
			current_object->speed_z = 0;
			current_object->centipede.hop_timer = CENTIPEDE_HOP_FRAMES;
		}
	}
	else
	{
		current_object->centipede.hop_timer--;
		current_object->speed_z -= FIXED(3) / 128;
	}
}

/* Draws a centipede piece sorted by the floor under it, and its shadow just behind. */
void draw_centipede_piece(void)
{
	struct object *shadow = current_object->child;

	queue_sprite_at_floor(current_object);
	add_to_rider_list(current_object);
	place_sprite_at_current_floor(shadow);
	queue_sprite_at_depth(shadow, shadow->screen_y - 10u);
}

/* A puff of sand where a centipede piece lands. */
void spawn_centipede_sand_puff(void)
{
	struct object *puff = NULL;

	game->spawn_count = 1u;
	puff = spawn_object_with_pieces(NULL);
	if (puff == NULL)
		return;
	copy_position_to(puff);
	puff->projected_y_int += 6u;
	puff->sand_puff.lifetime = 45;
	puff->sprite_frame = PICTURE_EFFECTS_SAND_PUFF_PUFF;
	puff->sprite_palette = PALETTE_SAND_PUFF;
	puff->sprite_scale = SCALE_FULL * 3 / 2;
	puff->handler = sand_puff_start;
}

/* The puff takes its place, then animates from the next frame. */
void sand_puff_start(void)
{
	unproject_object(current_object);
	add_to_rider_list(current_object);
	current_object->handler = sand_puff_animate;
}

/* The puff runs through its frames for its lifetime, or until it is over a pit. */
void sand_puff_animate(void)
{
	unproject_object(current_object);
	if (current_object->floor_z_int >= PIT_FLOOR_Z)
	{
		delete_object_and_children();
		return;
	}
	if (current_object->sand_puff.lifetime-- == 0u)
	{
		delete_object_and_children();
		return;
	}
	current_object->sand_puff.frame_index++;
	if (current_object->sand_puff.frame_index > 2)
		current_object->sand_puff.frame_index = 0;
	current_object->sprite_frame = sand_puff_frames[current_object->sand_puff.frame_index];
	queue_sprite(current_object);
	add_to_rider_list(current_object);
}

/* A piece of green stone wall. Its box is set but never used: it is only drawn. */
void wall_piece_init(void)
{
	const struct hitbox_size_and_offset *box = NULL;

	current_object->sprite_frame = wall_piece_frames[current_object->wall_variant];
	current_object->sprite_palette = PALETTE_WALL_PIECE;
	current_object->handler = wall_piece_draw;
	current_object->flags |= FLAG_BOX;
	current_object->hitbox_height = 40u;
	box = &wall_piece_boxes[current_object->wall_variant];
	current_object->hitbox_size_x = box->size_x;
	current_object->hitbox_size_y = box->size_y;
	current_object->hitbox_offset_x = box->offset_x;
	current_object->hitbox_offset_y = box->offset_y;
}

/* The wall piece, drawn a little in front near the top of the screen. */
void wall_piece_draw(void)
{
	int16_t depth = 0;

	unproject_object(current_object);
	if (delete_if_off_screen())
		return;
	depth = current_object->screen_y;
	if (depth <= 224)
	{
		depth += 20;
		if (depth > 238)
			depth = 238;
	}
	queue_sprite_at_depth(current_object, depth);
}

/* the block_variant that shakes low, with a shadow strip; the others are tall, with a second block */
enum { SHAKING_BLOCK_WITH_SHADOW = 0 };

/* A shaking block with one more part: a second block, or its shadow strip. Tried again next frame without a
   free piece. */
void shaking_block_init(void)
{
	const struct hitbox_size_and_offset *box = NULL;
	struct object *part = NULL;

	current_object->sprite_palette = PALETTE_SHAKING_BLOCK;
	current_object->flags |= FLAG_BOX;
	current_object->hitbox_height = 40u;
	box = &shaking_block_boxes[current_object->block_variant];
	current_object->hitbox_size_x = box->size_x;
	current_object->hitbox_size_y = box->size_y;
	current_object->hitbox_offset_x = box->offset_x;
	current_object->hitbox_offset_y = box->offset_y;
	game->spawn_count = 1u;
	part = add_pieces_to_current_object();
	if (part == NULL)
		return;
	if (current_object->block_variant != SHAKING_BLOCK_WITH_SHADOW)
	{
		part->sprite_frame = PICTURE_STAGE_0A_SHAKING_BLOCK_TALL_BLOCK_SIDE;
		part->sprite_palette = PALETTE_SHAKING_BLOCK;
	}
	else
	{
		part->sprite_frame = PICTURE_STAGE_0A_SHAKING_BLOCK_SHADOW;
		part->sprite_palette = PALETTE_SHAKING_BLOCK_SHADOW;
	}
	current_object->handler = shaking_block_animate;
}

/* The block shakes through its frames: behind everything with its shadow, or in front of everything with
   its second block. */
void shaking_block_animate(void)
{
	uint8_t bucket = 0;
	struct object *shadow = NULL, *second_block = NULL;

	unproject_object(current_object);
	if (delete_if_off_screen())
		return;
	if (current_object->shaking_block.frame_timer-- == 0u)
	{
		current_object->shaking_block.frame_timer = 2;
		current_object->sprite_frame = shaking_block_frames[current_object->block_variant][current_object->shaking_block.frame_index];
		current_object->shaking_block.frame_index++;
		if (current_object->shaking_block.frame_index > 2)
			current_object->shaking_block.frame_index = 0;
	}
	if (current_object->block_variant == SHAKING_BLOCK_WITH_SHADOW)
	{
		queue_sprite_in_bucket(current_object, BUCKET_BACK);
		shadow = current_object->child;
		bucket = place_sprite_at_current_floor(shadow);
		shadow->screen_x -= 16u;
		shadow->screen_y += 7u;
		queue_sprite_in_bucket(shadow, bucket);
	}
	else
	{
		queue_sprite_on_top(current_object);
		second_block = current_object->child;
		place_sprite_near_current(second_block, -40, 32);
		queue_sprite_on_top(second_block);
	}
}

/* A sandstone boulder and its second part, solid. */
void sand_rock_init(void)
{
	struct object *second_part = current_object->child;

	current_object->sprite_flags = 0u;
	current_object->sprite_frame = PICTURE_STAGE_0A_SAND_ROCK_ROCK;
	current_object->sprite_palette = PALETTE_SAND_ROCK;
	current_object->flags |= FLAG_BOX;
	current_object->hitbox_size_x = 34u;
	current_object->hitbox_size_y = 33u;
	current_object->hitbox_offset_x = -33;
	current_object->hitbox_offset_y = 3;
	current_object->hitbox_height = 32u;
	current_object->kind = CONTACT_SOLID;
	current_object->handler = sand_rock_update;
	second_part->sprite_flags = 0u;
	second_part->sprite_palette = PALETTE_SAND_ROCK;
}

/* At the first touch the boulder gives out its rings, if it has any, and crumbles. */
void sand_rock_update(void)
{
	unproject_object(current_object);
	fall_to_floor(current_object);
	if (delete_if_off_screen())
		return;
	if (current_object->sand_rock.crumbling != 0u)
	{
		sand_rock_crumble();
		return;
	}
	if ((current_object->flags & FLAG_TOUCHED) == 0u)
	{
		sand_rock_draw();
		return;
	}
	current_object->sand_rock.crumbling = 1u;
	if (current_object->sand_ring_count == 0u)
	{
		sand_rock_crumble();
		return;
	}
	game->released_ring_flip = 0u;
	game->rings_to_release = current_object->sand_ring_count;
	game->released_ring_angle = current_object->rock_ring_angle;
	drop_rings();
	sand_rock_draw();
}

/* The boulder and its part step through the crumbling frames, one apart, then go. */
void sand_rock_crumble(void)
{
	uint32_t frame = 0;

	current_object->sand_rock.frame_count++;
	if (current_object->sand_rock.frame_count <= 1)
	{
		sand_rock_draw();
		return;
	}
	if (current_object->sand_rock.crumble_frame <= 13)
	{
		frame = current_object->sand_rock.crumble_frame;
		current_object->sprite_frame = sand_rock_crumble_frames[frame];
		current_object->sand_rock.frame_count = 0;
		current_object->sand_rock.crumble_frame++;
		frame++;
		if (frame <= 13u)
			current_object->child->sprite_frame = sand_rock_crumble_frames[frame];
		sand_rock_draw();
		return;
	}
	current_object->sand_rock.frame_count = 0;
	current_object->sand_rock.crumble_frame = 0;
	current_object->sand_rock.crumbling = 0u;
	current_object->sprite_frame = sand_rock_crumble_frames[0];
	delete_object_and_children();
}

/* Draws the boulder; touchable while whole. */
void sand_rock_draw(void)
{
	queue_sprite_at_depth(current_object, current_object->screen_y + 20u);
	if (current_object->sand_rock.crumble_frame == 0)
		add_to_touchable_list(current_object);
}

/* Unused: draws the boulder's part over it. */
void sand_rock_draw_piece(void)
{
	struct object *second_part = current_object->child;

	second_part->screen_x = current_object->screen_x;
	second_part->screen_y = current_object->screen_y;
	queue_sprite_at_depth(second_part, second_part->screen_y + 31u);
}

/* A row of sand balls under the sand: the unseen leader and its balls, each a step further along and later
   in its bobbing than the one before. */
void sand_arch_init(void)
{
	struct object *last = NULL;
	uint16_t ball_phase = 0, phase_spacing = 0;
	uint32_t number = 0, ball_count = 0;
	struct object *previous_shadow = NULL, *ball = NULL, *ball_shadow = NULL;

	current_object->direction = current_object->arch_row_direction * 64u;
	current_object->sprite_flags = 0u;
	current_object->sprite_frame = PICTURE_STAGE_0A_SAND_ARCH_BALL;
	current_object->sprite_palette = PALETTE_SAND_ARCH_BALL;
	current_object->handler = sand_arch_update;
	previous_shadow = current_object->child;
	previous_shadow->sprite_flags = 0u;
	previous_shadow->sprite_frame = PICTURE_STAGE_0A_SAND_ARCH_BALL;
	previous_shadow->sprite_palette = PALETTE_SHADOW_PLAIN;
	ball_count = current_object->ball_count;
	phase_spacing = divide_s16(current_object->bob_spread, ball_count + 1u);
	do
	{
		number++;
		game->spawn_count = 2u;
		/* a failed spawn goes on with the last shadow (none at first) */
		ball = object_or_held(spawn_object_with_pieces(&last), ball_shadow);
		previous_shadow->child = ball;
		copy_position_to(ball);
		ball->sprite_flags = 0u;
		ball->sprite_frame = PICTURE_STAGE_0A_SAND_ARCH_BALL;
		ball->sprite_palette = PALETTE_SAND_ARCH_BALL;
		ball->direction = current_object->direction;
		ball->hitbox_size_x = 16u;
		ball->hitbox_height = 16u;
		ball->kind = CONTACT_HURT_IN_PLACE;
		ball->handler = sand_arch_ball_init;
		ball_phase = (ball_phase - phase_spacing) & DIRECTION_WRAP;
		ball->sand_arch.bob_phase = ball_phase;
		ball->sand_arch.row_position = number * 6u;
		ball_shadow = ball->child;
		ball_shadow->sprite_flags = 0u;
		ball_shadow->sprite_frame = PICTURE_STAGE_0A_SAND_ARCH_BALL;
		ball_shadow->sprite_palette = PALETTE_SHADOW_PLAIN;
		previous_shadow = ball_shadow;
	} while (number != ball_count);
}

/* The row's leader: only its shadow is drawn. Goes with its balls once all have fallen. The on-screen
   toggle it keeps in row_position is never read. */
void sand_arch_update(void)
{
	uint8_t bucket = 0;
	struct object *shadow = NULL;

	unproject_object(current_object);
	current_object->sand_arch.row_position = (current_object->sand_arch.row_position + is_on_screen(current_object)) % 2u;
	if (current_object->sand_arch.balls_gone < current_object->ball_count)
	{
		shadow = current_object->child;
		bucket = place_sprite_at_current_floor(shadow);
		queue_sprite_in_bucket(shadow, bucket);
		return;
	}
	delete_object_and_children();
}

/* Puts the ball at its place along the row. */
void sand_arch_ball_init(void)
{
	direction_to_speed(512u * current_object->sand_arch.row_position, current_object->direction, &current_object->speed_x, &current_object->speed_y);
	move_object_projected(current_object);
	current_object->speed_x = 0;
	current_object->speed_y = 0;
	current_object->handler = sand_arch_ball_delay;
	sand_arch_ball_delay();
}

/* The ball waits its turn, unseen. */
void sand_arch_ball_delay(void)
{
	add_to_rider_list(current_object);
	current_object->sand_arch.bob_phase += 2u;
	if (current_object->sand_arch.bob_phase <= 1023)
	{
		return;
	}
	current_object->sand_arch.bob_phase &= DIRECTION_WRAP;
	current_object->handler = sand_arch_ball_move;
}

/* The whole pixels from the object's height to its floor: negative once it is under it. */
static int16_t height_over_floor(const struct object *object)
{
	return object->floor_z_int - object->z_int;
}

/* frames a ball's spray keeps each picture, after the one that shows it */
#define SPRAY_FRAMES 2u

/* The ball bobs in and out of the sand as it goes, throwing spray at the surface. Over a pit it falls and
   counts itself gone. */
void sand_arch_ball_move(void)
{
	int16_t below_floor = 0;
	struct object *leader = NULL, *shadow = NULL;

	move_object_projected(current_object);
	add_to_touchable_list(current_object);
	add_to_rider_list(current_object);
	if (current_object->floor_z_int < PIT_FLOOR_Z)
	{
		sand_arch_ball_bob();
		below_floor = current_object->z_int - current_object->floor_z_int;
		if (below_floor >= 16)
			return;
		if (below_floor < -8)
			queue_sprite_at_floor(current_object);
	}
	else
	{
		if (current_object->z_int >= PIT_FLOOR_Z)
		{
			leader = current_object->parent;
			leader->sand_arch.balls_gone++;
			current_object->handler = sand_arch_ball_gone;
		}
		fall_to_floor(current_object);
		queue_sprite_at_floor(current_object);
	}
	shadow = current_object->child;
	if (height_over_floor(current_object) <= 16)
	{
		if (shadow->spray_timer-- == 0u)
		{
			shadow->spray_timer = SPRAY_FRAMES;
			shadow->sprite_frame = sand_arch_spray_frames[shadow->piece_frame];
			shadow->sprite_palette = PALETTE_SAND_SPRAY;
			shadow->piece_frame = (shadow->piece_frame + 1) % 4;
		}
		place_sprite_near_current(shadow, 0u, 8u);
		shadow->screen_y -= current_object->z_int - current_object->floor_z_int;
		queue_sprite(shadow);
		return;
	}
	shadow->sprite_frame = PICTURE_STAGE_0A_SAND_ARCH_BALL;
	shadow->sprite_palette = PALETTE_SHADOW_PLAIN;
	place_sprite_near_current(shadow, 0u, height_over_floor(current_object));
	queue_sprite_at_depth(shadow, shadow->screen_y - 16u);
	shadow->piece_frame = 0;
}

/* Does nothing: a ball that fell out of the stage, until its leader removes the row. */
void sand_arch_ball_gone(void)
{
}

/* The ball bobs up and down. */
void sand_arch_ball_bob(void)
{
	current_object->sand_arch.bob_phase += 12u;
	current_object->sand_arch.bob_phase &= DIRECTION_WRAP;
	current_object->speed_z = -sine_table[current_object->sand_arch.bob_phase] * 12;
}

/* A long green wall of five stepped panels, solid. */
void stepped_wall_init(void)
{
	current_object->sprite_flags = SPRITE_FROM_LEFT | SPRITE_FROM_BOTTOM;
	current_object->sprite_frame = PICTURE_STAGE_0A_STEPPED_WALL_WALL;
	current_object->sprite_palette = PALETTE_STEPPED_WALL | PALETTE_GROUP_1;
	current_object->flags |= FLAG_BOX;
	current_object->hitbox_size_x = 29u;
	current_object->hitbox_size_y = 220u;
	current_object->hitbox_offset_x = 115;
	current_object->hitbox_offset_y = -126;
	current_object->hitbox_height = 128u;
	current_object->kind = CONTACT_SOLID_STURDY;
	current_object->handler = stepped_wall_draw;
}

/* The stepped wall, behind everything. */
void stepped_wall_draw(void)
{
	unproject_object(current_object);
	if (!delete_if_off_screen())
	{
		queue_sprite_in_bucket(current_object, BUCKET_BACK);
		add_to_touchable_list(current_object);
	}
}

#define TORNADO_COLUMNS 5

/* a column's radius swings between these, by a step of less than TORNADO_RADIUS_STEP_SPAN */
#define TORNADO_RADIUS_LEAST        4096
#define TORNADO_RADIUS_MOST         26624
#define TORNADO_RADIUS_STEP_SPAN    1024u
#define TORNADO_RADIUS_FIRST_STEP   512u
/* the first column's radius, and what each next one has more */
#define TORNADO_FIRST_COLUMN_RADIUS 16384u
#define TORNADO_COLUMN_SPACING      8192u

/* scroll positions: the second tornado need not wait for the sand blocks' leader, and the rear zone goes */
#define SECOND_TORNADO_SCROLL 39936u
#define REAR_ZONE_END_SCROLL  58624u

/* the sides of the box of the tornado and of the hazards it leaves: the long one lies across its way */
#define TORNADO_BOX_SHORT 128u
#define TORNADO_BOX_LONG  240u
/* how far outside its floor block's edge a hazard is left */
#define HAZARD_BESIDE_BLOCK FIXED(8)
/* the zone trailing the tornado: how long it is, and how far behind it starts */
#define REAR_ZONE_LENGTH 512u
#define REAR_ZONE_GAP    64u

/* The quarter of the turn a tornado's direction is in (enum quarter). */
static uint16_t quarter_of(uint16_t direction)
{
	return direction / DIRECTION_QUARTER;
}

/* A tornado heading a full turn (QUARTER_FULL_TURN) counts as going toward minus y for its records, hazards and
   rear zone, and toward plus y where it moves and tests the screen. */

/* The tornado's five columns, spread round it with growing radius. Each keeps its own angle offset,
   radius and how fast the radius changes. */
static void tornado_add_columns(void)
{
	uint16_t angle_offset = 0, radius = TORNADO_FIRST_COLUMN_RADIUS;
	uint32_t i = 0;
	struct object *column = NULL, *column_top = NULL;

	for (i = 0; i < TORNADO_COLUMNS; i++)
	{
		column = object_or_held(allocate_object(), column);
		column->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
		column->sprite_palette = PALETTE_TORNADO_COLUMN;
		column->handler = tornado_column_circle;
		column->flags = 0u;
		column->sprite_offset_x = 0;
		column->sprite_offset_y = 0;
		column->tornado_column.radius_step = TORNADO_RADIUS_FIRST_STEP;
		column->tornado_column.radius = radius;
		radius += TORNADO_COLUMN_SPACING;
		column->tornado_column.angle_offset = angle_offset;
		angle_offset += 204u;
		column->animation = tornado_column_animation;
		column->animation_frame = 0u;
		column->animation_speed = 1;
		column->animation_timer = 0;
		current_object->tornado.columns[i] = column;
		column->parent = current_object;
		column->child = NULL;
		column_top = allocate_piece();
		if (column_top != NULL)
		{
			column_top->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
			column_top->sprite_palette = PALETTE_TORNADO_COLUMN;
			column->child = column_top;
		}
	}
}

/* The tornado of the stage list: waits while the sand blocks' leader is out, takes its place, lists and
   script from tornado_records, and adds its zone behind and its columns. */
void tornado_start(void)
{
	const struct tornado_start_record *record = NULL;

	if (game->sand_block_leader_active && (current_object->tornado_number != TORNADO_SECOND || game->scroll_position < SECOND_TORNADO_SCROLL))
		return;
	record = tornado_records[current_object->tornado_number];
	current_object->x = FIXED(record->x);
	current_object->y = FIXED(record->y);
	current_object->next_hazard = record->hazards;
	current_object->whirlwinds = record->whirlwinds;
	current_object->tornado.path = record->path;
	current_object->flags = FLAG_BOX;
	current_object->chaser.holding_back = false;
	current_object->kind = CONTACT_TORNADO;
	current_object->chaser.wait_timer = 0;
	current_object->tornado.rotation_angle = 0u;
	current_object->hitbox_height = 112u;
	current_object->tornado.off_screen = true;
	project_object(current_object);
	current_object->handler = tornado_move;
	game->chaser_object = current_object;
	game->tornado_object = current_object;
	game->group_leader_0_held = true;
	if (current_object->tornado_number == TORNADO_FIRST)
	{
		game->players_frozen = true;
		spawn_chaser_back_zone(1u);
	}
	else
		spawn_tornado_rear_zone();
	if (game->free_object_count >= TORNADO_COLUMNS)
		tornado_add_columns();
}

/* The tornado, a chaser: holds back while nobody is in play, one has a mishap or drops in; after its wait
   it loads the next script record once the scroll or its own place reaches it. */
void tornado_move(void)
{
	const struct tornado_path_step *step = NULL;

	if (game->map_screen_active)
	{
		tornado_remove_with_columns();
		return;
	}
	if (!chaser_reads_path(FLAG_CHASE_STARTED, current_object->direction < DIRECTION_PLUS_X || current_object->direction > DIRECTION_PLUS_Y ? 400 : -80))
	{
		tornado_move_step();
		return;
	}
	if (game->running_game_mode != GAME_MODE_SCREEN_WIPE)
		current_object->chaser.wait_timer--;
	if (current_object->chaser.wait_timer > 0)
	{
		tornado_move_step();
		return;
	}
	current_object->chaser.wait_timer = 0;
	step = current_object->tornado.path;
	if (step->position <= game->scroll_position)
	{
		tornado_load_record(step);
		return;
	}
	if (quarter_of(current_object->direction) > QUARTER_FULL_TURN)
		return;
	if (has_reached(current_object, quarter_of(current_object->direction), step->coordinate))
		tornado_load_record(step);
	else
		tornado_move_step();
}

/* Loads a script record: threshold, speeds, wait and direction. A negative catch_up_factor ends the script:
   the tornado goes, opening the goal if base_speed is negative too. */
void tornado_load_record(const struct tornado_path_step *step)
{
	uint16_t size_x = 0, size_y = 0;

	if (step->catch_up_factor < 0)
	{
		if (step->base_speed < 0)
			game->goal_unlocked = GOAL_UNLOCKED;
		tornado_remove_with_columns();
		return;
	}
	load_chaser_step(current_object, step->screen_threshold, step->catch_up_factor, step->base_speed, step->wait);
	current_object->direction = step->direction;
	current_object->tornado.path = step + 1;
	size_x = TORNADO_BOX_SHORT;
	size_y = TORNADO_BOX_LONG;
	switch (quarter_of(current_object->direction))
	{
	case QUARTER_Y_DOWN:
	case QUARTER_Y_UP:
	case QUARTER_FULL_TURN:
		size_x = TORNADO_BOX_LONG;
		size_y = TORNADO_BOX_SHORT;
		break;
	case QUARTER_X_UP:
		break;
	default:
		if (current_object->chaser.wait_timer == 0)
			game->players_frozen = false;
		break;
	}
	current_object->hitbox_size_x = size_x;
	current_object->hitbox_size_y = size_y;
	current_object->hitbox_offset_x = -(size_x / 2);
	current_object->hitbox_offset_y = -(size_y / 2);
	if (current_object->tornado.path == tornado_kind_0_end_record)
		game->group_leader_0_held = false;
	tornado_move_step();
}

/* Removes the tornado and tells its columns to go. */
void tornado_remove_with_columns(void)
{
	uint32_t i = 0;

	for (i = 0; i < TORNADO_COLUMNS; i++)
		current_object->tornado.columns[i]->flags |= FLAG_REMOVE_ME;
	delete_current_object();
}

/* A hold ends after enough scroll or time; then the tornado catches up, otherwise it keeps to its speed. */
static void tornado_drive(void)
{
	if (chaser_hold_ends(current_object, chase_held_back()))
		tornado_catch_up_speed();
	else
		tornado_choose_speed();
}

/* Once the tornado passes the next point of its hazard list, leaves a hazard at the edge of its floor
   block. */
static void tornado_leave_hazards(void)
{
	uint32_t x = 0, y = 0;
	const struct tornado_hazard *hazard = current_object->next_hazard;
	const struct floor_block *block = NULL;

	if (hazard->position > game->scroll_position)
		return;
	if (quarter_of(current_object->direction) > QUARTER_FULL_TURN || !has_reached(current_object, quarter_of(current_object->direction), hazard->coordinate))
		return;
	block = floor_block_numbered(current_object->floor_block);
	switch (quarter_of(current_object->direction))
	{
	case QUARTER_Y_DOWN:
	case QUARTER_FULL_TURN:
		x = block->x_min - HAZARD_BESIDE_BLOCK;
		y = current_object->y;
		break;
	case QUARTER_X_UP:
		x = current_object->x - FIXED(TORNADO_BOX_SHORT);
		y = block->y_min - HAZARD_BESIDE_BLOCK;
		break;
	case QUARTER_Y_UP:
		x = block->x_min - HAZARD_BESIDE_BLOCK;
		y = current_object->y - FIXED(TORNADO_BOX_SHORT);
		break;
	case QUARTER_X_DOWN:
		x = current_object->x;
		y = block->y_min - HAZARD_BESIDE_BLOCK;
		break;
	}
	spawn_tornado_hazard(x, y, current_object->z);
	current_object->next_hazard = hazard + 1;
}

/* The tornado's step: it stays on its floor, spins, throws whirlwinds, leaves hazards and moves. */
void tornado_move_step(void)
{
	find_floor(current_object);
	current_object->z = current_object->floor_z;
	current_object->z_int += 8u;
	current_object->tornado.rotation_angle -= 4u;
	current_object->tornado.rotation_angle &= DIRECTION_WRAP;
	project_object(current_object);
	add_to_zone_list(current_object);
	tornado_throw_whirlwinds();
	tornado_leave_hazards();
	tornado_drive();
}

/* Ends any hold and catches up. */
static void tornado_give_up_hold(void)
{
	if (current_object->chaser.holding_back)
		release_chaser(current_object);
	tornado_catch_up_speed();
}

/* base_speed while the tornado is on its side of screen_threshold; else it catches up. */
void tornado_choose_speed(void)
{
	if (current_object->screen_y < 0)
	{
		tornado_give_up_hold();
		return;
	}
	if (quarter_of(current_object->direction) > QUARTER_FULL_TURN)
		return;
	if (chaser_past_threshold(current_object))
		tornado_move_at_speed(current_object->chaser.base_speed);
	else
		tornado_give_up_hold();
}

/* The catching-up speed, from the camera's speed on this slope; at least base_speed. */
void tornado_catch_up_speed(void)
{
	tornado_move_at_speed(chaser_slope_catch_up_speed(current_object));
}

/* Moves the tornado, four times as fast once every player has finished, and repeats its wind while it is on
   screen. */
void tornado_move_at_speed(uint16_t move_speed)
{
	if (game->players_finished[0] && game->players_finished[1] && game->players_finished[2] && game->goal_unlocked == 0u)
		move_speed *= 4;
	game->chaser_speed = move_speed;
	if (current_object->chaser.wait_timer <= 0)
		move_chaser_ahead();
	switch (quarter_of(current_object->direction))
	{
	case QUARTER_Y_DOWN:
	case QUARTER_X_DOWN:
		if (current_object->screen_x > 384)
		{
			current_object->tornado.off_screen = true;
			return;
		}
		break;
	case QUARTER_X_UP:
	case QUARTER_Y_UP:
	case QUARTER_FULL_TURN:
		if (current_object->screen_x < -64)
		{
			current_object->tornado.off_screen = true;
			return;
		}
		break;
	}
	if (current_object->tornado.off_screen)
	{
		current_object->tornado.off_screen = false;
		current_object->tornado.sound_timer = 0u;
	}
	if (game->running_game_mode == GAME_MODE_GAME_OVER)
		return;
	if (current_object->tornado.sound_timer-- != 0u)
		return;
	play_sound(SOUND_WIND);
	current_object->tornado.sound_timer = 40;
}

/* The new step of a column's radius, at one of its limits. */
static uint16_t tornado_radius_step(void)
{
	return (next_random() + 256u) % TORNADO_RADIUS_STEP_SPAN;
}

/* A column of the tornado circles it, its radius swinging in and out, with its top half above. */
void tornado_column_circle(void)
{
	int16_t depth = 0;
	int32_t offset_x = 0, offset_y = 0;
	struct object *tornado = NULL, *column_top = NULL;

	if ((current_object->flags & FLAG_REMOVE_ME) != 0u)
	{
		delete_current_object();
		return;
	}
	current_object->tornado_column.radius += current_object->tornado_column.radius_step;
	if (current_object->tornado_column.radius < TORNADO_RADIUS_LEAST)
	{
		current_object->tornado_column.radius_step = tornado_radius_step();
		current_object->tornado_column.radius = TORNADO_RADIUS_LEAST;
	}
	else if (current_object->tornado_column.radius > TORNADO_RADIUS_MOST)
	{
		current_object->tornado_column.radius_step = -tornado_radius_step();
		current_object->tornado_column.radius = TORNADO_RADIUS_MOST;
	}
	tornado = current_object->parent;
	current_object->x = tornado->x;
	current_object->y = tornado->y;
	/* the column's offset from the tornado, at its angle and radius */
	polar_to_xy((tornado->tornado.rotation_angle + current_object->tornado_column.angle_offset) & DIRECTION_WRAP,
		current_object->tornado_column.radius, &offset_x, &offset_y);
	current_object->x += offset_x;
	current_object->y += offset_y;
	animate(current_object);
	find_floor(current_object);
	current_object->z = current_object->floor_z;
	project_object(current_object);
	queue_sprite(current_object);
	if (current_object->child == NULL)
		return;
	column_top = current_object->child;
	column_top->screen_x = current_object->screen_x;
	column_top->screen_y = current_object->screen_y;
	column_top->screen_y -= 224u;
	column_top->sprite_frame = tornado_column_top_frames[current_object->animation_frame];
	depth = current_object->screen_y;
	queue_sprite_at_depth(column_top, depth);
}

/* An unseen box the tornado leaves behind, turned with its way. Nothing with no object free. */
void spawn_tornado_hazard(uint32_t x, uint32_t y, uint32_t z)
{
	struct object *hazard = NULL;

	hazard = allocate_object();
	if (hazard == NULL)
		return;
	hazard->x = x;
	hazard->y = y;
	hazard->z = z;
	hazard->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
	hazard->handler = tornado_hazard_update;
	hazard->flags = FLAG_BOX;
	hazard->hitbox_offset_x = 0;
	hazard->hitbox_offset_y = 0;
	hazard->direction = current_object->direction;
	hazard->kind = CONTACT_SOLID_STURDY;
	hazard->hitbox_height = 80u;
	switch (quarter_of(hazard->direction))
	{
	case QUARTER_Y_DOWN:
	case QUARTER_Y_UP:
	case QUARTER_FULL_TURN:
		hazard->hitbox_size_x = TORNADO_BOX_LONG;
		hazard->hitbox_size_y = TORNADO_BOX_SHORT;
		break;
	case QUARTER_X_UP:
	case QUARTER_X_DOWN:
		hazard->hitbox_size_x = TORNADO_BOX_SHORT;
		hazard->hitbox_size_y = TORNADO_BOX_LONG;
		break;
	}
	project_object(hazard);
}

/* The hazard can be touched while near the screen, else it goes. */
void tornado_hazard_update(void)
{
	if (!is_off_screen_margin(current_object, 240u, 240u))
	{
		add_to_touchable_list(current_object);
		update_screen_position(current_object);
		return;
	}
	delete_current_object();
}

/* Throws a whirlwind at each scroll position of its list. */
void tornado_throw_whirlwinds(void)
{
	const uint16_t *position = current_object->whirlwinds;

	if (*position <= game->scroll_position)
	{
		spawn_whirlwind();
		current_object->whirlwinds = position + 1;
	}
}

/* The zone that follows behind the tornado, when an object is free. */
void spawn_tornado_rear_zone(void)
{
	struct object *zone = allocate_object();

	if (zone != NULL)
	{
		zone->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
		zone->kind = CONTACT_HEAVY;
		zone->flags = FLAG_SENDS_ITS_WAY | FLAG_BOX;
		zone->hitbox_height = 352u;
		zone->hitbox_offset_x = 0;
		zone->hitbox_offset_y = 0;
		zone->handler = tornado_rear_zone_follow;
	}
}

/* The zone behind the tornado: a long box trailing it, until the scroll reaches its end. */
void tornado_rear_zone_follow(void)
{
	const struct object *tornado = NULL;

	if (game->scroll_position >= REAR_ZONE_END_SCROLL)
	{
		delete_current_object();
		return;
	}
	tornado = object_or_first(game->chaser_object);
	current_object->hitbox_size_x = tornado->hitbox_size_x;
	current_object->hitbox_size_y = tornado->hitbox_size_y;
	current_object->x = tornado->x;
	current_object->y = tornado->y;
	current_object->hitbox_offset_x = tornado->hitbox_offset_x;
	current_object->hitbox_offset_y = tornado->hitbox_offset_y;
	current_object->z = tornado->z;
	current_object->z_int += 96u;
	current_object->direction = tornado->direction;
	switch (quarter_of(current_object->direction))
	{
	case QUARTER_Y_DOWN:
	case QUARTER_FULL_TURN:
		current_object->hitbox_size_y = REAR_ZONE_LENGTH;
		current_object->y_int += REAR_ZONE_GAP;
		current_object->hitbox_offset_y = 0;
		break;
	case QUARTER_X_UP:
		current_object->hitbox_size_x = REAR_ZONE_LENGTH;
		current_object->x_int -= REAR_ZONE_LENGTH + REAR_ZONE_GAP;
		current_object->hitbox_offset_x = 0;
		break;
	case QUARTER_Y_UP:
		current_object->hitbox_size_y = REAR_ZONE_LENGTH;
		current_object->y_int -= REAR_ZONE_LENGTH + REAR_ZONE_GAP;
		current_object->hitbox_offset_y = 0;
		break;
	case QUARTER_X_DOWN:
		current_object->hitbox_size_x = REAR_ZONE_LENGTH;
		current_object->x_int += REAR_ZONE_GAP;
		current_object->hitbox_offset_x = 0;
		break;
	}
	add_to_zone_list(current_object);
}

/* The parts of object's multi-part sprite; *p_count gets how many. */
static struct sprite_part *object_sprite_parts(const struct object *object, uint16_t *p_count)
{
	struct sprite_part_list *list = part_list_of(object);

	*p_count = list->count;
	return list->parts;
}

/* Gives every part of object's multi-part sprite the same frame. */
static void set_part_frames(const struct object *object, uint16_t frame)
{
	uint16_t i = 0, count = 0;
	struct sprite_part *parts = object_sprite_parts(object, &count);

	for (i = 0; i < count; i++)
		parts[i].frame = frame;
}

/* A patch of quicksand with a second sprite of many parts over it. A non-zero quicksand_undrawn
   makes it one that is never drawn. */
void quicksand_start(void)
{
	struct object *second_sprite = NULL, *list_holder = NULL;

	current_object->flags = 0u;
	if (current_object->quicksand_undrawn != 0u)
		current_object->flags |= QUICKSAND_UNDRAWN;
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED;
	current_object->sprite_frame = PICTURE_STAGE_0A_QUICKSAND_PIT;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = -52;
	current_object->hitbox_size_x = 96u;
	current_object->hitbox_height = 80u;
	current_object->hitbox_size_y = 0u;
	current_object->handler = quicksand_swirl;
	current_object->kind = CONTACT_QUICKSAND;
	current_object->palette_cycle.palette_index = 0u;
	current_object->palette_cycle.palette_delay = 4u;
	current_object->palette_cycle.palette_timer = 0u;
	current_object->palette_cycle.palette_list = quicksand_palettes;
	current_object->animation_frame = 0u;
	current_object->animation_speed = 4;
	current_object->animation_timer = 0;
	current_object->animation = quicksand_animation;
	find_floor(current_object);
	current_object->z = current_object->floor_z;
	current_object->z_int += 48u;
	project_object(current_object);
	current_object->child = NULL;
	if (game->free_piece_count >= 2)
	{
		second_sprite = allocate_piece();
		second_sprite->sprite_flags = VIDEO_SPRITE_PARTS_UNZOOMED;
		current_object->child = second_sprite;
		list_holder = object_or_held(allocate_piece(), second_sprite);
		second_sprite->part_list = hold_part_list(list_holder, quicksand_parts);
	}
}

/* how far above their screen row the quicksand's sprites are queued */
#define QUICKSAND_DEPTH_RAISE 88u

/* The quicksand's two sprites, one over the other. */
static void quicksand_draw(void)
{
	struct object *second_sprite = current_object->child;

	second_sprite->screen_x = current_object->screen_x;
	second_sprite->screen_y = current_object->screen_y;
	queue_sprite_at_depth(second_sprite, second_sprite->screen_y - QUICKSAND_DEPTH_RAISE);
	queue_sprite_at_depth(current_object, current_object->screen_y - QUICKSAND_DEPTH_RAISE);
}

/* The quicksand can be sunk into; it cycles its colours and frames, and goes with its parts once off the
   screen. */
void quicksand_swirl(void)
{
	uint8_t next_step = 0;
	const struct frame_animation *animation = NULL;
	struct object *second_sprite = NULL;

	if (check_left_screen_margin(current_object, 112u))
	{
		second_sprite = current_object->child;
		free_piece(part_list_holder(second_sprite->part_list));
		free_piece(second_sprite);
		delete_current_object();
		return;
	}
	add_to_touchable_list(current_object);
	update_screen_position(current_object);
	if ((current_object->flags & QUICKSAND_UNDRAWN) != 0u)
		return;
	cycle_sprite_palette();
	if (current_object->child == NULL)
	{
		queue_sprite_at_depth(current_object, current_object->screen_y - QUICKSAND_DEPTH_RAISE);
		return;
	}
	if (current_object->animation_timer-- > 1)
	{
		quicksand_draw();
		return;
	}
	current_object->animation_timer = current_object->animation_speed;
	animation = current_object->animation;
	next_step = current_object->animation_frame + 1u;
	if (animation->last_frame < next_step)
		next_step = 0u;
	current_object->animation_frame = next_step;
	set_part_frames(current_object->child, animation->frames[next_step]);
	quicksand_draw();
}

/* a sinkhole's box at full size */
#define SINKHOLE_HITBOX_SIZE_X 76u
#define SINKHOLE_HITBOX_HEIGHT 64u
/* the scale of a sinkhole that has not begun to open */
#define SINKHOLE_SHUT_SCALE    1

/* A sinkhole as the stage lists it: flipped with SPAWN_FLIPPED, and in the other bits the record of how fast it
   opens and after how much more scroll. */
static void set_listed_growth(struct object *hole, uint16_t listed, uint16_t *zoom_step, uint16_t *open_position)
{
	const struct sinkhole_growth *growth = &sinkhole_growth_records[listed & ~SPAWN_FLIPPED];

	if ((listed & SPAWN_FLIPPED) != 0u)
		hole->sprite_flags |= SPRITE_FLIP_X;
	*zoom_step = growth->zoom_step;
	*open_position = growth->open_delay + game->scroll_position;
}

/* A full-size measure of a sinkhole at its present scale. */
static int32_t at_scale(int32_t size, int16_t scale)
{
	return (size * scale) >> 8;
}

/* A sinkhole that opens a while after it is set up, flipped when listed_sinkhole has SPAWN_FLIPPED. */
void sinkhole_start(void)
{
	current_object->sprite_flags = SPRITE_FROM_TOP;
	set_listed_growth(current_object, current_object->listed_sinkhole, &current_object->sinkhole.zoom_step, &current_object->sinkhole.open_position);
	current_object->sprite_palette = PALETTE_SINKHOLE;
	current_object->sprite_scale = SINKHOLE_SHUT_SCALE;
	current_object->flags = 0u;
	current_object->sinkhole.unscaled_offset_x = (current_object->sprite_flags & SPRITE_FLIP_X) != 0u ? 8 : -8;
	current_object->sinkhole.unscaled_offset_y = -48;
	current_object->hitbox_size_x = 1u;
	current_object->sinkhole.unscaled_hitbox_size_x = SINKHOLE_HITBOX_SIZE_X;
	current_object->hitbox_height = SINKHOLE_HITBOX_HEIGHT;
	current_object->hitbox_size_y = 0u;
	current_object->handler = sinkhole_open;
	current_object->kind = CONTACT_SINKHOLE_EDGE;
	current_object->direction = (current_object->sprite_flags & SPRITE_FLIP_X) != 0u ? DIRECTION_MINUS_X : DIRECTION_PLUS_Y;
	current_object->animation_frame = 0u;
	current_object->animation_speed = 4;
	current_object->animation_timer = 0;
	current_object->animation = sinkhole_animation;
	find_floor(current_object);
	current_object->z = current_object->floor_z;
	project_object(current_object);
}

/* The sinkhole grows to its full size with its hitbox, and stays. */
void sinkhole_open(void)
{
	if (check_left_screen_margin(current_object, 104u))
	{
		delete_current_object();
		return;
	}
	if (game->scroll_position < current_object->sinkhole.open_position)
		return;
	if (current_object->sprite_scale < SCALE_FULL * 3 / 2)
	{
		if (current_object->sprite_scale == SINKHOLE_SHUT_SCALE)
			play_sound(SOUND_EARTHQUAKE);
		current_object->sprite_scale += current_object->sinkhole.zoom_step;
		current_object->sprite_offset_x = at_scale(current_object->sinkhole.unscaled_offset_x, current_object->sprite_scale);
		current_object->sprite_offset_y = at_scale(current_object->sinkhole.unscaled_offset_y, current_object->sprite_scale);
		animate(current_object);
		current_object->hitbox_size_x = at_scale(current_object->sinkhole.unscaled_hitbox_size_x, current_object->sprite_scale);
	}
	add_to_touchable_list(current_object);
	update_screen_position(current_object);
	current_object->draw_depth = current_object->screen_y;
	queue_sprite(current_object);
}

/* A triangle of sand on the floor, flipped when listed_sinkhole has SPAWN_FLIPPED. */
void sand_patch_start(void)
{
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED;
	if ((current_object->listed_sinkhole & SPAWN_FLIPPED) != 0u)
		current_object->sprite_flags |= SPRITE_FLIP_X;
	current_object->sprite_frame = PICTURE_STAGE_0A_SAND_PATCH_PATCH;
	current_object->sprite_palette = PALETTE_SAND_PATCH;
	current_object->handler = sand_patch_draw;
	current_object->flags = 0u;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 0;
	find_floor(current_object);
	current_object->z = current_object->floor_z;
	project_object(current_object);
}

/* The sand patch, until it leaves the screen. */
void sand_patch_draw(void)
{
	if (check_left_screen_margins(current_object, 56u, 16u))
	{
		delete_current_object();
		return;
	}
	update_screen_position(current_object);
	queue_sprite_at_depth(current_object, current_object->screen_y - 56u);
}

/* A sinkhole with a rim: this object stays as the zone of its edge and spawns the hole. */
void rimmed_sinkhole_start(void)
{
	struct object *hole = NULL, *rim = NULL;

	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED;
	current_object->hitbox_size_x = 112u;
	current_object->hitbox_height = SINKHOLE_HITBOX_HEIGHT;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 0;
	current_object->hitbox_size_y = 0u;
	current_object->flags &= ~FLAGS_LOWER_HALF;
	current_object->kind = CONTACT_SINKHOLE_RIM;
	hole = allocate_object();
	if (hole == NULL)
		return;
	current_object->handler = rimmed_sinkhole_edge_zone_update;
	current_object->parent = hole;
	hole->rimmed_sinkhole.edge_zone = current_object;
	hole->x = current_object->x;
	hole->y = current_object->y;
	hole->sprite_flags = 0u;
	set_listed_growth(hole, current_object->listed_sinkhole, &hole->rimmed_sinkhole.zoom_step, &hole->rimmed_sinkhole.open_position);
	hole->sprite_frame = PICTURE_STAGE_0A_RIMMED_SINKHOLE_OPEN;
	hole->sprite_palette = PALETTE_RIMMED_SINKHOLE;
	hole->sprite_scale = SINKHOLE_SHUT_SCALE;
	hole->flags = 0u;
	hole->sprite_offset_x = 0;
	hole->sprite_offset_y = 0;
	hole->handler = rimmed_sinkhole_open;
	hole->hitbox_size_x = 1u;
	hole->rimmed_sinkhole.unscaled_hitbox_size_x = SINKHOLE_HITBOX_SIZE_X;
	hole->hitbox_height = SINKHOLE_HITBOX_HEIGHT;
	hole->hitbox_size_y = 0u;
	hole->kind = CONTACT_SINKHOLE_EDGE;
	hole->direction = (hole->sprite_flags & SPRITE_FLIP_X) != 0u ? DIRECTION_PLUS_X : DIRECTION_MINUS_Y;
	hole->animation = rimmed_sinkhole_animation;
	hole->animation_frame = 0u;
	hole->animation_speed = 4;
	hole->animation_timer = 0;
	find_floor(hole);
	hole->z = hole->floor_z;
	current_object->z = hole->floor_z;
	project_object(hole);
	rim = allocate_piece();
	if (rim == NULL)
		return;
	rim->sprite_flags = 0u;
	if ((hole->sprite_flags & SPRITE_FLIP_X) != 0u)
		rim->sprite_flags |= SPRITE_FLIP_X;
	rim->sprite_frame = PICTURE_STAGE_0A_RIMMED_SINKHOLE_HOLE;
	rim->sprite_palette = PALETTE_RIMMED_SINKHOLE | PALETTE_GROUP_3;
	rim->sprite_scale = SINKHOLE_SHUT_SCALE;
	hole->child = rim;
}

/* The hole, with its rim just behind. */
static void rimmed_sinkhole_draw(void)
{
	int16_t depth = 0;
	struct object *rim = NULL;

	add_to_touchable_list(current_object);
	update_screen_position(current_object);
	depth = current_object->screen_y - 48;
	if (depth <= -15)
		depth = -15;
	current_object->draw_depth = depth;
	queue_sprite_at_depth(current_object, depth);
	rim = current_object->child;
	rim->screen_x = current_object->screen_x;
	rim->screen_y = current_object->screen_y;
	queue_sprite_at_depth(rim, current_object->draw_depth - 8u);
}

/* The hole and its rim grow to full size. Off screen they go, and tell the edge zone to. */
void rimmed_sinkhole_open(void)
{
	struct object *edge_zone = NULL;

	if (check_left_screen_margins(current_object, 88u, 32u))
	{
		free_piece(current_object->child);
		edge_zone = current_object->rimmed_sinkhole.edge_zone;
		edge_zone->flags |= FLAG_REMOVE_ME;
		delete_current_object();
		return;
	}
	if (game->scroll_position < current_object->rimmed_sinkhole.open_position)
		return;
	if (current_object->sprite_scale < SCALE_FULL)
	{
		if (current_object->sprite_scale == SINKHOLE_SHUT_SCALE)
			play_sound(SOUND_EARTHQUAKE);
		current_object->sprite_scale += current_object->rimmed_sinkhole.zoom_step;
		current_object->child->sprite_scale = current_object->sprite_scale;
		animate(current_object);
		current_object->hitbox_size_x = at_scale(current_object->rimmed_sinkhole.unscaled_hitbox_size_x, current_object->sprite_scale);
	}
	rimmed_sinkhole_draw();
}

/* The edge zone follows the hole's size and depth until the hole goes. */
void rimmed_sinkhole_edge_zone_update(void)
{
	const struct object *hole = NULL;

	if ((current_object->flags & FLAG_REMOVE_ME) != 0u)
	{
		delete_current_object();
		return;
	}
	hole = current_object->parent;
	current_object->sprite_scale = hole->sprite_scale;
	current_object->draw_depth = hole->draw_depth;
	add_to_touchable_list(current_object);
}

/* the leader starts without the tornado's leave once the scroll is here */
#define SAND_LEADER_START_SCROLL 20736u
/* up to this y the leader is no longer in the tornado's way */
#define SAND_LEADER_CLEAR_Y      2603

/* The unseen leader of the sand blocks, from its stage record. NULL with no object free. */
struct object *spawn_sand_block_leader(const struct leader_spawn *record)
{
	struct object *leader = NULL;

	leader = allocate_object_outside_loop();
	if (leader == NULL)
		return NULL;
	game->group_leaders[record->leader % 4u] = leader;
	leader->x = FIXED(record->x);
	leader->y = FIXED(record->y);
	leader->z = FIXED(record->z);
	leader->floor_z = leader->z;
	leader->direction = record->direction;
	leader->sand_block_leader.path = record->path;
	leader->handler = sand_block_leader_move;
	leader->flags = 0u;
	leader->sprite_offset_x = 0;
	leader->sprite_offset_y = 0;
	leader->chaser.holding_back = false;
	leader->chaser.wait_timer = 1;
	game->sand_block_leader_active = true;
	if (game->group_leader_0_held)
		leader->handler = sand_block_leader_wait;
	return leader;
}

/* The leader waits for the scroll, or for the tornado to let it go. */
void sand_block_leader_wait(void)
{
	if (game->scroll_position >= SAND_LEADER_START_SCROLL || !game->group_leader_0_held)
		current_object->handler = sand_block_leader_move;
}

/* Whether a heading (enum heading) goes toward smaller x or y. */
static bool goes_minus(uint16_t heading)
{
	return heading % 2u != 0u;
}

/* The sand blocks' leader, a chaser on its script; holds back while nobody is in play, one has a mishap or
   drops in. */
void sand_block_leader_move(void)
{
	if (chaser_reads_path(FLAG_CHASE_STARTED, goes_minus(current_object->direction) ? 352 : -32))
		sand_block_leader_read_script();
	else
		sand_block_leader_move_step();
}

/* Loads the next step of the script once the scroll reaches it; a negative catch_up_factor ends it. */
void sand_block_leader_read_script(void)
{
	const struct chase_step_at_scroll *step = NULL;

	if (current_object->chaser.wait_timer-- > 1)
	{
		sand_block_leader_move_step();
		return;
	}
	current_object->chaser.wait_timer = 0;
	step = current_object->sand_block_leader.path;
	if (game->scroll_position < step->position)
	{
		sand_block_leader_move_step();
		return;
	}
	if (step->catch_up_factor < 0)
	{
		delete_current_object();
		return;
	}
	load_chaser_step(current_object, step->screen_threshold, step->catch_up_factor, step->base_speed, step->wait);
	current_object->sand_block_leader.path = step + 1;
	sand_block_leader_move_step();
}

/* base_speed while the leader is on its side of screen_threshold; else its wait and any hold end and it
   catches up. */
static int16_t sand_block_leader_choose_speed(void)
{
	switch (current_object->direction)
	{
	case HEADING_PLUS_Y:
	case HEADING_PLUS_X:
	case HEADING_PLUS_Y_TOO:
		if (current_object->chaser.screen_threshold <= current_object->screen_x)
			return current_object->chaser.base_speed;
		break;
	case HEADING_MINUS_Y:
	case HEADING_MINUS_X:
		if (current_object->chaser.screen_threshold < current_object->screen_x || current_object->screen_y > 224)
			break;
		return current_object->chaser.base_speed;
	default:
		return 0;
	}
	chaser_stop_waiting(current_object);
	return chaser_catch_up_speed(current_object);
}

/* The middle of a floor block's side. */
static uint32_t floor_block_middle(int32_t low, int32_t high)
{
	return low + (high - low) / 2;
}

/* The leader moves along its way in the middle of its floor block; past the last blocks it is done. */
void sand_block_leader_move_step(void)
{
	int16_t move_speed = 0;
	const struct floor_block *block = NULL;

	find_floor(current_object);
	project_object(current_object);
	add_to_rider_list(current_object);
	if (chaser_hold_ends(current_object, game->no_player_in_play))
		move_speed = chaser_catch_up_speed(current_object);
	else
		move_speed = sand_block_leader_choose_speed();
	game->chaser_speed = move_speed;
	if (current_object->chaser.wait_timer > 0)
	{
		if (current_object->y_int <= SAND_LEADER_CLEAR_Y)
			game->sand_block_leader_active = false;
		return;
	}
	block = floor_block_numbered(current_object->floor_block);
	switch (current_object->direction)
	{
	case HEADING_PLUS_Y:
	case HEADING_PLUS_Y_TOO:
		current_object->y += chaser_step();
		current_object->x = floor_block_middle(block->x_min, block->x_max);
		break;
	case HEADING_MINUS_Y:
		current_object->y -= chaser_step();
		current_object->x = floor_block_middle(block->x_min, block->x_max);
		break;
	case HEADING_PLUS_X:
		current_object->x += chaser_step();
		current_object->y = floor_block_middle(block->y_min, block->y_max);
		break;
	case HEADING_MINUS_X:
		current_object->x -= chaser_step();
		current_object->y = floor_block_middle(block->y_min, block->y_max);
		break;
	default:
		return;
	}
	if (current_object->y_int <= SAND_LEADER_CLEAR_Y)
		game->sand_block_leader_active = false;
}

/* sand_block.state */
enum { SAND_BLOCK_START, SAND_BLOCK_WHOLE, SAND_BLOCK_BREAKING, SAND_BLOCK_SHRINKING, SAND_BLOCK_START_AGAIN };

/* Whether the block is near enough the screen to draw. */
static bool sand_block_is_near_screen(void)
{
	return current_object->screen_x >= -320 && current_object->screen_x <= 320;
}

/* The whole sand block, stood on, drawn while near the screen. */
static void sand_block_draw(void)
{
	add_to_platform_list(current_object);
	update_screen_position(current_object);
	if (!sand_block_is_near_screen())
		return;
	current_object->draw_depth = current_object->screen_y + current_object->group_member.depth_offset - current_object->sprite_offset_y;
	queue_sprite_at_depth(current_object, current_object->draw_depth);
}

/* The block breaks open: its cut face with the sand streaming from it, and the clip entries. */
static void sand_block_break(void)
{
	uint16_t i = 0, part_palette = 0, part_count = 0;
	struct object *face = NULL, *face_parts = NULL, *streams = NULL;
	struct sprite_part *parts = NULL;
	const struct sprite_part_list *part_list = NULL;

	face = allocate_object();
	face->sprite_flags = VIDEO_SPRITE_PARTS_UNZOOMED | SPRITE_FROM_LEFT;
	face->handler = sand_face_update;
	face->flags = 0u;
	face->speed_z = 0;
	face->sand_face.depth_offset = 112;
	face->animation_frame = 0u;
	face->animation_speed = 2;
	face->animation_timer = 0;
	face->animation = sand_face_animation;
	face->x = current_object->x;
	face->y = current_object->y;
	face->sprite_offset_x = -6;
	face->sprite_offset_y = 16;
	face->z = current_object->z;
	face->parent = current_object;
	current_object->sand_block.face_object = face;
	face_parts = object_or_held(allocate_piece(), face);
	face->part_list = hold_part_list(face_parts, sand_face_parts);
	part_list = current_object->part_list;
	face_parts->parts.parts[0].palette = part_list->parts[0].palette;
	face_parts->parts.parts[1].palette = part_list->parts[0].palette;
	streams = object_or_held(allocate_object(), face_parts);
	streams->sprite_flags = VIDEO_SPRITE_PARTS_UNZOOMED | SPRITE_FROM_LEFT;
	streams->handler = sand_streams_update;
	streams->flags = 0u;
	/* the streams hold their own part list */
	streams->part_list = hold_part_list(streams, sand_stream_parts);
	/* every stream part takes the palette of the face's first part */
	part_palette = object_sprite_parts(face, &part_count)->palette;
	parts = object_sprite_parts(streams, &part_count);
	for (i = 0; i < part_count; i++)
		parts[i].palette = part_palette;
	streams->parent = face;
	face->child = streams;
	add_clip_entry(add_clip_entry(current_object));
	if (current_object->screen_x <= 328 && current_object->screen_y <= 304)
		play_sound(SOUND_SAND_BREAKS);
}

/* The open block shrinks up to the leader, clipped there; then its face falls and it goes. */
static void sand_block_shrink(void)
{
	int16_t length = 0;
	uint32_t edge_x = 0, edge_y = 0;
	const struct object *leader = NULL;
	struct object *first_clip = NULL, *second_clip = NULL;

	update_screen_position(current_object);
	leader = current_object->parent;
	length = leader->y_int - current_object->y_int;
	current_object->hitbox_size_y = length;
	if (length > 0)
	{
		/* the block's far corner where the leader is, on the screen: the first clip cuts there */
		edge_x = current_object->x + FIXED(current_object->hitbox_size_x);
		edge_y = leader->y;
		project_point(current_object->floor_z, &edge_x, &edge_y);
		current_object->child->clip_right = edge_x;
		add_to_platform_list(current_object);
		if (sand_block_is_near_screen())
		{
			current_object->draw_depth = current_object->screen_y + current_object->group_member.depth_offset - current_object->sprite_offset_y;
			/* the second clip entry, the block, the first clip entry */
			first_clip = current_object->child;
			second_clip = first_clip->child;
			queue_sprite_at_depth(second_clip, current_object->draw_depth);
			queue_sprite_at_depth(current_object, current_object->draw_depth);
			queue_sprite_at_depth(first_clip, current_object->draw_depth);
		}
		return;
	}
	current_object->sand_block.face_object->flags |= FLAG_REMOVE_ME;
	first_clip = current_object->child;
	free_piece(first_clip);
	free_piece(first_clip->child);
	delete_current_object();
}

/* The y the leader has to reach for the block to break: 16 short of its far side. */
static int16_t sand_block_bite_line(void)
{
	return current_object->y_int + current_object->hitbox_size_y - 16;
}

/* A sand block holds until the leader gets into it; then it breaks open and is eaten. */
void sand_block_update(void)
{
	switch (current_object->member_state)
	{
	case SAND_BLOCK_START:
	case SAND_BLOCK_START_AGAIN:
		project_object(current_object);
		current_object->member_state++;
		/* fall through */
	case SAND_BLOCK_WHOLE:
		if (current_object->parent->y_int <= sand_block_bite_line())
			current_object->member_state++;
		sand_block_draw();
		return;
	case SAND_BLOCK_BREAKING:
		if (game->free_object_count < 2 || game->free_piece_count < 3)
		{
			sand_block_draw();
			return;
		}
		current_object->member_state++;
		sand_block_break();
		/* fall through: the face's first frame */
	case SAND_BLOCK_SHRINKING:
		sand_block_shrink();
		return;
	}
}

/* A frame of the cut face. */
static void sand_face_draw(void)
{
	animate_all_parts(current_object);
	project_object(current_object);
	queue_sprite_at_depth(current_object, current_object->screen_y - current_object->sand_face.depth_offset);
}

/* The moving cut face of a sand block follows the leader; told to go, it falls off the screen and takes its
   sand streams with it. */
void sand_face_update(void)
{
	const struct object *leader = NULL;

	if ((current_object->flags & FLAG_REMOVE_ME) == 0u)
	{
		/* its parent is the block, whose parent is the leader */
		leader = current_object->parent->parent;
		current_object->y = leader->y;
		current_object->z = leader->z;
		sand_face_draw();
		return;
	}
	if (current_object->screen_y >= 336)
	{
		free_piece(part_list_holder(current_object->part_list));
		current_object->child->flags |= FLAG_REMOVE_ME;
		delete_current_object();
		return;
	}
	current_object->sand_face.depth_offset = 56;
	current_object->animation = sand_face_fall_animation;
	current_object->speed_z += GRAVITY;
	current_object->z += current_object->speed_z;
	sand_face_draw();
}

/* The sand falling under the cut face, its parts all on the face's frame. */
void sand_streams_update(void)
{
	const struct object *face = NULL;

	if ((current_object->flags & FLAG_REMOVE_ME) != 0u)
	{
		delete_current_object();
		return;
	}
	face = current_object->parent;
	current_object->screen_x = face->screen_x - face->sprite_offset_x;
	current_object->screen_y = face->screen_y - face->sprite_offset_y;
	set_part_frames(current_object, sand_stream_frames[face->animation_frame]);
	queue_sprite_at_depth(current_object, face->screen_y - face->sand_face.depth_offset);
}

/* The two swirls of sand where a player starts to sink, each a streak with a puff. None with fewer than four
   objects free. */
void spawn_sink_swirl(void)
{
	uint32_t i = 0;
	struct object *streak = NULL, *puff = NULL;

	if (game->free_object_count < 4)
		return;
	for (i = 0; i < 2; i++)
	{
		streak = object_or_held(allocate_object(), puff);
		streak->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
		streak->sprite_palette = PALETTE_SINK_SWIRL_STREAK;
		streak->flags &= ~FLAGS_LOWER_HALF;
		streak->sprite_offset_x = 0;
		streak->sprite_offset_y = 0;
		streak->sink_swirl.depth_offset = sink_swirl_effects[i].depth_offset;
		streak->handler = sink_swirl_start;
		streak->animation = sink_swirl_effects[i].streak_animation;
		streak->animation_frame = FRAME_NONE;
		streak->animation_speed = 10;
		streak->animation_timer = 0;
		streak->x = current_object->x;
		streak->y = current_object->y;
		streak->z = current_object->z;
		streak->z_int += 8u;
		puff = object_or_held(take_free_object(), streak);
		puff->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
		puff->sprite_palette = PALETTE_SINK_SWIRL_PUFF;
		puff->flags &= ~FLAGS_LOWER_HALF;
		puff->animation = sink_swirl_effects[i].puff_animation;
		puff->animation_frame = FRAME_NONE;
		puff->animation_speed = 4;
		puff->animation_timer = 0;
		streak->child = puff;
	}
}

/* The swirl takes its place and animates. */
void sink_swirl_start(void)
{
	project_object(current_object);
	current_object->handler = sink_swirl_animate;
	sink_swirl_animate();
}

/* The streak and its puff play once, then go. */
void sink_swirl_animate(void)
{
	struct object *puff = current_object->child;

	if (animate(current_object).at_last_step)
	{
		push_free_object(puff);
		delete_current_object();
		return;
	}
	update_screen_position(current_object);
	animate(puff);
	puff->screen_x = current_object->screen_x;
	puff->screen_y = current_object->screen_y;
	queue_sprite_at_depth(puff, puff->screen_y + current_object->sink_swirl.depth_offset);
	queue_sprite_at_depth(current_object, current_object->screen_y + current_object->sink_swirl.depth_offset);
}
