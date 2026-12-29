/**
 *    Name:        scenes/title.c
 *    Description: the title screen: the SEGA logo, the emblem, the land, the craft, Sonic's loop, the clouds and the sky
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

#define SONIC_LEAP_STEPS   4     /* of title_sonic_step: up to here he comes up fast, 2 frames a step */
#define SONIC_FINGER_STEP  19    /* he holds it for a second, and Ray and Mighty start */
#define SONIC_LOOP_STEP    20    /* the rise ends and the loop starts */

#define LOOP_END           0xFF       /* ends Sonic's loop, which starts again */

#define CRAFT_Y            112  /* the height the small craft flies at, with its smoke */

/* the two tile pages a word of a layer's map names */
#define PAGE_PAIR(first, second)  ((first) | (second) << 8)

/* the SEGA logo's screen: the bitmap's pages, and two pixels of its backing's colour (142) */
#define BITMAP_PAGES          112
#define SEGA_LOGO_BACKING     0x8E8E

/* the waving sky: its two line tables by their pages, the rows that wave, and how far a row's and the far
   layer's scroll go before they wrap */
#define SKY_SCROLL_PAGE       2
#define SKY_SUMS_PAGE         8
#define SKY_FIRST_LINE        128
#define SKY_ROWS              128
#define SKY_ROW_WRAP          FIXED(512)
#define SKY_LAYER_WRAP        FIXED(1024)
#define SKY_CYCLE_PALETTE     1147    /* the palette whose colours the sky cycles */

/* a cloud of the sheet, by its number */
#define CLOUD_PICTURE(number)  (PICTURE_TITLE_CLOUDS + (number) * PICTURE_STEP)
#define CLOUD_SCALE_MAX        (SCALE_FULL * 5 / 4)    /* a cloud stops growing here */
#define CLOUD_SCALE_JUMP       288                     /* the second group goes to the largest past this */

/* the colours of what the title draws */
#define PALETTE_EMBLEM_SONIC  0x100u
#define PALETTE_MIGHTY        0x840u
#define PALETTE_RAY           0x830u
#define PALETTE_LAND          0xD70u
#define PALETTE_FLYING_CRAFT  0xEB0u
#define PALETTE_CLOUDS        0xD80u
#define PALETTE_SEGA_LOGO     0x420u

/* sega_logo_step: what the SEGA logo is doing; the title is built once it is done. */
enum logo_phase
{
	SEGA_LOGO_SET_UP,
	SEGA_LOGO_FADE_IN,
	SEGA_LOGO_ZOOM,
	SEGA_LOGO_ANIMATE,
	SEGA_LOGO_HOLD,
	SEGA_LOGO_FADE_OUT,
	SEGA_LOGO_WAIT,
	SEGA_LOGO_DONE
};

/* the pieces title_emblem_animate keeps */
enum emblem_piece
{
	EMBLEM_TOP_LEFT,
	EMBLEM_TOP_RIGHT,
	EMBLEM_BOTTOM_LEFT,
	EMBLEM_BOTTOM_RIGHT,
	EMBLEM_SONIC,
	EMBLEM_MIGHTY,
	EMBLEM_RAY,
	EMBLEM_PIECES
};

/* Makes the title: its variables, tile_bank_1_palette_list, title_sky_script and
   title_waving_background_script, front and far layers' scroll and pages, and the objects title_land_slide,
   title_emblem_animate, timed_spawner_run and title_sky_wave. */
static void build_title_scene(void)
{
	struct object *object = NULL;

	video_display_off();
	game->display_off_frames = 3;
	set_colour_offsets(0);
	game->title_sonic_step = 0;
	game->title_step_timer = 0;
	game->title_timer = 0;
	game->title_done = 0;
	game->title_ray_mighty_started = 0;
	game->title_ray_mighty_frame = 0;
	game->title_ray_mighty_delay = 3;
	game->title_ray_mighty_wait = 40;
	clear_sprite_buckets();
	video_planes_hide(VIDEO_PLANE_0 | VIDEO_PLANE_1 | VIDEO_PLANE_2 | VIDEO_PLANE_3 | VIDEO_PLANE_BITMAP);
	game->mixer_blend = 0;
	video_mode_clear(VIDEO_MODE_TILE_BANK);
	video_mode_set(VIDEO_MODE_TILE_BANK);
	game->vblank_copies_pending = 0;
	game->vblank_copy_count = 0;
	load_palette_list(tile_bank_1_palette_list);
	run_layer_script(title_sky_script);
	run_layer_script(title_waving_background_script);
	game->front_layer_scroll_x_int = 0;
	game->front_layer_scroll_y_int = -24;
	game->far_layer_scroll_x_int = 0;
	game->far_layer_scroll_y_int = -32;
	game->front_layer_pages[0] = 0;
	game->front_layer_pages[1] = 0;
	game->far_layer_pages[0] = PAGE_PAIR(5, 5);
	game->far_layer_pages[1] = PAGE_PAIR(5, 5);
	first_object = game->first_object;
	last_object = game->last_object;
	object = allocate_object_or_start_list();
	object->handler = title_land_slide;
	object->scene_started = 0;
	object = object_or_held(allocate_object(), object);
	object->handler = title_emblem_animate;
	object->scene_started = 0;
	object = object_or_held(allocate_object(), object);
	object->handler = timed_spawner_run;
	object->scene_started = 0;
	object = object_or_held(allocate_object(), object);
	object->handler = title_sky_wave;
	object->scene_started = 0;
	game->title_scene_built = 1;
	video_backdrop_table(0);
	video_planes_show(VIDEO_PLANE_0 | VIDEO_PLANE_1 | VIDEO_PLANE_2 | VIDEO_PLANE_3 | VIDEO_PLANE_BITMAP | VIDEO_OUTSIDE_PLANE_2 | VIDEO_OUTSIDE_PLANE_3 | VIDEO_OUTSIDE_BITMAP | VIDEO_WINDOWS_PLANE_0 | VIDEO_WINDOWS_PLANE_1 | VIDEO_WINDOWS_PLANE_2 | VIDEO_WINDOWS_PLANE_3 | VIDEO_WINDOWS_BITMAP);
	video_planes_hide(VIDEO_PLANE_0 | VIDEO_PLANE_1 | VIDEO_PLANE_BITMAP);
}

/* Every frame of the title: the SEGA logo, and once it is done the title is built. */
void run_title_screen(void)
{
	run_sega_logo();
	if (game->sega_logo_step == SEGA_LOGO_DONE && game->title_scene_built == 0)
		build_title_scene();
}

/* Draws one of the emblem's four quarters, an 8-bit picture, at x, y in layer. */
static void queue_emblem_quarter(struct object *quarter, uint16_t layer, int16_t x, int16_t y, uint16_t frame)
{
	quarter->sprite_layer = layer;
	quarter->screen_x = x;
	quarter->screen_y = y;
	quarter->sprite_frame = frame;
	quarter->sprite_palette = 0;
	quarter->sprite_flags = SPRITE_8_BITS;
	quarter->sprite_scale = SCALE_FULL;
	queue_sprite_in_layer(quarter);
}

/* Draws Ray or Mighty popping up beside the emblem. */
static void queue_popping_up(struct object *character, uint16_t frame, uint16_t palette, int16_t x)
{
	character->sprite_frame = frame;
	character->sprite_palette = palette;
	character->sprite_layer = 2;
	character->screen_y = 129;
	character->screen_x = x;
	character->sprite_flags = SPRITE_ANCHOR_FEET | SPRITE_OPAQUE;
	character->sprite_scale = SCALE_FULL;
	queue_sprite_in_layer(character);
}

/* Draws Sonic in the middle of the emblem, frame of his rise or loop, at height y. */
static void queue_emblem_sonic(struct object *sonic, uint16_t frame, int16_t y)
{
	sonic->screen_y = y;
	sonic->sprite_palette = PALETTE_EMBLEM_SONIC;
	sonic->sprite_frame = frame * PICTURE_STEP + PICTURE_TITLE_SONIC_RISE;
	sonic->sprite_layer = 0;
	sonic->screen_x = 161;
	sonic->sprite_flags = SPRITE_OPAQUE;
	sonic->sprite_scale = SCALE_FULL;
	queue_sprite_in_layer(sonic);
}

/* Ray and Mighty, once title_ray_mighty_started and title_ray_mighty_wait frames later. */
static void run_ray_and_mighty(void)
{
	if (game->title_ray_mighty_started == 0)
		return;
	if (game->title_ray_mighty_wait != 0)
	{
		game->title_ray_mighty_wait--;
		return;
	}
	game->title_ray_mighty_delay--;
	if (game->title_ray_mighty_delay == 0)
	{
		game->title_ray_mighty_delay = 2;
		game->title_ray_mighty_frame++;
		if (title_mighty_frames[game->title_ray_mighty_frame] == LIST_END)
			game->title_ray_mighty_frame--;
	}
	queue_popping_up(current_object->title_pieces.pieces[EMBLEM_MIGHTY], title_mighty_frames[game->title_ray_mighty_frame], PALETTE_MIGHTY, 218);
	queue_popping_up(current_object->title_pieces.pieces[EMBLEM_RAY], title_ray_frames[game->title_ray_mighty_frame], PALETTE_RAY, 102);
}

/* Moves Sonic on a step when title_step_timer has counted up to 0, and sets how long the next one lasts. */
static void step_emblem_sonic(void)
{
	if (game->title_step_timer < 0)
		return;
	game->title_sonic_step++;
	if (game->title_sonic_step <= SONIC_LEAP_STEPS)
		game->title_step_timer = -2;
	else if (game->title_sonic_step >= SONIC_LOOP_STEP)
		game->title_step_timer = -3;
	else if (game->title_sonic_step >= SONIC_FINGER_STEP)
	{
		game->title_step_timer = -60;
		game->title_ray_mighty_started = 1;
	}
	else
		game->title_step_timer = -4;
}

/* The title's emblem in four quarters, Sonic rising out of it and then looping, and from the step where he
   holds up a finger Ray and Mighty popping up. When title_timer reaches 600 the title is done: its pieces are freed and it goes. */
void title_emblem_animate(void)
{
	uint16_t sonic_frame = 0;
	int16_t sonic_y = 0;
	const uint8_t *loop_frames = NULL;
	struct object *piece = NULL, *sonic = NULL;
	int i;

	if (current_object->scene_started == 0)
	{
		for (i = 0; i < EMBLEM_PIECES; i++)
		{
			piece = object_or_held(allocate_piece(), piece);
			current_object->title_pieces.pieces[i] = piece;
		}
		current_object->scene_started = 1;
	}
	queue_emblem_quarter(current_object->title_pieces.pieces[EMBLEM_TOP_LEFT], 5, 90, 114, PICTURE_TITLE_EMBLEM_HALVES);
	queue_emblem_quarter(current_object->title_pieces.pieces[EMBLEM_TOP_RIGHT], 5, 230, 114, PICTURE_TITLE_EMBLEM_HALVES_1);
	queue_emblem_quarter(current_object->title_pieces.pieces[EMBLEM_BOTTOM_LEFT], 0, 99, 152, PICTURE_TITLE_EMBLEM_BANNER_HALVES);
	queue_emblem_quarter(current_object->title_pieces.pieces[EMBLEM_BOTTOM_RIGHT], 0, 219, 152, PICTURE_TITLE_EMBLEM_BANNER_HALVES_1);
	sonic = current_object->title_pieces.pieces[EMBLEM_SONIC];
	if (game->title_sonic_step < SONIC_LOOP_STEP)
	{
		sonic_y = 112 - title_sonic_rise_heights[game->title_sonic_step];
		sonic_frame = game->title_sonic_step;
	}
	else
	{
		loop_frames = title_sonic_loop_frames;
		while (loop_frames[game->title_sonic_step - SONIC_LOOP_STEP] == LOOP_END)
			game->title_sonic_step = SONIC_LOOP_STEP;
		sonic_y = 70;
		sonic_frame = loop_frames[game->title_sonic_step - SONIC_LOOP_STEP] - 1;
	}
	game->title_timer++;
	if (game->title_timer < 600)
	{
		queue_emblem_sonic(sonic, sonic_frame, sonic_y);
		game->title_step_timer++;
		run_ray_and_mighty();
		step_emblem_sonic();
		return;
	}
	game->title_done = 1;
	for (i = 0; i < EMBLEM_PIECES; i++)
		free_piece(current_object->title_pieces.pieces[i]);
	delete_current_object();
}

/* The strip of land with green hills (layer 7) at y 122, sliding left from x 400 half a pixel a frame until
   title_done, then removed. */
void title_land_slide(void)
{
	if (current_object->scene_started == 0)
	{
		current_object->sprite_frame = PICTURE_TITLE_LAND;
		current_object->sprite_palette = PALETTE_LAND;
		current_object->sprite_scale = SCALE_FULL;
		current_object->sprite_flags = 0;
		current_object->sprite_layer = 7;
		current_object->screen_y = 122;
		current_object->screen_x = 160;
		current_object->title_scroll.x = FIXED(400);
		current_object->scene_started = 1;
		current_object->step = 0;
	}
	if (game->title_done != 0)
	{
		delete_current_object();
		return;
	}
	current_object->title_scroll.x -= FIXED(1) / 2;
	current_object->screen_x = current_object->title_scroll.x >> 16;
	queue_sprite_in_layer(current_object);
}

/* Spawns the title's timed objects: counts frames in timer and, for each timed_spawns entry whose frame
   has passed, starts an object with the entry's handler. Removed at the list's
   end (time -1) or once title_done. */
void timed_spawner_run(void)
{
	handler_function handler = NULL;
	struct object *object = NULL;
	const struct timed_spawn *spawns = timed_spawns;
	const struct timed_spawn *spawn = NULL;

	if (current_object->scene_started == 0)
	{
		current_object->scene_started = 1;
		current_object->timed_spawner.list_index = 0;
		current_object->timer = 0;
	}
	for (;;)
	{
		spawn = &spawns[current_object->timed_spawner.list_index];
		if (spawn->time == -1 || game->title_done != 0)
		{
			delete_current_object();
			return;
		}
		if (current_object->timer <= spawn->time)
			break;
		handler = timed_spawns_handlers[current_object->timed_spawner.list_index];
		current_object->timed_spawner.list_index++;
		object = object_or_held(allocate_object(), object);
		object->handler = handler;
		object->scene_started = 0;
	}
	current_object->timer++;
}

/* A small craft (layer 7) flying left from x 340 at y 112, one pixel a
   frame; every 11 frames it leaves a title_smoke_puff_animate puff 4 pixels behind it. Removed once
   title_done. */
void title_flying_craft_move(void)
{
	struct object *puff = NULL;

	if (current_object->scene_started == 0)
	{
		current_object->scene_started = 1;
		current_object->sprite_frame = PICTURE_TITLE_FLYING_CRAFT_CRAFT;
		current_object->screen_x = 340;
		current_object->screen_y = CRAFT_Y;
		current_object->sprite_layer = 7;
		current_object->sprite_scale = SCALE_FULL;
		current_object->sprite_flags = 0;
		current_object->sprite_palette = PALETTE_FLYING_CRAFT;
		current_object->timer = 0;
	}
	if (game->title_done != 0)
	{
		delete_current_object();
		return;
	}
	current_object->screen_x--;
	queue_sprite_in_layer(current_object);
	current_object->timer++;
	if (current_object->timer > 10)
	{
		current_object->timer = 0;
		puff = allocate_object();
		puff->handler = title_smoke_puff_animate;
		puff->screen_x = current_object->screen_x + 4;
		puff->scene_started = 0;
	}
}

/* A puff of the craft's smoke (layer 7, y 112): the next frame every 3 frames; removed at the last one or
   once title_done. */
void title_smoke_puff_animate(void)
{
	const uint16_t *puff_frames = title_smoke_puff_frames;
	uint16_t frame = 0;

	if (current_object->scene_started == 0)
	{
		current_object->scene_started = 1;
		current_object->sprite_frame = PICTURE_TITLE_FLYING_CRAFT_SMOKE_PUFF;
		current_object->screen_y = CRAFT_Y;
		current_object->sprite_layer = 7;
		current_object->sprite_scale = SCALE_FULL;
		current_object->sprite_flags = 0;
		current_object->sprite_palette = PALETTE_FLYING_CRAFT;
		current_object->timer = 0;
		current_object->title.frame_index = 0;
	}
	if (game->title_done != 0)
	{
		delete_current_object();
		return;
	}
	current_object->timer++;
	if (current_object->timer >= 3)
	{
		current_object->timer = 0;
		frame = puff_frames[current_object->title.frame_index];
		current_object->title.frame_index++;
		current_object->sprite_frame = frame;
		if (frame == LIST_END)
		{
			delete_current_object();
			return;
		}
	}
	queue_sprite_in_layer(current_object);
}

/* Unused: sets up puff as a smoke puff like title_smoke_puff_animate's, but at y 122: layer 7, full size,
   not flipped, the craft's colours. */
void init_title_puff_sprite(struct object *puff)
{
	puff->screen_y = 122;
	puff->sprite_layer = 7;
	puff->sprite_scale = SCALE_FULL;
	puff->sprite_flags = 0;
	puff->sprite_palette = PALETTE_FLYING_CRAFT;
}

/* one cloud of a group: where it starts, its zoom and its picture */
struct title_cloud
{
	int16_t x, y;
	int16_t zoom;
	uint16_t sprite_frame;
};

/* A group is the object itself and up to TITLE_CLOUD_PIECES pieces it keeps. */
#define TITLE_CLOUD_PIECES 11

/* Places a cloud of the title. */
static void set_title_cloud(struct object *cloud, const struct title_cloud *look)
{
	cloud->screen_x = look->x;
	cloud->screen_y = look->y;
	cloud->sprite_scale = look->zoom;
	cloud->sprite_frame = look->sprite_frame;
	cloud->sprite_flags = 0;
	cloud->sprite_layer = 8;
	cloud->sprite_palette = PALETTE_CLOUDS;
}

/* The group's first frame: looks[0] on the object itself, the others on the pieces made for it. */
static void make_title_clouds(const struct title_cloud *looks, int count)
{
	struct object *piece = NULL;
	int i;

	current_object->scene_started = 1;
	set_title_cloud(current_object, &looks[0]);
	for (i = 0; i < count; i++)
	{
		piece = object_or_held(allocate_piece(), piece);
		current_object->title_pieces.pieces[i] = piece;
		set_title_cloud(piece, &looks[i + 1]);
	}
	current_object->timer = 0;
}

/* Every frame of a group of clouds, the object and count pieces (freed and drawn in order's order): every
   fourth frame each takes a step of drift, and all are drawn. Once title_done the pieces are freed and the
   object goes. */
static void run_title_clouds(const uint8_t *order, int count, void (*drift)(struct object *))
{
	struct object *clouds[TITLE_CLOUD_PIECES];
	int i;

	for (i = 0; i < count; i++)
		clouds[i] = current_object->title_pieces.pieces[order != NULL ? order[i] : i];
	if (game->title_done != 0)
	{
		for (i = 0; i < count; i++)
			free_piece(clouds[i]);
		delete_current_object();
		return;
	}
	current_object->timer++;
	if (current_object->timer > 3)
	{
		current_object->timer = 0;
		drift(current_object);
		for (i = 0; i < count; i++)
			drift(clouds[i]);
	}
	queue_sprite_in_layer(current_object);
	for (i = 0; i < count; i++)
		queue_sprite_in_layer(clouds[i]);
}

/* Twelve white clouds of several sizes (layer 8), moved by drift_title_cloud. */
void title_clouds_1_drift(void)
{
	static const struct title_cloud looks[12] =
	{
		{ 49, 37, 224, CLOUD_PICTURE(0) }, { 179, 42, 224, CLOUD_PICTURE(3) }, { 179, 42, 224, CLOUD_PICTURE(3) }, { 275, 32, 224, CLOUD_PICTURE(3) },
		{ 58, 90, 176, CLOUD_PICTURE(3) }, { 97, 70, 96, CLOUD_PICTURE(1) }, { 208, 77, 128, CLOUD_PICTURE(1) }, { 142, 99, 64, CLOUD_PICTURE(1) },
		{ 64, 127, 96, CLOUD_PICTURE(1) }, { 125, 122, 64, CLOUD_PICTURE(0) }, { 277, 116, 64, CLOUD_PICTURE(0) }, { 269, 62, 144, CLOUD_PICTURE(3) }
	};
	/* the last piece made is drawn and freed first, then the one before it */
	static const uint8_t order[11] = { 10, 9, 0, 1, 2, 3, 4, 5, 6, 7, 8 };

	if (current_object->scene_started == 0)
		make_title_clouds(looks, 11);
	run_title_clouds(order, 11, drift_title_cloud);
}

/* Seven more clouds (layer 8), moved by drift_title_cloud_jumping. */
void title_clouds_2_drift(void)
{
	static const struct title_cloud looks[7] =
	{
		{ 107, 65, 96, CLOUD_PICTURE(1) }, { 182, 64, 96, CLOUD_PICTURE(1) }, { 252, 54, 208, CLOUD_PICTURE(5) }, { 91, 86, 96, CLOUD_PICTURE(4) },
		{ 230, 81, 64, CLOUD_PICTURE(1) }, { 105, 113, 64, CLOUD_PICTURE(1) }, { 193, 113, 64, CLOUD_PICTURE(0) }
	};

	if (current_object->scene_started == 0)
		make_title_clouds(looks, 6);
	run_title_clouds(NULL, 6, drift_title_cloud_jumping);
}

/* Seven clouds coming in from the right (layer 8), moved by drift_title_cloud. */
void title_clouds_3_drift(void)
{
	static const struct title_cloud looks[7] =
	{
		{ 342, 95, 64, CLOUD_PICTURE(1) }, { 417, 94, 64, CLOUD_PICTURE(1) }, { 487, 84, 160, CLOUD_PICTURE(4) }, { 326, 116, 96, CLOUD_PICTURE(0) },
		{ 465, 111, 64, CLOUD_PICTURE(1) }, { 340, 143, 64, CLOUD_PICTURE(1) }, { 428, 143, 64, CLOUD_PICTURE(0) }
	};

	if (current_object->scene_started == 0)
		make_title_clouds(looks, 6);
	run_title_clouds(NULL, 6, drift_title_cloud);
}

/* Unused: sets up cloud as a title cloud at half size: layer 8, not flipped, the clouds' colours (the
   groups' set-up is the same with other sizes). */
void init_title_cloud_block(struct object *cloud)
{
	cloud->sprite_scale = SCALE_FULL / 2;
	cloud->sprite_layer = 8;
	cloud->sprite_flags = 0;
	cloud->sprite_palette = PALETTE_CLOUDS;
}

/* Moves a cloud up 1 and left 3 and grows it by 2, up to CLOUD_SCALE_MAX. */
void drift_title_cloud(struct object *cloud)
{
	cloud->screen_y--;
	cloud->screen_x -= 3;
	cloud->sprite_scale += 2;
	if (cloud->sprite_scale > CLOUD_SCALE_MAX)
		cloud->sprite_scale = CLOUD_SCALE_MAX;
}

/* drift_title_cloud, but a cloud past CLOUD_SCALE_JUMP goes to the largest at once. */
void drift_title_cloud_jumping(struct object *cloud)
{
	cloud->screen_y--;
	cloud->screen_x -= 3;
	cloud->sprite_scale += 2;
	if (cloud->sprite_scale > CLOUD_SCALE_JUMP)
		cloud->sprite_scale = CLOUD_SCALE_MAX;
}

/* The waving sky: first clears the row scroll table and its sums and turns the front layer's row scroll on
   (video_line_effects); then each frame its 128 rows add a sine_table value to their offsets and scroll
   by them, the far layer moves a quarter pixel and the colours cycle (title_sky_cycle_palettes). Removed once
   title_done. */
void title_sky_wave(void)
{
	uint32_t wave_offset = 0;
	int row;
	video_line_place row_offset = {0}, row_scroll = {0};

	if (current_object->scene_started == 0)
	{
		video_pages_fill(SKY_SCROLL_PAGE, 2, 0);
		video_pages_fill(SKY_SUMS_PAGE, 2, 0);
		video_line_effects(VIDEO_LINES_TABLE(1) | VIDEO_LINES_SCROLL(2));
		current_object->scene_started = 1;
		current_object->title_scroll.x = 0;
	}
	if (game->title_done != 0)
	{
		delete_current_object();
		return;
	}
	row_scroll = video_line_at(SKY_SCROLL_PAGE, SKY_FIRST_LINE);
	row_offset = video_line_at(SKY_SUMS_PAGE, SKY_FIRST_LINE);
	for (row = 0; row < SKY_ROWS; row++)
	{
		/* each row adds 8 times every second sine to its offset */
		wave_offset = (video_line_long_at(row_offset) + (uint16_t)sine_table[row * 2] * 8) & (SKY_ROW_WRAP - 1);    /* cut: a falling sine counts as 65536 more */
		video_line_long_put(row_offset, wave_offset);
		video_line_value(row_scroll, wave_offset >> 16);
		video_line_next(&row_scroll);
		video_line_next_long(&row_offset);
	}
	current_object->title_scroll.x += FIXED(1) / 4;
	current_object->title_scroll.x &= SKY_LAYER_WRAP - 1;
	game->far_layer_scroll_x_int = current_object->title_scroll.x >> 16;
	game->palette_cycle_records[0].delay = 3;
	game->palette_cycle_records[0].frame_count = 16;
	cycle_palette(&game->palette_cycle_records[0], title_sky_cycle_palettes, video_colour_of(SKY_CYCLE_PALETTE, 0), 5);
}

/* One step of the logo's zoom in: the sprite at sega_logo_scale, which grows; at full size the next step. */
static void zoom_sega_logo_in(struct object *logo)
{
	set_sega_logo_sprite(logo);
	logo->sprite_scale = game->sega_logo_scale;
	logo->sprite_frame = PICTURE_TITLE_SEGA_LOGO_SPIN_IN;
	queue_sprite_in_layer(logo);
	game->sega_logo_scale += 24;
	if (game->sega_logo_scale >= SCALE_FULL - 1)
	{
		game->sega_logo_step++;
		game->sega_logo_frame++;
	}
}

/* The logo's first frame: the screen off for 5 frames, the bitmap layer filled with the logo's
   backdrop colour, the colour offsets at 32. */
static void set_up_sega_logo(void)
{
	video_display_off();
	game->display_off_frames = 5;
	init_sprites();
	clear_sprite_buckets();
	clear_bitmap_layer(true);
	game->title_scene_built = 1;
	game->title_done = 0;
	set_bitmap_scroll(0, 1);
	colour_offset_off(SCREEN_TEXT);
	colour_offset_on(SCREEN_BITMAP | SCREEN_SPRITES);
	set_colour_offsets(32);
	video_planes_hide(VIDEO_PLANE_0 | VIDEO_PLANE_1 | VIDEO_PLANE_2 | VIDEO_PLANE_3);
	video_backdrop_table_clear(VIDEO_BACKDROP_BANK(1));
	game->sega_logo_frame = 0;
	game->sega_logo_timer = 0;
	game->sega_logo_scale = 0;
	video_plane_mixing(VIDEO_PLANE_BITMAP, VIDEO_MIXING(1, 2, 0));
	video_mode_set(VIDEO_MODE_BITMAP_8BPP);
	video_pages_fill(0, BITMAP_PAGES, SEGA_LOGO_BACKING);
	game->sega_logo_step++;
}

/* Fades in, a step of the colour offsets every 2 frames, to 63. */
static void fade_sega_logo_in(struct object *logo)
{
	game->sega_logo_timer++;
	if (game->sega_logo_timer < 2)
		return;
	game->sega_logo_timer = 0;
	game->sega_logo_scale &= ~(SCALE_FULL - 1);
	step_colour_offsets(1);
	if (game->color_offset_red >= 63)
	{
		game->sega_logo_timer = 0;
		game->sega_logo_step++;
		zoom_sega_logo_in(logo);
	}
}

/* The logo's animation, a frame every other frame, to the last one. */
static void animate_sega_logo(struct object *logo)
{
	set_sega_logo_sprite(logo);
	queue_sprite_in_layer(logo);
	game->sega_logo_timer++;
	if (game->sega_logo_timer < 2)
		return;
	game->sega_logo_timer = 0;
	game->sega_logo_frame++;
	if (game->sega_logo_frame > 30)
	{
		game->sega_logo_step++;
		game->sega_logo_frame--;
		game->sega_logo_timer = 0;
		game->sega_logo_scale = 0;
		set_colour_offsets(63);
	}
}

/* The SEGA logo, by sega_logo_step: the set-up, a fade in, a zoom in (sega_logo_scale + 24 a frame), its
   animation, 105 frames, a fade out, 60 frames. Its sprite is a piece taken and freed every frame. */
void run_sega_logo(void)
{
	struct object *logo = NULL;

	if (game->sega_logo_step == SEGA_LOGO_DONE)
		return;
	if (game->sega_logo_step == SEGA_LOGO_SET_UP)
		set_up_sega_logo();
	logo = allocate_piece();
	game->screen_sprite_block = logo;
	switch (game->sega_logo_step)
	{
	case SEGA_LOGO_SET_UP:
		game->sega_logo_timer = 0;
		game->sega_logo_step++;
		zoom_sega_logo_in(logo);
		break;
	case SEGA_LOGO_FADE_IN:
		fade_sega_logo_in(logo);
		break;
	case SEGA_LOGO_ZOOM:
		zoom_sega_logo_in(logo);
		break;
	case SEGA_LOGO_ANIMATE:
		animate_sega_logo(logo);
		break;
	case SEGA_LOGO_HOLD:
		set_sega_logo_sprite(logo);
		queue_sprite_in_layer(logo);
		game->sega_logo_timer++;
		if (game->sega_logo_timer >= 105)
			game->sega_logo_step++;
		break;
	case SEGA_LOGO_FADE_OUT:
		set_sega_logo_sprite(logo);
		queue_sprite_in_layer(logo);
		step_colour_offsets(-1);
		if (game->color_offset_red < 33)
		{
			game->sega_logo_step++;
			game->sega_logo_timer = 0;
		}
		break;
	case SEGA_LOGO_WAIT:
		game->sega_logo_timer++;
		if (game->sega_logo_timer >= 60)
		{
			game->sega_logo_step++;
			video_mode_set(VIDEO_MODE_BITMAP_8BPP);
			video_pages_fill(0, BITMAP_PAGES, 0);
			colour_offset_off(SCREEN_BITMAP | SCREEN_SPRITES);
			game->title_scene_built = 0;
		}
		break;
	}
	free_piece(game->screen_sprite_block);
}

/* The SEGA logo's sprite: at 160,112, layer 0, full size, not flipped, the frame of its spin
   by sega_logo_frame. */
void set_sega_logo_sprite(struct object *logo)
{
	logo->screen_x = 160;
	logo->screen_y = 112;
	logo->sprite_palette = PALETTE_SEGA_LOGO;
	logo->sprite_layer = 0;
	logo->sprite_scale = SCALE_FULL;
	logo->sprite_flags = 0;
	logo->sprite_frame = game->sega_logo_frame * PICTURE_STEP + PICTURE_TITLE_SEGA_LOGO_SPIN_IN;
}
