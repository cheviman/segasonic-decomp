/**
 *    Name:        engine/sprites.c
 *    Description: animation and the sprite list: animation steps (frames, flips, moves, offsets, multi-part sprites), part palette cycles, the depth buckets, build_sprite_list and the buffer swap at VBLANK
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

#define SPRITE_BUCKET_COUNT 256u    /* the depths sprites are sorted by */
#define HEIGHT_PIXELS       256u    /* a frame record's height: its low part is the pixels, the rest where its picture is */

/* The height in pixels of a frame record. */
static uint16_t frame_height(const struct sprite_frame_record *record)
{
	return record->height % HEIGHT_PIXELS;
}

/* Every palette_delay frames (palette_timer) the next palette of palette_list (it starts with the
   last index; it wraps) goes into every part of the object's part_list. The objects whose parts are written hold a
   list of their own (hold_part_list). */
void cycle_part_palettes(struct object *object)
{
	const struct sprite_palette_cycle *cycle = NULL;
	struct sprite_part_list *list = NULL;
	const int8_t timer = object->palette_cycle.palette_timer;
	uint16_t palette = 0, count = 0;
	uint8_t index = 0;
	uint32_t i = 0;

	object->palette_cycle.palette_timer = timer - 1;
	if (timer > 1)
		return;
	object->palette_cycle.palette_timer = object->palette_cycle.palette_delay;
	cycle = object->palette_cycle.palette_list;
	index = object->palette_cycle.palette_index + 1;
	if ((int8_t)index > (int8_t)cycle->last_index)
		index = 0u;
	object->palette_cycle.palette_index = index;
	palette = cycle->palettes[index];
	list = part_list_of(object);
	count = list->count;
	for (i = 0; i < count; i++)
		list->parts[i].palette = palette;
}

/* Counts animation_timer down; when it runs out it is reloaded from animation_speed. */
static bool animation_timer_ran_out(struct object *object)
{
	const int8_t timer = object->animation_timer;

	object->animation_timer = timer - 1;
	if (timer > 1)
		return false;
	object->animation_timer = object->animation_speed;
	return true;
}

/* Moves animation_frame on (back with backwards) through an animation whose last step is last_frame,
   wrapping round. progress says whether it went round (wrapped) and whether the new step is the last one
   (at_last_step: 0 going back). Returns the new step. */
static uint8_t advance_animation_frame(struct object *object, int8_t last_frame, bool backwards, struct animation_progress *progress)
{
	const int8_t before = object->animation_frame, moved = backwards ? before - 1 : before + 1;
	const int8_t first = backwards ? last_frame : 0, last = backwards ? 0 : last_frame;
	const bool wrapped = backwards ? moved < 0 : moved > last_frame;

	*progress = (struct animation_progress){ .stepped = true, .wrapped = wrapped, .at_last_step = !wrapped && moved == last };
	object->animation_frame = wrapped ? first : moved;
	return object->animation_frame;
}

/* advance_animation_frame for the object's animation, backwards while FLAG_BACKWARD is set. */
static uint8_t next_step(struct object *object, int16_t last_frame, struct animation_progress *progress)
{
	return advance_animation_frame(object, last_frame, (object->flags & FLAG_BACKWARD) != 0u, progress);
}

/* The animation timer (animation_timer, reloaded from animation_speed when it runs out), then
   animate_flagged_step. */
struct animation_progress animate_flagged_steps(struct object *object)
{
	if (!animation_timer_ran_out(object))
		return (struct animation_progress){0};
	return animate_flagged_step(object);
}

/* The next step of an animation whose steps are flips and a frame, always forwards: its flips go into
   sprite_flags and its frame into sprite_frame. */
struct animation_progress animate_flagged_step(struct object *object)
{
	const struct frame_animation *animation = object->animation;
	const struct flagged_step *step = NULL;
	struct animation_progress progress = {0};
	uint8_t frame = 0;

	frame = advance_animation_frame(object, animation->last_frame, false, &progress);
	step = &flagged_steps(animation)[frame];
	object->sprite_flags = (object->sprite_flags & ~SPRITE_FLIPS) | step->flags;
	object->sprite_frame = step->frame;
	return progress;
}

/* Counts animation_timer down; when it runs out it reloads it from animation_speed and moves to the next
   step (animate_step). */
struct animation_progress animate(struct object *object)
{
	if (!animation_timer_ran_out(object))
		return (struct animation_progress){0};
	return animate_step(object);
}

/* The next step (the one before with FLAG_BACKWARD), wrapping round, and sprite_frame = its frame. */
struct animation_progress animate_step(struct object *object)
{
	const struct frame_animation *animation = object->animation;
	struct animation_progress progress = {0};
	const uint8_t frame = next_step(object, animation->last_frame, &progress);

	object->sprite_frame = animation->frames[frame];
	return progress;
}

/* offset, negated when the object is flipped that way (sprite_flags). */
static int16_t flipped(struct object *object, int8_t offset, uint16_t flip)
{
	return (object->sprite_flags & flip) != 0u ? -offset : offset;
}

/* animate with steps of frame, dx, dy: on each new step sprite_frame takes the frame and projected_x and
   projected_y_int move by dx, dy (negated by the flips). True on reaching the last step. */
bool animate_and_move(struct object *object)
{
	const struct frame_animation *animation = NULL;
	const struct animation_step *step = NULL;
	struct animation_progress progress = {0};

	if (!animation_timer_ran_out(object))
		return false;
	animation = object->animation;
	step = &moving_steps(animation)[next_step(object, animation->last_frame, &progress)];
	object->sprite_frame = step->frame;
	object->projected_x += flipped(object, step->dx, SPRITE_FLIP_X);
	object->projected_y_int += flipped(object, step->dy, SPRITE_FLIP_Y);
	return progress.at_last_step;
}

/* The same steps of frame, dx, dy, but placing the object at anchor_x, anchor_y plus dx, dy
   (set_step_around_anchor). True on reaching the last step. */
bool animate_around_anchor(struct object *object)
{
	const struct frame_animation *animation = NULL;
	uint8_t frame = 0;
	struct animation_progress progress = {0};

	if (!animation_timer_ran_out(object))
		return false;
	animation = object->animation;
	frame = next_step(object, animation->last_frame, &progress);
	set_step_around_anchor(object, frame, moving_steps(animation));
	return progress.at_last_step;
}

/* Puts the object on step frame of the steps at steps (a frame, dx, dy): sprite_frame = the
   step's frame, projected_x = anchor_x + dx, projected_y_int = anchor_y + dy, dx and dy negated by the
   flips. */
void set_step_around_anchor(struct object *object, uint32_t frame, const struct animation_step *steps)
{
	const struct animation_step *step = &steps[frame];

	object->sprite_frame = step->frame;
	object->projected_x = flipped(object, step->dx, SPRITE_FLIP_X) + object->anchor_x;
	object->projected_y_int = flipped(object, step->dy, SPRITE_FLIP_Y) + object->anchor_y;
}

/* Adds an animation step's dx, dy to screen_x and screen_y, negated by the x and y flips. */
static void add_step_screen_offset(struct object *object, const struct animation_step *step)
{
	object->screen_x += flipped(object, step->dx, SPRITE_FLIP_X);
	object->screen_y += flipped(object, step->dy, SPRITE_FLIP_Y);
}

/* animate with steps of frame, dx, dy whose dx, dy are added to screen_x and screen_y
   (add_step_screen_offset); between steps the current step's offset is added again
   (apply_step_screen_offset). True on reaching the last step. */
bool animate_with_screen_offset(struct object *object)
{
	const struct frame_animation *animation = NULL;
	const struct animation_step *step = NULL;
	struct animation_progress progress = {0};

	if (!animation_timer_ran_out(object))
	{
		apply_step_screen_offset(object);
		return false;
	}
	animation = object->animation;
	step = &moving_steps(animation)[next_step(object, animation->last_frame, &progress)];
	object->sprite_frame = step->frame;
	add_step_screen_offset(object, step);
	return progress.at_last_step;
}

/* Adds the current animation step's dx, dy to screen_x and screen_y again, without moving on
   (animate_with_screen_offset between steps). */
void apply_step_screen_offset(struct object *object)
{
	const struct frame_animation *animation = object->animation;

	add_step_screen_offset(object, &moving_steps(animation)[object->animation_frame]);
}

/* The animation timer of a sprite whose steps are part lists: when animation_timer runs out it reloads
   from animation_speed and animate_part_list_step moves on. */
void animate_part_list(struct object *object)
{
	if (animation_timer_ran_out(object))
		animate_part_list_step(object);
}

/* animate_step for multi-part sprites: animation_frame moves on (backwards with FLAG_BACKWARD,
   wrapping) and part_list = the next part list. */
void animate_part_list_step(struct object *object)
{
	const struct part_list_animation *animation = object->part_animation;
	struct animation_progress progress = {0};
	const uint8_t frame = next_step(object, animation->last_frame, &progress);

	object->part_list = animation->steps[frame].list;
}

/* animate for a multi-part sprite: on each new step (backwards with FLAG_BACKWARD, wrapping) the step's
   frame is written into every part of part_list. True on reaching the last step. */
bool animate_all_parts(struct object *object)
{
	const struct frame_animation *animation = NULL;
	struct sprite_part_list *list = NULL;
	uint16_t sprite_frame = 0, count = 0;
	struct animation_progress progress = {0};
	uint32_t i = 0;

	if (!animation_timer_ran_out(object))
		return false;
	animation = object->animation;
	sprite_frame = animation->frames[next_step(object, animation->last_frame, &progress)];
	list = part_list_of(object);
	count = list->count;
	for (i = 0; i < count; i++)
		list->parts[i].frame = sprite_frame;
	return progress.at_last_step;
}

/* The three set-ups: the hook, how many frames each wait takes, then init_sprite_hardware. */
static void set_up_sprites(handler_function vblank_hook, uint8_t frames_per_wait)
{
	game->vblank_hook = vblank_hook;
	game->frames_to_wait = frames_per_wait;
	game->frames_per_wait = frames_per_wait;
	init_sprite_hardware();
}

/* Unused: init_sprites with vblank_hook = cancel_sprite_buffer_swap: the VBLANK only clears
   sprite_list_ready, so the sprite buffers never swap. */
void init_sprites_without_swaps(void)
{
	set_up_sprites(cancel_sprite_buffer_swap, 0u);
}

/* Unused: init_sprites with vblank_hook = swap_sprite_buffers_now, a swap at every VBLANK whether the
   list is ready or not, and one frame a wait. */
void init_sprites_swapping_every_frame(void)
{
	set_up_sprites(swap_sprite_buffers_now, 1u);
}

/* Sets the sprites up: the lists swap at the VBLANK after each one is ready. */
void init_sprites(void)
{
	set_up_sprites(swap_sprite_buffers, 0u);
}

/* The end of init_sprites: the sprites flipped as setting_monitor_flip says, their settings from
   sprite_control_init, the lists' first two entries from sprite_list_header, sprite_back_buffer and
   sprite_list_start after them, end marks in the buffers, clear_sprite_buckets. */
void init_sprite_hardware(void)
{
	video_sprite_place list_start = {0};
	uint32_t i = 0;

	video_sprites_flip(game->setting_monitor_flip);
	video_sprites_set_up(sprite_control_init);
	list_start = video_program_sprites(sprite_list_header, video_sprite_lists(), 16u);
	game->sprite_buffer_flip = 0u;
	game->sprite_back_buffer = video_sprite_number(list_start);
	game->sprite_list_start = video_sprite_number(list_start);
	video_sprite_list_end(list_start, VIDEO_SPRITE_END);
	for (i = 1; i < 4u; i++)
		video_sprite_list_end(video_sprite_list(list_start, i), VIDEO_SPRITE_END);
	game->sprite_list_end_command = VIDEO_SPRITE_END;
	clear_sprite_buckets();
}

/* An object's sprite as a record gives it: its flags, then a frame and its palette or, for a sprite of several parts,
   its part list. */
void set_sprite_of_record(struct object *object, const struct record_sprite *sprite)
{
	const uint16_t flags = sprite->flags;
	const bool parts = (flags & VIDEO_SPRITE_KIND) == VIDEO_SPRITE_PARTS || (flags & VIDEO_SPRITE_KIND) == VIDEO_SPRITE_PARTS_UNZOOMED;

	object->sprite_flags = flags;
	if (parts)
		object->part_list = sprite->part_list;
	object->sprite_frame = parts ? 0u : sprite->frame;
	object->sprite_palette = parts ? 0u : sprite->palette;
}

/* Empties the 256 depth buckets. */
void clear_sprite_buckets(void)
{
	uint32_t bucket = 0;

	for (bucket = 0u; bucket < SPRITE_BUCKET_COUNT; bucket++)
		game->sprite_buckets[bucket] = NULL;
}

/* The depth of screen line y: y + 16, clamped to 0-254. */
static uint16_t depth_of_line(uint16_t y)
{
	int16_t depth = y + 16;

	if (depth < 0)
		return 0u;
	return depth < 254 ? depth : 254;
}

/* The depth of the floor height floor_z under the object. */
static uint16_t depth_of_floor(struct object *object, int32_t floor_z)
{
	return depth_of_line(point_to_screen(floor_z, object->projected_y));
}

/* Queues the object for drawing at the depth of its screen_y (queue_sprite_at_depth). */
void queue_sprite(struct object *object)
{
	queue_sprite_at_depth(object, object->screen_y);
}

/* Pushes the object (through draw_next) onto depth bucket 255 - clamp(depth + 16, 0, 254):
   the lower on screen, the later it is drawn. Returns the clamped depth. */
uint16_t queue_sprite_at_depth(struct object *object, uint32_t depth)
{
	const uint16_t clamped = depth_of_line(depth);

	queue_sprite_in_bucket(object, BUCKET_BACK - clamped);
	return clamped;
}

/* Pushes the object onto bucket sprite_layer (0-255): the HUD and overlays. */
void queue_sprite_in_layer(struct object *object)
{
	queue_sprite_in_bucket(object, object->sprite_layer);
}

/* Queues the object in bucket 0, drawn last, over everything. */
void queue_sprite_on_top(struct object *object)
{
	queue_sprite_in_bucket(object, BUCKET_FRONT);
}

/* Pushes the object onto depth bucket bucket (255 is drawn first, under everything; 0 last). */
void queue_sprite_in_bucket(struct object *object, uint32_t bucket)
{
	object->draw_next = game->sprite_buckets[bucket % SPRITE_BUCKET_COUNT];
	game->sprite_buckets[bucket % SPRITE_BUCKET_COUNT] = object;
}

/* Queues the object at the depth of the floor under it, for objects in the air; returns the
   clamped depth. */
uint16_t queue_sprite_at_floor(struct object *object)
{
	uint16_t depth = depth_of_floor(object, object->floor_z);

	queue_sprite_in_bucket(object, BUCKET_BACK - depth);
	return depth;
}

/* queue_sprite_at_floor with previous_floor_z. */
uint16_t queue_sprite_at_previous_floor(struct object *object)
{
	uint16_t depth = depth_of_floor(object, object->previous_floor_z);

	queue_sprite_in_bucket(object, BUCKET_BACK - depth);
	return depth;
}

/* Queues the object at the depth of screen_y - sprite_offset_y, its base before the sprite
   offset. */
uint16_t queue_sprite_at_base(struct object *object)
{
	uint16_t depth = depth_of_line(object->screen_y - object->sprite_offset_y);

	queue_sprite_in_bucket(object, BUCKET_BACK - depth);
	return depth;
}

/* The bucket queue_sprite_at_depth would use for depth: 255 - clamp(depth + 16, 0, 254). Nothing is
   queued. */
uint16_t depth_to_bucket(int16_t depth)
{
	return BUCKET_BACK - depth_of_line(depth);
}

/* Unused: queue_sprite_at_depth with bucket_offset added to the bucket (modulo 256): that many buckets
   further back. */
void queue_sprite_at_depth_offset(struct object *object, int16_t depth, uint8_t bucket_offset)
{
	queue_sprite_in_bucket(object, BUCKET_BACK - depth_of_line(depth) + bucket_offset);
}

/* Unused: the depth and the bucket queue_sprite_at_previous_floor would use. Nothing is queued. */
void get_previous_floor_bucket(struct object *object, uint32_t *floor_depth, uint32_t *bucket)
{
	const uint16_t depth = depth_of_floor(object, object->previous_floor_z);

	*bucket = BUCKET_BACK - depth;
	*floor_depth = depth;
}

/* The VBLANK hook init_sprites sets: once sprite_list_ready (which it clears), the finished list is
   shown and the other buffer is filled next. */
void swap_sprite_buffers(void)
{
	if (!game->sprite_list_ready)
		return;
	game->sprite_list_ready = false;
	game->sprite_buffer_flip += 2u;
	swap_sprite_buffers_now();
}

/* sprite_buffer_flip + 2, then the list drawn in and the one shown (video_sprite_list_show)
   from that step's sprite_buffer_swaps. As the hook of
   init_sprites_swapping_every_frame it goes through all four records, else through every other one. */
void swap_sprite_buffers_now(void)
{
	const struct sprite_buffer_swap *swap = NULL;

	game->sprite_buffer_flip += 2u;
	swap = &sprite_buffer_swaps[(game->sprite_buffer_flip >> 1) & 3u];
	game->sprite_back_buffer = video_sprite_number(video_sprite_named(swap->back_buffer_offset));
	video_sprite_list_show(swap->list_jump);
}

/* Unused: sprite_list_ready = 0, so swap_sprite_buffers skips the next swap. init_sprites_without_swaps
   makes it the vblank_hook, and then the buffers never swap. */
void cancel_sprite_buffer_swap(void)
{
	game->sprite_list_ready = false;
}

/* Unused: sized_pixels (where a sized frame's picture starts) = the frame record's address plus row times
   its width >> 2 (the width halved first unless the frame has 8 bits a pixel): the frame from row
   row down. */
void load_sized_frame_address_at_row(struct object *object, uint16_t row)
{
	const struct sprite_frame_record *record = sprite_frame_record_by_tile(object->sprite_frame);
	const uint16_t row_bytes = (object->sprite_flags & SPRITE_8_BITS) != 0u ? record->width : record->width >> 1;

	object->sized_pixels = (row_bytes >> 2) * row + record->address;
}

/* Unused: sized_pixels = where the frame's record says its picture starts, which sized frames are
   drawn from. */
void load_sized_frame_address(struct object *object)
{
	object->sized_pixels = sprite_frame_record_by_tile(object->sprite_frame)->address;
}

/* Unused: sprite_width and sprite_height = the width and height of the frame's record (the one of
   sprite_frame), the size sized frames are drawn at. */
void load_frame_size(struct object *object)
{
	const struct sprite_frame_record *record = sprite_frame_record_by_tile(object->sprite_frame);

	object->sprite_width = record->width;
	object->sprite_height = frame_height(record);
}

/* A size in pixels at scale (SCALE_FULL: its own), rounded. */
static uint16_t zoomed(uint16_t size, uint32_t scale)
{
	return (size * scale + SCALE_FULL / 2) / SCALE_FULL;
}

/* The height word of a sprite showing the frame of record drawn this high: the record's high byte, the
   pixels' address bits, over it. */
static uint16_t height_word(const struct sprite_frame_record *record, uint16_t drawn)
{
	return (record->height - frame_height(record)) | drawn;
}

/* The entry of a sprite of the object showing the frame of record. */
static void add_object_sprite(struct object *object, video_sprite_place *entry, const struct sprite_frame_record *record, uint16_t flags, uint16_t height, uint16_t width, uint16_t pixels)
{
	struct video_sprite sprite = {0};

	sprite.flags = flags;
	sprite.source_width = record->width;
	sprite.source_height = frame_height(record);
	sprite.height = height;
	sprite.width = width;
	sprite.bank = record->bank_bits;
	sprite.y = object->screen_y;
	sprite.x = object->screen_x;
	sprite.pixels = pixels;
	sprite.palette = object->sprite_palette;
	video_sprite_add(entry, &sprite);
}

/* One entry for each part of the object's part list, at scale, around its screen point. False,
   with nothing drawn, for a list of over 16 parts. */
static bool add_part_sprites(struct object *object, video_sprite_place *entry, uint32_t scale)
{
	const struct sprite_part_list *list = part_list_of(object);
	const struct sprite_part *part = list->parts;
	struct video_sprite sprite = {0};
	const uint16_t sprite_flags = object->sprite_flags;
	const int16_t screen_x = object->screen_x, screen_y = object->screen_y;
	const int32_t zoom = scale;
	const int32_t scale_x = (sprite_flags & SPRITE_FLIP_X) != 0u ? -zoom : zoom;
	const int32_t scale_y = (sprite_flags & SPRITE_FLIP_Y) != 0u ? -zoom : zoom;
	uint32_t parts_left = list->count;

	if (parts_left > 16u)
		return false;
	do
	{
		const struct sprite_frame_record *record = sprite_frame_record_by_tile(part->frame);

		sprite.flags = part->flags ^ (sprite_flags & VIDEO_SPRITE_PART_FLAGS);
		sprite.source_width = record->width;
		sprite.source_height = frame_height(record);
		sprite.height = height_word(record, zoomed(frame_height(record), scale));
		sprite.width = zoomed(record->width, scale);
		sprite.bank = record->bank_bits;
		sprite.y = ((part->dy * scale_y) >> 8) + screen_y;
		sprite.x = ((part->dx * scale_x) >> 8) + screen_x;
		sprite.pixels = record->address;
		sprite.palette = part->palette;
		video_sprite_add(entry, &sprite);
		part++;
	} while (--parts_left != 0u);
	return true;
}

/* Makes clip a clip entry of the whole screen, as an object the sprite queues take. */
void set_clip_entry(struct object *clip)
{
	clip->sprite_flags = VIDEO_SPRITE_CLIP_INSIDE;
	clip->clip_bottom = SCREEN_HEIGHT;
	clip->clip_left = 0u;
	clip->clip_right = SCREEN_WIDTH;
	clip->sprite_layer = 0u;
	clip->screen_y = 0;
	clip->screen_x = 0;
	clip->hitbox_size_x = 0u;
}

/* Sets up a clip entry as the child of 'above', and returns it. */
struct object *add_clip_entry(struct object *above)
{
	struct object *clip = object_or_held(allocate_piece(), above);

	set_clip_entry(clip);
	clip->parent = above;
	above->child = clip;
	return clip;
}

/* A clip entry from the object's own members. */
static void add_object_clip(struct object *object, video_sprite_place *entry)
{
	struct video_sprite_clip clip = {0};

	clip.control_top = object->sprite_flags;
	clip.bottom = object->clip_bottom;
	clip.left = object->clip_left;
	clip.right = object->clip_right;
	clip.outside_top = object->sprite_layer;
	clip.outside_bottom = object->screen_y;
	clip.outside_left = object->screen_x;
	clip.outside_right = object->hitbox_size_x;
	video_sprite_add_clip(entry, &clip);
}

/* The object's entries, by the sprite kind of its sprite_flags: a scaled or unscaled frame, a
   clip, a jump, a sized frame, or one per part. False for a part list too long to draw. */
static bool add_object(struct object *object, video_sprite_place *entry)
{
	const struct sprite_frame_record *record = NULL;
	const uint16_t sprite_flags = object->sprite_flags;
	uint32_t scale = SCALE_FULL;

	switch (sprite_flags & VIDEO_SPRITE_KIND)
	{
	case VIDEO_SPRITE_DRAWN:
		record = sprite_frame_record_by_tile(object->sprite_frame);
		scale = (uint16_t)object->sprite_scale;    /* cut: a size has no sign here; the member has one for the shrinking sprites */
		add_object_sprite(object, entry, record, sprite_flags, height_word(record, zoomed(frame_height(record), scale)), zoomed(record->width, scale), record->address);
		break;
	case VIDEO_SPRITE_UNZOOMED:
		record = sprite_frame_record_by_tile(object->sprite_frame);
		add_object_sprite(object, entry, record, sprite_flags & VIDEO_SPRITE_PLAIN_FLAGS, height_word(record, frame_height(record)), record->width, record->address);
		break;
	case VIDEO_SPRITE_CLIP:
	case VIDEO_SPRITE_CLIP_INSIDE:
		add_object_clip(object, entry);
		break;
	case VIDEO_SPRITE_ORIGIN:
		video_sprite_add_origin(entry, object->screen_x, object->screen_y);
		break;
	case VIDEO_SPRITE_SIZED:
		record = sprite_frame_record_by_tile(object->sprite_frame);
		add_object_sprite(object, entry, record, sprite_flags & VIDEO_SPRITE_PLAIN_FLAGS, height_word(record, object->sprite_height), object->sprite_width, object->sized_pixels);
		break;
	case VIDEO_SPRITE_PARTS:
		scale = (uint16_t)object->sprite_scale;    /* cut: a size has no sign here; the member has one for the shrinking sprites */
		/* fall through: zoomed */
	case VIDEO_SPRITE_PARTS_UNZOOMED:
		return add_part_sprites(object, entry, scale);
	}
	return true;
}

/* Writes the sprite list from sprite_list_start, emptying the depth buckets from 255 (drawn first) to
   0: each object's entries (add_object; over 16 parts: impossible_state_trap). Returns the place
   after the last entry. */
video_sprite_place build_sprite_list(void)
{
	video_sprite_place sprite_entry = video_sprite_place_of(game->sprite_list_start);
	struct object *object = NULL;
	uint32_t bucket = 256u;

	while (bucket-- != 0u)
	{
		for (object = game->sprite_buckets[bucket]; object != NULL; object = object->draw_next)
		{
			if (!add_object(object, &sprite_entry))
			{
				impossible_state_trap();
				return sprite_entry;
			}
		}
		game->sprite_buckets[bucket] = NULL;
	}
	return sprite_entry;
}
