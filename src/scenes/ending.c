/**
 *    Name:        scenes/ending.c
 *    Description: stage 0x11, the ending: the runners, the tower and the explosions, the flash to white, the credits (portraits, name plates, scrolling blocks), Eggman flying away and the three running across
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"


/* the colours of what the ending draws */
#define PALETTE_BIG_EXPLOSION   0x1100u
#define PALETTE_BLAST           0x10B0u
#define PALETTE_BLAST_DEBRIS    0x10C0u
#define PALETTE_HORIZON         0x10F0u
#define PALETTE_DUST_CLOUD      0x10D0u
#define PALETTE_SONIC_FORWARD   0x130u
#define PALETTE_RAY_FORWARD     0x140u
#define PALETTE_MIGHTY_FORWARD  0x150u
#define PALETTE_ROAD            0x12B0u
#define PALETTE_NAME_PLATE      0x1020u
#define PALETTE_STARRING        0x1030u
#define PALETTE_CREDITS         0x1010u
#define PALETTE_EXHAUST_FLAME   0x10E0u
#define PALETTE_EGGMAN_FLYING   0x1250u
#define PALETTE_SMOKE_PUFF      0x1280u
#define PALETTE_CLOSE_UP        0x1230u
#define PALETTE_CLOSE_UP_CRAFT  0x1240u
#define PALETTE_TWINKLE         0x1270u
#define PALETTE_SONIC_ACROSS    0x1220u
#define PALETTE_RAY_ACROSS      0x1210u
#define PALETTE_MIGHTY_ACROSS   0x1200u

/* scene_started of ending_horizon_show */
enum horizon_step
{
	HORIZON_SET_UP,
	HORIZON_SHOWN,
	HORIZON_DUST_STARTED
};

/* a credit part's slot: which of the page's eight places keeps it */
enum credit_slot
{
	CREDIT_SLOT_1 = 0x38,
	CREDIT_SLOT_2 = 0x40,
	CREDIT_SLOT_3 = 0x44,
	CREDIT_SLOT_4 = 0x48,
	CREDIT_SLOT_5 = 0x4C,
	CREDIT_SLOT_6 = 0x50,
	CREDIT_SLOT_7 = 0x54,
	CREDIT_SLOT_8 = 0x58
};

/* step of ending_window_open: the edges of the window that have reached the screen's */
#define WINDOW_LEFT_OPEN    0x1u
#define WINDOW_TOP_OPEN     0x2u
#define WINDOW_RIGHT_OPEN   0x4u
#define WINDOW_BOTTOM_OPEN  0x8u
#define WINDOW_ALL_OPEN     (WINDOW_LEFT_OPEN | WINDOW_TOP_OPEN | WINDOW_RIGHT_OPEN | WINDOW_BOTTOM_OPEN)

/* ending_scene_step */
enum scene_phase
{
	SCENE_SET_UP,
	SCENE_SPAWN,
	SCENE_RUNNING
};

/* the steps of ending_eggman_fly_away once the machine is small */
enum leaving_phase
{
	TWINKLE_START,
	TWINKLE_GROW,
	TWINKLE_SHRINK,
	TWINKLE_FREE,
	CIRCLE_SET_UP,
	CIRCLE_OPEN,
	CIRCLE_DONE,
	TWINKLE_START_2
};

#define PUFFS            8      /* of the smoke behind Eggman's machine */
#define HALF_SCREEN      (SCREEN_HEIGHT / 2)    /* lines */
#define BLAST_PICTURE_FRAMES 6  /* frames each picture of a blast or of the big explosion stays */
#define PORTRAIT_X       232    /* of the credits' portrait, its backdrop and the name plate under it */
#define PORTRAIT_Y       76     /* of the portrait and its backdrop */
#define SECOND_OFFSET_WHITE 31  /* the second colour offsets at their highest */

/* the two tile pages a word of a layer's map names */
#define PAGE_PAIR(first, second)  ((first) | (second) << 8)

/* the mixer: the bits of its blending controls that the credits keep, the blending the close-up and the circle
   give a layer, and every layer and the sprites on the second colour offsets */
#define MIXER_BLEND_KEPT_BITS     0x1F00
#define LAYER_BLEND_ENDING        0x580
#define ALL_ON_SECOND_OFFSETS     0x80FF

#define CREDITS_BACKDROP          0x5FD2    /* a 15-bit colour */
#define EGGMAN_CYCLE_PALETTE      1118      /* the palette whose colours the close-up cycles */

/* the line tables of the circle's left and right window edges, by their pages */
#define CIRCLE_LEFT_PAGE          40
#define CIRCLE_RIGHT_PAGE         41

/* One object of the first scene: a new one at handler; with none free, the handler and the set-up go to
   last, the one before. Returns the one set up. */
static struct object *spawn_ending_first_scene_object(struct object *last, handler_function handler)
{
	struct object *object = object_or_held(allocate_object_outside_loop(), last);

	object->handler = handler;
	init_ending_scene_object(object);
	return object;
}

/* Starts an object of the ending at handler, marked as not set up yet, and returns it; with none free,
   object (the last one made) gets the handler. */
static struct object *start_ending_object(struct object *object, handler_function handler)
{
	object = object_or_held(allocate_object_outside_loop(), object);
	object->handler = handler;
	object->scene_started = 0;
	return object;
}

/* One step of the fade running, with the second colour offsets following the first. */
static void update_ending_fade(void)
{
	update_fade();
	game->color_offset_2_red = game->color_offset_red;
	game->color_offset_2_blue = game->color_offset_blue;
	game->color_offset_2_green = game->color_offset_green;
}

/* The ending's screen: display off for 16 frames, layers and palettes, every sound stopped, colour offsets 32,
   pages and scrolls, the portrait's window closed and the six pictures (layer scripts). */
static void set_up_ending_screen(void)
{
	int i;

	video_display_off();
	game->display_off_frames = 16;
	set_stage_layer_mixing();
	clear_sprite_buckets();
	clear_bitmap_layer(0);
	init_video_settings();
	load_stage_palette_set();
	queue_sound(SOUND_STOP_ALL);
	set_colour_offsets(32);
	video_planes_hide(VIDEO_PLANE_0 | VIDEO_PLANE_1 | VIDEO_PLANE_2 | VIDEO_PLANE_3 | VIDEO_PLANE_BITMAP);
	game->ground_layer_pages[0] = PAGE_PAIR(0, 1);
	game->ground_layer_pages[1] = PAGE_PAIR(2, 3);
	game->middle_layer_pages[0] = PAGE_PAIR(15, 16);
	game->middle_layer_pages[1] = PAGE_PAIR(17, 18);
	game->front_layer_pages[0] = PAGE_PAIR(10, 11);
	game->front_layer_pages[1] = PAGE_PAIR(12, 13);
	game->far_layer_pages[0] = PAGE_PAIR(5, 6);
	game->far_layer_pages[1] = PAGE_PAIR(7, 8);
	game->ground_layer_scroll_x_int = 0;
	game->ground_layer_scroll_y_int = 0;
	game->middle_layer_scroll_x_int = 0;
	game->middle_layer_scroll_y_int = 0;
	game->front_layer_scroll_x_int = 0;
	game->front_layer_scroll_y_int = 0;
	game->far_layer_scroll_x_int = 0;
	game->far_layer_scroll_y_int = 0;
	game->ending_scene_step = SCENE_SPAWN;
	game->ending_first_scene_done = 0;
	colour_offset_off(SCREEN_ALL);
	video_mode_clear(VIDEO_MODE_PLANE_2_OFF);
	video_mode_clear(VIDEO_MODE_PLANE_3_OFF);
	video_mode_clear(VIDEO_MODE_ZOOM_Y_APART);
	video_plane_zoom_x(0, PLANE_ZOOM_FULL);
	video_plane_zoom_y(0, PLANE_ZOOM_FULL);
	video_plane_zoom_x(1, PLANE_ZOOM_FULL);
	video_plane_zoom_y(1, PLANE_ZOOM_FULL);
	game->ground_layer_center_x = 0;
	game->ground_layer_center_y = 0;
	game->middle_layer_center_x = 0;
	game->middle_layer_center_y = 0;
	video_window_set(1, VIDEO_WINDOW_LEFT, 0);
	video_window_set(1, VIDEO_WINDOW_RIGHT, 0);
	video_window_set(1, VIDEO_WINDOW_TOP, 0);
	video_window_set(1, VIDEO_WINDOW_BOTTOM, 0);
	{
		const void *const scripts[6] = { blue_sky_script, aerial_city_script, sonic_head_pattern_script,
			ending_eggman_machine_script, ending_logo_script, ending_bars_script };

		for (i = 0; i < 6; i++)
			run_layer_script(scripts[i]);
	}
	game->ground_layer_pages[0] = PAGE_PAIR(7, 7);
	game->ground_layer_pages[1] = PAGE_PAIR(8, 8);
	game->middle_layer_pages[0] = PAGE_PAIR(1, 1);
	game->middle_layer_pages[1] = PAGE_PAIR(1, 1);
	game->front_layer_pages[0] = PAGE_PAIR(5, 5);
	game->front_layer_pages[1] = PAGE_PAIR(5, 5);
}

/* Builds the ending by ending_scene_step: the screen, then the tower, the horizon, the three runners and
   the road. */
void build_ending_scene(void)
{
	struct object *last = NULL;

	switch (game->ending_scene_step)
	{
	case SCENE_SET_UP:
		set_up_ending_screen();
		break;
	case SCENE_SPAWN:
		if (game->free_object_count == 0)
			break;
		last = spawn_ending_first_scene_object(last, ending_tower_animate);
		last = spawn_ending_first_scene_object(last, ending_horizon_show);
		last = spawn_ending_first_scene_object(last, ending_sonic_run_forward);
		last = spawn_ending_first_scene_object(last, ending_ray_run_forward);
		last = spawn_ending_first_scene_object(last, ending_mighty_run_forward);
		spawn_ending_first_scene_object(last, ending_road_scroll);
		break;
	}
}

/* Clears the started flag, step and timer of object, a new scene object, and the scene is running. */
void init_ending_scene_object(struct object *object)
{
	object->scene_started = 0;
	object->step = 0;
	object->timer = 0;
	game->ending_scene_step = SCENE_RUNNING;
}

/* The tower behind the runners: the first frame runs cloudy_horizon_script and turns the far layer on; sprite and
   palette from ending_tower_frames by its timer (standing, then collapsing), layer 7, and every frame
   run_tower_spawns starts the debris, blasts, explosion and flash on time. Removed at the end of the
   list. */
void ending_tower_animate(void)
{
	const struct ending_tower_frame *frame = ending_tower_frames;

	if (current_object->scene_started == 0)
	{
		run_layer_script(cloudy_horizon_script);
		video_planes_show(VIDEO_PLANE_3);
		game->far_layer_pages[0] = 0;
		game->far_layer_pages[1] = 0;
		current_object->ending.list_index = 0;
		current_object->timer = 0;
		current_object->scene_started = 1;
	}
	current_object->sprite_layer = 7;
	current_object->screen_x = 160;
	current_object->screen_y = 107;
	current_object->sprite_scale = SCALE_FULL;
	current_object->sprite_flags = 0;
	while (frame->end_time != -1 && current_object->timer >= frame->end_time)
		frame++;
	if (frame->end_time != -1)
	{
		current_object->sprite_frame = frame->sprite_frame;
		current_object->sprite_palette = frame->sprite_palette;
		queue_sprite_in_layer(current_object);
	}
	if (frame->sprite_palette == LIST_END)
	{
		delete_current_object();
		return;
	}
	current_object->timer++;
	run_tower_spawns();
}

/* A burning chunk of the tower: a rumble on its first frame, then it follows path with these sprite flags. */
static void fly_ending_debris(const struct debris_path_step *path, uint16_t flags)
{
	if (current_object->scene_started == 0)
	{
		queue_sound(SOUND_RUMBLE);
		current_object->scene_started = 1;
		current_object->timer = 0;
	}
	current_object->sprite_flags = flags;
	animate_ending_debris(path);
}

/* A burning chunk flying off the tower top (from the tower's timed list): a rumble on its first frame,
   then animate_ending_debris along ending_debris_1_path hanging from its top right corner. */
void ending_debris_1_fly(void)
{
	fly_ending_debris(ending_debris_1_path, SPRITE_FROM_RIGHT | SPRITE_FROM_TOP);
}

/* The second chunk: a rumble, then animate_ending_debris along ending_debris_2_path, hanging from its
   place. */
void ending_debris_2_fly(void)
{
	fly_ending_debris(ending_debris_2_path, SPRITE_ANCHOR_HANGING);
}

/* The third chunk: a rumble, then animate_ending_debris along ending_debris_3_path from its top right corner. */
void ending_debris_3_fly(void)
{
	fly_ending_debris(ending_debris_3_path, SPRITE_FROM_RIGHT | SPRITE_FROM_TOP);
}

/* A blast at x, y: its sound on the first frame, then the next of frames; removed at the list's end. */
static void show_blast(int16_t x, int16_t y, uint16_t sound, const uint16_t *frames)
{
	const uint16_t *frame = NULL;

	if (current_object->scene_started == 0)
	{
		queue_sound(sound);
		start_ending_blast();
	}
	current_object->screen_x = x;
	current_object->screen_y = y;
	frame = &frames[current_object->ending.frame_index];
	if (*frame == LIST_END)
	{
		delete_current_object();
		return;
	}
	draw_ending_blast_frame(frame);
}

/* A blast at the tower's base (from the tower's timed list): its sound on its
   first frame, at 144,160, with ending_tower_blast_frames. */
void ending_tower_blast_1(void)
{
	show_blast(144, 160, SOUND_BLAST, ending_tower_blast_frames);
}

/* The second tower blast, at 161,152: as ending_tower_blast_1. */
void ending_tower_blast_2(void)
{
	show_blast(161, 152, SOUND_BLAST, ending_tower_blast_frames);
}

/* The third tower blast, at 174,160: as ending_tower_blast_1. */
void ending_tower_blast_3(void)
{
	show_blast(174, 160, SOUND_BLAST, ending_tower_blast_frames);
}

/* A blast along the horizon (from the tower's timed list): its sound on its first
   frame, at 53,170, with ending_horizon_blast_frames. */
void ending_horizon_blast_1(void)
{
	show_blast(53, 170, SOUND_FIRE, ending_horizon_blast_frames);
}

/* The second horizon blast, at 82,168: as ending_horizon_blast_1. */
void ending_horizon_blast_2(void)
{
	show_blast(82, 168, SOUND_FIRE, ending_horizon_blast_frames);
}

/* The third horizon blast, at 115,165: as ending_horizon_blast_1. */
void ending_horizon_blast_3(void)
{
	show_blast(115, 165, SOUND_FIRE, ending_horizon_blast_frames);
}

/* The fourth horizon blast, at 147,160: as ending_horizon_blast_1. */
void ending_horizon_blast_4(void)
{
	show_blast(147, 160, SOUND_FIRE, ending_horizon_blast_frames);
}

/* The fifth horizon blast, at 173,158: as ending_horizon_blast_1. */
void ending_horizon_blast_5(void)
{
	show_blast(173, 158, SOUND_FIRE, ending_horizon_blast_frames);
}

/* The sixth horizon blast, at 198,162: as ending_horizon_blast_1. */
void ending_horizon_blast_6(void)
{
	show_blast(198, 162, SOUND_FIRE, ending_horizon_blast_frames);
}

/* The seventh horizon blast, at 207,175: as ending_horizon_blast_1. */
void ending_horizon_blast_7(void)
{
	show_blast(207, 175, SOUND_FIRE, ending_horizon_blast_frames);
}

/* The eighth horizon blast, at 228,172: as ending_horizon_blast_1. */
void ending_horizon_blast_8(void)
{
	show_blast(228, 172, SOUND_FIRE, ending_horizon_blast_frames);
}

/* The ninth horizon blast: as ending_horizon_blast_1, but only its first frame is at 248,176; later
   frames are at 228,172, the eighth blast's spot. */
void ending_horizon_blast_9(void)
{
	if (current_object->scene_started != 0)
		show_blast(228, 172, SOUND_FIRE, ending_horizon_blast_frames);
	else
		show_blast(248, 176, SOUND_FIRE, ending_horizon_blast_frames);
}

/* Starts a blast: marks it set up, its animation at the first frame. */
void start_ending_blast(void)
{
	current_object->scene_started = 1;
	current_object->ending.frame_index = 0;
	current_object->timer = 0;
}

/* Puts one of the big explosion's two sprites over the tower: layer 9, full size. */
static void place_big_explosion(struct object *sprite)
{
	sprite->screen_x = 161;
	sprite->screen_y = 98;
	sprite->sprite_layer = 9;
	sprite->sprite_scale = SCALE_FULL;
	sprite->sprite_palette = PALETTE_BIG_EXPLOSION;
}

/* The big explosion at the tower (from its timed list), with its sound: two blasts drawn one over the other,
   the object and a piece, each with its own list of frames, the next every 6 frames. At the end of the
   object's list the piece is freed and the object removed. */
void ending_big_explosion(void)
{
	struct object *second_blast = NULL;
	const struct ending_explosion_frame *frames = ending_big_explosion_frames, *second_frames = ending_big_explosion_frames_2;
	const struct ending_explosion_frame *frame = NULL, *second_frame = NULL;

	if (current_object->scene_started == 0)
	{
		current_object->ending.frame_index = 0;
		current_object->timer = 0;
		current_object->scene_started = 1;
		current_object->step = 0;
		place_big_explosion(current_object);
		second_blast = allocate_piece();
		current_object->ending.parts[0] = second_blast;
		place_big_explosion(second_blast);
		queue_sound(SOUND_EXPLOSION);
	}
	frame = &frames[current_object->ending.frame_index];
	second_frame = &second_frames[current_object->ending.frame_index];
	if (frame->sprite_frame == LIST_END)
	{
		free_piece(current_object->ending.parts[0]);
		delete_current_object();
		return;
	}
	current_object->sprite_frame = frame->sprite_frame;
	current_object->sprite_flags = frame->sprite_flags;
	queue_sprite_in_layer(current_object);
	if (second_frame->sprite_frame != LIST_END)
	{
		second_blast = current_object->ending.parts[0];
		second_blast->sprite_frame = second_frame->sprite_frame;
		second_blast->sprite_flags = second_frame->sprite_flags;
		queue_sprite_in_layer(second_blast);
	}
	current_object->timer++;
	if (current_object->timer >= BLAST_PICTURE_FRAMES)
	{
		current_object->timer = 0;
		current_object->ending.frame_index++;
	}
}

/* The flash to white (from the tower's timed list): the picture is switched to the second colour offsets,
   which go up from 0 by 1 every 3 frames. At 31 the first scene is done, ending_credits_fade_in starts and
   the object is removed. */
void ending_flash_to_white(void)
{
	if (current_object->scene_started == 0)
	{
		current_object->scene_started = 1;
		game->mixer_offset_select = ALL_ON_SECOND_OFFSETS;
		set_second_colour_offsets(0);
		current_object->timer = 0;
	}
	current_object->timer++;
	if (current_object->timer >= 3)
	{
		step_second_colour_offsets(1);
		current_object->timer = 0;
	}
	if (game->color_offset_2_red != SECOND_OFFSET_WHITE)
		return;
	game->ending_first_scene_done = 1;
	start_ending_object(NULL, ending_credits_fade_in);
	delete_current_object();
}

/* Draws this frame of a blast (layer 6, full size); the next one every 6 frames. */
void draw_ending_blast_frame(const uint16_t *frame)
{
	current_object->sprite_frame = *frame;
	current_object->sprite_layer = 6;
	current_object->sprite_flags = 0;
	current_object->sprite_scale = SCALE_FULL;
	current_object->sprite_palette = PALETTE_BLAST;
	queue_sprite_in_layer(current_object);
	current_object->timer++;
	if (current_object->timer >= BLAST_PICTURE_FRAMES)
	{
		current_object->ending.frame_index++;
		current_object->timer = 0;
	}
}

/* Moves a piece of debris along path: the first record whose end_time is above the object's timer gives
   its screen x, y and sprite (layer 6); removed at the list's end. */
void animate_ending_debris(const struct debris_path_step *path)
{
	current_object->timer++;
	for (;;)
	{
		if (path->end_time == -1)
		{
			delete_current_object();
			return;
		}
		if (current_object->timer < path->end_time)
			break;
		path++;
	}
	current_object->sprite_palette = PALETTE_BLAST_DEBRIS;
	current_object->sprite_layer = 6;
	current_object->screen_x = path->screen_x;
	current_object->screen_y = path->screen_y;
	current_object->sprite_frame = path->sprite_frame;
	current_object->sprite_scale = SCALE_FULL;
	queue_sprite_in_layer(current_object);
}

/* One step of the tower's timed list: once the timer reaches the next record's time, an object starts with
   that record's handler and the list moves on; at the list's end nothing happens. */
void run_tower_spawns(void)
{
	struct object *spawned = NULL;
	const struct timed_spawn *spawns = timed_spawns_2;
	const struct timed_spawn *spawn = &spawns[current_object->ending.list_index];

	if (spawn->end_mark != LIST_END && spawn->time <= current_object->timer)
	{
		spawned = allocate_object_outside_loop();
		spawned->handler = timed_spawns_2_handlers[current_object->ending.list_index];
		spawned->scene_started = 0;
		current_object->ending.list_index++;
	}
}

/* The dark hills under the tower (layer 5) at 158,190; after 600
   frames it starts ending_dust_cloud_rise once; removed once ending_first_scene_done is 1. */
void ending_horizon_show(void)
{
	if (current_object->scene_started == HORIZON_SET_UP)
	{
		current_object->scene_started = HORIZON_SHOWN;
		current_object->timer = 0;
	}
	if (game->ending_first_scene_done == 1)
	{
		delete_current_object();
		return;
	}
	current_object->sprite_layer = 5;
	current_object->screen_x = 158;
	current_object->screen_y = 190;
	current_object->sprite_scale = SCALE_FULL;
	current_object->sprite_frame = PICTURE_ENDING_HORIZON;
	current_object->sprite_flags = 0;
	current_object->sprite_palette = PALETTE_HORIZON;
	queue_sprite_in_layer(current_object);
	current_object->timer++;
	if (current_object->scene_started == HORIZON_SHOWN && current_object->timer >= 600)
	{
		start_ending_object(NULL, ending_dust_cloud_rise);
		current_object->scene_started = HORIZON_DUST_STARTED;
	}
}

/* The dust cloud along the horizon after the collapse: at x 158 (layer 6), every 7
   frames the next (screen y, sprite) of ending_dust_cloud_frames, the first after 7; removed once
   ending_first_scene_done is 1. */
void ending_dust_cloud_rise(void)
{
	const struct dust_cloud_frame *frame = NULL;

	if (current_object->scene_started == 0)
	{
		current_object->ending.frame = ending_dust_cloud_frames;
		current_object->scene_started = 1;
		current_object->timer = 0;
	}
	if (game->ending_first_scene_done == 1)
	{
		delete_current_object();
		return;
	}
	current_object->timer++;
	current_object->sprite_layer = 6;
	current_object->screen_x = 158;
	current_object->sprite_scale = SCALE_FULL;
	current_object->sprite_flags = 0;
	current_object->sprite_palette = PALETTE_DUST_CLOUD;
	frame = current_object->ending.frame;
	if (frame->screen_y != -1 && current_object->timer >= 7)
	{
		current_object->screen_y = frame->screen_y;
		current_object->sprite_frame = frame->sprite_frame;
		current_object->ending.frame = frame + 1;
		current_object->timer = 0;
	}
	/* (nothing to show before its first frame) */
	if (current_object->ending.frame != ending_dust_cloud_frames)
		queue_sprite_in_layer(current_object);
}

/* the first frame of a runner of the first scene: small, at the x given and y 192 */
static void start_runner_forward(int16_t x)
{
	current_object->scene_started = 1;
	current_object->ending.frame_index = 0;
	current_object->sprite_scale = SCALE_FULL / 4;
	current_object->screen_y = 192;
	current_object->screen_x = x;
	current_object->timer = 0;
	current_object->cycle_count = 0;
}

/* whether this is the frame, one in 32, on which a runner of the first scene moves */
static bool runner_forward_moves(void)
{
	current_object->cycle_count++;
	if (current_object->cycle_count != 32)
		return false;
	current_object->cycle_count = 0;
	return true;
}

/* A frame of a runner of the first scene: from start_x, x_step across and 1 pixel up every 32 frames. */
static void run_runner_forward(const uint16_t *frames, uint16_t palette, uint16_t layer, int16_t start_x, int16_t x_step)
{
	const uint16_t *frame = NULL;

	if (current_object->scene_started == 0)
		start_runner_forward(start_x);
	frame = &frames[current_object->ending.frame_index];
	current_object->sprite_palette = palette;
	current_object->sprite_layer = layer;
	if (runner_forward_moves())
	{
		current_object->screen_x += x_step;
		current_object->screen_y--;
	}
	animate_ending_runner(frame);
}

/* Sonic, the centre runner of the first scene: at x 160, with ending_sonic_run_frames. */
void ending_sonic_run_forward(void)
{
	run_runner_forward(ending_sonic_run_frames, PALETTE_SONIC_FORWARD, 0, 160, 0);
}

/* Ray, the left runner of the first scene: from x 144, going left, with ending_ray_run_frames. */
void ending_ray_run_forward(void)
{
	run_runner_forward(ending_ray_run_frames, PALETTE_RAY_FORWARD, 1, 144, -2);
}

/* Mighty, the right runner of the first scene: from x 176, going right, with ending_mighty_run_frames. */
void ending_mighty_run_forward(void)
{
	run_runner_forward(ending_mighty_run_frames, PALETTE_MIGHTY_FORWARD, 1, 176, 2);
}

/* The road under the runners (layer 2) at 159,212: the next of the 5
   ending_road_frames every frame; removed once ending_first_scene_done is 1. */
void ending_road_scroll(void)
{
	if (current_object->scene_started == 0)
	{
		current_object->scene_started = 1;
		current_object->ending.frame_index = 0;
		current_object->sprite_scale = SCALE_FULL;
		current_object->screen_y = 212;
		current_object->screen_x = 159;
		current_object->sprite_layer = 2;
		current_object->sprite_flags = 0;
		current_object->sprite_palette = PALETTE_ROAD;
		current_object->timer = 0;
		current_object->cycle_count = 0;
	}
	current_object->cycle_count++;
	if (game->ending_first_scene_done == 1)
	{
		delete_current_object();
		return;
	}
	if (current_object->cycle_count > 4)
		current_object->cycle_count = 0;
	current_object->sprite_frame = ending_road_frames[current_object->cycle_count];
	queue_sprite_in_layer(current_object);
}

/* Back from white for the credits: the first frame loads the credits' palettes, puts the second colour
   offsets at their highest, starts ending_credits_spawner_run and sets up the layers, the backdrop colour
   and the scrolls. After 120 frames it starts ending_music_play once and lowers the offsets by 1 every 3
   frames; removed once they are at 0. */
void ending_credits_fade_in(void)
{
	if (current_object->scene_started == 0)
	{
		load_credits_palettes();
		set_second_colour_offsets(SECOND_OFFSET_WHITE);
		start_ending_object(NULL, ending_credits_spawner_run);
		video_planes_show(VIDEO_PLANE_0 | VIDEO_PLANE_1 | VIDEO_PLANE_2 | VIDEO_PLANE_3 | VIDEO_WINDOWS_PLANE_1 | VIDEO_WINDOWS_PLANE_2 | VIDEO_WINDOWS_PLANE_3 | VIDEO_WINDOWS_BITMAP);
		video_planes_hide(VIDEO_PLANE_3 | VIDEO_PLANE_BITMAP | VIDEO_OUTSIDE_PLANE_1 | VIDEO_WINDOWS_PLANE_1);
		video_backdrop_table_set(VIDEO_BACKDROP_BANK(1));
		video_backdrop_colour(CREDITS_BACKDROP);
		game->front_layer_scroll_x_int = 0;
		game->front_layer_scroll_y_int = 0;
		game->middle_layer_scroll_x_int = 0;
		game->middle_layer_scroll_y_int = 0;
		game->mixer_blend &= MIXER_BLEND_KEPT_BITS;
		current_object->cycle_count = 0;
		current_object->timer = 0;
		current_object->scene_started = 1;
		current_object->step = 0;
	}
	current_object->timer++;
	if (current_object->timer < 120)
		return;
	current_object->timer = 121;
	if (current_object->step == 0)
	{
		start_ending_object(NULL, ending_music_play);
		current_object->step = 1;
	}
	if (game->color_offset_2_red == 0)
	{
		delete_current_object();
		return;
	}
	current_object->cycle_count++;
	if (current_object->cycle_count >= 3)
	{
		step_second_colour_offsets(-1);
		current_object->cycle_count = 0;
	}
}

/* The credits' timer object: counts its timer and runs run_credits_spawns, which starts the portrait,
   the name plate and the seven credit blocks. */
void ending_credits_spawner_run(void)
{
	if (current_object->scene_started == 0)
	{
		current_object->scene_started = 1;
		current_object->timer = 0;
		current_object->ending.list_index = 0;
	}
	current_object->timer++;
	run_credits_spawns();
}

/* Switches to the second bank of tiles, drops what was waiting to be copied to video and loads
   tile_bank_1_palette_list. */
void load_credits_palettes(void)
{
	video_mode_clear(VIDEO_MODE_TILE_BANK);
	video_mode_set(VIDEO_MODE_TILE_BANK);
	game->vblank_copies_pending = 0;
	game->vblank_copy_count = 0;
	load_palette_list(tile_bank_1_palette_list);
}

/* Stops every sound and starts the ending music on its first frame, then the ending_music_cues sounds
   at their times; removed at the list's end. */
void ending_music_play(void)
{
	const struct ending_music_cue *cues = ending_music_cues;
	const struct ending_music_cue *cue = NULL;

	if (current_object->scene_started == 0)
	{
		current_object->scene_started = 1;
		current_object->timer = 0;
		queue_sound(SOUND_STOP_ALL);
		queue_sound(SOUND_MUSIC_ENDING);
		current_object->sprite_offset_x = 0;
		current_object->sprite_offset_y = 0;
		current_object->ending.list_index = 0;
	}
	cue = &cues[current_object->ending.list_index];
	if (cue->time == -1)
	{
		delete_current_object();
		return;
	}
	if (cue->time <= current_object->timer)
	{
		queue_sound(cue->sound_id);
		current_object->ending.list_index++;
	}
	current_object->timer++;
}

/* Draws a picture of the credits at x, y on a sprite: in front, full size, not flipped. */
static void draw_credits_picture(struct object *sprite, uint16_t frame, uint16_t palette, int16_t x, int16_t y)
{
	sprite->sprite_frame = frame;
	sprite->sprite_palette = palette;
	sprite->screen_x = x;
	sprite->screen_y = y;
	sprite->sprite_layer = SPRITE_LAYER_FRONT;
	sprite->sprite_scale = SCALE_FULL;
	sprite->sprite_flags = 0;
	queue_sprite_in_layer(sprite);
}

/* The credits' character portrait at 232,76: sprite and palette from ending_portrait_frames and
   ending_portrait_palettes by its timer, over a backdrop (its palettes from
   ending_portrait_backdrop_palettes) kept in a second piece; at the end both are removed. */
void ending_portrait_show(void)
{
	const struct ending_timed_frame *frame = ending_portrait_frames;
	const struct ending_timed_palette *palette = ending_portrait_palettes;
	const struct ending_timed_palette *backdrop_palette = ending_portrait_backdrop_palettes;
	struct object *backdrop = NULL;

	if (current_object->scene_started == 0)
	{
		current_object->scene_started = 1;
		current_object->timer = 0;
		current_object->ending.parts[0] = allocate_piece();
	}
	current_object->timer++;
	while (frame->end_time < current_object->timer)
	{
		frame++;
		palette++;
		if (frame->end_time == -1)
		{
			free_piece(current_object->ending.parts[0]);
			delete_current_object();
			return;
		}
	}
	draw_credits_picture(current_object, frame->sprite_frame, palette->sprite_palette, PORTRAIT_X, PORTRAIT_Y);
	while (backdrop_palette->end_time < current_object->timer)
	{
		backdrop_palette++;
		if (backdrop_palette->end_time == -1)
			return;
	}
	backdrop = current_object->ending.parts[0];
	draw_credits_picture(backdrop, PICTURE_ENDING_PORTRAITS_BACKDROP, backdrop_palette->sprite_palette, PORTRAIT_X, PORTRAIT_Y);
}

/* The name plate under the portrait: the first frame makes the portrait's window at 177,33-288,120 and
   takes a piece for the top ("starring", at 233,24); the plate by its timer from
   ending_name_plate_frames at 232,163, the ground layer scrolling 1 a frame; at the end ending_window_open. */
void ending_name_plate_show(void)
{
	const struct ending_timed_frame *frame = ending_name_plate_frames;
	struct object *starring = NULL;

	if (current_object->scene_started == 0)
	{
		current_object->scene_started = 1;
		current_object->timer = 0;
		video_window_set(1, VIDEO_WINDOW_LEFT, 177);
		video_window_set(1, VIDEO_WINDOW_RIGHT, 288);
		video_window_set(1, VIDEO_WINDOW_TOP, 33);
		video_window_set(1, VIDEO_WINDOW_BOTTOM, 120);
		current_object->ending.parts[1] = allocate_piece();
	}
	current_object->timer++;
	while (frame->end_time < current_object->timer)
	{
		frame++;
		if (frame->end_time == -1)
		{
			start_ending_object(NULL, ending_window_open);
			delete_current_object();
			return;
		}
	}
	game->ground_layer_scroll_x_int++;
	draw_credits_picture(current_object, frame->sprite_frame, PALETTE_NAME_PLATE, PORTRAIT_X, 163);
	starring = current_object->ending.parts[1];
	draw_credits_picture(starring, PICTURE_ENDING_NAME_PLATES_STARRING, PALETTE_STARRING, 233, 24);
}

/* Keeps a credit part in the slot of the page that its data names by number; the lists use these eight. */
static void keep_credit_part(uint16_t slot, struct object *part)
{
	switch (slot)
	{
	case CREDIT_SLOT_1: current_object->ending.parts[0] = part; break;
	case CREDIT_SLOT_2: current_object->ending.parts[1] = part; break;
	case CREDIT_SLOT_3: current_object->ending.parts[2] = part; break;
	case CREDIT_SLOT_4: current_object->ending.parts[3] = part; break;
	case CREDIT_SLOT_5: current_object->ending.parts[4] = part; break;
	case CREDIT_SLOT_6: current_object->ending.parts[5] = part; break;
	case CREDIT_SLOT_7: current_object->ending.parts[6] = part; break;
	case CREDIT_SLOT_8: current_object->ending.parts[7] = part; break;
	}
}

/* The first frame of a credit page: the object is its heading, and every record of parts takes a
   piece, kept in the page. */
static void build_credits_page(uint16_t heading_frame, const void *parts)
{
	const struct credit_part *record = NULL;
	struct object *part = NULL;

	current_object->scene_started = 1;
	current_object->timer = 0;
	current_object->step = 0;
	current_object->screen_y = 244;
	current_object->sprite_frame = heading_frame;
	current_object->sprite_palette = PALETTE_CREDITS;
	init_credits_sprite(current_object);
	current_object->ending.next_part = parts;
	for (record = current_object->ending.next_part; record->sprite_frame != LIST_END; record = current_object->ending.next_part)
	{
		part = object_or_held(allocate_piece(), part);
		part->sprite_frame = record->sprite_frame;
		part->screen_y = record->screen_y;
		part->sprite_palette = record->sprite_palette;
		keep_credit_part(record->slot, part);
		current_object->ending.next_part = record + 1;
		init_credits_sprite(part);
	}
}

/* A frame of a credit page: the heading and its count parts move up 1 pixel every 2 frames. Once the last
   part is at screen y -20 the page is marked done, and on the next frame the parts are freed and the page
   removed. */
static void run_credits_page(int count)
{
	struct object *last_part = NULL;
	int i;

	if (current_object->step != 0)
	{
		for (i = 0; i < count; i++)
			free_piece(current_object->ending.parts[i]);
		delete_current_object();
		return;
	}
	current_object->timer++;
	scroll_credits_sprite(current_object);
	for (i = 0; i < count; i++)
		scroll_credits_sprite(current_object->ending.parts[i]);
	wrap_credits_scroll_timer();
	last_part = current_object->ending.parts[count - 1];
	if (last_part->screen_y <= -20)
		current_object->step = 1;
}

/* A page with more than two parts: built and scrolled as a short one on its first frame, then by all its
   count parts. */
static void scroll_long_credits_page(uint16_t heading_frame, const void *parts, int count)
{
	if (current_object->scene_started == 0)
	{
		build_credits_page(heading_frame, parts);
		scroll_credits_block();
		return;
	}
	run_credits_page(count);
}

/* The first credit block: the team logo and its one part. */
void ending_credits_team_logo_scroll(void)
{
	if (current_object->scene_started == 0)
		build_credits_page(PICTURE_ENDING_CREDITS_TEAM_LOGO_1, credits_team_logo_parts);
	run_credits_page(1);
}

/* The DIRECTOR. credit block: its heading and two parts. */
void ending_credits_director_scroll(void)
{
	if (current_object->scene_started == 0)
		build_credits_page(PICTURE_ENDING_CREDITS_HEADINGS_1, credits_director_parts);
	scroll_credits_block();
}

/* A frame of a credit block with two parts. The longer blocks use it only on their first frame. */
void scroll_credits_block(void)
{
	run_credits_page(2);
}

/* The PROGRAM. credit block: its heading and four parts. */
void ending_credits_program_scroll(void)
{
	scroll_long_credits_page(PICTURE_ENDING_CREDITS_HEADINGS, credits_program_parts, 4);
}

/* The DESIGN. credit block: its heading and five parts. */
void ending_credits_design_scroll(void)
{
	scroll_long_credits_page(PICTURE_ENDING_CREDITS_HEADINGS_5, credits_design_parts, 5);
}

/* The SOUND. credit block: its heading and four parts. */
void ending_credits_sound_scroll(void)
{
	scroll_long_credits_page(PICTURE_ENDING_CREDITS_HEADINGS_4, credits_sound_parts, 4);
}

/* The VOICE ACTOR. credit block: its heading and five parts. */
void ending_credits_voice_actor_scroll(void)
{
	scroll_long_credits_page(PICTURE_ENDING_CREDITS_HEADINGS_6, credits_voice_actor_parts, 5);
}

/* The SPECIAL THANKS. credit block, the last: its heading and eight parts. */
void ending_credits_special_thanks_scroll(void)
{
	scroll_long_credits_page(PICTURE_ENDING_CREDITS_HEADINGS_2, credits_special_thanks_parts, 8);
}

/* Draws a sprite of a credit block (its heading or a part), 1 pixel higher once the block's timer has
   reached 2. */
void scroll_credits_sprite(struct object *sprite)
{
	if (current_object->timer >= 2)
		sprite->screen_y--;
	queue_sprite_in_layer(sprite);
}

/* Puts the block's timer back to 0 once it reaches 2: the credits move 1 pixel every 2 frames. */
void wrap_credits_scroll_timer(void)
{
	if (current_object->timer >= 2)
		current_object->timer = 0;
}

/* Puts a sprite of a credit block at screen x 88, layer 0, not flipped, full size. */
void init_credits_sprite(struct object *sprite)
{
	sprite->screen_x = 88;
	sprite->sprite_layer = 0;
	sprite->sprite_flags = 0;
	sprite->sprite_scale = SCALE_FULL;
}

/* One step of the credits' timed list: once the timer reaches the next record's time, an object starts with
   that record's handler and the list moves on; at the list's end the timer object is removed. */
void run_credits_spawns(void)
{
	struct object *spawned = NULL;
	const struct timed_spawn *spawns = timed_spawns_3;
	const struct timed_spawn *spawn = &spawns[current_object->ending.list_index];

	if (spawn->end_mark == LIST_END)
	{
		delete_current_object();
		return;
	}
	if (spawn->time <= current_object->timer)
	{
		spawned = allocate_object_outside_loop();
		spawned->handler = timed_spawns_3_handlers[current_object->ending.list_index];
		spawned->scene_started = 0;
		current_object->ending.list_index++;
	}
}

/* Draws a runner of the first scene with this frame: it grows by 1 every 4 frames and
   takes the next of its 12 frames every 2; removed once ending_first_scene_done is 1. */
void animate_ending_runner(const uint16_t *frame)
{
	if (game->ending_first_scene_done == 1)
	{
		delete_current_object();
		return;
	}
	current_object->sprite_frame = *frame;
	current_object->sprite_flags = SPRITE_OPAQUE;
	queue_sprite_in_layer(current_object);
	current_object->timer++;
	if (current_object->timer % 4 == 2)
		current_object->sprite_scale++;
	if (current_object->timer % 2 != 0)
	{
		current_object->ending.frame_index++;
		if (current_object->ending.frame_index > 11)
			current_object->ending.frame_index = 0;
	}
}

/* An edge of the portrait's window, which can have gone past the screen's: signed. */
static int16_t portrait_window_edge(uint32_t edge)
{
	return video_window_edge(1, edge);
}

/* Opens the portrait window: it grows by 1 pixel a frame on each side up to the whole screen
   (step collects a bit per finished edge) while the ground layer scrolls 1 a frame; then it starts
   ending_credits_fade_out and is removed. */
void ending_window_open(void)
{
	if (current_object->scene_started == 0)
	{
		current_object->scene_started = 1;
		current_object->step = 0;
	}
	game->ground_layer_scroll_x_int++;
	video_window_set(1, VIDEO_WINDOW_LEFT, video_window_edge(1, VIDEO_WINDOW_LEFT) - 1);
	video_window_set(1, VIDEO_WINDOW_RIGHT, video_window_edge(1, VIDEO_WINDOW_RIGHT) + 1);
	video_window_set(1, VIDEO_WINDOW_TOP, video_window_edge(1, VIDEO_WINDOW_TOP) - 1);
	video_window_set(1, VIDEO_WINDOW_BOTTOM, video_window_edge(1, VIDEO_WINDOW_BOTTOM) + 1);
	if (portrait_window_edge(VIDEO_WINDOW_LEFT) <= 0)
	{
		video_window_set(1, VIDEO_WINDOW_LEFT, 0);
		current_object->step |= WINDOW_LEFT_OPEN;
	}
	if (portrait_window_edge(VIDEO_WINDOW_TOP) <= 0)
	{
		video_window_set(1, VIDEO_WINDOW_TOP, 0);
		current_object->step |= WINDOW_TOP_OPEN;
	}
	if (portrait_window_edge(VIDEO_WINDOW_RIGHT) >= SCREEN_WIDTH)
	{
		video_window_set(1, VIDEO_WINDOW_RIGHT, SCREEN_WIDTH);
		current_object->step |= WINDOW_RIGHT_OPEN;
	}
	if (portrait_window_edge(VIDEO_WINDOW_BOTTOM) >= SCREEN_HEIGHT)
	{
		video_window_set(1, VIDEO_WINDOW_BOTTOM, SCREEN_HEIGHT);
		current_object->step |= WINDOW_BOTTOM_OPEN;
	}
	if (current_object->step != WINDOW_ALL_OPEN)
		return;
	start_ending_object(NULL, ending_credits_fade_out);
	delete_current_object();
}

/* A frame of a fade an object of the ending runs: started on its first one; true once it is done. */
static bool ending_fade_done(uint16_t kind)
{
	if (current_object->scene_started == 0)
	{
		game->fade_step = FADE_STEP_SET_UP;
		game->fade_kind = kind;
		current_object->scene_started = 1;
	}
	update_ending_fade();
	return game->fade_kind < 0;
}

/* Fades the credits to black; then it starts ending_eggman_scene_fade_in and is removed. */
void ending_credits_fade_out(void)
{
	if (!ending_fade_done(FADE_TO_BLACK))
		return;
	start_ending_object(NULL, ending_eggman_scene_fade_in);
	delete_current_object();
}

/* Sets up Eggman's scene on its first frame (the stripes, the layers' pages, all four layers shown) and
   fades it in from black; then it starts ending_eggman_fly_in and is removed. */
void ending_eggman_scene_fade_in(void)
{
	struct object *fly_in = NULL;

	if (current_object->scene_started != 0)
	{
		update_ending_fade();
		if (game->fade_kind >= 0)
			return;
		fly_in = allocate_object_outside_loop();
		fly_in->ending_eggman.started = 0;
		fly_in->handler = ending_eggman_fly_in;
		delete_current_object();
		return;
	}
	video_planes_hide(VIDEO_PLANE_0 | VIDEO_PLANE_1 | VIDEO_PLANE_3);
	run_layer_script(ending_stripes_script);
	game->ground_layer_pages[0] = PAGE_PAIR(3, 3);
	game->ground_layer_pages[1] = PAGE_PAIR(3, 3);
	game->middle_layer_pages[0] = PAGE_PAIR(2, 2);
	game->middle_layer_pages[1] = PAGE_PAIR(2, 2);
	game->front_layer_pages[0] = PAGE_PAIR(7, 7);
	game->front_layer_pages[1] = PAGE_PAIR(8, 8);
	game->far_layer_pages[0] = PAGE_PAIR(15, 15);
	game->far_layer_pages[1] = PAGE_PAIR(15, 15);
	video_planes_show(VIDEO_PLANE_0 | VIDEO_PLANE_1 | VIDEO_PLANE_2 | VIDEO_PLANE_3);
	current_object->scene_started = 1;
	game->fade_step = FADE_STEP_SET_UP;
	game->fade_kind = FADE_FROM_BLACK;
	game->ground_layer_scroll_x_int = 0;
}

/* The first frame of the fly-in: the path, the jet flame and the puffs, the last four with frames of their
   own. */
static void start_eggman_fly_in(void)
{
	struct object *flame = NULL, *puff = NULL;
	int i;

	current_object->ending_eggman.started = 1;
	current_object->step = 0;
	current_object->screen_y = 112;
	current_object->screen_x = -32;
	current_object->ending_eggman.path = ending_eggman_flight_path;
	current_object->timer = 480;
	flame = allocate_piece();
	current_object->ending_eggman.exhaust_flame = flame;
	puff = flame;
	for (i = 0; i < PUFFS; i++)
	{
		puff = object_or_held(allocate_piece(), puff);
		current_object->ending_eggman.puffs[i] = puff;
		init_eggman_smoke_puff(puff);
		if (i >= 4)
			puff->sprite_frame = PICTURE_ENDING_EGGMAN_SMOKE_PUFFS_3 - PICTURE_STEP * (i - 4);
	}
}

/* The jet flame 32 behind the machine, its two frames in turn. */
static void draw_eggman_exhaust_flame(void)
{
	struct object *flame = current_object->ending_eggman.exhaust_flame;

	flame->sprite_frame = PICTURE_ENDING_EGGMAN_EXHAUST_FLAME;
	if (current_object->timer % 4 >= 2)
		flame->sprite_frame = PICTURE_ENDING_EGGMAN_EXHAUST_FLAME_1;
	flame->screen_x = current_object->screen_x - 32;
	flame->screen_y = current_object->screen_y;
	flame->sprite_layer = 0;
	flame->sprite_scale = SCALE_FULL;
	flame->sprite_flags = 0;
	flame->sprite_palette = PALETTE_EXHAUST_FLAME;
	queue_sprite_in_layer(flame);
}

/* Every 10 frames each puff takes the place of the one before it, the first the machine's tail; they show
   while timer is above 50. */
static void trail_eggman_puffs(void)
{
	struct object *puffs[PUFFS];
	int i;

	for (i = 0; i < PUFFS; i++)
		puffs[i] = current_object->ending_eggman.puffs[i];
	if (current_object->timer % 10 == 0)
	{
		for (i = PUFFS - 1; i > 0; i--)
		{
			puffs[i]->screen_x = puffs[i - 1]->screen_x;
			puffs[i]->screen_y = puffs[i - 1]->screen_y;
		}
		puffs[0]->screen_x = current_object->screen_x - 52;
		puffs[0]->screen_y = current_object->screen_y;
	}
	if (current_object->timer > 50)
	{
		for (i = 0; i < PUFFS; i++)
			queue_sprite_in_layer(puffs[i]);
	}
}

/* The machine where it is becomes ending_eggman_turn's, and the flame and the puffs are freed. */
static void end_eggman_fly_in(void)
{
	struct object *turn = start_ending_object(NULL, ending_eggman_turn);
	int i;

	turn->sprite_frame = current_object->sprite_frame;
	turn->screen_x = current_object->screen_x;
	turn->screen_y = current_object->screen_y;
	turn->sprite_layer = current_object->sprite_layer;
	turn->sprite_flags = current_object->sprite_flags;
	turn->sprite_palette = current_object->sprite_palette;
	turn->sprite_scale = current_object->sprite_scale;
	free_piece(current_object->ending_eggman.exhaust_flame);
	/* a bug of the original, kept: the path is freed as if it were a part */
	free_piece(&game->freed_path);
	for (i = 0; i < PUFFS; i++)
		free_piece(current_object->ending_eggman.puffs[i]);
	delete_current_object();
}

/* Eggman's machine flies in along ending_eggman_flight_path for 480 frames with its jet flame, until x
   166, and its smoke; Eggman's line at 260. Then ending_eggman_turn. */
void ending_eggman_fly_in(void)
{
	const struct screen_point *point = NULL;

	if (current_object->ending_eggman.started == 0)
		start_eggman_fly_in();
	current_object->timer--;
	if (current_object->timer == 260)
		queue_sound(SOUND_EGGMAN_LINE_75);
	if (current_object->timer == 0)
	{
		end_eggman_fly_in();
		return;
	}
	point = current_object->ending_eggman.path;
	current_object->screen_x = point->x;
	current_object->screen_y = point->y;
	current_object->sprite_layer = 0;
	current_object->sprite_frame = PICTURE_ENDING_EGGMAN_TURN;
	current_object->sprite_palette = PALETTE_EGGMAN_FLYING;
	current_object->sprite_scale = SCALE_FULL;
	current_object->sprite_flags = 0;
	current_object->ending_eggman.path = point + 1;
	queue_sprite_in_layer(current_object);
	if (current_object->screen_x != 166)
		draw_eggman_exhaust_flame();
	else
		current_object->ending_eggman.path++;
	trail_eggman_puffs();
}

/* Sets up one of Eggman's smoke puffs, piece: layer 0, at screen -16,0,
   full size. */
void init_eggman_smoke_puff(struct object *piece)
{
	piece->sprite_frame = PICTURE_ENDING_EGGMAN_SMOKE_PUFFS_4;
	piece->sprite_layer = 0;
	piece->screen_x = -16;
	piece->screen_y = 0;
	piece->sprite_scale = SCALE_FULL;
	piece->sprite_flags = 0;
	piece->sprite_palette = PALETTE_SMOKE_PUFF;
}

/* Eggman turns to the viewer: the sprite from ending_eggman_turn_frames by its timer (the other sprite
   fields come from the fly-in); at the list's end it starts ending_eggman_scene_fade_out and is removed. */
void ending_eggman_turn(void)
{
	const struct ending_timed_frame *frames = ending_eggman_turn_frames;
	const struct ending_timed_frame *frame = NULL;

	if (current_object->scene_started == 0)
	{
		current_object->scene_started = 1;
		current_object->timer = 0;
		current_object->step = 0;
	}
	current_object->timer++;
	frame = &frames[current_object->step];
	if (frame->end_time == -1)
	{
		start_ending_object(NULL, ending_eggman_scene_fade_out);
		delete_current_object();
		return;
	}
	if (frame->end_time < current_object->timer)
		current_object->step++;
	current_object->sprite_frame = frame->sprite_frame;
	queue_sprite_in_layer(current_object);
}

/* Fades Eggman's scene to black; then it starts ending_close_up_fade_in and ending_eggman_fly_away and is
   removed. */
void ending_eggman_scene_fade_out(void)
{
	struct object *made = NULL;

	if (!ending_fade_done(FADE_TO_BLACK))
		return;
	made = start_ending_object(made, ending_close_up_fade_in);
	made = start_ending_object(made, ending_eggman_fly_away);
	delete_current_object();
}

/* Fades the close-up in from black; removed when the fade is done. */
void ending_close_up_fade_in(void)
{
	if (!ending_fade_done(FADE_FROM_BLACK))
		return;
	delete_current_object();
}

/* Sets up a sprite of the close-up in the middle of the screen. */
static void place_close_up_sprite(struct object *sprite, uint16_t layer, int16_t scale, uint16_t flags, uint16_t frame, uint16_t palette)
{
	sprite->screen_x = 160;
	sprite->screen_y = 112;
	sprite->sprite_layer = layer;
	sprite->sprite_scale = scale;
	sprite->sprite_flags = flags;
	sprite->sprite_frame = frame;
	sprite->sprite_palette = palette;
}

/* The first frame of the close-up: Eggman, his craft and the twinkle, the last two pieces of their own. */
static void start_eggman_fly_away(void)
{
	struct object *craft = NULL, *twinkle = NULL;

	current_object->scene_started = 1;
	current_object->step = 0;
	game->palette_cycle_records[0] = (struct palette_cycle){ .delay = 6, .frame_count = 9 };
	video_planes_set_hidden(VIDEO_PLANE_BITMAP);
	video_planes_hide(VIDEO_PLANE_2);
	game->mixer_middle_layer_blend = LAYER_BLEND_ENDING;
	game->mixer_blend = 0;
	place_close_up_sprite(current_object, 1, SCALE_FULL * 2, 0, PICTURE_ENDING_EGGMAN_EGGMAN_CLOSE_UP, PALETTE_CLOSE_UP);
	craft = allocate_piece();
	current_object->ending.parts[0] = craft;
	place_close_up_sprite(craft, 0, SCALE_FULL * 2, SPRITE_FROM_TOP, PICTURE_ENDING_EGGMAN_CRAFT_CLOSE_UP,
		PALETTE_CLOSE_UP_CRAFT);
	twinkle = object_or_held(allocate_piece(), craft);
	current_object->ending.parts[1] = twinkle;
	place_close_up_sprite(twinkle, 0, 0, 0, PICTURE_ENDING_EGGMAN_TWINKLE_1, PALETTE_TWINKLE);
	queue_sound(SOUND_EGGMAN_LINE_72);
}

/* Eggman and his craft grow smaller, going away. */
static void shrink_eggman(void)
{
	struct object *craft = NULL;
	uint16_t scale_step = 0;

	scale_step = current_object->sprite_scale < SCALE_FULL ? 2 : 3;
	current_object->sprite_scale -= scale_step;
	queue_sprite_in_layer(current_object);
	craft = current_object->ending.parts[0];
	craft->sprite_scale -= scale_step;
	queue_sprite_in_layer(craft);
}

/* The front layer covers the screen and a window table per line cuts the circle out of it. */
static void set_up_circle_wipe(struct object *twinkle)
{
	video_line_effects(VIDEO_LINES_TABLE(20) | VIDEO_LINES_SCROLL(2) | VIDEO_LINES_SELECT(2) | VIDEO_LINES_WINDOW(2));
	video_plane_windows(VIDEO_PLANE_WINDOW(2, 2));
	video_plane_pages(2, VIDEO_PLANE_PAGES(2, 2, 2, 2));
	game->mixer_front_layer_blend = LAYER_BLEND_ENDING;
	game->mixer_blend = 0;
	video_planes_set_hidden(VIDEO_PLANE_1 | VIDEO_PLANE_BITMAP | VIDEO_OUTSIDE_PLANE_2 | VIDEO_WINDOWS_PLANE_2);
	game->front_layer_scroll_x_fraction = 0;
	game->front_layer_scroll_y_fraction = 0;
	game->circle_wipe_radius = 0;
	twinkle->cycle_count = 0;
	video_pages_fill(CIRCLE_LEFT_PAGE, 1, 1);
	video_pages_fill(CIRCLE_RIGHT_PAGE, 1, 0);
}

/* One frame of the circle opening around 160,112: the window edges of half the lines, the other half on the
   next frame; the radius grows by 3 every other frame. */
static void open_circle_wipe(struct object *twinkle)
{
	video_line_place left_entry = {0}, right_entry = {0};
	uint16_t half_width = 0;
	int16_t line_dy = 0, squared = 0;
	int line;

	twinkle->cycle_count++;
	if ((twinkle->cycle_count & 1) != 0)
	{
		left_entry = video_line_at(CIRCLE_LEFT_PAGE, HALF_SCREEN);
		right_entry = video_line_at(CIRCLE_RIGHT_PAGE, HALF_SCREEN);
		game->circle_wipe_line = HALF_SCREEN;
	}
	else
	{
		game->circle_wipe_radius += 3;
		left_entry = video_line_at(CIRCLE_LEFT_PAGE, 0);
		right_entry = video_line_at(CIRCLE_RIGHT_PAGE, 0);
		game->circle_wipe_line = 0;
	}
	for (line = 0; line < HALF_SCREEN; line++)
	{
		line_dy = game->circle_wipe_line - HALF_SCREEN;
		/* a bug of the original, kept: the square is 16 bits signed, so past 32767 it counts as outside */
		squared = game->circle_wipe_radius * game->circle_wipe_radius - line_dy * line_dy;
		if (squared >= 0)
		{
			half_width = square_root(squared);
			game->circle_wipe_left = SCREEN_WIDTH / 2 - half_width;
			game->circle_wipe_right = SCREEN_WIDTH / 2 + half_width;
		}
		else if ((twinkle->cycle_count & 1) != 0
		         ? video_lines_between(video_line_at(CIRCLE_LEFT_PAGE, 0), left_entry) <= game->circle_wipe_radius + HALF_SCREEN
		         : HALF_SCREEN - game->circle_wipe_radius <= video_lines_between(video_line_at(CIRCLE_LEFT_PAGE, 0), left_entry))
		{
			/* a line the circle has passed: open across */
			game->circle_wipe_left = 0;
			game->circle_wipe_right = SCREEN_WIDTH - 1;
		}
		else
		{
			game->circle_wipe_left = 1;
			game->circle_wipe_right = 0;
		}
		if (game->circle_wipe_left <= 0)
			game->circle_wipe_left = 0;
		if (game->circle_wipe_right >= SCREEN_WIDTH - 1)
			game->circle_wipe_right = SCREEN_WIDTH - 1;
		video_line_value(left_entry, game->circle_wipe_left);
		video_line_value(right_entry, game->circle_wipe_right);
		game->circle_wipe_line++;
		video_line_next(&left_entry);
		video_line_next(&right_entry);
	}
}

/* The palette of Eggman's machine: the next of 9, every 6 frames. */
static void cycle_eggman_palette(void)
{
	cycle_palette(&game->palette_cycle_records[0], ending_eggman_cycle_palettes, video_colour_of(EGGMAN_CYCLE_PALETTE, 0), 1);
}

/* Eggman's machine in close-up flying off, the palette cycling; once small: a sound, a twinkle growing
   and shrinking, then a circle opening to the three runners across. */
void ending_eggman_fly_away(void)
{
	struct object *twinkle = NULL, *runner = NULL;

	if (current_object->scene_started == 0)
		start_eggman_fly_away();
	cycle_eggman_palette();
	if (current_object->sprite_scale >= SCALE_FULL / 8)
	{
		shrink_eggman();
		return;
	}
	twinkle = current_object->ending.parts[1];
	switch (current_object->step)
	{
	case TWINKLE_START:
	case TWINKLE_START_2:
		queue_sound(SOUND_FIRE);
		game->front_layer_pages[0] = PAGE_PAIR(2, 2);
		game->front_layer_pages[1] = PAGE_PAIR(2, 2);
		current_object->step = TWINKLE_GROW;
		return;
	case TWINKLE_GROW:
		twinkle->sprite_scale += 5;
		queue_sprite_in_layer(twinkle);
		if (twinkle->sprite_scale >= SCALE_FULL + 16)
			current_object->step = TWINKLE_SHRINK;
		return;
	case TWINKLE_SHRINK:
		twinkle->sprite_scale -= 5;
		if (twinkle->sprite_scale >= 0)
		{
			queue_sprite_in_layer(twinkle);
			return;
		}
		current_object->step = TWINKLE_FREE;
		return;
	case TWINKLE_FREE:
		free_piece(current_object->ending.parts[0]);
		free_piece(current_object->ending.parts[1]);
		current_object->step = CIRCLE_SET_UP;
		return;
	case CIRCLE_SET_UP:
		current_object->step = CIRCLE_OPEN;
		set_up_circle_wipe(twinkle);
		return;
	case CIRCLE_OPEN:
		open_circle_wipe(twinkle);
		if (game->circle_wipe_radius > SCREEN_HEIGHT)
			current_object->step = CIRCLE_DONE;
		return;
	case CIRCLE_DONE:
		runner = start_ending_object(runner, ending_sonic_run_across);
		runner = start_ending_object(runner, ending_ray_run_across);
		start_ending_object(runner, ending_mighty_run_across);
		delete_current_object();
		return;
	}
}

/* The first frame of a runner crossing: the object is the body, and a piece 4 to the left and 26 below,
   one layer down, is the legs. */
static void start_ending_runner_across(uint16_t body_frame, uint16_t leg_frame, uint16_t palette, int16_t scale, uint16_t body_layer)
{
	struct object *legs = NULL;

	current_object->sprite_layer = body_layer;
	current_object->sprite_palette = palette;
	current_object->sprite_frame = body_frame;
	current_object->sprite_scale = scale;
	init_ending_runner_across(current_object);
	legs = allocate_piece();
	current_object->ending.parts[0] = legs;
	legs->sprite_frame = leg_frame;
	legs->sprite_scale = scale;
	legs->sprite_palette = palette;
	legs->sprite_layer = body_layer - 1;
	init_ending_runner_across(legs);
	legs->screen_y += 26;
	legs->screen_x -= 4;
}

/* A frame of a runner crossing: both sprites move on by speed. */
static void move_runner_across(int speed)
{
	struct object *legs = NULL;

	animate_ending_runner_across();
	legs = current_object->ending.parts[0];
	current_object->screen_x += speed;
	legs->screen_x += speed;
}

/* Sonic crossing the screen first: body on layer 1, legs on layer 0, 5 pixels a frame. After 120 frames
   the ending is finished. */
void ending_sonic_run_across(void)
{
	if (current_object->scene_started != 0)
	{
		current_object->ending.run_frames++;
		if (current_object->ending.run_frames >= 120)
			game->ending_finished = 1;
		move_runner_across(5);
		return;
	}
	start_ending_runner_across(PICTURE_ENDING_SONIC_RUN_ACROSS_BODY, PICTURE_ENDING_SONIC_RUN_ACROSS_LEGS,
		PALETTE_SONIC_ACROSS, SCALE_FULL, 1);
	current_object->ending.body_frames = ending_sonic_body_frames;
	current_object->ending.leg_frames = ending_sonic_leg_frames;
	current_object->ending.run_frames = 0;
}

/* Ray crossing the screen behind Sonic: a little smaller, body on layer 3, legs on layer 2, 4 pixels a
   frame. */
void ending_ray_run_across(void)
{
	if (current_object->scene_started != 0)
	{
		move_runner_across(4);
		return;
	}
	start_ending_runner_across(PICTURE_ENDING_RAY_RUN_ACROSS_BODY, PICTURE_ENDING_RAY_RUN_ACROSS_LEGS,
		PALETTE_RAY_ACROSS, 240, 3);
	current_object->ending.body_frames = ending_ray_body_frames;
	current_object->ending.leg_frames = ending_ray_leg_frames;
}

/* Mighty crossing the screen last: smaller still, body on layer 4, legs on layer 3, 3 pixels a frame. */
void ending_mighty_run_across(void)
{
	if (current_object->scene_started != 0)
	{
		move_runner_across(3);
		return;
	}
	start_ending_runner_across(PICTURE_ENDING_MIGHTY_RUN_ACROSS_BODY, PICTURE_ENDING_MIGHTY_RUN_ACROSS_LEGS,
		PALETTE_MIGHTY_ACROSS, 224, 4);
	current_object->ending.body_frames = ending_mighty_body_frames;
	current_object->ending.leg_frames = ending_mighty_leg_frames;
}

/* Sets up one sprite of a runner across (the body or the legs): at 0,104, in palette group 1, mirrored.
   The runner is marked set up and its counters cleared. */
void init_ending_runner_across(struct object *sprite)
{
	current_object->scene_started = 1;
	current_object->timer = 0;
	current_object->cycle_count = 0;
	sprite->screen_y = 104;
	sprite->screen_x = 0;
	sprite->sprite_palette |= PALETTE_GROUP_1;
	sprite->sprite_flags = SPRITE_FLIP_X | SPRITE_OPAQUE;
}

/* Draws a runner crossing the screen: the body frame changes every 4 frames between two, the legs go round
   four frames, one a frame. At screen x 768 both go back to 0. */
void animate_ending_runner_across(void)
{
	const uint16_t *leg_frame = NULL;
	struct object *legs = NULL;

	current_object->timer++;
	current_object->cycle_count++;
	current_object->timer %= 8;
	current_object->cycle_count %= 4;
	leg_frame = current_object->ending.leg_frames + current_object->cycle_count;
	current_object->sprite_frame = current_object->ending.body_frames[current_object->timer / 4];
	queue_sprite_in_layer(current_object);
	legs = current_object->ending.parts[0];
	legs->sprite_frame = *leg_frame;
	queue_sprite_in_layer(legs);
	if (current_object->screen_x >= 768)
	{
		legs->screen_x = 0;
		current_object->screen_x = 0;
	}
}
