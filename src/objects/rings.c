/**
 *    Name:        objects/rings.c
 *    Description: rings: the stage rows, spinning, carried and scattered rings, sparkles; the unused gauge ring and template spawner
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

/* the colour sets of what this file draws */
#define PALETTE_RING     0x8430u    /* a thrown ring and the gauge ring */
#define PALETTE_SPARKLE  0x1B0u     /* a taken ring's sparkle and a ring's glint */

#define GLINT_STEP     21         /* a ring's animation step on which it glints */
#define GAUGE_TURN_SPEED 136u     /* how fast the gauge ring turns along its arcs */
#define GAUGE_DIRECTION_STEPS 16    /* the gauge ring's direction counts in sixteenths of a direction */
#define SCATTER_STILL  0xFFFFu    /* a scatter_direction with no speed and no jump */

enum gauge_ring_step
{
	GAUGE_RING_RISING = 0,
	GAUGE_RING_FALLING = 1,
	GAUGE_RING_RISING_TOO = 2
};

/* A ring and its shadow go. */
static void delete_ring_and_shadow(void)
{
	free_piece(current_object->child);
	delete_current_object();
}

/* The current ring glints on the frame its animation gets to GLINT_STEP. */
static void glint_on_step(void)
{
	if (current_object->animation_speed == current_object->animation_timer && current_object->animation_frame == GLINT_STEP)
		spawn_ring_glint();
}

/* A ring taken: its sound and sparkle, and it goes with its shadow. */
static void take_ring(void)
{
	play_sound(SOUND_RING);
	spawn_ring_sparkle();
	delete_ring_and_shadow();
}

/* Whether the player touching a ring cannot take it: hurt or tumbling, with hurt_contact_delay running. */
bool toucher_cannot_take_ring(const struct object *toucher)
{
	const struct player *player = NULL;

	if (toucher->kind > CHARACTER_MIGHTY)
		return false;
	player = &game->players[toucher->player];
	return (player->state == PLAYER_HURT || player->state == PLAYER_TUMBLING) && player->hurt_contact_delay != 0;
}

/* The ring and its shadow go back to their full size and start to shrink away (scattered_ring_vanish). */
void start_ring_vanish(void)
{
	struct object *shadow = current_object->child;

	current_object->sprite_flags = SPRITE_ANCHOR_FEET;
	current_object->sprite_scale = SCALE_FULL;
	shadow->sprite_flags = VIDEO_SPRITE_DRAWN;
	shadow->sprite_scale = SCALE_FULL;
	current_object->handler = scattered_ring_vanish;
	scattered_ring_vanish();
}

/* The parts of a ring that its stage_object_templates record gives. */
static void init_ring_from_template(struct object *ring, const struct stage_object_template *model)
{
	ring->sprite_flags = model->sprite_flags;
	ring->sprite_frame = model->sprite_frame;
	ring->sprite_palette = model->sprite_palette;
	ring->hitbox_size_x = model->hitbox_size_x;
	ring->hitbox_size_y = 0u;
	ring->animation_speed = model->animation_speed;
	ring->animation_timer = model->animation_timer;
	ring->animation_frame = model->animation_frame;
	ring->kind = model->kind;
	ring->animation = model->animation;
	ring->handler = model->handler;
	ring->sprite_offset_x = model->sprite_offset_x;
	ring->sprite_offset_y = model->sprite_offset_y;
	ring->hitbox_height = model->hitbox_height;
}

/* A ring's shadow: its sprite, in a piece. */
static void init_ring_shadow(struct object *shadow)
{
	shadow->sprite_flags = VIDEO_SPRITE_UNZOOMED;
	shadow->sprite_palette = PALETTE_SHADOW;
	shadow->sprite_frame = PICTURE_EFFECTS_SHADOW_OVALS_2;
}

/* The next ring of the row, at ring_row_x/_y (which move on a step), hover_height above its floor, and its
   shadow. */
static void spawn_row_ring(void)
{
	const struct stage_object_template *model = &stage_object_templates[game->ring_row_template];
	struct object *ring = allocate_object_outside_loop(), *shadow = NULL;

	init_ring_from_template(ring, model);
	ring->row_ring.hover_height = model->hover_height;
	ring->flags = 0u;
	ring->x = whole_pixels(game->ring_row_x);
	ring->y = whole_pixels(game->ring_row_y);
	game->ring_row_x += game->ring_row_dx;
	game->ring_row_y += game->ring_row_dy;
	find_floor(ring);
	ring->z = ring->floor_z;
	ring->z_int -= ring->row_ring.hover_height;
	project_object(ring);
	shadow = allocate_piece();
	init_ring_shadow(shadow);
	shadow->shadow_blink = 0u;
	ring->child = shadow;
	shadow->parent = ring;
}

/* Spawns the stage's ring rows (stage_template_spawns, started on the stage's first call): once the scroll
   reaches a record, its count of rings, a step apart, each with a shadow. A record passed by 256 is skipped;
   it waits while fewer objects or pieces than rings are free. */
void spawn_ring_rows(void)
{
	const struct ring_row *row = NULL;
	const uint32_t init_flags = game->stage_init_flags;

	game->stage_init_flags = init_flags | INIT_RING_ROWS;
	if ((init_flags & INIT_RING_ROWS) == 0u)
		game->ring_spawn_cursor = stage_template_spawns[game->stage];
	row = game->ring_spawn_cursor;
	if (row->position <= game->scroll_position)
	{
		if (scrolled_since(row->position) >= 256)
			game->ring_spawn_cursor = row + 1;
		else if (row->ring_count <= game->free_object_count && row->ring_count <= game->free_piece_count)
		{
			game->ring_row_template = row->ring_template;
			game->ring_row_rings_left = row->ring_count;
			game->ring_row_x = row->x;
			game->ring_row_y = row->y;
			game->ring_row_dx = row->dx;
			game->ring_row_dy = row->dy;
			do
				spawn_row_ring();
			while (game->ring_row_rings_left-- > 1);
			game->ring_spawn_cursor = row + 1;
		}
	}
}

/* Handler of the spinning ring: removed with its shadow while the map is shown or the "you failed" screen
   runs; touched, it is taken unless its toucher cannot take it; else ring_spin_keep_spinning. */
void ring_spin(void)
{
	if (game->map_screen_active || game->running_game_mode == GAME_MODE_YOU_FAILED)
	{
		delete_ring_and_shadow();
		return;
	}
	if ((current_object->flags & FLAG_TOUCHED) == 0u || toucher_cannot_take_ring(current_object->touched_by))
	{
		ring_spin_keep_spinning();
		return;
	}
	take_ring();
}

/* The spinning ring's frame while not taken: animates, with a glint at step GLINT_STEP; removed with its shadow once
   it leaves the screen, else touchable and drawn with its shadow. On slippery floors the shadow piece shows
   the ring again, mirrored as far below the floor as it is above. */
void ring_spin_keep_spinning(void)
{
	struct object *mirrored = NULL;

	animate(current_object);
	glint_on_step();
	update_screen_position(current_object);
	if (check_left_screen(current_object))
	{
		delete_ring_and_shadow();
		return;
	}
	add_to_touchable_list(current_object);
	queue_sprite_at_floor(current_object);
	if (current_object->floor_type != FLOOR_SLIPPERY)
	{
		draw_child_shadow();
		return;
	}
	if (current_object->floor_block >= 0 && current_object->child != NULL)
	{
		mirrored = current_object->child;
		mirrored->sprite_frame = current_object->sprite_frame;
		mirrored->sprite_palette = (current_object->sprite_palette & PALETTE_COLOURS) | PALETTE_GROUP_1;
		mirrored->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
		mirrored->screen_x = current_object->projected_x - game->view_x + current_object->sprite_offset_x;
		mirrored->screen_y = point_to_screen(current_object->floor_z * 2 - current_object->z + FIXED(24), current_object->projected_y) - current_object->sprite_offset_y;
		queue_sprite_at_depth(mirrored, mirrored->screen_y - 24);
	}
}

/* Handler of a ring that does not spin: removed with its shadow when touched (with its sound) or off the
   screen; else touchable and drawn with its shadow. */
void still_ring_wait(void)
{
	if ((current_object->flags & FLAG_TOUCHED) != 0u)
	{
		play_sound(SOUND_RING);
		delete_ring_and_shadow();
		return;
	}
	update_screen_position(current_object);
	if (is_off_screen(current_object))
	{
		delete_ring_and_shadow();
		return;
	}
	add_to_touchable_list(current_object);
	queue_sprite_at_floor(current_object);
	draw_child_shadow();
}

/* Handler of a carried ring until it stands on a platform, then carried_ring_spin; meanwhile a rider, not
   drawn, its shadow in the platform palette. */
void carried_ring_wait(void)
{
	if ((current_object->flags & FLAG_ON_PLATFORM) != 0u)
		current_object->handler = carried_ring_spin;
	add_to_rider_list(current_object);
	current_object->child->sprite_palette = PALETTE_SHADOW_PLAIN;
}

/* Handler of a ring that rides a platform: removed with its shadow while the map is shown; touched, it is
   taken unless its toucher cannot take it; else carried_ring_keep_spinning. */
void carried_ring_spin(void)
{
	if (game->map_screen_active)
	{
		delete_ring_and_shadow();
		return;
	}
	if ((current_object->flags & FLAG_TOUCHED) == 0u || toucher_cannot_take_ring(current_object->touched_by))
	{
		carried_ring_keep_spinning();
		return;
	}
	take_ring();
}

/* The frame of a ring riding a platform while not taken: it floats hover_height above the platform, on its
   floor block, with a glint at step GLINT_STEP; touchable and drawn with its shadow, removed with it once it leaves
   the screen. */
void carried_ring_keep_spinning(void)
{
	const struct object *platform = NULL;

	remember_platform();
	platform = current_object->platform;
	current_object->floor_z = platform->z;
	current_object->z = current_object->floor_z;
	current_object->z_int -= current_object->row_ring.hover_height;
	current_object->floor_block = platform->floor_block;
	animate(current_object);
	glint_on_step();
	update_screen_position(current_object);
	if (check_left_screen(current_object))
	{
		delete_ring_and_shadow();
		return;
	}
	add_to_touchable_list(current_object);
	queue_sprite_at_floor(current_object);
	draw_child_shadow();
}

/* Unused: does nothing. */
void carried_ring_spin_spare_return(void)
{

}

/* A thrown ring's sprite, box, animation and timers, at the current object, taking no touches yet. */
static void init_thrown_ring(struct object *ring)
{
	ring->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
	ring->sprite_frame = PICTURE_OBJECTS_RINGS_SPIN;
	ring->sprite_palette = PALETTE_RING;
	ring->hitbox_size_x = 16u;
	ring->hitbox_size_y = 0u;
	ring->hitbox_height = 32u;
	ring->kind = CONTACT_RING;
	ring->x = current_object->x;
	ring->y = current_object->y;
	ring->z = current_object->z;
	ring->animation_speed = 2;
	ring->animation_timer = 2;
	ring->animation_frame = 0u;
	ring->animation = ring_animation;
	ring->flags = FLAG_NO_CONTACT | FLAG_TOUCHED;
	ring->scattered_ring.lifetime = 300;
	ring->scattered_ring.pickup_delay = 30;
	ring->sprite_offset_x = 0;
	ring->sprite_offset_y = 0;
	ring->handler = scattered_ring_wait;
}

/* A thrown ring's jump, speed and direction (see scatter_rings); count is the rings left with it. */
static void throw_ring(struct object *ring, int16_t count)
{
	uint16_t direction = 0;

	ring->speed_z = 0;
	if (game->scatter_direction >> 8 == 0u)
		ring->speed_z = -FIXED(8) - next_random() % FIXED(2);
	ring->speed = 0;
	if (game->scatter_direction % 256 == 0u)
		ring->speed = FIXED(128) + next_random() % FIXED(128);
	if ((count & 1) == 0)
		ring->direction = DIRECTION_TURN - game->scatter_direction;    /* the mirror of the one before */
	else
	{
		direction = next_random() % DIRECTION_QUARTER + (DIRECTION_PLUS_Y - DIRECTION_EIGHTH);
		ring->direction = direction;
		game->scatter_direction = direction;
	}
}

/* Throws count rings (at most 10) from the current object, each with a shadow, until there is no room;
   returns the last one, NULL when none was made. A ring at an odd count takes a random direction, kept in
   scatter_direction, and the next its mirror. Speed and jump are random only while scatter_direction's bytes are 0,
   so the kept direction leaves later rings without them. */
static struct object *scatter_rings(int16_t count)
{
	struct object *ring = NULL, *shadow = NULL, *last_ring = NULL;

	if (count > 10)
		count = 10;
	do
	{
		if (game->free_piece_count <= 0)
			break;
		ring = allocate_object();
		if (ring == NULL)
			break;
		init_thrown_ring(ring);
		throw_ring(ring, count);
		set_speed_from_direction(ring);
		if ((current_object->flags & FLAG_WAS_ON_PLATFORM) != 0u)
		{
			ring->flags |= FLAG_ON_PLATFORM;
			ring->platform = current_object->platform;
		}
		last_ring = ring;
		shadow = allocate_piece();    /* a piece was free: there is one */
		init_ring_shadow(shadow);
		ring->child = shadow;
		shadow->parent = ring;
		count--;
	} while (count != 0);
	return last_ring;
}

/* One ring with no speed and no jump, which falls from where the current object is (scatter_direction). */
void scatter_rings_fixed(void)
{
	game->scatter_direction = SCATTER_STILL;
	scatter_rings(1);
}

/* scatter_rings with scatter_direction cleared first, so the rings get a random speed and jump (until the
   kept direction turns them off for the rings after the first odd count). */
struct object *scatter_rings_random(int16_t count)
{
	game->scatter_direction = 0u;
	return scatter_rings(count);
}

/* Counts pickup_delay down: false once it has run out. */
bool ring_pickup_delay_runs(void)
{
	return current_object->scattered_ring.pickup_delay-- > 1;
}

/* Handler of a ring just thrown: moves while pickup_delay counts down, players ignoring its touches; then
   goes on to scattered_ring_live. */
void scattered_ring_wait(void)
{
	if (ring_pickup_delay_runs())
	{
		move_scattered_ring();
		return;
	}
	current_object->flags &= ~FLAG_NO_CONTACT;
	current_object->handler = scattered_ring_live;
	scattered_ring_live();
}

/* Handler of a scattered ring that can be taken: after lifetime frames it shrinks away; touched, it is taken
   unless its toucher cannot take it; else it moves on. */
void scattered_ring_live(void)
{
	if (current_object->scattered_ring.lifetime-- <= 1)
	{
		start_ring_vanish();
		return;
	}
	if ((current_object->flags & FLAG_TOUCHED) == 0u || toucher_cannot_take_ring(current_object->touched_by))
	{
		move_scattered_ring();
		return;
	}
	take_ring();
}

/* Moves a scattered ring by its speed, stepping back and turning round when the floor ahead is more than 8
   above it; it falls and bounces with three quarters of its speed_z, and glints. On screen it is touchable,
   a rider and drawn with its shadow; off it, it shrinks away. */
void move_scattered_ring(void)
{
	int32_t rebound_speed = 0;

	current_object->x += current_object->speed_x;
	current_object->y += current_object->speed_y;
	find_floor(current_object);
	if (current_object->z_int - current_object->floor_z_int > 8)
	{
		current_object->x -= current_object->speed_x;
		current_object->y -= current_object->speed_y;
		current_object->speed_x = -current_object->speed_x;
		current_object->speed_y = -current_object->speed_y;
		current_object->floor_block = current_object->previous_floor_block;
		current_object->floor_z = current_object->previous_floor_z;
	}
	current_object->speed_z += GRAVITY;
	current_object->z += current_object->speed_z;
	if (current_object->floor_z_int <= current_object->z_int)
	{
		current_object->z = current_object->floor_z;
		rebound_speed = -current_object->speed_z;
		current_object->speed_z = rebound_speed - (rebound_speed >> 2);
	}
	project_object(current_object);
	animate(current_object);
	glint_on_step();
	if (is_off_screen_margin(current_object, 32u, 88u))
	{
		start_ring_vanish();
		return;
	}
	remember_platform();
	add_to_touchable_list(current_object);
	add_to_rider_list(current_object);
	queue_sprite_at_floor(current_object);
	draw_child_shadow();
}

/* Handler of a scattered ring going away: drifts on while it and its shadow shrink; removed with its shadow
   once it has shrunk away. */
void scattered_ring_vanish(void)
{
	struct object *shadow = NULL;
	int16_t old_scale = 0;

	current_object->x += current_object->speed_x;
	current_object->y += current_object->speed_y;
	shadow = current_object->child;
	shadow->sprite_scale -= 16;
	old_scale = current_object->sprite_scale;
	current_object->sprite_scale = old_scale - 16;
	if (old_scale > 16)
	{
		project_object(current_object);
		queue_sprite_at_floor(current_object);
		draw_child_shadow();
		return;
	}
	delete_ring_and_shadow();
}

/* The sparkle of a taken ring, 16 up from the current object; nothing when no object is free. */
void spawn_ring_sparkle(void)
{
	struct object *sparkle = allocate_object();

	if (sparkle == NULL)
		return;
	sparkle->animation = ring_sparkle_animation;
	sparkle->sprite_offset_x = 0;
	sparkle->sprite_offset_y = -16;
	init_sparkle_object(sparkle);
}

/* A glint on the current ring, 16 right of it and 8 up; nothing when no object is free. */
void spawn_ring_glint(void)
{
	struct object *glint = allocate_object();

	if (glint == NULL)
		return;
	glint->animation = ring_glint_animation;
	glint->sprite_offset_x = 16;
	glint->sprite_offset_y = -8;
	init_sparkle_object(glint);
}

/* Sets up a new sparkle or glint at the current object: unzoomed, its animation to start from the first step
   at 2 frames a step, sparkle_start next. */
void init_sparkle_object(struct object *sparkle)
{
	sparkle->sprite_flags = VIDEO_SPRITE_UNZOOMED;
	sparkle->sprite_palette = PALETTE_SPARKLE;
	sparkle->flags = 0u;
	sparkle->handler = sparkle_start;
	sparkle->x = current_object->x;
	sparkle->y = current_object->y;
	sparkle->floor_z = current_object->floor_z;
	sparkle->z = current_object->z;
	sparkle->animation_frame = FRAME_NONE;
	sparkle->animation_timer = 0;
	sparkle->animation_speed = 2;
}

/* First frame of a sparkle or glint: projects it to the screen, then becomes sparkle_animate. */
void sparkle_start(void)
{
	project_object(current_object);
	current_object->handler = sparkle_animate;
	sparkle_animate();
}

/* Handler of a sparkle or glint: animates it and draws it just in front of its floor point; removed at the
   end of its animation. */
void sparkle_animate(void)
{
	if (animate(current_object).at_last_step != 0u)
	{
		delete_current_object();
		return;
	}
	update_screen_position(current_object);
	queue_sprite_at_depth(current_object, point_to_screen(current_object->floor_z, current_object->projected_y) + 16);
}

/* Unused: spawns a ring that flies from the current object (its parent) to that player's health gauge, to
   get there across in 60 frames (gauge_ring_update). */
void spawn_gauge_ring(void)
{
	struct object *ring = allocate_object();

	if (ring == NULL)
		return;
	ring->sprite_flags = VIDEO_SPRITE_DRAWN;
	ring->sprite_palette = PALETTE_RING;
	ring->sprite_frame = PICTURE_OBJECTS_RINGS_SPIN;
	ring->sprite_offset_x = 0;
	ring->sprite_offset_y = 0;
	ring->handler = gauge_ring_update;
	ring->flags = 0u;
	ring->sprite_scale = SCALE_FULL;
	ring->animation = ring_animation;
	ring->animation_speed = 4;
	ring->animation_timer = 0;
	ring->animation_frame = 0u;
	ring->parent = current_object;
	ring->screen_x = current_object->screen_x;
	ring->screen_y = current_object->screen_y - 32;
	ring->x = whole_pixels(current_object->screen_x);
	ring->y = whole_pixels(ring->screen_y);
	ring->gauge_ring.base_y = ring->screen_y;
	ring->direction = 0u;
	ring->gauge_ring.step = GAUGE_RING_RISING;
	ring->gauge_ring.gauge = current_object->kind;
	ring->speed_x = (hud_gauge_positions_3p[current_object->player].x + 16 - ring->screen_x) * FIXED(1) / 60;
	ring->gauge_ring.turn_speed = GAUGE_TURN_SPEED;
	ring->gauge_ring.hop_timer = 30;
	play_sound(SOUND_COIN);
}

/* Unused: the gauge ring's handler: rises, then falls into its gauge. */
void gauge_ring_update(void)
{
	switch (current_object->gauge_ring.step)
	{
	case GAUGE_RING_RISING:
	case GAUGE_RING_RISING_TOO:
		gauge_ring_rise();
		break;
	case GAUGE_RING_FALLING:
		gauge_ring_fall_into_gauge();
		break;
	}
	animate(current_object);
	queue_sprite(current_object);
}

/* Unused: the gauge ring's first step: moves across while it rises along a sine arc; after hop_timer frames
   its arc is rebased on the gauge's height, its drop set from the distance down to the gauge, and it goes on
   to the second step. */
void gauge_ring_rise(void)
{
	uint16_t gauge_y = 0, y = 0;

	current_object->x += current_object->speed_x;
	current_object->screen_x = current_object->x_int;
	current_object->direction = (current_object->direction + current_object->gauge_ring.turn_speed) % (DIRECTION_TURN * GAUGE_DIRECTION_STEPS);
	y = (-sine_table[current_object->direction / GAUGE_DIRECTION_STEPS] >> 8) + current_object->gauge_ring.base_y;
	current_object->y_int = y;
	current_object->screen_y = y;
	if (current_object->gauge_ring.hop_timer-- <= 1)
	{
		current_object->gauge_ring.step++;
		gauge_y = hud_gauge_positions_3p[current_object->gauge_ring.gauge].y;
		current_object->gauge_ring.base_y = gauge_y;
		current_object->gauge_ring.drop_height = -(int32_t)(uint16_t)((gauge_y - current_object->screen_y) * 4);    /* cut: a gauge above the ring gives a long fall, not a rise */
		current_object->gauge_ring.turn_speed = GAUGE_TURN_SPEED;
	}
}

/* Unused: the gauge ring's second step: moves across and drops along a sine arc onto its gauge while it
   shrinks; once gone, the parent's health goes up by 1. */
void gauge_ring_fall_into_gauge(void)
{
	current_object->x += current_object->speed_x;
	current_object->screen_x = current_object->x_int;
	current_object->direction = (current_object->direction + current_object->gauge_ring.turn_speed) % (DIRECTION_TURN * GAUGE_DIRECTION_STEPS);
	current_object->y = sine_table[current_object->direction / GAUGE_DIRECTION_STEPS] * current_object->gauge_ring.drop_height + whole_pixels(current_object->gauge_ring.base_y);
	current_object->screen_y = current_object->y_int;
	current_object->sprite_scale -= 8;
	if (current_object->sprite_scale > 0)
		return;
	current_object->parent->health++;
	delete_current_object();
}

/* Puts a template ring at template_spawn_x/_y/_z: projected, on its floor, with its shadow. */
static void place_template_ring(struct object *ring)
{
	struct object *shadow = NULL;

	ring->flags = 0u;
	ring->x = whole_pixels(game->template_spawn_x);
	ring->y = whole_pixels(game->template_spawn_y);
	ring->z = whole_pixels(game->template_spawn_z);
	project_object(ring);
	find_floor(ring);
	shadow = allocate_piece();    /* a piece was free: there is one */
	init_ring_shadow(shadow);
	ring->child = shadow;
	shadow->parent = ring;
}

/* Unused: with a piece free, spawns the first of stage_object_templates (the spinning ring) at x, y, z with a
   shadow (place_template_ring). */
void spawn_first_stage_template(uint16_t x, uint16_t y, uint16_t z)
{
	struct object *ring = NULL;

	game->template_spawn_x = x;
	game->template_spawn_y = y;
	game->template_spawn_z = z;
	if (game->free_piece_count > 0)
	{
		ring = allocate_object();
		if (ring != NULL)
		{
			init_ring_from_template(ring, stage_object_templates);
			place_template_ring(ring);
		}
	}
}

/* Unused: spawn_first_stage_template for the template_index-th of stage_object_templates. */
void spawn_stage_template(uint16_t template_index, uint16_t x, uint16_t y, uint16_t z)
{
	struct object *ring = NULL;

	game->template_spawn_x = x;
	game->template_spawn_y = y;
	game->template_spawn_z = z;
	game->template_spawn_index = template_index;
	if (game->free_piece_count > 0)
	{
		ring = allocate_object();
		if (ring != NULL)
		{
			init_ring_from_template(ring, &stage_object_templates[game->template_spawn_index]);
			place_template_ring(ring);
		}
	}
}
