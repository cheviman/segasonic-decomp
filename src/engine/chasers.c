/**
 *    Name:        engine/chasers.c
 *    Description: what every hazard that chases the players does: steps of its path, its speed behind the camera, and the hold while a player is in trouble
 *    Version:     0.1.0
 *    Created:     28-12-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 *
 *    A chaser goes at base_speed while it is past screen_threshold, and catches up with the camera when it is left behind.
 *    While a player is in trouble it holds back: it stands still, unless the camera leaves it, until the hold is over.
 */
#include "game.h"

#define HOLD_SCROLL 768     /* a hold is over after this much scroll */
#define HOLD_FRAMES 255u    /* or after this many frames */

/* Whether the chasers have to hold back: nobody is in play, a player has had a mishap or one is dropping in. */
bool chase_held_back(void)
{
	return game->no_player_in_play || game->player_mishap || game->player_dropping_in;
}

/* How far the camera has scrolled since the scroll position 'start'. */
int16_t scrolled_since(uint16_t start)
{
	return game->scroll_position - start;
}

/* A chaser starts holding back: no speed of its own, and 'hold_threshold' as its screen threshold; what it had is
   kept for release_chaser. */
void chaser_hold_back(struct object *chaser, int16_t hold_threshold)
{
	chaser->chaser.holding_back = true;
	chaser->chaser.saved_base_speed = chaser->chaser.base_speed;
	chaser->chaser.base_speed = 0;
	chaser->chaser.hold_start_position = game->scroll_position;
	chaser->chaser.hold_timer = HOLD_FRAMES;
	chaser->chaser.saved_threshold = chaser->chaser.screen_threshold;
	chaser->chaser.screen_threshold = hold_threshold;
}

/* A frame of a hold: whether it is over, by scroll or by time. The time starts over while 'waiting'. */
bool chaser_hold_over(struct object *chaser, bool waiting)
{
	if (scrolled_since(chaser->chaser.hold_start_position) >= HOLD_SCROLL)
		return true;
	if (waiting)
		chaser->chaser.hold_timer = HOLD_FRAMES;
	return chaser->chaser.hold_timer-- == 0u;
}

/* A chaser's frame, before it moves: whether it reads its path. It does on its first frame, which 'started_flag' marks,
   and while play goes on; when a player gets into trouble it starts holding back at 'hold_threshold' instead. */
bool chaser_reads_path(uint32_t started_flag, int16_t hold_threshold)
{
	const bool started = (current_object->flags & started_flag) != 0u;

	current_object->flags |= started_flag;
	if (!started)
		return true;
	if (current_object->chaser.holding_back)
		return false;
	if (!chase_held_back())
		return true;
	chaser_hold_back(current_object, hold_threshold);
	return false;
}

/* A chaser stops holding back: it gets back the speed and screen threshold it had. */
void release_chaser(struct object *chaser)
{
	chaser->chaser.holding_back = false;
	chaser->chaser.screen_threshold = chaser->chaser.saved_threshold;
	chaser->chaser.base_speed = chaser->chaser.saved_base_speed;
}

/* A frame of a chaser that may be holding back: whether its hold ends now, and then it is let go. */
bool chaser_hold_ends(struct object *chaser, bool waiting)
{
	if (!chaser->chaser.holding_back || !chaser_hold_over(chaser, waiting))
		return false;
	release_chaser(chaser);
	return true;
}

/* A chaser left behind neither waits nor holds back any more. */
void chaser_stop_waiting(struct object *chaser)
{
	chaser->chaser.wait_timer = 0;
	if (chaser->chaser.holding_back)
		release_chaser(chaser);
}

/* How far chaser_speed moves a chaser in a frame. */
int32_t chaser_step(void)
{
	return game->chaser_speed * CHASER_SPEED_UNIT;
}

/* Moves the current object, a chaser, a step along the quarter its direction is in. */
void move_chaser_ahead(void)
{
	switch (current_object->direction / DIRECTION_QUARTER)
	{
	case QUARTER_Y_DOWN:
		current_object->y -= chaser_step();
		break;
	case QUARTER_X_UP:
		current_object->x += chaser_step();
		break;
	case QUARTER_Y_UP:
	case QUARTER_FULL_TURN:
		current_object->y += chaser_step();
		break;
	case QUARTER_X_DOWN:
		current_object->x -= chaser_step();
		break;
	}
}

/* The speed of a chaser left behind: the camera's speed times its catch_up_factor (in 256ths; the product is cut to 16
   bits first), at least its base_speed. */
int16_t chaser_speed_behind(struct object *chaser, uint32_t camera_speed)
{
	int16_t speed = (uint16_t)(camera_speed * chaser->chaser.catch_up_factor) >> 8;    /* cut: only the low 16 bits of the product are used */

	if (speed <= chaser->chaser.base_speed)
		speed = chaser->chaser.base_speed;
	return speed;
}

/* chaser_speed_behind of the camera's speed on the ground. */
int16_t chaser_catch_up_speed(struct object *chaser)
{
	compute_camera_ground_speed();
	return chaser_speed_behind(chaser, game->camera_ground_speed_int);
}

/* chaser_speed_behind of the camera's speed along the slope the chaser is on. */
int16_t chaser_slope_catch_up_speed(struct object *chaser)
{
	uint32_t slope_factor = 0;

	if ((chaser->floor_slope | chaser->floor_type) != 0u)
		slope_factor = floor_slopes[chaser->floor_slope].factor;
	compute_camera_slope_speed(slope_factor);
	return chaser_speed_behind(chaser, game->camera_slope_speed_int);
}

/* Loads a step of a chaser's path into it: screen threshold, catch-up factor, base speed and wait. */
void load_chaser_step(struct object *chaser, int16_t screen_threshold, int16_t catch_up_factor, int16_t base_speed, uint16_t wait)
{
	chaser->chaser.screen_threshold = screen_threshold;
	chaser->chaser.catch_up_factor = catch_up_factor;
	chaser->chaser.base_speed = base_speed;
	chaser->chaser.wait_timer = wait;
}
