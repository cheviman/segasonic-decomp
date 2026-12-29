/**
 *    Name:        stage/layers.c
 *    Description: the stage's background: the palettes animated per stage, the palette sets and the backdrop, and the four tilemap layers (pictures, mixing, per-stage scroll)
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

/* a layer's blend setting: the layers it blends with */
#define BLEND_WITH_GROUND 0x80u
#define BLEND_WITH_MIDDLE 0x100u
#define BLEND_WITH_FRONT  0x200u
#define BLEND_WITH_FAR    0x400u
#define BLEND_WITH_BITMAP 0x800u

#define MIXER_BLEND_LOW 0xFFu        /* and what is under them */
#define MIXER_BLEND_AMOUNT_3 0xB00u  /* blending on, amount 3 */
#define MIXER_BLEND_STAGE_06 0xA4u   /* stage 6's background: colours go to both halves of the palette */

#define EVERY_PLANE (VIDEO_PLANE_0 | VIDEO_PLANE_1 | VIDEO_PLANE_2 | VIDEO_PLANE_3 | VIDEO_PLANE_TEXT | VIDEO_PLANE_BITMAP)
/* stage 6's background planes: the ground and far layers and the text, drawn outside the windows too */
#define STAGE_06_PLANES (VIDEO_PLANE_0 | VIDEO_PLANE_3 | VIDEO_PLANE_TEXT | VIDEO_OUTSIDE_PLANE_0 | VIDEO_OUTSIDE_PLANE_1)

#define LAYER_WRAP_X 1023u  /* a plane's 2 x 2 pages: 1024 x 512 pixels */
#define LAYER_WRAP_Y 511u
#define SHAKE_PIXEL 256     /* a pixel of stage_06_shake */

#define ROW_SCROLL_WAVE_STEPS 128
#define ROW_SCROLL_PAGE_0 42u /* the tile pages of the front layer's two row scroll tables */
#define ROW_SCROLL_PAGE_1 40u

/* a colour the forest's palettes bring, by its number, and what it is once they are in */
#define FOREST_COLOUR_NUMBER 0x61D0u
#define FOREST_COLOUR 0x7B0u

#define FAR_MARK_COLOUR 0xF70u /* the other colour 0 that goes with the far layer's marked cells */

/* the palettes (rows of 16 colours) that the animations write */
enum animated_palettes
{
	PALETTE_ROW_STAGE_04 = 0x428,
	PALETTE_ROW_STAGE_06_CYCLE_0 = 0x41D,
	PALETTE_ROW_STAGE_06_CYCLE_1 = 0x420,
	PALETTE_ROW_STAGE_09 = 0x445,
	PALETTE_ROW_STAGE_10_0 = 0x452,
	PALETTE_ROW_STAGE_10_1 = 0x453,
	PALETTE_ROW_STAGE_12 = 0x440,
	PALETTE_ROW_STAGES_13_14 = 0x446,
	PALETTE_ROW_STAGE_15_0 = 0x449,
	PALETTE_ROW_STAGE_15_1 = 0x448,
	PALETTE_ROW_STAGE_16_0 = 0x45A,
	PALETTE_ROW_STAGE_16_1 = 0x44A,
	PALETTE_ROW_GROUND_PICTURE = 0x45F,
	PALETTE_ROW_STAGE = 0x5C0,
};

/* the backdrop's colours */
enum backdrop
{
	BACKDROP_STAGES_03_07 = 0x200,
	BACKDROP_STAGES_09_19 = 0x6212,
	BACKDROP_UNUSED = 0x19AA,
};

/* The pages of a plane's 2 x 2 map, a byte each. */
void set_plane_pages(uint16_t *pages, uint8_t top_left, uint8_t top_right, uint8_t bottom_left, uint8_t bottom_right)
{
	pages[0] = top_left | top_right << 8;
	pages[1] = bottom_left | bottom_right << 8;
}

/* Four bytes of a 2 x 2 block of a table with rows of width bytes, the first in the low byte. */
uint32_t block_of_bytes(const uint8_t *block, int width)
{
	return block[0] | block[1] << 8 | block[width] << 16 | block[width + 1] * (1u << 24);
}

/* The cloudy horizon and the forest, palette set 1, once its palettes are in. */
static void show_stage_06_forest(void)
{

	if (game->mixer_blend != MIXER_BLEND_STAGE_06)
	{
		game->mixer_blend = MIXER_BLEND_STAGE_06;
		return;
	}
	load_default_palettes();
	load_palette_set_and_backdrop(1u);
	if (video_colour_at(FOREST_COLOUR_NUMBER) != FOREST_COLOUR)
	{
		game->mixer_blend = MIXER_BLEND_STAGE_06;
		return;
	}
	game->camera_x = 0;
	game->camera_y = -FIXED(96);
	update_camera_view();
	game->far_layer_scroll_x_int = 0u;
	game->far_layer_scroll_y_int = 0u;
	game->middle_layer_scroll_x = 0u;
	game->middle_layer_scroll_y = 0u;
	game->ground_layer_scroll_x = 0u;
	game->ground_layer_scroll_y = -FIXED(96);
	video_planes_hide(EVERY_PLANE);
	run_layer_script(cloudy_horizon_script);
	run_layer_script(stage_06_forest_script);
	set_plane_pages(game->far_layer_pages, 0, 0, 0, 0);
	set_plane_pages(game->ground_layer_pages, 5, 5, 5, 5);
	video_planes_show(STAGE_06_PLANES);
	game->stage_06_background_step++;
}

/* The upper jaw on the ground layer and the lower one on the far layer, above and below the screen. */
static void show_stage_06_jaws(void)
{

	video_planes_hide(EVERY_PLANE);
	game->mixer_blend &= MIXER_BLEND_HIGH;
	run_layer_script(clear_tile_page_00_script);
	run_layer_script(stage_06_upper_jaw_script);
	run_layer_script(clear_tile_page_0a_script);
	run_layer_script(stage_06_lower_jaw_script);
	set_plane_pages(game->ground_layer_pages, 1, 0, 0, 0);
	set_plane_pages(game->far_layer_pages, 6, 0, 0, 0);
	video_planes_show(STAGE_06_PLANES);
	game->ground_layer_scroll_x_int = 0u;
	game->ground_layer_scroll_y_int = 144u;
	game->far_layer_scroll_x_int = 0u;
	game->far_layer_scroll_y_int = -144;
	video_plane_mixing(VIDEO_PLANE_0, mixer_defaults->layer[1] | VIDEO_MIXING(15u, 0u, 0u));
	video_plane_mixing(VIDEO_PLANE_3, mixer_defaults->layer[4] | VIDEO_MIXING(15u, 0u, 0u));
	game->stage_06_background_step++;
}

/* Closes the jaws over the screen, 16 pixels a frame each; once shut, the shake and its sound. */
static void close_stage_06_jaws(void)
{
	int16_t upper = 0, lower = 0; /* how far each jaw still is, signed */

	game->ground_layer_scroll_y_int -= 16u;
	upper = game->ground_layer_scroll_y_int;
	if (upper <= 0)
		game->ground_layer_scroll_y_int = 0u;
	game->far_layer_scroll_y_int += 16u;
	lower = game->far_layer_scroll_y_int;
	if (lower >= 0)
		game->far_layer_scroll_y_int = 0u;
	if ((game->ground_layer_scroll_y_int | game->far_layer_scroll_y_int) != 0u)
		return;
	game->stage_06_background_step = BACKGROUND_SHAKE;
	game->stage_06_shake = 8 * SHAKE_PIXEL;
	game->stage_06_shake_sign = 0;
	play_sound(SOUND_CLANK);
}

/* A palette set's cycle from its start: 6 frames of palettes, one every delay + 1 frames, to rows rows
   at colour. */
static void start_palette_set_cycle(struct palette_set_cycle *cycle_set, uint32_t colour, const void *frames, uint8_t delay, uint8_t rows)
{
	cycle_set->dest = video_colour_number(video_colour_of(colour, 0u));
	cycle_set->frames = frames;
	cycle_set->timer = delay;
	cycle_set->delay = delay;
	cycle_set->rows_left = rows;
	cycle_set->rows = rows;
	cycle_set->frame = 0;
	cycle_set->frame_count = 6;
}

/* The cloudy horizon and the island tower, with its two palette cycles ready. */
static void show_stage_06_island_tower(void)
{

	game->mixer_blend &= MIXER_BLEND_HIGH;
	game->mixer_blend |= MIXER_BLEND_STAGE_06;
	start_palette_set_cycle(&game->palette_set_cycles[0], PALETTE_ROW_STAGE_06_CYCLE_0, stage_06_cycle_palettes_0, 2u, 3u);
	start_palette_set_cycle(&game->palette_set_cycles[1], PALETTE_ROW_STAGE_06_CYCLE_1, stage_06_cycle_palettes_1, 7u, 2u);
	game->camera_x = 0;
	game->camera_y = 0;
	update_camera_view();
	game->far_layer_scroll_x_int = 0u;
	game->far_layer_scroll_y_int = 0u;
	game->ground_layer_scroll_x_int = 0u;
	game->ground_layer_scroll_y_int = 0u;
	video_planes_hide(EVERY_PLANE);
	run_layer_script(cloudy_horizon_script);
	run_layer_script(stage_06_island_tower_script);
	set_plane_pages(game->far_layer_pages, 0, 1, 2, 3);
	set_plane_pages(game->ground_layer_pages, 5, 6, 7, 8);
	video_planes_show(STAGE_06_PLANES);
	video_plane_mixing(VIDEO_PLANE_0, mixer_defaults->layer[1]);
	video_plane_mixing(VIDEO_PLANE_3, mixer_defaults->layer[4]);
	game->stage_06_background_step++;
}

/* Runs the island tower's two palette cycles to their ends; both start again when two rolls of 0-15 in a
   row come out at 2 or less. */
static void cycle_stage_06_tower_palettes(void)
{
	int rolls = 0;

	if (game->palette_set_cycles[0].frame != 0)
	{
		cycle_palette_set(&game->palette_set_cycles[0]);
		cycle_palette_set(&game->palette_set_cycles[1]);
		return;
	}
	if (game->palette_set_cycles[1].frame != 0)
	{
		cycle_palette_set(&game->palette_set_cycles[1]);
		return;
	}
	for (rolls = 0; rolls < 2; rolls++)
	{
		if (next_random() % 16u > 2)
			return;
	}
	cycle_palette_set(&game->palette_set_cycles[0]);
	cycle_palette_set(&game->palette_set_cycles[1]);
}

/* The shake after the jaws shut: the ground and far layers up and down on alternate frames, dying away. */
static void shake_stage_06(void)
{
	uint16_t shake_y = 0;
	int16_t previous_shake = 0;

	if (game->stage_06_shake == 0u)
		return;
	previous_shake = game->stage_06_shake;
	game->stage_06_shake = previous_shake - SHAKE_PIXEL / 2;
	if (previous_shake < SHAKE_PIXEL / 2)
		game->stage_06_shake = 0u;
	shake_y = game->stage_06_shake / SHAKE_PIXEL;
	game->stage_06_shake_sign = game->stage_06_shake_sign == 0 ? -1 : 0;
	if (game->stage_06_shake_sign != 0)
		shake_y = -shake_y;
	game->ground_layer_scroll_y_int = shake_y;
	game->far_layer_scroll_y_int = shake_y;
}

/* The stage 6 opening's background, by stage_06_background_step: the cloudy horizon and the forest
   drifting sideways; the upper and lower jaws drawn and closed over the screen, then a shake dying away;
   the horizon and the island tower with two palette cycles started at random. */
void update_stage_06_background(void)
{
	switch (game->stage_06_background_step)
	{
	case BACKGROUND_START:
	case BACKGROUND_START_2:
		game->mixer_blend &= MIXER_BLEND_HIGH;
		game->mixer_blend |= MIXER_BLEND_STAGE_06;
		game->camera_x = 0;
		game->camera_y = 0;
		update_camera_view();
		game->stage_06_background_step++;
		return;
	case BACKGROUND_FOREST:
		show_stage_06_forest();
		return;
	case BACKGROUND_DRIFT:
		game->ground_layer_scroll_x -= FIXED(1) / 8;
		game->middle_layer_scroll_x -= FIXED(1) / 16;
		game->far_layer_scroll_x_int = game->middle_layer_scroll_x >> 16;
		/* x's sign, one word over: the far layer's y fraction */
		game->far_layer_scroll_y_fraction = game->middle_layer_scroll_x >> 31 != 0u ? UINT16_MAX : 0u;
		return;
	case BACKGROUND_JAWS:
		show_stage_06_jaws();
		return;
	case BACKGROUND_CLOSE_JAWS:
		close_stage_06_jaws();
		return;
	case BACKGROUND_ISLAND_TOWER:
		show_stage_06_island_tower();
		return;
	case BACKGROUND_TOWER_CYCLES:
		cycle_stage_06_tower_palettes();
		return;
	case BACKGROUND_SHAKE:
		shake_stage_06();
		return;
	}
}

/* Runs the stage's palette animation: animate_palette_stage_04, _09, _0a, _0c,
   animate_palette_stage_0d_0e (stages 13 and 14), _0f or _10; the other stages have none. */
void animate_stage_palette(void)
{
	switch (game->stage)
	{
	case STAGE_LANDSLIDE_LIMBO:
		animate_palette_stage_04();
		return;
	case STAGE_ICY_ISLE:
		animate_palette_stage_09();
		return;
	case STAGE_DESERT_DODGE:
		animate_palette_stage_0a();
		return;
	case STAGE_EGGMANS_TOWER_2:
		animate_palette_stage_0c();
		return;
	case STAGE_EGGMANS_TOWER_3:
	case STAGE_EGGMANS_TOWER_4:
		animate_palette_stage_0d_0e();
		return;
	case STAGE_EGGMANS_TOWER_5:
		animate_palette_stage_0f();
		return;
	case STAGE_WILD_WATER_WAYS:
		animate_palette_stage_10();
		return;
	}
}

/* One of the two palette cycles of a stage (record 0 or 1): every delay frames the next of frames
   palettes of rows rows, from source to the colour row colour. */
static void animate_palette_cycle(uint32_t record, uint8_t delay, int8_t frames, const struct palette_row *palettes, uint32_t colour,
	uint32_t rows)
{
	struct palette_cycle *cycle = &game->palette_cycle_records[record];

	cycle->delay = delay;
	cycle->frame_count = frames;
	cycle_palette(cycle, palettes, video_colour_of(colour, 0u), rows);
}

/* Stage 16's palette animation: stage_10_cycle_palettes_0, 8 frames of 6 rows every 6, and
   stage_10_cycle_palettes_1, 8 of 1 row every 4. */
void animate_palette_stage_10(void)
{
	animate_palette_cycle(0, 6, 8, stage_10_cycle_palettes_0, PALETTE_ROW_STAGE_16_0, 6);
	animate_palette_cycle(1, 4, 8, stage_10_cycle_palettes_1, PALETTE_ROW_STAGE_16_1, 1);
}

/* Stage 12's palette animation: stage_0c_cycle_palettes, 8 frames of 1 row every 6. */
void animate_palette_stage_0c(void)
{
	animate_palette_cycle(0, 6, 8, stage_0c_cycle_palettes, PALETTE_ROW_STAGE_12, 1);
}

/* The palette animation of stages 13 and 14: stage_0d_0e_cycle_palettes, 8 frames of 1 row every 6. */
void animate_palette_stage_0d_0e(void)
{
	animate_palette_cycle(0, 6, 8, stage_0d_0e_cycle_palettes, PALETTE_ROW_STAGES_13_14, 1);
}

/* Stage 15's palette animation: stage_0f_cycle_palettes_0, 6 frames of 3 rows every 12, and
   stage_0f_cycle_palettes_1, 6 of 1 row every 6. */
void animate_palette_stage_0f(void)
{
	animate_palette_cycle(0, 12, 6, stage_0f_cycle_palettes_0, PALETTE_ROW_STAGE_15_0, 3);
	animate_palette_cycle(1, 6, 6, stage_0f_cycle_palettes_1, PALETTE_ROW_STAGE_15_1, 1);
}

/* Stage 10's palette animation: stage_0a_cycle_palettes_0, 6 frames of 1 row every 5, and
   stage_0a_cycle_palettes_1, 10 of 9 rows every 5. */
void animate_palette_stage_0a(void)
{
	animate_palette_cycle(0, 5, 6, stage_0a_cycle_palettes_0, PALETTE_ROW_STAGE_10_0, 1);
	animate_palette_cycle(1, 5, 10, stage_0a_cycle_palettes_1, PALETTE_ROW_STAGE_10_1, 9);
}

/* Stage 9's palette animation: stage_09_cycle_palettes, 7 frames of 2 rows every 3. */
void animate_palette_stage_09(void)
{
	animate_palette_cycle(0, 3, 7, stage_09_cycle_palettes, PALETTE_ROW_STAGE_09, 2);
}

/* Stage 4's palette animation: stage_04_cycle_palettes, 8 frames every 4, each to 2 rows. */
void animate_palette_stage_04(void)
{
	animate_palette_cycle(0, 4, 8, stage_04_cycle_palettes, PALETTE_ROW_STAGE_04, 2);
}

/* Steps the palette cycle at cycle: every delay frames it queues the next 16-colour frame of palettes
   to the rows at dest, 16 colours apart, back to the first after
   frame_count. */
void cycle_palette(struct palette_cycle *cycle, const struct palette_row *palettes, video_colour_place dest, uint32_t rows)
{
	const struct palette_row *source = palettes + cycle->frame;

	if (cycle->timer <= 0)
	{
		cycle->timer = cycle->delay;
		do
		{
			queue_vblank_copy(source, dest);
			video_colour_step(&dest, 16u);
			rows--;
		} while (rows != 0u);
		cycle->frame++;
		if (cycle->frame_count <= cycle->frame)
			cycle->frame = 0;
	}
	cycle->timer--;
}

/* Steps a palette set's cycle: every delay + 1 frames it
   queues the next 16-colour frame of its palettes to each of its rows, 16 colours apart, back to the
   first after frame_count. */
void cycle_palette_set(struct palette_set_cycle *cycle_set)
{
	const struct palette_row *palettes = cycle_set->frames;
	video_colour_place dest = {0};

	if (cycle_set->timer != 0u)
	{
		cycle_set->timer--;
		if (cycle_set->frame_count <= cycle_set->frame)
			cycle_set->frame = 0;
		return;
	}
	cycle_set->timer = cycle_set->delay;
	cycle_set->rows_left = cycle_set->rows;
	do
	{
		dest = video_colour_place_of(video_colour_number_after(cycle_set->dest, (cycle_set->rows - cycle_set->rows_left) * 16));
		queue_vblank_copy(palettes + cycle_set->frame, dest);
		if (cycle_set->rows_left != 0u)
			cycle_set->rows_left--;
	} while (cycle_set->rows_left != 0u);
	cycle_set->frame++;
	cycle_set->timer--;
	if (cycle_set->frame_count <= cycle_set->frame)
		cycle_set->frame = 0;
}

/* load_palette_set_and_backdrop for the current stage. */
void load_stage_palette_set(void)
{
	load_palette_set_and_backdrop(game->stage);
}

/* Loads palette set set: its tile bank from stage_tile_bank_bits, its palette list from
   stage_palette_sets, the backdrop as one colour, and the backdrop's colour by the current stage, not set:
   one colour in stages 3 and 7, another in 9 and 19, else 0. */
void load_palette_set_and_backdrop(uint32_t set)
{
	const uint8_t *banks = stage_tile_bank_bits;

	video_mode_clear(VIDEO_MODE_TILE_BANK);
	video_mode_set(banks[set] << 10);
	game->vblank_copies_pending = 0u;
	game->vblank_copy_count = 0u;
	load_palette_list(stage_palette_sets[set]);
	video_backdrop_table_set(VIDEO_BACKDROP_BANK(1u));
	switch (game->stage)
	{
	case STAGE_TOWER_TOP:
	case STAGE_1:
	case STAGE_2:
	case STAGE_LANDSLIDE_LIMBO:
	case STAGE_CAGE:
	case STAGE_OPENING:
	case STAGE_VOLCANIC_VAULT:
	case STAGE_DESERT_DODGE:
	case STAGE_EGGMANS_TOWER_1:
	case STAGE_EGGMANS_TOWER_2:
	case STAGE_EGGMANS_TOWER_3:
	case STAGE_EGGMANS_TOWER_4:
	case STAGE_EGGMANS_TOWER_5:
	case STAGE_WILD_WATER_WAYS:
	case STAGE_ESCAPE:
	case STAGE_18:
		video_backdrop_colour(0u);
		break;
	case STAGE_TRAP_TOWER:
	case STAGE_HOW_TO_PLAY:
		video_backdrop_colour(BACKDROP_STAGES_03_07);
		break;
	case STAGE_ICY_ISLE:
	case STAGE_19:
		video_backdrop_colour(BACKDROP_STAGES_09_19);
		break;
	}
}

/* Unused: the backdrop's colour = BACKDROP_UNUSED, a case of load_palette_set_and_backdrop's stage switch that no
   stage uses. */
void set_unused_backdrop_colour(void)
{
	video_backdrop_colour(BACKDROP_UNUSED);
}

/* Prepares a full-screen picture on the ground layer: display off for 3 frames, the other tile bank, the
   tile_bank_1_palette_list palettes, only the ground layer and the text layer on, the ground layer scroll 0 and pages 0. */
void init_ground_layer_picture_screen(void)
{

	video_display_off();
	game->display_off_frames = 3u;
	video_mode_clear(VIDEO_MODE_TILE_BANK);
	video_mode_set(VIDEO_MODE_TILE_BANK);
	game->vblank_copies_pending = 0u;
	game->vblank_copy_count = 0u;
	load_palette_list(tile_bank_1_palette_list);
	video_planes_set_hidden(VIDEO_PLANE_1 | VIDEO_PLANE_2 | VIDEO_PLANE_3 | VIDEO_PLANE_BITMAP);
	game->ground_layer_scroll_x_int = 0u;
	game->ground_layer_scroll_y_int = 0u;
	set_plane_pages(game->ground_layer_pages, 0, 0, 0, 0);
}

/* Unused: init_ground_layer_picture_screen, then winners_dont_use_drugs_script on page 0: the "WINNERS DON'T USE
   DRUGS" screen with the FBI seal. */
void show_winners_dont_use_drugs_screen(void)
{
	init_ground_layer_picture_screen();

	run_layer_script(winners_dont_use_drugs_script);
}

/* Unused: init_ground_layer_picture_screen, then recycle_it_script on page 0: the "RECYCLE IT, DON'T TRASH IT!"
   screen with the EPA seal. */
void show_recycle_it_screen(void)
{
	init_ground_layer_picture_screen();

	run_layer_script(recycle_it_script);
}

/* init_ground_layer_picture_screen, then the ground layer on page 1 with a repeating pattern of Sonic heads
   (sonic_head_pattern_script) in its own 16 colours (ground_layer_picture_palette): the background of the ranking and PLAYER SELECT screens. */
void show_ground_layer_picture(void)
{
	init_ground_layer_picture_screen();

	set_plane_pages(game->ground_layer_pages, 1, 1, 1, 1);
	run_layer_script(sonic_head_pattern_script);
	queue_vblank_copy(ground_layer_picture_palette, video_colour_of(PALETTE_ROW_GROUND_PICTURE, 0u));
}

/* The stage's layer mixing: the four tile layers' priorities (stage_layer_priorities), which of them are
   hidden (stage_layer_disables) and their line scrolling (stage_rowscroll_settings). */
void set_stage_layer_mixing(void)
{
	const uint8_t *priorities = stage_layer_priorities[game->stage];
	uint32_t i = 0;

	for (i = 0; i < 4; i++)
		video_plane_mixing(VIDEO_PLANE_0 << i, priorities[i] + VIDEO_MIXING(0u, 0u, 2u));
	video_planes_show(VIDEO_PLANE_0 | VIDEO_PLANE_1 | VIDEO_PLANE_2 | VIDEO_PLANE_3);
	video_planes_hide(stage_layer_disables[game->stage]);
	video_line_effects(stage_rowscroll_settings[game->stage]);
}

/* Puts the middle layer on tile pages 15-18 and clears them, then sets the stage's blending: one setting for stages 9
   and 19, one for stage 16, one for the rest. */
void init_middle_layer(void)
{

	set_plane_pages(game->middle_layer_pages, 15, 16, 17, 18);
	run_layer_script(clear_tile_page_0f_script);
	run_layer_script(clear_tile_page_10_script);
	run_layer_script(clear_tile_page_11_script);
	run_layer_script(clear_tile_page_12_script);
	switch (game->stage)
	{
	case STAGE_TOWER_TOP:
	case STAGE_1:
	case STAGE_2:
	case STAGE_TRAP_TOWER:
	case STAGE_LANDSLIDE_LIMBO:
	case STAGE_CAGE:
	case STAGE_OPENING:
	case STAGE_HOW_TO_PLAY:
	case STAGE_VOLCANIC_VAULT:
	case STAGE_DESERT_DODGE:
	case STAGE_EGGMANS_TOWER_1:
	case STAGE_EGGMANS_TOWER_2:
	case STAGE_EGGMANS_TOWER_3:
	case STAGE_EGGMANS_TOWER_4:
	case STAGE_EGGMANS_TOWER_5:
	case STAGE_ESCAPE:
	case STAGE_18:
		game->mixer_middle_layer_blend &= ~BLEND_WITH_GROUND;
		return;
	case STAGE_ICY_ISLE:
	case STAGE_19:
		game->mixer_ground_layer_blend &= ~(BLEND_WITH_GROUND | BLEND_WITH_MIDDLE | BLEND_WITH_FRONT | BLEND_WITH_FAR);
		game->mixer_middle_layer_blend &= ~(BLEND_WITH_GROUND | BLEND_WITH_MIDDLE | BLEND_WITH_FRONT | BLEND_WITH_FAR);
		game->mixer_front_layer_blend &= ~(BLEND_WITH_GROUND | BLEND_WITH_MIDDLE | BLEND_WITH_FRONT | BLEND_WITH_FAR);
		game->mixer_far_layer_blend &= ~(BLEND_WITH_GROUND | BLEND_WITH_MIDDLE | BLEND_WITH_FRONT | BLEND_WITH_FAR);
		game->mixer_ground_layer_blend |= BLEND_WITH_MIDDLE;
		return;
	case STAGE_WILD_WATER_WAYS:
		game->mixer_ground_layer_blend |= BLEND_WITH_MIDDLE;
		game->mixer_blend |= MIXER_BLEND_AMOUNT_3;
		game->mixer_middle_layer_blend &= ~(BLEND_WITH_MIDDLE | BLEND_WITH_FRONT | BLEND_WITH_FAR | BLEND_WITH_BITMAP);
		game->mixer_middle_layer_blend &= ~BLEND_WITH_GROUND;
		return;
	}
	unreachable();
}

/* The middle layer follows the camera in stages 3, 7, 8, 9, 10, 11 and 16; in the other stages it stays put. */
void update_middle_layer_scroll(void)
{
	switch (game->stage)
	{
	case STAGE_TRAP_TOWER:
	case STAGE_HOW_TO_PLAY:
	case STAGE_VOLCANIC_VAULT:
	case STAGE_ICY_ISLE:
	case STAGE_DESERT_DODGE:
	case STAGE_EGGMANS_TOWER_1:
	case STAGE_WILD_WATER_WAYS:
		set_middle_layer_scroll_to_camera();
		break;
	}
}

/* The middle layer's scroll = the camera's position in whole pixels (camera_x_pixels, camera_y_pixels). */
void set_middle_layer_scroll_to_camera(void)
{
	game->middle_layer_scroll_x_int = game->camera_x_pixels;
	game->middle_layer_scroll_y_int = game->camera_y_pixels;
}

/* Fills the front layer's two row scroll tables, 256 lines each, with a sine wave two periods long. */
static void fill_row_scroll_waves(void)
{
	uint32_t table = 0, i = 0;
	video_line_place line = {0};

	game->row_scroll_wave_step = 0u;
	for (table = 0; table < 2; table++)
	{
		line = video_line_at(table == 0u ? ROW_SCROLL_PAGE_0 : ROW_SCROLL_PAGE_1, 0u);
		for (i = 0; i < 256; i++)
		{
			game->row_scroll_wave_step %= ROW_SCROLL_WAVE_STEPS;
			video_line_value(line, sine_table[game->row_scroll_wave_step * 8] >> 13);
			game->row_scroll_wave_step++;
			video_line_next(&line);
		}
	}
}

/* The front layer blends with the ground layer, at amount 3. */
static void blend_front_layer(void)
{
	game->mixer_front_layer_blend |= BLEND_WITH_GROUND;
	game->mixer_blend &= MIXER_BLEND_LOW;
	game->mixer_blend |= MIXER_BLEND_AMOUNT_3;
}

/* Puts the front layer on tile pages 10-13 and clears them, then sets the stage's blending; in stages 1 and 2 it
   also fills the row scroll tables with a wave and blends the front layer, as stage 4 does without the wave. */
void init_front_layer(void)
{

	set_plane_pages(game->front_layer_pages, 10, 11, 12, 13);
	run_layer_script(clear_tile_page_0a_script);
	run_layer_script(clear_tile_page_0b_script);
	run_layer_script(clear_tile_page_0c_script);
	run_layer_script(clear_tile_page_0d_script);
	switch (game->stage)
	{
	case STAGE_TOWER_TOP:
	case STAGE_ESCAPE:
	case STAGE_18:
		game->mixer_front_layer_blend &= ~BLEND_WITH_GROUND;
		return;
	case STAGE_1:
	case STAGE_2:
		fill_row_scroll_waves();
		blend_front_layer();
		return;
	case STAGE_TRAP_TOWER:
	case STAGE_CAGE:
	case STAGE_OPENING:
	case STAGE_HOW_TO_PLAY:
	case STAGE_VOLCANIC_VAULT:
	case STAGE_ICY_ISLE:
	case STAGE_DESERT_DODGE:
	case STAGE_EGGMANS_TOWER_1:
	case STAGE_EGGMANS_TOWER_2:
	case STAGE_EGGMANS_TOWER_3:
	case STAGE_EGGMANS_TOWER_4:
	case STAGE_EGGMANS_TOWER_5:
		game->mixer_front_layer_blend &= ~BLEND_WITH_GROUND;
		return;
	case STAGE_LANDSLIDE_LIMBO:
		blend_front_layer();
		return;
	case STAGE_WILD_WATER_WAYS:
	case STAGE_19:
		game->mixer_front_layer_blend &= ~(BLEND_WITH_MIDDLE | BLEND_WITH_FRONT | BLEND_WITH_FAR | BLEND_WITH_BITMAP);
		return;
	}
	unreachable();
}

/* Scrolls the front layer by stage: with the camera in stages 1, 2, 9, 10, 16 and 19, and in its own way in stages
   3, 7 and 4; elsewhere it stays put. */
void update_front_layer_scroll(void)
{
	switch (game->stage)
	{
	case STAGE_1:
	case STAGE_2:
	case STAGE_ICY_ISLE:
	case STAGE_DESERT_DODGE:
	case STAGE_WILD_WATER_WAYS:
	case STAGE_19:
		set_front_layer_scroll_to_camera();
		break;
	case STAGE_TRAP_TOWER:
	case STAGE_HOW_TO_PLAY:
		set_front_layer_scroll_stages_03_07();
		break;
	case STAGE_LANDSLIDE_LIMBO:
		set_front_layer_scroll_stage_04();
		break;
	}
}

/* The front layer's scroll = the camera's position in whole pixels (camera_x_pixels, camera_y_pixels). */
void set_front_layer_scroll_to_camera(void)
{
	game->front_layer_scroll_x_int = game->camera_x_pixels;
	game->front_layer_scroll_y_int = game->camera_y_pixels;
}

/* Stages 3 and 7: the front layer on pages 10-13, scrolled with the camera, 16 further in x and y once
   scroll_position reaches 37209. */
void set_front_layer_scroll_stages_03_07(void)
{
	set_plane_pages(game->front_layer_pages, 10, 11, 12, 13);
	game->front_layer_scroll_x_int = game->camera_x >> 16;
	game->front_layer_scroll_y_int = game->camera_y >> 16;
	if (game->scroll_position >= 37209)
	{
		game->front_layer_scroll_x_int = game->camera_x_pixels + 16;
		game->front_layer_scroll_y_int = game->camera_y_pixels + 16;
	}
}

/* Stage 4: the front layer on pages 10-13, scrolled with the camera. */
void set_front_layer_scroll_stage_04(void)
{
	set_plane_pages(game->front_layer_pages, 10, 11, 12, 13);
	set_front_layer_scroll_to_camera();
}

/* The far layer on the given pages, at scroll 0. */
static void show_far_layer_pages(uint8_t top_left, uint8_t top_right, uint8_t bottom_left, uint8_t bottom_right)
{
	set_plane_pages(game->far_layer_pages, top_left, top_right, bottom_left, bottom_right);
	game->far_layer_scroll_x_int = 0u;
	game->far_layer_scroll_y_int = 0u;
}

/* Draws the far layer for the stage and sets far_layer_block_map_width (stage_far_layer_widths): the default script with
   set_far_layer_page_5_flags in stages 0-3, 5-7, 17 and 18, the stages' own scripts in 4, 8 (also 19), 10
   and 12-16, cleared pages 5-8 in 9 and 11; then its pages, mostly with the scroll at 0. */
void init_far_layer(void)
{
	const uint32_t stage = game->stage;

	game->far_layer_block_map_width = stage_far_layer_widths[stage];
	switch (stage)
	{
	case STAGE_TOWER_TOP:
	case STAGE_1:
	case STAGE_2:
	case STAGE_TRAP_TOWER:
	case STAGE_CAGE:
	case STAGE_OPENING:
	case STAGE_HOW_TO_PLAY:
	case STAGE_ESCAPE:
	case STAGE_18:
		run_layer_script(default_far_layer_script);
		show_far_layer_pages(5, 5, 6, 6);
		set_far_layer_page_5_flags();
		return;
	case STAGE_LANDSLIDE_LIMBO:
		run_layer_script(stage_04_far_layer_script);
		run_layer_script(stage_04_far_layer_fill_script);
		show_far_layer_pages(5, 5, 6, 6);
		return;
	case STAGE_VOLCANIC_VAULT:
	case STAGE_19:
		run_layer_script(stage_08_far_layer_script);
		show_far_layer_pages(5, 5, 5, 5);
		return;
	case STAGE_ICY_ISLE:
	case STAGE_EGGMANS_TOWER_1:
		run_layer_script(clear_tile_page_05_script);
		run_layer_script(clear_tile_page_06_script);
		run_layer_script(clear_tile_page_07_script);
		run_layer_script(clear_tile_page_08_script);
		set_plane_pages(game->far_layer_pages, 5, 6, 7, 8);
		game->video_layer_opaque_shadow = 0u;
		return;
	case STAGE_DESERT_DODGE:
		run_layer_script(stage_0a_far_layer_script);
		show_far_layer_pages(7, 7, 7, 7);
		return;
	case STAGE_EGGMANS_TOWER_2:
		run_layer_script(stage_0c_far_layer_script);
		show_far_layer_pages(5, 5, 5, 5);
		return;
	case STAGE_EGGMANS_TOWER_3:
		run_layer_script(stage_0d_far_layer_script);
		show_far_layer_pages(5, 5, 5, 5);
		return;
	case STAGE_EGGMANS_TOWER_4:
		run_layer_script(stage_0e_far_layer_script);
		show_far_layer_pages(5, 5, 5, 5);
		return;
	case STAGE_EGGMANS_TOWER_5:
		run_layer_script(stage_0f_far_layer_script);
		show_far_layer_pages(5, 5, 5, 5);
		return;
	case STAGE_WILD_WATER_WAYS:
		run_layer_script(stage_10_far_layer_script);
		show_far_layer_pages(5, 5, 5, 5);
		return;
	}
}

/* Unused: a case of init_far_layer no stage uses: clears tile pages 10-13 (as init_front_layer does)
   and puts the far layer on them, scroll 0, then set_far_layer_page_5_flags. */
void init_far_layer_cleared_pages(void)
{
	run_layer_script(clear_tile_page_0a_script);
	run_layer_script(clear_tile_page_0b_script);
	run_layer_script(clear_tile_page_0c_script);
	run_layer_script(clear_tile_page_0d_script);
	show_far_layer_pages(13, 12, 11, 10);
	set_far_layer_page_5_flags();
}

/* Unused: the far layer on pages 5, 5, 6, 6 with scroll 0: the end of init_far_layer's stage 4 case again,
   without its scripts. */
void show_default_far_layer_pages(void)
{
	show_far_layer_pages(5, 5, 6, 6);
}

/* Sets video_layer_opaque_shadow and the other colour 0, and marks every cell of tile page 5 onwards
   (1024 cells). */
void set_far_layer_page_5_flags(void)
{
	video_cell_place dest = {0};
	uint32_t i = 0;

	game->video_layer_opaque_shadow = VIDEO_PLANE_1 | VIDEO_PLANE_3;
	video_colour_other(0u, FAR_MARK_COLOUR);
	dest = video_cell_at(5u, 0u, 0u);
	for (i = 0; i < 1024; i++)
	{
		video_tile_word(dest, video_tile_word_at(dest) | VIDEO_TILE_MARK);
		video_cell_right(&dest);
	}
}

/* The far layer's parallax by stage: half the view (y + 128) with select_far_layer_pages in stages 3, 5, 6, 7 and 10,
   and in stage 0 until scroll_ended (then a quarter); three quarters in stages 12 and 14, a quarter in 16,
   the camera itself in 9 and 20; the other stages leave it alone. */
void update_far_layer_scroll(void)
{
	int16_t three_views_x = 0, three_views_y = 0;

	switch (game->stage)
	{
	case STAGE_TOWER_TOP:
		if (game->scroll_ended != 0)
		{
			game->far_layer_scroll_x_int = game->view_x >> 2;
			game->far_layer_scroll_y_int = (game->view_y >> 2) + 128;
			break;
		}
		/* fall through */
	case STAGE_TRAP_TOWER:
	case STAGE_CAGE:
	case STAGE_OPENING:
	case STAGE_HOW_TO_PLAY:
	case STAGE_DESERT_DODGE:
		game->far_layer_scroll_x_int = game->view_x >> 1;
		game->far_layer_scroll_y_int = (game->view_y >> 1) + 128;
		select_far_layer_pages();
		return;
	case STAGE_ICY_ISLE:
	case 20: /* number: past the last stage, no stage has it */
		game->far_layer_scroll_x_int = game->camera_x_pixels;
		game->far_layer_scroll_y_int = game->camera_y_pixels;
		break;
	case STAGE_EGGMANS_TOWER_2:
	case STAGE_EGGMANS_TOWER_4:
		/* three times the view, wrapped to 16 bits as a signed number before the quarter */
		three_views_x = game->view_x * 3;
		three_views_y = game->view_y * 3;
		game->far_layer_scroll_x_int = three_views_x >> 2;
		game->far_layer_scroll_y_int = three_views_y >> 2;
		break;
	case STAGE_WILD_WATER_WAYS:
		game->far_layer_scroll_x_int = game->view_x >> 2;
		game->far_layer_scroll_y_int = game->view_y >> 2;
		break;
	}
}

/* Sets far_layer_pages from the stage's stage_far_layer_block_maps: the pages of the 2 x 2 blocks at the far layer's scroll
   (get_far_layer_block), each placed by far_layer_quadrant_grid (rows of 3, quadrants 0-3) at the parity of the
   block's column and of its row x (far_layer_block_map_width - 1); the scroll is wrapped to the pages (1024 x 512). */
void select_far_layer_pages(void)
{
	const uint8_t *map = NULL, *grid = NULL;
	uint32_t block_pages = 0, quadrants = 0, pages = 0, i = 0;

	get_far_layer_block();
	game->far_layer_block_row *= game->far_layer_block_map_width;
	map = stage_far_layer_block_maps[game->stage];
	map += game->far_layer_block_row + game->far_layer_block_column;
	get_far_layer_block();
	game->far_layer_block_row *= game->far_layer_block_map_width - 1;
	grid = &far_layer_quadrant_grid[game->far_layer_block_row & 1][game->far_layer_block_column & 1];
	game->far_layer_scroll_x_int &= LAYER_WRAP_X;
	game->far_layer_scroll_y_int &= LAYER_WRAP_Y;
	block_pages = block_of_bytes(map, game->far_layer_block_map_width);
	quadrants = block_of_bytes(grid, 3);
	for (i = 0; i < 4; i++)
		pages |= ((block_pages >> (8 * i)) & UINT8_MAX) << (8 * ((quadrants >> (8 * i)) % 4u));
	game->far_layer_pages[0] = pages;
	game->far_layer_pages[1] = pages >> 16;
}

/* The far layer block under its scroll: blocks of 512 x 256 pixels, the rows counted from 1024 above. */
void get_far_layer_block(void)
{
	const int16_t x = game->far_layer_scroll_x_int, y = game->far_layer_scroll_y_int + 1024; /* signed */

	game->far_layer_block_column = x >> 9;
	game->far_layer_block_row = y >> 8;
}

/* Copies the stage's own palette (stage_palettes) to the palettes from 92 on. */
void load_stage_palette(void)
{
	const struct stage_palette *palette = &stage_palettes[game->stage];

	video_program_colours(palette->colours, video_colour_of(PALETTE_ROW_STAGE, 0u), palette->colour_count);
}
