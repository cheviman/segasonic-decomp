/**
 *    Name:        objects/shared.c
 *    Description: objects several stages use: the signs, the scenery sprites, the walls players and objects bounce off, the zones behind the chasers, the pacer that keeps two players together, the hold on a group leader; object types 4 and 13; the crawler, which nothing spawns
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

/* the colour sets of what this file draws */
#define PALETTE_CRAWLER_HEAD     0x90B0u
#define PALETTE_CRAWLER_SEGMENT  0x90A0u
#define PALETTE_CRAWLER_TAIL     0x90C0u
#define PALETTE_FLOOR_SIGN       0x8450u
#define PALETTE_EDITOR_ARROW     0x8230u    /* the wall editor's arrows */

/* wall_kinds size_x or size_y with this bit: the rest is a length for each part */
#define WALL_SIZE_PER_PART 0x8000u

/* the players the pacer slows: the one ahead, and the next of three */
#define PACER_SPEED_SCALE_FIRST  13
#define PACER_SPEED_SCALE_SECOND 14

#define SCENERY_KIND_FIXED_HEIGHT 13    /* the scenery sprite that does not stand on its floor */

/* built_wall.seen_flags: which of the wall's two ends have come on screen and left it again */
#define WALL_START_SEEN 0x1u
#define WALL_START_GONE 0x2u
#define WALL_END_SEEN 0x4u
#define WALL_END_GONE 0x8u

/* Cycles the current object's palette: every palette_delay frames palette_index steps on through the list at
   palette_cycle.palette_list (its last index, then the palettes), back to 0 after the last, and
   sprite_palette takes that entry. */
void cycle_sprite_palette(void)
{
	const struct sprite_palette_cycle *cycle = NULL;
	int8_t frames_left = current_object->palette_cycle.palette_timer;
	uint8_t index = 0;

	current_object->palette_cycle.palette_timer = frames_left - 1;
	if (frames_left > 1)
		return;
	current_object->palette_cycle.palette_timer = current_object->palette_cycle.palette_delay;
	cycle = current_object->palette_cycle.palette_list;
	index = current_object->palette_cycle.palette_index + 1u;
	if ((int8_t)index > (int8_t)cycle->last_index)
		index = 0u;
	current_object->palette_cycle.palette_index = index;
	current_object->sprite_palette = cycle->palettes[index];
}

/* Object type 13: it becomes sign kind sign_number where it is, shown for sign_duration frames (stage 4's
   "BREAK!!", stage 9's "CATCH!!"). */
void sign_start_from_type(void)
{
	unproject_object(current_object);
	place_sign(current_object->x_int, current_object->y_int, current_object->sign_number, current_object->z_int, current_object);
	current_object->sign.frames_left = current_object->sign_duration;
}

/* A crawler piece's collision box from its record of crawler_collision_boxes. */
static void crawler_set_box(struct object *piece, const struct hitbox_size_and_offset *box)
{
	piece->hitbox_size_x = box->size_x;
	piece->hitbox_size_y = box->size_y;
	piece->hitbox_offset_x = box->offset_x;
	piece->hitbox_offset_y = box->offset_y;
}

/* Sets up a crawler piece's second part as its shadow. */
static void crawler_shadow_init(struct object *shadow)
{
	shadow->sprite_frame = PICTURE_EFFECTS_SHADOW_OVALS;
	shadow->sprite_palette = PALETTE_SHADOW;
	shadow->sprite_scale = SCALE_FULL;
}

/* The last piece built, made the crawler's tail. */
static void crawler_make_tail(struct object *object, uint8_t variant)
{
	object->direction = DIRECTION_PLUS_Y + DIRECTION_EIGHTH;
	object->crawler.walk_step = -1;
	const struct crawler_piece_offset *offset = &crawler_tail_offsets[variant];
	object->projected_x += offset->dx;
	object->projected_y_int += offset->dy;
	object->sprite_frame = crawler_tail_frames[variant];
	object->sprite_palette = PALETTE_CRAWLER_TAIL;
	crawler_set_box(object, &crawler_collision_boxes[variant]);
	object->flags |= FLAG_BOX;
	object->hitbox_height = 32;
	object->kind = CONTACT_CRAWLER_SHELL;
	object->handler = crawler_segment_update;
}

/* The object itself, made the crawler's head, with its shadow. */
static void crawler_make_head(uint8_t variant)
{
	current_object->parent = current_object;
	const struct crawler_piece_offset *offset = &crawler_head_offsets[variant];
	current_object->projected_x += offset->dx;
	current_object->projected_y_int += offset->dy;
	current_object->sprite_palette = PALETTE_CRAWLER_HEAD;
	const uint8_t head_variant = current_object->crawler_variant;
	current_object->sprite_frame = crawler_head_frames[head_variant];
	crawler_set_box(current_object, &crawler_collision_boxes[head_variant]);
	current_object->hitbox_height = 32;
	current_object->kind = CONTACT_CRAWLER_SHELL;
	current_object->flags |= FLAG_BOX;
	current_object->handler = crawler_head_update;
	crawler_shadow_init(current_object->child);
}

/* The crawler (object type 21, which no stage spawns): eight segments, each with its shadow, stepped from
   the object by crawler_segment_offsets with staggered step timers and walking frames; the last becomes the
   tail and the object the head. */
void crawler_init(void)
{
	struct object *last = NULL;
	struct object *made = NULL;
	const uint8_t variant = current_object->crawler_variant;
	int8_t walk_step = 0;
	uint16_t offset_x = 0, offset_y = 0;
	const struct crawler_piece_offset *offset = NULL;
	struct object *piece = NULL;    /* the segment being set up, then its shadow */
	struct object *segment = NULL;  /* the last segment made */

	for (int i = 0; i < 8; i++)
	{
		game->spawn_count = 2u;
		made = spawn_object_with_pieces(&last);
		piece = object_or_held(made, piece);
		copy_position_to(piece);
		offset = &crawler_segment_offsets[variant];
		offset_x += offset->dx;
		offset_y += offset->dy;
		piece->projected_x += offset_x;
		piece->projected_y_int += offset_y;
		walk_step++;
		if (walk_step > 5)
			walk_step = 0;
		piece->direction = DIRECTION_PLUS_Y + DIRECTION_EIGHTH;
		piece->crawler.step_timer = (i + 1) * 4;
		piece->crawler.walk_step = walk_step;
		piece->sprite_palette = PALETTE_CRAWLER_SEGMENT;
		piece->flags |= FLAG_BOX;
		piece->hitbox_size_x = 41;
		piece->hitbox_size_y = 47;
		piece->hitbox_offset_x = 10;
		piece->hitbox_offset_y = -61;
		piece->hitbox_height = 32;
		piece->kind = CONTACT_CRAWLER;
		piece->handler = crawler_segment_animate;
		piece->crawler_variant = current_object->crawler_variant;
		piece->on_platform = current_object->on_platform;
		piece->crawl_direction = current_object->crawl_direction;
		segment = piece;
		piece = piece->child;
		crawler_shadow_init(piece);
	}
	crawler_make_tail(segment, variant);
	crawler_make_head(variant);
}

/* Draws the current crawler piece's shadow (its child) on the floor under it. */
static void crawler_draw_shadow(void)
{
	struct object *shadow = current_object->child;

	place_sprite_at_current_floor(shadow);
	queue_sprite_at_depth(shadow, shadow->screen_y - 10);
}

/* Sorts the current crawler piece 15 behind its platform's draw_depth. */
static void crawler_queue_on_platform(void)
{
	queue_sprite_at_depth(current_object, object_or_first(current_object->platform)->draw_depth - 15);
}

/* The crawler's head: moves, falls to its floor and is removed off screen. A player within 40 in x (53 for
   variant 1) starts the crawl. Touchable, a rider, drawn with its shadow (over a pit with on_platform: at
   its platform's depth, no shadow); then crawler_step. */
void crawler_head_update(void)
{
	move_object_projected(current_object);
	fall_to_floor(current_object);
	current_object->crawler.over_pit = current_object->floor_z_int >= PIT_FLOOR_Z;
	if (delete_if_off_screen())
		return;
	find_nearest_player_x(current_object);
	if (game->nearest_player_distance <= (current_object->crawler_head_variant == 0u ? 40 : 53))
		current_object->crawler.triggered = 1u;
	current_object->direction = DIRECTION_PLUS_Y + DIRECTION_EIGHTH;
	add_to_touchable_list(current_object);
	add_to_rider_list(current_object);
	if (current_object->crawler.over_pit != 0u && current_object->on_platform != 0u)
		crawler_queue_on_platform();
	else
	{
		queue_sprite(current_object);
		crawler_draw_shadow();
	}
	crawler_step();
}

/* Every 4 frames the next of the variant's six walking frames (crawler_walk_steps into
   crawler_segment_frames, walk_step back to 0 after 5), then crawler_segment_update. */
void crawler_segment_animate(void)
{
	current_object->crawler.frame_timer++;
	if (current_object->crawler.frame_timer > 3)
	{
		current_object->crawler.frame_timer = 0;
		current_object->sprite_frame = crawler_segment_frames[crawler_walk_steps[current_object->crawler_variant].steps[current_object->crawler.walk_step]];
		current_object->crawler.walk_step++;
		if (current_object->crawler.walk_step > 5)
			current_object->crawler.walk_step = 0;
	}
	crawler_segment_update();
}

/* Draws a segment or the tail (walk_step -1; variant 1's sorted 8 in front) and its shadow. */
static void crawler_segment_draw(void)
{
	if (current_object->crawler_variant != 0u && current_object->crawler.walk_step == -1)
		queue_sprite_at_depth(current_object, current_object->screen_y + 8);
	else
		queue_sprite(current_object);
	crawler_draw_shadow();
}

/* A segment or the tail: moves, touchable, a rider, falls to its floor (removed off screen while the head is
   over a pit) and is drawn. Over a pit while the head is not, it stops falling and is not drawn; with
   on_platform it sorts at its platform's depth. Then crawler_step. */
void crawler_segment_update(void)
{
	move_object_projected(current_object);
	if (current_object->parent->crawler.over_pit != 0u && delete_if_off_screen())
		return;
	add_to_touchable_list(current_object);
	add_to_rider_list(current_object);
	fall_to_floor(current_object);

	const bool over_pit = current_object->floor_z_int >= PIT_FLOOR_Z;
	if (over_pit && current_object->parent->crawler.over_pit == 0u)
		current_object->speed_z = 0;
	else if (over_pit && current_object->on_platform != 0u)
		crawler_queue_on_platform();
	else
		crawler_segment_draw();
	crawler_step();
}

/* Once the head has started the crawl: every 5 frames the piece changes between moving (at speed 512 along
   its crawl_direction) and standing. */
void crawler_step(void)
{
	if (current_object->parent->crawler.triggered == 0u)
		return;
	if (current_object->crawler.step_timer-- == 0u)
	{
		current_object->speed_x = 0;
		current_object->speed_y = 0;
		current_object->crawler.moving = current_object->crawler.moving == 0u;
		current_object->crawler.step_timer = 4u;
	}
	if (current_object->crawler.moving != 0u)
		direction_to_speed(512, current_object->crawl_direction, &current_object->speed_x, &current_object->speed_y);
}

/* Object type 4's handler: does nothing. No stage list uses type 4. */
void object_type_4_idle(void)
{
}

/* Gives the current chaser its back zone: a new solid object that sends what touches it its way, with the
   end_position and handler of chaser_back_zones record zone_index, parent the chaser. */
void spawn_chaser_back_zone(uint32_t zone_index)
{
	const struct back_zone_record *record = NULL;
	struct object *new_zone = NULL;

	new_zone = allocate_object();
	if (new_zone == NULL)
		return;
	new_zone->kind = CONTACT_HEAVY;
	new_zone->flags = FLAG_SENDS_ITS_WAY | FLAG_BOX;
	record = &chaser_back_zones[zone_index];
	new_zone->chaser_back_zone.end_position = record->limit;
	new_zone->handler = record->handler;
	new_zone->parent = current_object;
}

/* The back zone of a stage 8 boulder, burning: removed once the boulder is falling away, else
   chaser_back_zone_update. */
void boulder_back_zone_update(void)
{
	current_object->kind = CONTACT_FLAME;
	if (current_object->parent->burning_boulder.state == BOULDER_FALL_AWAY)
		delete_current_object();
	else
		chaser_back_zone_update();
}

/* Takes the parent's box, position, height and direction. */
static void back_zone_copy_parent(void)
{
	const struct object *parent = current_object->parent;

	current_object->hitbox_size_x = parent->hitbox_size_x;
	current_object->hitbox_size_y = parent->hitbox_size_y;
	current_object->x = parent->x;
	current_object->y = parent->y;
	current_object->hitbox_offset_x = parent->hitbox_offset_x;
	current_object->hitbox_offset_y = parent->hitbox_offset_y;
	current_object->z = parent->z;
	current_object->direction = parent->direction;
	current_object->hitbox_height = parent->hitbox_height;
}

/* Removed once scroll_position reaches end_position; until then it takes its parent's box, position, height
   and direction, turns the box into one 512 long right behind the parent and joins the zone list. */
void chaser_back_zone_update(void)
{
	if (current_object->chaser_back_zone.end_position <= game->scroll_position)
	{
		delete_current_object();
		return;
	}
	back_zone_copy_parent();
	switch (current_object->direction / DIRECTION_QUARTER)
	{
	case QUARTER_Y_DOWN:
	case QUARTER_FULL_TURN:
		current_object->y_int += current_object->hitbox_offset_y;
		current_object->y_int += current_object->hitbox_size_y;
		current_object->hitbox_size_y = 512;
		current_object->hitbox_offset_y = 0;
		break;
	case QUARTER_X_UP:
		current_object->x_int += current_object->hitbox_offset_x;
		current_object->hitbox_size_x = 512;
		current_object->x_int -= current_object->hitbox_size_x;
		current_object->hitbox_offset_x = 0;
		break;
	case QUARTER_Y_UP:
		current_object->y_int += current_object->hitbox_offset_y;
		current_object->hitbox_size_y = 512;
		current_object->y_int -= current_object->hitbox_size_y;
		current_object->hitbox_offset_y = 0;
		break;
	case QUARTER_X_DOWN:
		current_object->x_int += current_object->hitbox_offset_x;
		current_object->x_int += current_object->hitbox_size_x;
		current_object->hitbox_size_x = 512;
		current_object->hitbox_offset_x = 0;
		break;
	}
	add_to_zone_list(current_object);
}

/* Gives the roller being built, the current object, its back zone: a new solid object, parent the roller,
   that takes its limit from chaser_back_zones record zone_index (roller_back_zone_update). */
void spawn_roller_back_zone(uint32_t zone_index)
{
	struct object *zone = NULL;

	zone = allocate_object();
	if (zone == NULL)
		return;
	zone->kind = CONTACT_ROLLER;
	zone->flags = FLAG_SENDS_ITS_WAY | FLAG_BOX;
	zone->roller_back_zone.limit = chaser_back_zones[zone_index].limit;
	zone->handler = roller_back_zone_update;
	zone->parent = current_object;
}

/* Takes the leader's box, position, height and direction and turns the box into one 512 deep behind it and
   418 across, in the zone list; removed once the leader reaches roller_back_zone.limit the way it goes. */
void roller_back_zone_update(void)
{
	back_zone_copy_parent();
	switch (current_object->direction / DIRECTION_QUARTER)
	{
	case QUARTER_Y_DOWN:
	case QUARTER_FULL_TURN:
		if (current_object->y_int <= current_object->roller_back_zone.limit)
		{
			delete_current_object();
			return;
		}
		current_object->y_int += current_object->hitbox_size_y;
		current_object->hitbox_size_y = 512;
		current_object->hitbox_size_x = 418;
		break;
	case QUARTER_X_UP:
		if (current_object->roller_back_zone.limit <= current_object->x_int)
		{
			delete_current_object();
			return;
		}
		current_object->x_int += current_object->hitbox_offset_x;
		current_object->hitbox_size_x = 512;
		current_object->x_int -= current_object->hitbox_size_x;
		current_object->y_int -= 176;
		current_object->hitbox_size_y = 418;
		current_object->hitbox_offset_x = 0;
		break;
	case QUARTER_Y_UP:
		if (current_object->roller_back_zone.limit <= current_object->y_int)
		{
			delete_current_object();
			return;
		}
		current_object->y_int += current_object->hitbox_offset_y;
		current_object->hitbox_size_y = 512;
		current_object->y_int -= current_object->hitbox_size_y;
		current_object->x_int -= 176;
		current_object->hitbox_size_x = 418;
		current_object->hitbox_offset_y = 0;
		break;
	case QUARTER_X_DOWN:
		if (current_object->x_int <= current_object->roller_back_zone.limit)
		{
			delete_current_object();
			return;
		}
		current_object->x_int += current_object->hitbox_size_x;
		current_object->hitbox_size_x = 512;
		current_object->hitbox_size_y = 418;
		break;
	default:
		return;
	}
	add_to_zone_list(current_object);
}

/* Stage list object (stages 3, 4 and 8): takes its end from pacer_end_positions[sprite_frame]
   (player_pacer.end_position), then player_pacer_update now and every frame after. */
void player_pacer_start(void)
{
	current_object->player_pacer.end_position = pacer_end_positions[current_object->sprite_frame];
	current_object->handler = player_pacer_update;
	player_pacer_update();
}

/* How far along the course the player's object is: its y or its x. */
static int16_t pacing_coordinate(const struct player *player, bool along_y)
{
	const struct object *object = player->object;

	return along_y ? object->y_int : object->x_int;
}

/* Changes two players over. */
static void swap_players(struct player **first, struct player **second)
{
	struct player *held = *first;

	*first = *second;
	*second = held;
}

/* Until the scroll reaches its end (then removed) it slows the players in front: of the players in play
   ranked along the course, with two the one ahead gets speed_scale 13; with three, the first 13 and the
   second 14. Every other player's speed_scale is cleared. */
void player_pacer_update(void)
{
	struct player *ranked[3] = { NULL, NULL, NULL };
	int playing = 0;

	for (int i = 0; i < 3; i++)
		game->players[i].speed_scale = 0u;
	if (current_object->player_pacer.end_position <= game->scroll_position)
	{
		delete_current_object();
		return;
	}
	for (int i = 0; i < 3; i++)
		if (game->player_statuses[i] == STATUS_PLAYING)
			ranked[playing++] = &game->players[i];
	if (playing < 2)
		return;

	const uint32_t quarter = pacing_quarter(ranked[0]);
	const bool along_y = quarter == QUARTER_Y_DOWN || quarter == QUARTER_Y_UP;

	if (pacing_coordinate(ranked[0], along_y) < pacing_coordinate(ranked[1], along_y))
		swap_players(&ranked[0], &ranked[1]);
	if (playing == 3)
	{
		if (pacing_coordinate(ranked[0], along_y) < pacing_coordinate(ranked[2], along_y))
			swap_players(&ranked[0], &ranked[2]);
		if (pacing_coordinate(ranked[1], along_y) < pacing_coordinate(ranked[2], along_y))
			swap_players(&ranked[1], &ranked[2]);
	}
	/* on a course toward smaller values the last of the list is the one ahead */
	ranked[quarter == QUARTER_Y_DOWN || quarter == QUARTER_X_DOWN ? playing - 1 : 0]->speed_scale = PACER_SPEED_SCALE_FIRST;
	if (playing == 3)
		ranked[1]->speed_scale = PACER_SPEED_SCALE_SECOND;
}

/* The way the course runs at player: the travel direction of the floor block under it (enum quarter). */
uint32_t pacing_quarter(const struct player *player)
{
	const uint8_t direction = floor_block_numbered(player->object->floor_block)->travel_direction;

	return direction == QUARTER_FULL_TURN ? QUARTER_Y_DOWN : direction;
}

/* Stage list object made a sign: record sprite_frame of object_kinds gives its z and the rest
   (init_sign_from_kind). */
void sign_start(void)
{
	const struct sign_kind *kind = &object_kinds[current_object->sprite_frame];

	current_object->z = whole_pixels(kind->z);
	init_sign_from_kind(kind, current_object);
}

/* A free object made sign kind of object_kinds at x, y, z (place_sign), for code outside the object list.
   */
void spawn_sign(uint16_t x, uint16_t y, uint16_t kind, uint16_t z)
{
	struct object *sign = NULL;

	sign = allocate_object_outside_loop();
	if (sign != NULL)
		place_sign(x, y, kind, z, sign);
}

/* spawn_sign for the handlers that run from the object list. */
void spawn_listed_sign(uint16_t x, uint16_t y, uint16_t kind, uint16_t z)
{
	struct object *sign = allocate_object();

	if (sign != NULL)
		place_sign(x, y, kind, z, sign);
}

/* Puts the object sign at x, y, z and sets it up from record kind of object_kinds, without the record's
   own z. */
void place_sign(uint16_t x, uint16_t y, uint32_t kind, uint16_t z, struct object *sign)
{
	sign->x = whole_pixels(x);
	sign->y = whole_pixels(y);
	sign->z = whole_pixels(z);
	init_sign_from_kind(&object_kinds[kind], sign);
}

/* Sets up the object sign from an object_kinds record, all but its z: its frame, how long it shows
   (sign.frames_left), its palette cycle (a step every 4 frames) and handler, parent the current object.
   Then projects it. */
void init_sign_from_kind(const struct sign_kind *kind, struct object *sign)
{
	sign->sprite_frame = kind->sprite_frame;
	sign->sign.frames_left = kind->duration;
	sign->palette_cycle.palette_list = kind->palette_list;
	sign->handler = kind->handler;
	sign->sprite_flags = VIDEO_SPRITE_UNZOOMED;
	sign->flags = 0u;
	sign->sprite_offset_x = 0;
	sign->sprite_offset_y = 0;
	sign->palette_cycle.palette_index = 0u;
	sign->palette_cycle.palette_delay = 4u;
	sign->palette_cycle.palette_timer = 0u;
	sign->parent = current_object;
	project_object(sign);
}

/* sign_show, except on the YOU FAILED screen, where the sign is removed. */
void sign_show_unless_you_failed(void)
{
	if (game->running_game_mode != GAME_MODE_YOU_FAILED)
		sign_show();
	else
		delete_current_object();
}

/* sign_show while the parent's player is stuck or trapped; removed once it is not. */
void sign_show_while_player_busy(void)
{
	const struct player *player = &game->players[current_object->parent->player];

	if (player->state == PLAYER_STUCK || player->state == PLAYER_STUCK_ON_OBJECT || player->state == PLAYER_TRAPPED)
		sign_show();
	else
		delete_current_object();
}

/* The "BREAK!!" sign: sign_show until goal_unlocked is set, then removed. */
void sign_show_until_goal_unlocked(void)
{
	if (game->goal_unlocked == 0u)
		sign_show();
	else
		delete_current_object();
}

/* sign_show while the parent's speed_z_int is 0; removed once it is not. */
void sign_show_while_parent_still(void)
{
	if (current_object->parent->speed_z_int == 0)
		sign_show();
	else
		delete_current_object();
}

/* sign_show until exit_gate_landed is set, then removed (only the unused exit gate sets the flag). */
void sign_show_until_gate_closed(void)
{
	if (!game->exit_gate_landed)
		sign_show();
	else
		delete_current_object();
}

/* The arrow over "BREAK!!" in stage 5: sign_show_unless_stage_0 until cage_bar_hit is set, then removed. */
void sign_show_until_cage_bar_hit(void)
{
	if (!game->cage_bar_hit)
		sign_show_unless_stage_0();
	else
		delete_current_object();
}

/* sign_show, except on the tower top, where the sign is removed. */
void sign_show_unless_stage_0(void)
{
	if (game->stage != STAGE_TOWER_TOP)
		sign_show();
	else
		delete_current_object();
}

/* Counts sign.frames_left down and draws the object on top; removed when it runs out. */
static void sign_count_down(void)
{
	int16_t frames_left = current_object->sign.frames_left;

	current_object->sign.frames_left = frames_left - 1;
	if (frames_left > 1)
		queue_sprite_on_top(current_object);
	else
		delete_current_object();
}

/* Each frame: placed on the screen, its palette cycled, counted down and drawn on top; removed when its
   time runs out. */
void sign_show(void)
{
	update_screen_position(current_object);
	cycle_sprite_palette();
	sign_count_down();
}

/* Puts the current sign at its parent's screen x, height above the floor point under it. */
static void sign_place_above(const struct object *parent, int height)
{
	current_object->screen_x = parent->screen_x;
	current_object->screen_y = point_to_screen(parent->floor_z, parent->projected_y) - height;
}

/* The palette cycled, drawn on top 56 above the floor point under the parent, at the parent's screen x,
   while the parent is attacking; removed once it is not. */
void sign_follow_parent(void)
{
	const struct object *parent = NULL;

	cycle_sprite_palette();
	parent = current_object->parent;
	sign_place_above(parent, 56);
	if ((parent->flags & FLAG_ATTACKING) != 0u)
		queue_sprite_on_top(current_object);
	else
		delete_current_object();
}

/* The palette cycled, drawn on top 40 above the floor point under the parent, at the parent's screen x,
   while the parent's player is in a zone; removed once it is not. */
void sign_follow_player(void)
{
	const struct object *parent = NULL;
	const struct player *player = NULL;

	cycle_sprite_palette();
	parent = current_object->parent;
	sign_place_above(parent, 40);
	player = &game->players[parent->player < 2u ? parent->player : 2u];
	if (player->state == PLAYER_IN_ZONE)
		queue_sprite_on_top(current_object);
	else
		delete_current_object();
}

/* Unused: a stage list object made a screen sign: its x_int/y_int become the screen position and
   sprite_frame the kind, then place_screen_sign on itself. */
void screen_sign_start(void)
{
	place_screen_sign(current_object->x_int, current_object->y_int, current_object->sprite_frame, current_object);
}

/* Unused: takes a free object (allocate_object_outside_loop) and makes it a screen sign of kind at
   screen_x, screen_y (place_screen_sign); nothing when none is free. */
void spawn_screen_sign(uint16_t screen_x, uint16_t screen_y, uint16_t kind)
{
	struct object *sign = NULL;

	sign = allocate_object_outside_loop();
	if (sign != NULL)
		place_screen_sign(screen_x, screen_y, kind, sign);
}

/* Unused: spawn_screen_sign with allocate_object. */
void spawn_listed_screen_sign(uint16_t screen_x, uint16_t screen_y, uint16_t kind)
{
	struct object *sign = allocate_object();

	if (sign != NULL)
		place_screen_sign(screen_x, screen_y, kind, sign);
}

/* Unused: sets up sign at screen_x, screen_y from screen_sign_kinds[kind]: its frame, how long it shows
   (sign.frames_left) and palette cycle (a step every 4 frames), handler screen_sign_show. It is never
   projected: the position stays a screen position. */
void place_screen_sign(uint16_t screen_x, uint16_t screen_y, uint16_t kind, struct object *sign)
{
	const struct screen_sign_kind *record = &screen_sign_kinds[kind];

	sign->screen_x = screen_x;
	sign->screen_y = screen_y;
	sign->sprite_frame = record->sprite_frame;
	sign->sign.frames_left = record->duration;
	sign->screen_sign.palette_list = record->palette_list;
	sign->sprite_flags = VIDEO_SPRITE_UNZOOMED;
	sign->flags = 0u;
	sign->handler = screen_sign_show;
	sign->screen_sign.palette_index = 0u;
	sign->screen_sign.palette_delay = 4u;
	sign->screen_sign.palette_timer = 0u;
}

/* Unused: sign_show for a screen sign, which is not placed from the course. */
void screen_sign_show(void)
{
	cycle_sprite_palette();
	sign_count_down();
}

/* Unused: a stage list object made a sign on the floor (floor_sign_sprites[sprite_frame]), on its floor,
   then floor_sign_update. */
void floor_sign_start(void)
{
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
	current_object->sprite_palette = PALETTE_FLOOR_SIGN;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 0;
	current_object->flags = 0u;
	current_object->handler = floor_sign_update;
	current_object->sprite_frame = floor_sign_sprites[current_object->sprite_frame];
	find_floor(current_object);
	current_object->z = current_object->floor_z;
	project_object(current_object);
}

/* Unused: drawn until it has left the screen, then removed. */
void floor_sign_update(void)
{
	if (!check_left_screen(current_object))
	{
		update_screen_position(current_object);
		queue_sprite(current_object);
	}
	else
		delete_current_object();
}

/* Stage list object, one of the stages' static scenery sprites: loads scenery_sprite_kinds[sprite_frame]
   (sprite flags, frame, palette, depth_offset, handler) and stands on its floor (kind 13 at a fixed height
   instead); projected. */
void scenery_sprite_start(void)
{
	const struct scenery_kind_record *record = NULL;
	uint16_t kind = current_object->sprite_frame;

	game->scenery_sprite_kind = kind;
	record = scenery_sprite_kinds[kind];
	set_sprite_of_record(current_object, &record->sprite);
	current_object->scenery_sprite.depth_offset = record->depth_offset;
	current_object->handler = record->handler;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 0;
	current_object->flags = 0u;
	if (game->scenery_sprite_kind != SCENERY_KIND_FIXED_HEIGHT)
	{
		find_floor(current_object);
		current_object->z = current_object->floor_z;
	}
	else
		current_object->z = FIXED(141);
	project_object(current_object);
}

/* scenery_sprite_draw; removed once the YOU FAILED screen has run 60 frames. */
void scenery_sprite_draw_until_you_failed(void)
{
	if (game->running_game_mode == GAME_MODE_YOU_FAILED && game->game_mode_timer >= 60)
		delete_current_object();
	else
		scenery_sprite_draw();
}

/* Draws the current scenery sprite at depth screen_y + depth_offset. */
static void scenery_sprite_queue(void)
{
	update_screen_position(current_object);
	queue_sprite_at_depth(current_object, current_object->screen_y + current_object->scenery_sprite.depth_offset);
}

/* Drawn at depth screen_y + depth_offset until map_screen_active is set (the map screen), then removed. */
void scenery_sprite_draw(void)
{
	if (!game->map_screen_active)
		scenery_sprite_queue();
	else
		delete_current_object();
}

/* Drawn at depth screen_y + depth_offset until check_left_screen says it has left the screen, then
   removed. */
void scenery_sprite_draw_until_offscreen(void)
{
	if (!check_left_screen(current_object))
		scenery_sprite_queue();
	else
		delete_current_object();
}

/* scenery_sprite_draw_until_offscreen with a margin of 80 (check_left_screen_margin). */
void scenery_sprite_draw_wide_margin(void)
{
	if (!check_left_screen_margin(current_object, 80))
		scenery_sprite_queue();
	else
		delete_current_object();
}

/* The handler of scenery kind 10 (stage 15): its palette cycles through scenery_sprite_palettes every 6
   frames, the sprite 16 higher; then scenery_sprite_cycle_palette from the next frame. */
void scenery_sprite_cycle_palette_start(void)
{
	current_object->palette_cycle.palette_index = 0u;
	current_object->palette_cycle.palette_delay = 6u;
	current_object->palette_cycle.palette_timer = 0u;
	current_object->palette_cycle.palette_list = scenery_sprite_palettes;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = -16;
	current_object->handler = scenery_sprite_cycle_palette;
}

/* Until map_screen_active is set (then removed): cycle_sprite_palette, then drawn at depth screen_y +
   depth_offset like scenery_sprite_draw. */
void scenery_sprite_cycle_palette(void)
{
	if (!game->map_screen_active)
	{
		cycle_sprite_palette();
		scenery_sprite_queue();
	}
	else
		delete_current_object();
}

/* Stage list object: loads group_leader_hold_records[sprite_frame] (leader number, direction, coordinate, end
   scroll position, which_flag) and holds leader 0, or leaders 1 to 3 when which_flag is set, so the leaders
   spawned meanwhile wait; then group_leader_hold_wait. */
void group_leader_hold_start(void)
{
	const struct group_leader_hold_record *record = group_leader_hold_records[current_object->sprite_frame];

	current_object->group_leader_hold.leader = record->leader;
	current_object->direction = record->direction;
	current_object->group_leader_hold.coordinate = record->coordinate;
	current_object->group_leader_hold.end_position = record->end_position;
	current_object->group_leader_hold.which_flag = record->which_flag;
	/* a bug kept: which_flag over 255 holds one set of leaders and releases the other */
	if ((uint8_t)current_object->group_leader_hold.which_flag != 0u)    /* cut: the bug, only the low byte is tested */
		game->group_leaders_1_3_held = true;
	else
		game->group_leader_0_held = true;
	current_object->handler = group_leader_hold_wait;
}

/* Clears the held flag group_leader_hold_start set and removes the hold. */
static void group_leader_hold_release(void)
{
	if (current_object->group_leader_hold.which_flag != 0u)
		game->group_leaders_1_3_held = false;
	else
		game->group_leader_0_held = false;
	delete_current_object();
}

/* Releases its leaders and is removed once scroll_position reaches end_position, or once
   group_leaders[leader] reaches coordinate the way direction (enum quarter) says. */
void group_leader_hold_wait(void)
{
	const struct object *leader = NULL;

	if (current_object->group_leader_hold.end_position <= game->scroll_position)
	{
		group_leader_hold_release();
		return;
	}
	leader = object_or_first(game->group_leaders[current_object->group_leader_hold.leader]);
	if (current_object->direction <= QUARTER_FULL_TURN && has_reached(leader, current_object->direction, current_object->group_leader_hold.coordinate))
		group_leader_hold_release();
}

/* The wall's wall_kinds record: sprite_frame is its number. */
static const struct wall_kind *wall_kind_of(struct object *wall)
{
	return &wall_kinds[wall->sprite_frame];
}

/* Moves wall_spawn_cursor on to the stage's next record. */
static void wall_spawn_next(void)
{
	game->wall_spawn_cursor = game->wall_spawn_cursor + 1;
}

/* Once scroll_position reaches the stage's next wall_spawns record (records 256 or more behind are skipped)
   spawns that wall: position, end_position, kind, part count, handler wall_update, parts from
   build_wall_parts and its far corner's screen offset in
   built_wall.far_corner_x and _y. Short of free pieces it tries again next
   call. */
void spawn_walls(void)
{
	const struct wall_spawn *record = NULL;
	const struct wall_kind *kind = NULL;
	struct object *wall = NULL;
	uint32_t corner_x = 0, corner_y = 0, init_flags = 0;
	int16_t pieces_needed = 0;
	uint16_t spawn_position = 0, scroll = 0;

	init_flags = game->stage_init_flags;
	game->stage_init_flags = init_flags | INIT_WALLS;
	if ((init_flags & INIT_WALLS) == 0u)
		game->wall_spawn_cursor = wall_spawns[game->stage];
	record = game->wall_spawn_cursor;
	spawn_position = record->position;
	scroll = game->scroll_position;
	if (spawn_position > scroll)
		return;
	if (scrolled_since(spawn_position) >= 256)
	{
		wall_spawn_next();
		return;
	}
	wall = allocate_object_outside_loop();
	if (wall == NULL)
		return;
	wall->built_wall.end_position = record->end_position;
	wall->x = whole_pixels(record->x);
	wall->y = whole_pixels(record->y);
	wall->z = whole_pixels(record->z);
	wall->floor_z = wall->z;
	wall->sprite_frame = record->kind;
	wall->built_wall.part_count = record->part_count;
	wall->built_wall.depth_from_next = record->depth_from_next;
	wall->handler = wall_update;
	wall->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
	wall->hitbox_height = 256;
	wall->flags = 0u;
	wall->built_wall.edge_flags = 0u;
	pieces_needed = wall->built_wall.part_count;
	if (wall_kind_of(wall)->second_sprite >= 0)
		pieces_needed *= 2;
	if (pieces_needed >= game->free_piece_count)
	{
		delete_object_outside_loop(wall);
		return;
	}
	build_wall_parts(wall);
	kind = wall_kind_of(wall);
	wall->hitbox_offset_x = kind->hitbox_offset_x;
	wall->hitbox_offset_y = kind->hitbox_offset_y;
	wall->sprite_offset_x = kind->sprite_offset_x;
	wall->sprite_offset_y = kind->sprite_offset_y;
	wall->direction = kind->direction;
	project_object(wall);
	game->wall_corner_x = wall->x + whole_pixels(wall->hitbox_size_x);
	game->wall_corner_y = wall->y + whole_pixels(wall->hitbox_size_y);
	corner_x = game->wall_corner_x;
	corner_y = game->wall_corner_y;
	project_point(wall->z, &corner_x, &corner_y);
	wall->built_wall.far_corner_x = corner_x - wall->screen_x;
	wall->built_wall.far_corner_y = corner_y - wall->screen_y;
	wall_spawn_next();
}

/* spawn_walls' handler: until scroll_position reaches end_position (or, with end_position 0, until
   check_wall_left_screen says both ends have gone) wall_update_list_and_draw; then, or as soon as the map
   screen comes up, frees its pieces and is removed. */
void wall_update(void)
{
	struct object *piece = NULL;

	update_screen_position(current_object);
	if (!game->map_screen_active)
	{
		uint16_t end_position = current_object->built_wall.end_position;

		if (end_position == 0u ? !check_wall_left_screen() : game->scroll_position < end_position)
		{
			wall_update_list_and_draw();
			return;
		}
	}
	piece = current_object;
	while (piece->child != NULL)
	{
		free_piece(piece->child);
		piece = piece->child;
	}
	delete_current_object();
}

/* Joins the wall list and, unless invisible, draws its parts as a strip from its screen position, each a step
   on from the last (those off screen skipped): each sorted 16 in front of its own y, or 16 behind the next
   part's with depth_from_next, and with a second sprite its second part under everything. */
void wall_update_list_and_draw(void)
{
	struct object *piece = current_object, *shadow = NULL;
	uint16_t x = 0, y = 0, next_x = 0, next_y = 0;

	add_to_wall_list(current_object);
	if (current_object->built_wall.invisible)
		return;
	x = current_object->screen_x;
	y = current_object->screen_y;
	game->wall_sprite_offset_x = (uint8_t)current_object->sprite_offset_x;    /* cut: a negative offset counts as 256 more */

	const bool sort_by_next = current_object->built_wall.depth_from_next != 0u;
	while (piece->child != NULL)
	{
		piece = piece->child;
		piece->screen_x = x;
		next_x = x + piece->hitbox_centre_x;
		piece->screen_y = y;
		next_y = y + piece->hitbox_centre_y;

		/* where the part ends and starts without the wall's offset */
		const int16_t part_end = next_x - game->wall_sprite_offset_x;
		const int16_t part_start = piece->screen_x - game->wall_sprite_offset_x;

		if (part_end <= -32 || part_start > SCREEN_WIDTH + 32)
		{
			if (!current_object->built_wall.no_second_sprite)
				piece = piece->child;
		}
		else
		{
			queue_sprite_at_depth(piece, sort_by_next ? next_y - 16 : y + 16);
			if (!current_object->built_wall.no_second_sprite)
			{
				shadow = piece->child;
				shadow->screen_x = shadow->hitbox_centre_x + piece->screen_x;
				shadow->screen_y = shadow->hitbox_centre_y + piece->screen_y;
				piece = shadow;
				queue_sprite_in_bucket(piece, BUCKET_BACK);
			}
		}
		x = next_x;
		y = next_y;
	}
}

/* Follows the wall's two ends in built_wall.seen_flags: its start (screen position less the sprite offsets) has been on
   screen, then has left again; the same for its far corner (at the screen offset spawn_walls keeps in
   built_wall.far_corner_x and _y). True once both ends have come and gone. */
bool check_wall_left_screen(void)
{
	if (!in_span(current_object->screen_x - current_object->sprite_offset_x + 16, SCREEN_WIDTH + 32) || !in_span(current_object->screen_y - current_object->sprite_offset_y + 32, SCREEN_HEIGHT + 64))
	{
		if ((current_object->built_wall.seen_flags & WALL_START_SEEN) != 0)
			current_object->built_wall.seen_flags |= WALL_START_GONE;
	}
	else
		current_object->built_wall.seen_flags |= WALL_START_SEEN;
	if (in_span(current_object->screen_x + current_object->built_wall.far_corner_x + 16, SCREEN_WIDTH + 32) && in_span(current_object->screen_y + current_object->built_wall.far_corner_y + 32, SCREEN_HEIGHT + 64))
		current_object->built_wall.seen_flags |= WALL_END_SEEN;
	else if ((current_object->built_wall.seen_flags & WALL_END_SEEN) != 0)
		current_object->built_wall.seen_flags |= WALL_END_GONE;
	return (current_object->built_wall.seen_flags & WALL_START_GONE) != 0 && (current_object->built_wall.seen_flags & WALL_END_GONE) != 0;
}

/* Unused: fills wall_editor_side_text with wall_editor_far_label ("Oku", far) when the
   wall's depth_from_next is set, else wall_editor_near_label ("Temae", near). */
void wall_editor_set_side_label(void)
{
	const void *label = current_object->wall_editor.depth_from_next != 0u ? wall_editor_far_label : wall_editor_near_label;

	memcpy(game->wall_editor_side_text, label, sizeof game->wall_editor_side_text);
}

/* The next of the wall editor's arrows, up to 7 (nothing resets the count), on the current object's platform
   when it rides one, at marker_x, marker_y. NULL when there are seven. */
static struct object *wall_editor_new_arrow(uint32_t marker_x, uint32_t marker_y)
{
	int16_t count = game->wall_editor_arrow_count + 1;
	struct object *arrow = NULL;

	if (count >= 8)
		return NULL;
	game->wall_editor_arrow_count = count;
	arrow = &game->wall_editor_arrows[count - 1];
	arrow->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
	arrow->sprite_frame = PICTURE_OBJECTS_SIGNS_SMALL_ARROWS;
	arrow->sprite_palette = PALETTE_EDITOR_ARROW;
	arrow->sprite_offset_x = 0;
	arrow->sprite_offset_y = 0;
	arrow->flags = 0u;
	if ((current_object->flags & (FLAG_ON_PLATFORM | FLAG_WAS_ON_PLATFORM)) != 0u)
	{
		arrow->flags |= FLAG_ON_PLATFORM;
		arrow->platform = current_object->platform;
	}
	arrow->x = marker_x;
	arrow->y = marker_y;
	return arrow;
}

/* Unused: draws one more wall editor arrow at marker_x, marker_y on the floor there, projected and drawn
   on top. */
void wall_editor_draw_arrow(uint32_t marker_x, uint32_t marker_y)
{
	struct object *arrow = wall_editor_new_arrow(marker_x, marker_y);

	if (arrow == NULL)
		return;
	find_floor(arrow);
	arrow->z = arrow->floor_z;
	project_object(arrow);
	queue_sprite_on_top(arrow);
}

/* Unused: wall_editor_draw_arrow with z = marker_z instead of the floor's. */
void wall_editor_draw_arrow_at_z(uint32_t marker_x, uint32_t marker_y, uint32_t marker_z)
{
	struct object *arrow = wall_editor_new_arrow(marker_x, marker_y);

	if (arrow == NULL)
		return;
	arrow->z = marker_z;
	project_object(arrow);
	queue_sprite_on_top(arrow);
}

/* Unused: prints the wall's kind (its wall_kinds number, in sprite_frame) after the wall editor menu's
   "Pattern No.". */
void wall_editor_draw_pattern_number(void)
{
	uint8_t pattern = current_object->sprite_frame;

	draw_hex_2(pattern, 0u, video_text_cell(12, 18));
}

/* Unused: frees the wall's chain of pieces and builds it again with build_wall_parts. */
void wall_editor_rebuild_parts(void)
{
	struct object *tail = current_object;

	while (tail->child != NULL)
	{
		free_piece(tail->child);
		tail = tail->child;
	}
	build_wall_parts(current_object);
}

/* Takes a free piece and chains it after tail as a part of the current wall; NULL when none is free. */
static struct object *wall_add_part(struct object *tail, int16_t sprite_frame, uint8_t step_x, uint8_t step_y, uint16_t palette)
{
	struct object *part = allocate_piece();

	if (part == NULL)
		return NULL;
	part->sprite_frame = sprite_frame;
	part->hitbox_centre_x = step_x;
	part->hitbox_centre_y = step_y;
	part->sprite_flags = tail->sprite_flags;
	part->sprite_palette = palette;
	part->parent = tail;
	tail->child = part;
	return part;
}

/* Sets the wall's box and palette from its wall_kinds record (a negative size is a size per part, times the
   built_wall.part_count) and chains its parts: per step one with the part sprite and x/y step, and
   a second (its shadow's palette) when the kind has a second sprite. A negative part sprite makes the wall
   invisible. */
void build_wall_parts(struct object *wall)
{
	const struct wall_kind *kind = wall_kind_of(wall);
	struct object *tail = wall, *part = NULL;
	uint32_t parts_left = 0;

	wall->hitbox_size_x = kind->size_x;
	wall->hitbox_size_y = kind->size_y;
	if ((wall->hitbox_size_x & WALL_SIZE_PER_PART) != 0u)
		wall->hitbox_size_x = wall->built_wall.part_count * (wall->hitbox_size_x % WALL_SIZE_PER_PART);
	else if ((wall->hitbox_size_y & WALL_SIZE_PER_PART) != 0u)
		wall->hitbox_size_y = wall->built_wall.part_count * (wall->hitbox_size_y % WALL_SIZE_PER_PART);
	parts_left = wall->built_wall.part_count;
	wall->sprite_palette = kind->palette;
	if (kind->part_sprite >= 0)
	{
		wall->built_wall.invisible = false;
		wall->built_wall.no_second_sprite = kind->second_sprite < 0;
		do
		{
			part = wall_add_part(tail, kind->part_sprite, kind->part_step_x, kind->part_step_y, wall->sprite_palette);
			if (part == NULL)
				break;
			tail = part;
			if (kind->second_sprite >= 0)
			{
				part = wall_add_part(tail, kind->second_sprite, kind->second_offset_x, kind->second_offset_y, PALETTE_SHADOW);
				if (part == NULL)
					break;
				tail = part;
			}
		} while (--parts_left != 0u);
	}
	else
		wall->built_wall.invisible = true;
	tail->child = NULL;
}
