/**
 *    Name:        engine/geometry.c
 *    Description: between the map and the screen: projecting objects, the floor under a point, unprojecting a screen point; square roots, angles and BCD
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

#define OWN_VIEW_SCROLL 42480u   /* the scroll position from which each player has its own view */

/* Where the object's x, y lies around the box of other (bits: before it, low, or past
   it, high), 0 inside. */
uint16_t side_of_box(struct object *object, const struct object *other)
{
	const int16_t left = other->x_int + other->hitbox_offset_x;
	const int16_t top = other->y_int + other->hitbox_offset_y;
	uint16_t sides = 0;

	if (left >= object->x_int)
		sides |= BOX_SIDE_LOW_X;
	else if (span_end(left, other->hitbox_size_x) <= object->x_int)
		sides |= BOX_SIDE_HIGH_X;
	if (top >= object->y_int)
		sides |= BOX_SIDE_LOW_Y;
	else if (span_end(top, other->hitbox_size_y) <= object->y_int)
		sides |= BOX_SIDE_HIGH_Y;
	return sides;
}

/* The object's speed_x and speed_y: speed (whole pixels) along its direction. */
static void set_speed_along_direction(struct object *object, uint16_t speed)
{
	const int16_t direction = object->direction;

	object->speed_x = (sine_table[direction] * speed) >> 6;
	object->speed_y = -((cosine_table[direction] * speed) >> 6);
}

/* speed_x = sine_table[direction] * speed_int >> 6 and speed_y = -(cosine_table[direction] * speed_int
   >> 6): speed (its whole part) along direction. */
void set_speed_from_direction(struct object *object)
{
	set_speed_along_direction(object, object->speed_int);
}

/* The offset length away along angle: dx = sine_table[angle] * length >> 6, dy = -(cosine_table[angle] *
   length >> 6). */
void polar_to_xy(int16_t angle, uint16_t length, int32_t *dx, int32_t *dy)
{
	*dx = (sine_table[angle] * length) >> 6;
	*dy = -((cosine_table[angle] * length) >> 6);
}

/* set_speed_from_direction with current_player's ground_speed_int as the speed. */
void set_speed_from_player_speed(struct object *object)
{
	set_speed_along_direction(object, current_player->ground_speed_int);
}

/* value times cos 45 degrees in 256ths, wrapping in 32 bits. */
static int32_t times_cos_45(int32_t value)
{
	return value * COS_45;
}

/* The isometric projection of the map point x, y (16.16): x + y across (whole pixels), y - x down
   (16.16), both times cos 45 degrees. */
static int32_t isometric_x(int32_t x, int32_t y)
{
	return times_cos_45((x + y) >> 8) >> 16;
}

/* How far down the isometric projection of the map point x, y is. */
static uint32_t isometric_y(int32_t x, int32_t y)
{
	return times_cos_45((y - x) >> 9);
}

/* The pixel row of the projected y at height z (both 16.16), before the view. */
static int32_t row_at_height(int32_t projected_y, int32_t z)
{
	return (projected_y + z) >> 16;
}

/* projected_x and projected_y from the object's x, y. */
static void set_projected_position(struct object *object)
{
	const int32_t projected_x = isometric_x(object->x, object->y);
	const uint32_t projected_y = isometric_y(object->x, object->y);

	object->projected_x = projected_x;
	object->projected_y = projected_y;
}

/* The row of the drawn map of the height 'z' over or under the spot 'projected_y' of the map (both 16.16). */
int32_t map_row_of(int32_t projected_y, int32_t z)
{
	return (int32_t)((uint32_t)projected_y + z) >> 16;    /* cut: the sum wraps, the row keeps its sign */
}

/* map_row_of, as a row of the screen. */
int32_t screen_row_of(int32_t projected_y, int32_t z)
{
	return map_row_of(projected_y, z) - game->view_y;
}

/* The object's isometric screen point: projected_x and projected_y from its x, y, then
   update_screen_position. */
void project_object(struct object *object)
{
	set_projected_position(object);
	update_screen_position(object);
}

/* screen_x = projected_x - view_x + sprite_offset_x and screen_y = (projected_y + z) >> 16 - view_y +
   sprite_offset_y. */
void update_screen_position(struct object *object)
{
	object->screen_x = object->projected_x - game->view_x + object->sprite_offset_x;
	object->screen_y = row_at_height(object->projected_y, object->z) - game->view_y + object->sprite_offset_y;
}

/* The screen position of the map point x, y (16.16) at height z: projected as in project_object, less the
   view, in x and y. */
void project_point(uint32_t z, uint32_t *x, uint32_t *y)
{
	const int32_t projected_x = isometric_x(*x, *y);
	const uint32_t projected_y = isometric_y(*x, *y);

	const uint16_t column = projected_x - game->view_x;    /* the screen point is kept in 16 bits */

	*x = column;
	*y = point_to_screen(z, projected_y);
}

/* The screen y, at height z, of a point already projected. */
uint16_t point_to_screen(uint32_t z, uint32_t projected_y)
{
	return row_at_height(projected_y, z) - game->view_y;
}

/* project_object for the player's own view: from OWN_VIEW_SCROLL on, screen_y takes current_player's
   own_view_y in place of view_y. */
void project_object_in_own_view(struct object *object)
{
	uint16_t view_y = 0;

	set_projected_position(object);
	object->screen_x = object->projected_x - game->view_x + object->sprite_offset_x;
	view_y = game->scroll_position < OWN_VIEW_SCROLL ? game->view_y : current_player->own_view_y;
	object->screen_y = row_at_height(object->projected_y, object->z) - view_y + object->sprite_offset_y;
}

/* Whether one of the four points of outline lies in the 576 by 480 area from left, top. */
static bool outline_has_point_in_area(const struct floor_outline *outline, int16_t left, int16_t top)
{
	const struct floor_outline_corner *corners = outline->corners;
	uint32_t i = 0;

	for (i = 0; i < 4u; i++)
		if (in_span(corners[i].x - left, 576) && in_span(corners[i].y - top, 480))
			return true;
	return false;
}

/* Lists in nearby_floor_blocks (count in nearby_floor_block_count) the floor blocks with one of the four
   points of their floor_block_bounds in the area view_x - 128 .. + 448, view_y - 128 .. + 352 (the
   bounds' extremes are tested first). Nothing while nearby_floor_blocks_locked. */
void find_nearby_floor_blocks(void)
{
	const struct floor_outline_list *bounds_list = NULL;
	const struct floor_outline *outlines = NULL;
	const int16_t left = game->view_x - 128;
	const int16_t right = game->view_x + 448;
	const int16_t top = game->view_y - 128;
	const int16_t bottom = game->view_y + 352;
	uint16_t nearby_count = 0;
	uint32_t i = 0;

	if (game->nearby_floor_blocks_locked != 0u)
		return;
	bounds_list = game->floor_block_bounds;
	outlines = bounds_list->outlines;
	for (i = 0; i < bounds_list->count; i++)
	{
		const struct floor_outline *outline = &outlines[i];

		if (outline->corners[OUTLINE_LEFT].x > right || left > outline->corners[OUTLINE_RIGHT].x || outline->corners[OUTLINE_TOP].y > bottom || top > outline->corners[OUTLINE_BOTTOM].y)
			continue;
		if (outline_has_point_in_area(outline, left, top))
			game->nearby_floor_blocks[nearby_count++] = i;
	}
	game->nearby_floor_block_count = nearby_count;
}

/* Whether the map point x, y is inside the box of a floor block. */
static bool floor_block_holds(const struct floor_block *block, int32_t x, int32_t y)
{
	return block->x_min <= x && x <= block->x_max && block->y_min <= y && y <= block->y_max;
}

/* How far into a sloped block the point x, y is along the slope: from y_min, or from x_min when the
   slope rises along x. */
static int32_t distance_up_slope(const struct floor_slope *slope, const struct floor_block *block, int32_t x, int32_t y)
{
	return (slope->flags & SLOPE_ALONG_X) == 0u ? y - block->y_min : x - block->x_min;
}

/* Keeps the object's floor in previous_floor_block and previous_floor_z while it is a real one. */
static void keep_previous_floor(struct object *object)
{
	if (object->floor_block >= 0 && object->floor_z_int < NO_FLOOR_HEIGHT)
	{
		object->previous_floor_block = object->floor_block;
		object->previous_floor_z = object->floor_z;
	}
}

/* floor_type and floor_attribute from the block's type. */
static void set_floor_type(struct object *object, const struct floor_block *block)
{
	object->floor_type = floor_types[block->type_index].floor_type;
	object->floor_attribute = floor_types[block->type_index].floor_attribute;
}

/* floor_z = the height of block (whole pixels), floor_slope = its slope; on a slope floor_z adds (y -
   y_min, or x - x_min when the slope rises along x) >> 12, rounded, times the slope's factor >> 4. */
static void set_floor_z(struct object *object, const struct floor_block *block)
{
	const struct floor_slope *slope = NULL;
	int32_t distance = 0, rise = 0, scaled = 0;

	object->floor_z = whole_pixels(block->height);
	object->floor_slope = block->slope;
	if (block->slope == 0u)
		return;
	slope = &floor_slopes[block->slope];
	distance = distance_up_slope(slope, block, object->x, object->y);
	rise = (distance >> 12) + ((distance >> 11) & 1);
	scaled = (uint32_t)rise * slope->factor;    /* cut: the product wraps in 32 bits */
	rise = scaled >> 4;
	object->floor_z += rise;
}

/* find_floor on a platform: its floor block and its z, on a sloped block the block's height and the
   slope's rise. */
static void set_floor_from_platform(struct object *object)
{
	const struct object *platform = NULL;
	const struct floor_block *block = NULL;
	const struct floor_slope *slope = NULL;
	int32_t distance = 0;

	keep_previous_floor(object);
	platform = object->platform;
	object->floor_block = platform->floor_block;
	object->floor_z = platform->z;
	block = floor_block_numbered(object->floor_block);
	set_floor_type(object, block);
	object->floor_slope = block->slope;
	if (block->slope == 0u)
		return;
	slope = &floor_slopes[block->slope];
	distance = distance_up_slope(slope, block, object->x, object->y);
	object->floor_z = (distance >> 16) * slope->factor + whole_pixels(block->height);
}

/* find_floor off a platform: the first nearby_floor_blocks block holding the object's x, y. */
static void set_floor_from_blocks(struct object *object)
{
	uint32_t i = 0;

	for (i = 0; i < game->nearby_floor_block_count; i++)
	{
		const uint16_t number = game->nearby_floor_blocks[i];
		const struct floor_block *block = floor_block_numbered(number);

		if (floor_block_holds(block, object->x, object->y))
		{
			keep_previous_floor(object);
			object->floor_block = number;
			set_floor_type(object, block);
			set_floor_z(object, block);
			return;
		}
	}
	keep_previous_floor(object);
	object->floor_block = -1;
	set_floor_z(object, no_floor_block);
}

/* The floor under the object, from the nearby_floor_blocks block holding its x, y: floor_block,
   floor_type, floor_attribute, then set_floor_z (none: floor_block -1 and no_floor_block's); on a platform
   its block and z. The old real floor goes to previous_floor_block and previous_floor_z. */
void find_floor(struct object *object)
{
	if ((object->flags & FLAG_ON_PLATFORM) != 0u)
		set_floor_from_platform(object);
	else
		set_floor_from_blocks(object);
}

/* Unused: find_floor's floor z for any point: returns the nearby_floor_blocks block whose box holds
   x, y (no_floor_block when none), floor_z = its height plus, on a slope, (y - y_min, or x - x_min)
   >> 16 times the floor_slopes factor. With no block nearby floor_z is left alone. */
const struct floor_block *get_floor_z_at_point(uint32_t x, uint32_t y, uint32_t *floor_z)
{
	const struct floor_block *block = find_floor_block_at_point(x, y);

	if (game->nearby_floor_block_count != 0u)
	{
		*floor_z = whole_pixels(block->height);
		if (block->slope != 0u)
		{
			const struct floor_slope *slope = &floor_slopes[block->slope];

			const uint32_t along = distance_up_slope(slope, block, x, y);

			*floor_z += (along >> 16) * slope->factor;
		}
	}
	return block;
}

/* Unused: returns the floor block of nearby_floor_blocks whose box holds the point x, y, or
   no_floor_block when none does (the first block when no block is nearby). */
const struct floor_block *find_floor_block_at_point(uint32_t x, uint32_t y)
{
	uint32_t i = 0;

	if (game->nearby_floor_block_count == 0u)
		return floor_block_numbered(0);
	for (i = 0; i < game->nearby_floor_block_count; i++)
	{
		const struct floor_block *block = floor_block_numbered(game->nearby_floor_blocks[i]);

		if (floor_block_holds(block, x, y))
			return block;
	}
	return no_floor_block;
}

/* The map x, y under the screen point x, y at height z: adds view_x and view_y, takes z off y, doubles it
   and unprojects (unproject_point), into x and y. */
void screen_point_to_ground(uint32_t z, uint32_t *x, uint32_t *y)
{
	*x = whole_pixels(*x + game->view_x);
	*y = (whole_pixels(*y + game->view_y) - z) * 2u;
	unproject_point(x, y);
}

/* The inverse of project_object: from a projected x and twice the projected y (16.16), the map x and y,
   (x - y) and (y + x) times cos 45 degrees. */
void unproject_point(uint32_t *x, uint32_t *y)
{
	const int32_t difference = *x - *y;
	const int32_t sum = *y + *x;

	*x = (difference >> 8) * COS_45;
	*y = (sum >> 8) * COS_45;
}

/* The integer square root of square, found a bit at a time from the top. */
uint16_t square_root(uint32_t square)
{
	uint32_t remainder = 0, root = 0;
	uint32_t i = 0;

	for (i = 0; i < 16u; i++, square <<= 2)
	{
		uint32_t trial = 0;

		remainder = (remainder << 2) | (square >> 30);
		trial = (root << 2) | 1u;
		root <<= 1;
		if (remainder >= trial)
		{
			remainder -= trial;
			root |= 1u;
		}
	}
	return root;
}

/* The angle (0 to DIRECTION_WRAP) of the vector dx, dy: the smaller of |dx| and |dy| over the larger (times 256)
   picks a byte of angle_ratios, added to the base angle angle_octants gives for the signs and the larger
   axis (taken from ~entry when the entry is negative). */
uint16_t angle_of_vector(int16_t dy, int16_t dx)
{
	const uint16_t abs_dx = dx < 0 ? -dx : dx;
	const uint16_t abs_dy = dy < 0 ? -dy : dy;
	uint16_t angle = 0;
	uint32_t octant = 0, ratio = 0;
	int16_t base = 0;

	if (dx < 0)
		octant += 1u;
	if (dy < 0)
		octant += 2u;
	if (abs_dy < abs_dx)
		ratio = abs_dy * 256 / abs_dx;
	else
	{
		octant += 4u;
		if (abs_dy != 0u)
			ratio = abs_dx * 256 / abs_dy;
	}
	angle = angle_ratios[ratio];
	base = angle_octants[octant];
	/* a negative entry: the angle goes back from ~entry */
	if (base < 0)
		return (~base - angle) & DIRECTION_WRAP;
	return (base + angle) & DIRECTION_WRAP;
}

/* Unused: returns the number the 8 BCD digits of bcd stand for, from the top digit down. */
uint32_t convert_from_bcd(uint32_t bcd)
{
	uint32_t number = 0;
	int shift = 0;

	for (shift = 28; shift >= 0; shift -= 4)
		number = number * 10u + (bcd >> shift) % 16;
	return number;
}

/* number in BCD, the lowest 8 digits of it. */
uint32_t to_bcd(uint32_t number)
{
	uint32_t bcd = 0, shift = 0;

	do
	{
		bcd |= (number % 10u) << shift;
		number /= 10u;
		shift += 4u;
	} while (shift < 32u && number != 0u);
	return bcd;
}

/* Unused: number in BCD, 24 digits: the lowest 8 in bcd[0], the next in bcd[1], the top ones in
   bcd[2]. */
void convert_64_to_bcd(uint64_t number, uint32_t bcd[3])
{
	uint32_t digit = 0;

	bcd[0] = 0u;
	bcd[1] = 0u;
	bcd[2] = 0u;
	for (digit = 0; number != 0u; digit++, number /= 10u)
		bcd[digit / 8u] |= number % 10u << (digit % 8u * 4u);
}

/* The climbing wall an object is on, by its floor's attribute; off a wall, one that goes straight up. */
const struct climb_wall *climb_wall_under(const struct object *object)
{
	static const struct climb_wall no_wall = {0};

	if (object->floor_type != FLOOR_CLIMB_WALL && object->floor_attribute == 0u)
		return &no_wall;
	return &climb_walls[object->floor_attribute];
}
