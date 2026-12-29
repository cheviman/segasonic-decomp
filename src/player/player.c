/**
 *    Name:        player/player.c
 *    Description: the player: starting, joining, resetting and placing a player, player_update, the movement (screen edges, trackball, turning, jumps, walls), the shadow, the floor checks, the restart point, the checks of every frame, and check_player_contacts (what touching each kind of object does)
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

/* the colour sets of the shadows and effects drawn here */
#define PALETTE_SHADOW_UNMARKED       0x1FFEu    /* PALETTE_SHADOW without its mark */
#define PALETTE_SHADOW_PLAIN_UNMARKED 0x07A0u    /* PALETTE_SHADOW_PLAIN without its mark: on slow floors */
#define PALETTE_PIT_SINKING_SHADOW    0x2D50u
#define PALETTE_SINKING_SHADOW        0x1020u    /* in quicksand and liquid */
#define PALETTE_SCENE_SHADOW          0x0160u    /* the opening scene's */
#define PALETTE_SCENE_GLOVES          0x8130u    /* the opening scene's gloves */
#define PALETTE_ATTACK_SONIC          0x8320u    /* the attack effect, by character */
#define PALETTE_ATTACK_RAY            0x8700u
#define PALETTE_ATTACK_MIGHTY         0x8710u
#define PALETTE_HURT_FLASH            0x83B0u
#define PALETTE_TUMBLE_EFFECT         0x8360u

/* game->health_setting: how many rings give a point of health */
enum ring_health_setting
{
	RING_IS_HEALTH = 0,
	FOUR_RINGS_A_HEALTH = 1,
	FOUR_RINGS_A_HEALTH_2 = 2,
	EIGHT_RINGS_A_HEALTH = 3,
	RING_IS_HEALTH_2 = 4,
};

/* an object a player's attack hit: the flag the player uses to attack */
#define OBJECT_HIT 0x40u

/* the fastest a player runs and climbs (speed, 16.16) */
#define MAX_SPEED       FIXED(1280)
#define MAX_CLIMB_SPEED FIXED(768)

/* speed_int from which running into a step or a solid thing bounces the player off (5 pixels a frame) */
#define BOUNCE_OFF_SPEED 1280

/* frames a solid object stops a player before it is pushed out of it, and frames of no control after bouncing
   off a wall */
#define PUSH_OUT_DELAY   30
#define WALL_BOUNCE_LOCK 10u

/* sink_depth, in 1/256 pixels: where it starts and stays at least, what it grows by a frame, what a floor's
   limit takes back, and where the player drowns */
#define SINK_START_DEPTH 256
#define SINK_SPEED       51
#define SINK_PULL_BACK   160
#define SINK_DEATH_DEPTH 8192

/* one of the 16 directions a player is drawn facing, and the bits of a direction rounded to one */
#define DIRECTION_SIXTEENTH 64
#define SNAPPED_DIRECTION   (DIRECTION_WRAP & ~(DIRECTION_SIXTEENTH - 1))

/* ledge_side while there is no ledge */
#define SIDE_NOT_USED (-1)

/* substates that start a state at a phase */
enum state_phase
{
	OVER_EDGE_JUMPED = 1,
	HURT_PADDED_WALL = 1,
	CLIMB_ON_WALL = 3,
	HURT_ELECTRIC = 7,
};

#define CATAPULT_FIRED 1u
#define ROD_GRABBABLE_ANGLE 768u
#define TUMBLE_EFFECT_END_FRAME 11

/* outside a game, the input bits that make the players 1 to 3 jump */
#define INPUT_BIT_1P_IDLE_JUMP 25u
#define INPUT_BIT_2P_IDLE_JUMP 26u
#define INPUT_BIT_3P_IDLE_JUMP 27u

/* restart_point's kinds: a map place (two of them) or a screen point on the ground */
enum restart_kind
{
	RESTART_MAP = 0,
	RESTART_SCREEN = 1,
	RESTART_MAP_2 = 2,
};

/* player_path_step's flags */
#define PATH_JUMP 1u
#define PATH_PASS_BY 2u

/* the characters' voices, by character: Sonic, Ray, Mighty */
static const enum sound_id join_voices[3] = {SOUND_SONIC_JOIN, SOUND_RAY_JOIN, SOUND_MIGHTY_JOIN};
static const enum sound_id return_voices[3] = {SOUND_SONIC_RESTART, SOUND_RAY_RESTART, SOUND_MIGHTY_RESTART};
static const enum sound_id edge_voices[3] = {SOUND_SONIC_SCREEN_EDGE, SOUND_RAY_SCREEN_EDGE, SOUND_MIGHTY_SCREEN_EDGE};
static const enum sound_id sink_voices[3] = {SOUND_SONIC_CRY, SOUND_RAY_CRY, SOUND_MIGHTY_CRY};

/* One of three by index, a character's kind or a player's number: 0, 1, anything else the third. */
static uint32_t pick_of_three(uint32_t index, uint32_t first, uint32_t second, uint32_t third)
{
	if (index == 0u)
		return first;
	return index == 1u ? second : third;
}

/* The side across from side. */
uint32_t opposite_side(uint32_t side)
{
	return (side + 2u) % 4u;
}

/* The side the direction points at, half a quadrant on either way. */
uint8_t side_of_direction(uint32_t direction)
{
	return ((direction + DIRECTION_EIGHTH) & DIRECTION_WRAP) / DIRECTION_QUARTER;
}

/* The direction back from the quarter. */
static uint32_t turned_back(uint32_t quarter)
{
	return (quarter * DIRECTION_QUARTER + DIRECTION_PLUS_Y) & DIRECTION_WRAP;
}

/* The nearest of the 16 directions, 0 to 15. */
static uint32_t direction_sixteenth(uint32_t direction)
{
	return ((direction + DIRECTION_SIXTEENTH / 2) & DIRECTION_WRAP) / DIRECTION_SIXTEENTH;
}

/* How far to turn from one direction to the other the short way round, in 1/65536 of a turn. */
static int16_t turn_between(uint16_t from, uint16_t to)
{
	/* a turn is 1024 of direction: scaled to 16 bits, the difference takes the short way round */
	return (to << 6) - (from << 6);
}

/* The state of a player that does not play: waiting to join, or not playing for the third player on a 2-player
   cabinet. */
static uint8_t out_of_game_state(void)
{
	if ((game->cabinet_config & 1u) == 0u && current_object->player == 2u)
		return PLAYER_NOT_PLAYING;
	return PLAYER_WAITING_TO_JOIN;
}

/* Changes the player's state, keeping the one it leaves in previous_state. */
static void change_state_keeping_previous(uint8_t state)
{
	current_player->previous_state = current_player->state;
	current_player->state = state;
}

/* Takes back this frame's move: the previous x and y, floor block and floor height. */
static void return_to_previous_floor(void)
{
	current_object->x = current_player->previous_x;
	current_object->y = current_player->previous_y;
	current_object->floor_block = current_object->previous_floor_block;
	current_object->floor_z = current_object->previous_floor_z;
}

/* Stops the player dead, with 3 frames of free turning. */
static void halt_player(void)
{
	current_object->speed = 0;
	current_object->speed_x = 0;
	current_object->speed_y = 0;
	current_player->free_turn_timer = 3u;
	current_object->flags |= FLAG_HALTED;
}

/* Bounces the player off toward a side. Bug kept: bounce_speed_z loses its low byte here. */
static void start_bounce(uint8_t side)
{
	current_player->bounce_direction = side;
	current_player->bounce_speed_z &= ~LOW_BYTE;
	current_player->state = PLAYER_BOUNCING;
	current_player->substate = 0u;
}

/* Player 1's object starts: player = 0, then player_start. */
void player_1_start(void)
{
	current_object->player = 0u;
	player_start();
}

/* Player 2's object starts: player = 1, then player_start. */
void player_2_start(void)
{
	current_object->player = 1u;
	player_start();
}

/* Player 3's object starts: player = 2, then player_start. */
void player_3_start(void)
{
	current_object->player = 2u;
	player_start();
}

/* A new game for the player object: links it with its player (current_player), health = starting_health,
   no rings, kind = its character, not playing yet, two full-screen clip entries; in_game 1 when try_join
   succeeds. Next comes player_start_stage. */
void player_start(void)
{
	uint32_t i = 0;

	take_current_player();
	current_player->joined_health_setting = game->health_setting;
	current_player->object = current_object;
	memset(&current_object->player_view, 0, sizeof current_object->player_view);
	current_object->player_view.block = current_player;
	current_object->health = game->starting_health;
	current_object->handler = player_start_stage;
	current_player->state = out_of_game_state();
	current_player->stages_reached = 1u;
	current_player->path_request = 0u;
	current_player->rings = 0u;
	current_player->is_joining = false;
	current_player->ending_done = false;
	current_player->ending_step = 0u;
	current_player->rings_to_health = 0;
	current_object->kind = current_object->player;
	for (i = 0; i < 2; i++)
		set_clip_entry(&current_player->clips[i]);
	current_player->in_game = 0;
	if (try_join())
		current_player->in_game = 1;
}

/* Makes player_update the handler, for a player already in the stage (reset_objects_from_list sets it). */
void player_resume(void)
{
	current_object->handler = player_update;
}

/* The handler of a player who paid to join: the character select (player_select_character) until it is done,
   except during the game's own character select; then player_reset_joined. */
void player_join(void)
{
	take_current_player();
	if (game->running_game_mode != GAME_MODE_CHARACTER_SELECT || game->game_mode != GAME_MODE_CHARACTER_SELECT)
	{
		game->player_statuses[current_object->player] = STATUS_JOINING;
		player_select_character();
		if (current_player->substate != 0u)
			return;
	}
	current_object->handler = player_reset_joined;
	player_reset_joined();
}

/* The player's handler at a stage start: marked as starting a stage, no rings of the stage yet, the HUD
   (player_hud_init), then player_restart. */
void player_start_stage(void)
{
	take_current_player();
	current_object->flags |= FLAG_STAGE_START;
	current_player->flags &= ~PLAYER_FLAG_JOINED;
	current_player->stage_rings = 0u;
	player_hud_init();
	player_restart();
}

/* The handler set for a player that comes back after losing health (off screen, sunk, fallen):
   player_restart without the stage-start flag. */
void player_respawn(void)
{
	current_object->flags &= ~FLAG_STAGE_START;
	player_restart();
}

/* Restarts the player: in a game (in_game above 0) player_reset; otherwise it does not play: in_game 0,
   out_of_game_state, player_update as its handler. */
void player_restart(void)
{
	take_current_player();
	current_player->flags &= ~PLAYER_FLAG_JOINED;
	if (current_player->in_game > 0)
	{
		player_reset();
		return;
	}
	current_player->previous_z &= ~LOW_BYTE;
	current_player->in_game = 0;
	current_player->state = out_of_game_state();
	current_object->handler = player_update;
}

/* After joining: marked as joined, health = starting_health, rings_to_health 0 and, unless a stage exit
   is under way, players_finished cleared for it; then player_reset. */
void player_reset_joined(void)
{
	current_object->flags &= ~FLAG_STAGE_START;
	take_current_player();
	current_player->flags |= PLAYER_FLAG_JOINED;
	current_object->health = game->starting_health;
	current_player->rings_to_health = 0;
	if (!game->stage_exit_started)
	{
		game->players_finished[current_object->player] = false;
	}
	player_reset();
}

/* Clears what a restart leaves behind: speeds, floor, walk, path, timers and what the player was doing. */
static void clear_player_motion(void)
{
	current_object->speed = 0;
	current_object->speed_x = 0;
	current_object->speed_y = 0;
	current_object->speed_z = 0;
	current_object->sprite_layer = 0u;
	current_object->z = 0;
	current_player->previous_z = FIXED(PIT_FLOOR_Z);
	current_player->trackball_x = 0;
	current_player->trackball_y = 0;
	current_player->substate = 0u;
	current_player->control_lock = 0u;
	current_player->hit_stop = 0u;
	current_player->ignore_screen_edges = 0u;
	current_player->walk_cycle = 0;
	current_player->walk_pending_x = 0;
	current_player->walk_pending_y = 0;
	current_object->previous_floor_block = 0;
	current_object->screen_x = 0;
	current_object->screen_y = 0;
	current_player->path = 0u;
	current_player->mishap_flag = false;
	current_player->scene_step_seen = 0u;
	current_player->speed_scale = 0u;
	current_player->goal_step = 0u;
	current_player->entry_step = 0u;
	current_player->zone_sign_spawned = false;
	current_player->flags &= PLAYER_FLAG_JOINED;
	current_player->ridden_object = NULL;
	current_player->splash_zone = false;
	current_player->was_in_splash_zone = false;
	current_player->stage_b_path_done = false;
	current_player->hurt_contact_delay = 0;
	current_player->stall_frames = 0;
	current_player->state = PLAYER_STANDING;
	current_player->enter_on_respawn = false;
}

/* Resets the player for a start or a respawn: speeds, movement, path and timers cleared, standing, 120
   frames invulnerable and blinking unless a stage starts, the stage's palette for its character; plays its
   character's join or return voice unless a stage starts or the character select runs; then player_place. */
void player_reset(void)
{
	current_object->sprite_palette &= PALETTE_COLOURS | PALETTE_GROUP_2;
	current_player->invulnerable_timer = 0;
	current_object->flags &= ~FLAG_BLINKING;
	if ((current_object->flags & FLAG_STAGE_START) == 0u)
	{
		current_player->invulnerable_timer = 120;
		current_object->flags |= FLAG_BLINKING;
	}
	current_object->sprite_flags = SPRITE_OPAQUE | SPRITE_ANCHOR_FEET;
	current_object->sprite_frame = PICTURE_SONIC_STANDING_DOWN;
	current_object->sprite_scale = SCALE_FULL;
	current_object->flags &= (FLAG_STAGE_START | FLAG_BLINKING);
	clear_player_motion();
	if (game->game_in_progress && (current_object->flags & FLAG_STAGE_START) != 0u)
		current_player->enter_on_respawn = true;
	current_player->facing = DIRECTION_PLUS_Y / DIRECTION_SIXTEENTH;
	current_player->target_heading = DIRECTION_PLUS_Y;
	current_player->heading = DIRECTION_PLUS_Y;
	current_player->facing_angle = DIRECTION_PLUS_Y;
	current_object->hitbox_size_x = 8u;
	current_object->hitbox_size_y = 0u;
	current_object->hitbox_height = 24u;
	current_player->grey_screen_request = 0u;
	current_player->sink_depth = SINK_START_DEPTH;
	current_player->free_turn_timer = 2u;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = 10;
	current_object->animation_frame = 0u;
	current_object->animation_timer = 0;
	current_object->animation = sonic_walking_animations[0];
	/* three palette lists a stage, one a character */
	current_object->player_view.palette_list = player_palette_lists[game->stage][current_object->kind];
	current_object->sprite_palette = current_object->player_view.palette_list->normal_palette;
	if ((current_object->flags & FLAG_STAGE_START) != 0u || game->running_game_mode == GAME_MODE_CHARACTER_SELECT)
	{
		player_place();
		return;
	}
	if ((current_player->flags & PLAYER_FLAG_JOINED) != 0u)
		play_sound(join_voices[current_object->kind]);
	else
		play_sound(return_voices[current_object->kind]);
	player_place();
}

/* The player takes its place on its floor: drawn from there, in the lists, with its HUD; one that has just
   joined outside a stage exit and stage 8's opening gets mishap_flag. */
static void show_placed_player(void)
{
	current_player->previous_z = current_object->floor_z;
	current_object->previous_floor_z = current_object->floor_z;
	project_object(current_object);
	current_player->screen_x = FIXED(current_object->projected_x);
	remember_platform();
	add_player_to_lists();
	player_hud_start();
	if (!game->stage_exit_started && !game->stage_08_rush_running && (current_player->flags & PLAYER_FLAG_JOINED) != 0u)
		current_player->mishap_flag = true;
}

/* Places the player at its restart point on its floor (start_climb_at_spawn on a wall) and sets
   entry_status and player_status: entering over a pit or while touched or in a zone, waiting for the
   scene (set_player_entry_by_scene), else playing, staying the handler while it waits; then
   add_player_to_lists and player_hud_start. */
void player_place(void)
{
	uint8_t entry_status = STATUS_ENTERING;
	handler_function handler = player_place;

	take_current_player();
	place_player_at_restart_point();
	find_floor(current_object);
	current_object->z = current_object->floor_z;
	current_player->substate = 0u;
	current_player->state = PLAYER_STANDING;
	start_climb_at_spawn();
	if (current_object->floor_z_int < NO_FLOOR_HEIGHT)
	{
		if (current_player->previous_z_int == PIT_FLOOR_Z)
			entry_status = STATUS_PLAYING;
		else if ((current_object->flags & FLAG_TOUCHED) == 0u && (current_object->flags & FLAG_IN_ZONE) == 0u)
		{
			entry_status = STATUS_PLAYING;
			handler = player_update;
		}
	}
	current_object->handler = handler;
	current_player->entry_status = entry_status;
	set_player_entry_by_scene();
	game->player_statuses[current_object->player] = current_player->entry_status;
	game->player_status_spare = 0u;
	current_object->flags &= ~FLAG_WAITING;
	if (current_player->entry_status != STATUS_WAITING)
	{
		show_placed_player();
		return;
	}
	current_object->flags |= FLAG_WAITING;
	check_player_stalled();
	if (current_player->state != PLAYER_HURT)
	{
		show_placed_player();
		return;
	}
	current_object->handler = player_update;
	current_player->entry_status = STATUS_PLAYING;
	game->player_statuses[current_object->player] = current_player->entry_status;
}

/* The player object's handler: the hurt output and the HUD, invulnerable_timer counting down to -1, the
   entry path, goal and scene checks that force states, then the code of its state. */
void player_update(void)
{
	take_current_player();
	current_object->flags &= ~FLAG_STAGE_START;
	game->skip_player_summary = false;
	update_hurt_output();
	player_hud_update();
	current_player->invulnerable_timer--;
	if (current_player->invulnerable_timer < 0)
		current_player->invulnerable_timer = -1;
	check_stage_entry_path();
	check_player_reached_goal();
	check_scene_states();
	player_dispatch_state();
}

/* player_dispatch_state_again asks player_dispatch_state's loop for one more turn. */
static bool run_state_again;

/* A state that hands the player on to another one asks for it as its last act: player_dispatch_state
   runs it once the state has returned. */
void player_dispatch_state_again(void)
{
	run_state_again = true;
}

/* What each state runs: player_move for the moving ones, its own function for each other. A state with
   none runs nothing. */
static void (*const state_codes[])(void) =
{
	[PLAYER_STANDING] = player_move,
	[PLAYER_WALKING] = player_move,
	[PLAYER_FALLING] = player_move,
	[PLAYER_JUMPING] = player_move,
	[PLAYER_SKIDDING] = player_move,
	[PLAYER_RUNNING] = player_move,
	[PLAYER_RUNNING_FAST] = player_move,
	[PLAYER_HOPPING] = player_move,
	[PLAYER_MOVING_2] = player_move,
	[PLAYER_INACTIVE] = player_state_inactive,
	[PLAYER_TEETERING] = player_state_teetering,
	[PLAYER_FALLING_OFF_EDGE] = player_state_falling_off_edge,
	[PLAYER_OVER_EDGE] = player_state_over_edge,
	[PLAYER_DROPPING] = player_state_dropping,
	[PLAYER_FALLING_INTO_PIT] = player_state_falling_into_pit,
	[PLAYER_CLIMBING] = player_state_climbing,
	[PLAYER_WAITING_TO_JOIN] = player_state_not_playing,
	[PLAYER_NOT_PLAYING] = player_state_not_playing,
	[PLAYER_HURT] = player_state_hurt,
	[PLAYER_BOUNCING] = player_state_bouncing,
	[PLAYER_LAUNCHED] = player_state_launched,
	[PLAYER_LAUNCHED_2] = player_state_launched,
	[PLAYER_LAUNCHED_3] = player_state_launched,
	[PLAYER_LAUNCHED_4] = player_state_launched,
	[PLAYER_HELD] = player_state_held,
	[PLAYER_DYING] = player_state_dying,
	[PLAYER_STAGE_SCENE] = player_state_stage_scene,
	[PLAYER_SCENE_THROWN] = player_state_scene_thrown,
	[PLAYER_INACTIVE_2] = player_state_inactive_unused,
	[PLAYER_SHORT_ANIMATION] = player_state_short_animation,
	[PLAYER_OPENING_SCENE] = player_state_opening_scene,
	[PLAYER_STUCK] = player_state_stuck,
	[PLAYER_INTRO_TURN] = player_state_intro_turn,
	[PLAYER_BLOWN_AWAY] = player_state_blown_away,
	[PLAYER_TUMBLING] = player_state_tumbling,
	[PLAYER_STAGE_EXIT] = player_state_stage_exit,
	[PLAYER_IN_ZONE] = player_state_in_zone,
	[PLAYER_CONTINUE] = player_state_continue,
	[PLAYER_OUT_OF_GAME] = player_state_out_of_game,
	[PLAYER_FLOOR_8_SEQUENCE] = player_state_floor_8_sequence,
	[PLAYER_PULLED] = player_state_pulled,
	[PLAYER_CLIMBING_OBJECT] = player_state_climbing_object,
	[PLAYER_SWEPT_AWAY] = player_state_swept_away,
	[PLAYER_TRIPPED] = player_state_tripped,
	[PLAYER_ENTERING_STAGE] = player_state_entering_stage,
	[PLAYER_FINAL_STAGE] = player_state_final_stage,
	[PLAYER_STUCK_ON_OBJECT] = player_state_stuck_on_object,
	[PLAYER_HELD_STILL] = player_state_held_still,
	[PLAYER_GAME_OVER] = player_state_game_over,
	[PLAYER_STUNNED] = player_state_stunned,
	[PLAYER_CAUGHT] = player_state_caught,
	[PLAYER_CARRIED_OFF] = player_state_carried_off,
	[PLAYER_TRAPPED] = player_state_trapped,
	[PLAYER_SINKING] = player_state_sinking,
	[PLAYER_CHOOSING_CHARACTER] = player_state_choosing_character,
	[PLAYER_RIDING] = player_state_riding,
	[PLAYER_KNOCKED_OFF] = player_state_knocked_off,
	[PLAYER_STAGE_B_SEQUENCE] = player_state_stage_b_sequence,
	[PLAYER_YOU_FAILED] = player_state_you_failed,
};

/* Runs the player's state's code once. */
static void player_run_state(void)
{
	const uint32_t state = current_player->state;

	if (state < sizeof state_codes / sizeof state_codes[0] && state_codes[state] != NULL)
		state_codes[state]();
}

/* Runs the code of the player's state: player_move for the moving states, a function of its own for each
   other state. A state that hands the player on to another one asks for it (player_dispatch_state_again)
   and this loops, so the new state runs in the same frame. Nothing bounds the turns: while player_move
   steers nothing (control lock, pushed out, in the air) a state that called it can run again. */
void player_dispatch_state(void)
{
	do
	{
		run_state_again = false;
		player_run_state();
	} while (run_state_again);
}

/* Off screen (but in stage 8 before scroll 16384) the player loses 8 health and respawns, or dies when
   that empties it; stage 5 only respawns it. Near an edge it sets screen_edge, says its edge voice once
   with 2 or more players in the stage's range, is pushed back and, on edges the scroll pushes, moves
   with the camera. */
void keep_player_on_screen(void)
{
	int16_t base_x = 0, base_y = 0;
	uint16_t edge = 0, scroll_direction = 0, direction_row = 0, scrolled_into_range = 0;
	uint32_t slope_direction = 0, slope_factor = 0, slope_speed = 0, push_y = 0;
	const struct edge_voice_scroll_range *voice_range = NULL;

	if (game->nearby_floor_blocks_locked != 0u || (current_object->flags & FLAG_ON_PATH) != 0u)
		return;
	base_x = current_object->screen_x - current_object->sprite_offset_x;
	base_y = current_object->screen_y - current_object->sprite_offset_y;
	if ((game->stage != STAGE_VOLCANIC_VAULT || game->scroll_position >= VOLCANIC_FIRST_PART_END) && (base_x < -16 || base_x >= 336 || base_y < -224 || base_y >= 256))
	{
		if (game->stage != STAGE_CAGE)
			lose_8_health();
		else
			current_object->handler = player_respawn;
		return;
	}
	if ((current_object->flags & FLAG_NO_EDGE_PUSH) != 0u || current_player->ignore_screen_edges != 0u || current_object->floor_z_int >= NO_FLOOR_HEIGHT)
		return;
	if (base_x <= 16)
		edge = SIDE_X_MIN;
	else if (base_x >= 296)
		edge = SIDE_X_MAX;
	else
	{
		if (current_player->state == PLAYER_JUMPING)
			base_y -= 9;
		base_y += current_object->floor_z_int - current_object->z_int;
		if (base_y <= 32)
			edge = SIDE_Y_MIN;
		else if (base_y >= 208)
			edge = SIDE_Y_MAX;
		else
			return;
	}
	current_player->screen_edge = edge;
	if ((current_player->flags & PLAYER_FLAG_EDGE_VOICE) == 0u)
	{
		voice_range = &edge_voice_scroll_ranges[game->stage];
		scrolled_into_range = game->scroll_position - voice_range->start;
		if (scrolled_into_range < voice_range->length && game->players_in_play >= 2)
		{
			play_sound(edge_voices[current_object->kind]);
			current_player->flags |= PLAYER_FLAG_EDGE_VOICE;
		}
	}
	slope_factor = 0u;
	if ((current_object->floor_slope | current_object->floor_type) != 0u)
		slope_factor = floor_slopes[current_object->floor_slope].factor;
	compute_camera_slope_speed(slope_factor);
	push_player_from_screen_edge();
	if (game->camera_slope_speed == 0u)
		return;
	scroll_direction = game->camera_scroll_direction;
	direction_row = (scroll_direction % DIRECTION_QUARTER != 0u ? 4u : 0u) + scroll_direction / DIRECTION_QUARTER;
	if (screen_edge_scroll_carry_flags[direction_row][current_player->screen_edge] >= 0)
		return;
	slope_direction = game->camera_slope_direction;
	slope_speed = game->camera_slope_speed >> 14;
	current_object->x += (int32_t)(sine_table[slope_direction] * slope_speed) >> 8;    /* cut: a signed product */
	current_player->previous_x = current_object->x;
	push_y = (int32_t)(cosine_table[slope_direction] * slope_speed) >> 8;    /* cut: a signed product */
	current_object->y -= push_y;
	current_player->previous_y = current_object->y;
}

/* Pushes the player 2 pixels along the angle screen_edge_push_directions gives for screen_edge; when its
   direction is not within a quarter turn after that entry's direction, it first goes back to its
   previous position, floor block and floor_z. */
void push_player_from_screen_edge(void)
{
	const struct screen_edge_push *push = &screen_edge_push_directions[current_player->screen_edge];
	int32_t step_x = 0, step_y = 0;

	if (((current_object->direction - push->limit_direction) & DIRECTION_WRAP) > DIRECTION_QUARTER)
		return_to_previous_floor();
	polar_to_xy(push->push_direction, 512u, &step_x, &step_y);
	current_object->x += step_x;
	current_object->y += step_y;
	current_player->previous_x = current_object->x;
	current_player->previous_y = current_object->y;
}

/* Turns the camera's movement (camera_velocity_x/y) into scroll_drift_speed and scroll_drift_direction
   for floor block block: on a flat block its length and angle (y counting double), on a slope y slowed
   by the slope's factor and the block's own direction; also camera_scroll_direction. Skipped when block
   and velocity are unchanged. */
void compute_scroll_drift(const struct floor_block *block)
{
	int32_t divisor = 0;
	uint32_t velocity_x = 0, velocity_y = 0;

	if (game->scroll_drift_block == block && game->scroll_drift_vx == game->camera_velocity_x && game->scroll_drift_vy == game->camera_velocity_y)
		return;
	game->scroll_drift_block = block;
	if (block->slope == 0u)
	{
		velocity_x = game->camera_velocity_x >> 5;
		velocity_y = game->camera_velocity_y >> 4;
		game->scroll_drift_speed = square_root(velocity_x * velocity_x + velocity_y * velocity_y) << 13;
		game->scroll_drift_direction = (angle_of_vector(game->camera_velocity_y >> 8, game->camera_velocity_x >> 9) + DIRECTION_EIGHTH) & DIRECTION_WRAP;
	}
	else
	{
		divisor = floor_slopes[block->slope].factor;
		if (divisor < 0)
			divisor = -divisor;
		velocity_y = game->camera_velocity_y;
		divisor += FIXED(1);
		velocity_y = divide_s32(velocity_y << 11, divisor);
		velocity_x = game->camera_velocity_x >> 5;
		game->scroll_drift_speed = square_root(velocity_x * velocity_x + velocity_y * velocity_y) << 13;
		game->scroll_drift_direction = block->travel_direction * DIRECTION_QUARTER;
	}
	game->camera_scroll_direction = angle_of_vector(game->camera_velocity_y >> 5, game->camera_velocity_x >> 5);
	game->scroll_drift_vx = game->camera_velocity_x;
	game->scroll_drift_vy = game->camera_velocity_y;
}

/* The slip effect player_state_dropping spawns: animates and is deleted when its animation is back at
   frame 0; drawn on top when its slip_side is SIDE_Y_MAX or more, else under
   everything. */
void slip_effect_update(void)
{
	animate(current_object);
	if (current_object->animation_frame == 0u)
	{
		delete_current_object();
		return;
	}
	update_screen_position(current_object);
	if (current_object->slip_side >= SIDE_Y_MAX)
	{
		queue_sprite_on_top(current_object);
		return;
	}
	queue_sprite_in_bucket(current_object, BUCKET_BACK);
}

/* The length of (x, y), squared, as the game measures speeds: the root cut to 16 bits and squared again. */
static uint32_t squared_length(uint32_t x, uint32_t y)
{
	const uint32_t length = square_root(x * x + y * y);

	return length * length;
}

/* Reads the trackball and sets the speed to its length squared, at most max_speed. */
static void set_capped_trackball_speed(int32_t max_speed)
{
	int32_t speed = 0;

	read_player_trackball();
	speed = squared_length(current_player->trackball_x, current_player->trackball_y);
	if (speed > max_speed)
		speed = max_speed;
	current_object->speed = speed;
}

/* Sets the player's speed from its trackball: the length of (trackball_x, trackball_y) squared, at most
   MAX_SPEED, along its angle (direction = angle + 128), then speed_x and speed_y
   (set_speed_from_direction). */
void set_speed_from_trackball(void)
{
	set_capped_trackball_speed(MAX_SPEED);
	current_object->direction = (angle_of_vector(current_player->trackball_y, current_player->trackball_x) + DIRECTION_EIGHTH) & DIRECTION_WRAP;
	set_speed_from_direction(current_object);
}

/* As set_speed_from_trackball for climbing: speed at most MAX_CLIMB_SPEED and direction the trackball's angle
   itself. */
void set_climb_speed_from_trackball(void)
{
	set_capped_trackball_speed(MAX_CLIMB_SPEED);
	current_object->direction = angle_of_vector(current_player->trackball_y, current_player->trackball_x);
	set_speed_from_direction(current_object);
}

/* Sets the speed from the trackball (set_speed_from_trackball) and adds to ledge_pullback the part of it
   that points back from the ledge on ledge_side (SIDE_NONE: none). */
void update_ledge_pullback(void)
{
	set_speed_from_trackball();
	switch (current_player->ledge_side)
	{
	case SIDE_Y_MIN:
	case SIDE_Y_MIN_TOO:
		if (current_object->speed_y_int >= 0)
			current_player->ledge_pullback += current_object->speed_y_int;
		break;
	case SIDE_X_MAX:
		if (current_object->speed_x_int < 0)
			current_player->ledge_pullback -= current_object->speed_x_int;
		break;
	case SIDE_Y_MAX:
		if (current_object->speed_y_int < 0)
			current_player->ledge_pullback -= current_object->speed_y_int;
		break;
	case SIDE_X_MIN:
		if (current_object->speed_x_int >= 0)
			current_player->ledge_pullback += current_object->speed_x_int;
		break;
	}
}

/* Which side of its previous floor block the object has gone past, SIDE_NONE while still inside. */
int16_t get_ledge_side(void)
{
	const struct floor_block *block = floor_block_numbered(current_object->previous_floor_block);

	if (current_object->x < block->x_min)
		return SIDE_X_MIN;
	if (current_object->x > block->x_max)
		return SIDE_X_MAX;
	if (current_object->y < block->y_min)
		return SIDE_Y_MIN;
	if (current_object->y > block->y_max)
		return SIDE_Y_MAX;
	return SIDE_NONE;
}

/* The screen depth of the floor the player last stood on. */
static uint16_t previous_floor_depth(void)
{
	return screen_row_of(current_object->projected_y, current_object->previous_floor_z);
}

/* Blocks a player never runs off: it teeters at their edge, however fast. */
static bool block_always_teeters(const struct floor_block *block)
{
	return block->type_index == BLOCK_ALWAYS_TEETERS || block->type_index == BLOCK_ALWAYS_TEETERS_4
	       || block->type_index == BLOCK_ALWAYS_TEETERS_2 || block->type_index == BLOCK_ALWAYS_TEETERS_3;
}

/* A jump with no floor block under it: over the edge it left, falling, drawn behind what it left. */
void jump_over_edge(void)
{
	uint32_t side = 0;

	change_state_keeping_previous(PLAYER_OVER_EDGE);
	current_player->substate = OVER_EDGE_JUMPED;
	side = get_ledge_side();
	if (side == SIDE_NONE)
		side = opposite_side(floor_block_numbered(current_object->previous_floor_block)->travel_direction);
	current_player->ledge_side = side;
	current_player->fall_draw_depth = previous_floor_depth();
	if (current_object->floor_type == FLOOR_PLATFORM)
	{
		if (current_player->ledge_side < SIDE_Y_MAX)
			current_player->fall_draw_depth = object_or_first(current_object->platform)->draw_depth - 1u;
		current_player->fall_draw_depth -= 16u;
	}
	else if (current_player->ledge_side < SIDE_Y_MAX)
		current_player->fall_draw_depth -= game->stage == STAGE_DESERT_DODGE ? 48u : 16u;
	current_object->flags &= ~FLAG_AT_OBJECT_EDGE;
	if (floor_block_numbered(current_object->previous_floor_block)->type_index == BLOCK_OBJECT_EDGE || current_object->floor_type == FLOOR_PLATFORM)
	{
		current_object->flags |= FLAG_AT_OBJECT_EDGE;
		current_player->edge_object = object_or_first(current_object->platform)->parent;
	}
	current_player->heading = current_object->direction;
	current_player->ledge_pullback = 0;
	current_player->slip_distance = 0;
	current_player->control_lock = 0u;
	current_object->sprite_palette = current_object->player_view.palette_list->normal_palette;
	current_object->flags &= ~FLAG_ATTACKING;
	current_object->flags &= ~FLAG_ON_SINKHOLE_EDGE;
	current_player->flags |= PLAYER_FLAG_OVER_EDGE;
	current_object->flags &= ~FLAG_HOLD_HEADING;
}

/* Jumping with no floor block under it, the player goes over the edge; on the ground over a pit it
   teeters, or goes over when faster than 2 pixels a frame off most blocks, or with PLAYER_FLAG_NO_TEETER.
   Hopping or jumping over a floor: check_fall_into_pit. */
void check_player_floor_edge(void)
{
	uint8_t next_state = 0;

	if (current_player->state == PLAYER_HOPPING)
		check_fall_into_pit();
	else if (current_player->state == PLAYER_JUMPING)
	{
		if (current_object->floor_block >= 0)
			check_fall_into_pit();
		else
			jump_over_edge();
	}
	else if (current_player->state != PLAYER_FALLING && current_object->floor_z_int > NO_FLOOR_HEIGHT)
	{
		if ((current_player->flags & PLAYER_FLAG_NO_TEETER) != 0u)
		{
			change_state_keeping_previous(PLAYER_OVER_EDGE);
			current_player->substate = 0u;
			if (current_object->speed_int < 512)
				polar_to_xy(current_object->direction, 256u, &current_object->speed_x, &current_object->speed_y);
		}
		else
		{
			current_player->substate = 0u;
			next_state = PLAYER_TEETERING;
			if (current_object->floor_type != FLOOR_PLATFORM && (current_object->flags & FLAG_WAS_ON_PLATFORM) == 0u
			    && !block_always_teeters(floor_block_numbered(current_object->previous_floor_block)) && current_object->speed_int > 512)
				next_state = PLAYER_OVER_EDGE;
			change_state_keeping_previous(next_state);
		}
	}
}

/* Over a pit (not on a spring floor), a player falling or still (speed_z not negative) at or below its
   previous floor's height falls into it. */
void check_fall_into_pit(void)
{
	if (current_object->speed_z_int >= 0 && current_object->floor_z_int >= NO_FLOOR_HEIGHT && current_object->floor_type != FLOOR_SPRING && current_object->previous_floor_z_int <= current_object->z_int)
	{
		current_player->substate = 0u;
		current_player->state = PLAYER_FALLING_INTO_PIT;
	}
}

/* Puts the player object in hitter_list and rider_list for this frame's contact checks. */
void add_player_to_lists(void)
{
	add_to_hitter_list(current_object);
	add_to_rider_list(current_object);
}

/* Copies "on a platform this frame" into "was on one", so the next frame knows the player was on
   one. */
void remember_platform(void)
{
	current_object->flags &= ~FLAG_WAS_ON_PLATFORM;
	if ((current_object->flags & FLAG_ON_PLATFORM) != 0u)
		current_object->flags |= FLAG_WAS_ON_PLATFORM;
}

/* While invulnerable_timer runs on a blinking player, toggles hidden each frame; once it
   is out, clears both, so the player shows. */
void update_player_blink(void)
{
	if (current_player->invulnerable_timer < 0)
	{
		current_object->flags &= ~FLAG_HIDDEN;
		current_object->flags &= ~FLAG_BLINKING;
		return;
	}
	if ((current_object->flags & FLAG_BLINKING) == 0u)
		return;
	toggle_hidden();
}

/* Hides or shows the player: the blink. */
void toggle_hidden(void)
{
	current_object->flags ^= FLAG_HIDDEN;
}

/* The player leaves the ground from no ledge. */
static void start_jump(void)
{
	current_player->state = PLAYER_JUMPING;
	current_player->substate = 0u;
	current_player->ledge_side = SIDE_NOT_USED;
}

/* Unless players_frozen: on a spring floor the player hops unless jump_delay is 2; elsewhere, once
   jump_delay has run out, not falling and with no control_lock, start_jump_if_pressed. */
void check_player_jump(void)
{
	int8_t jump_delay = 0;

	if (game->players_frozen)
		return;
	if (current_object->floor_type == FLOOR_SPRING)
	{
		if (current_player->jump_delay != 2)
		{
			current_player->state = PLAYER_HOPPING;
			current_player->substate = 0u;
			current_player->ledge_side = SIDE_NOT_USED;
		}
		return;
	}
	jump_delay = current_player->jump_delay;
	current_player->jump_delay = jump_delay - 1;
	if (jump_delay < 1)
	{
		current_player->jump_delay = 0;
		if (current_player->state != PLAYER_FALLING && current_player->control_lock == 0u)
			start_jump_if_pressed();
	}
}

/* Starts a jump when the player's button (its own input bit, in a game or outside one) is newly pressed,
   unless pushed_out or on a path. */
void start_jump_if_pressed(void)
{
	uint32_t button_bit = 0;

	if (current_player->pushed_out != 0 || current_player->path != 0u)
		return;
	if (game->game_in_progress)
		button_bit = pick_of_three(current_object->player, INPUT_BIT_1P_JUMP, INPUT_BIT_2P_JUMP, INPUT_BIT_3P_JUMP);
	else
		button_bit = pick_of_three(current_object->player, INPUT_BIT_1P_IDLE_JUMP, INPUT_BIT_2P_IDLE_JUMP, INPUT_BIT_3P_IDLE_JUMP);
	if ((game->inputs_pressed & (1u << button_bit)) != 0u)
	{
		start_jump();
	}
}

/* Faces the player's movement and throws it back with a hop: off a wall, or off what it attacked. */
static void hop_back(void)
{
	face_movement_direction();
	current_object->speed = FIXED(1024);
	current_object->speed_z = -FIXED(3) / 2;
	current_player->state_timer = 6;
}

/* Stops the player and stands it. */
static void halt_and_stand(void)
{
	halt_player();
	change_state_keeping_previous(PLAYER_STANDING);
}

/* Counts the frames the player has been in this wall's box: whether it is among the wall's first 30. */
static bool does_wall_still_block(void)
{
	if (current_player->last_wall != current_object->wall)
	{
		current_player->wall_timer = 30;
		current_player->last_wall = current_object->wall;
		return true;
	}
	if (current_player->wall_timer <= 1)
	{
		current_player->wall_timer = 0;
		return false;
	}
	current_player->wall_timer--;
	return true;
}

/* In a wall's box the player goes back to its previous place and floor, for 30 frames per wall. Jumping or
   hopping it bounces off; at 2 pixels a frame or more, or on a slow floor, it turns along the wall
   (push_player_out_of_wall_deflect); else it stops. Not on a path. */
void push_player_out_of_wall(void)
{
	uint32_t angle = 0;
	uint16_t bounce_direction = 0;

	if (current_player->path_request != 0u || current_player->path != 0u || game->all_players_path_request != 0u)
		return;
	if ((current_object->flags & FLAG_IN_WALL) == 0u)
	{
		current_player->last_wall = NULL;
		return;
	}
	if (does_wall_still_block())
	{
		if ((game->stage != STAGE_VOLCANIC_VAULT || game->scroll_position >= VOLCANIC_FIRST_PART_END) && current_player->state != PLAYER_FLOOR_8_SEQUENCE && current_player->state != PLAYER_PULLED)
			current_object->flags |= FLAG_NO_EDGE_PUSH;
		return_to_previous_floor();
		current_player->control_lock = 0u;
	}
	if (current_player->state == PLAYER_JUMPING || current_player->state == PLAYER_HOPPING)
	{
		current_object->direction = turned_back(current_object->wall->direction);
		hop_back();
		current_object->flags |= FLAG_HOLD_HEADING;
		current_player->control_lock = WALL_BOUNCE_LOCK;
	}
	else if (game->running_game_mode == GAME_MODE_STAGE_05_SWITCH || current_player->state == PLAYER_HURT || current_player->state == PLAYER_TUMBLING)
		halt_and_stand();
	else if (current_player->state == PLAYER_FLOOR_8_SEQUENCE || current_player->state == PLAYER_PULLED)
	{
		angle = (game->scroll_drift_direction + DIRECTION_TURN / 2) & DIRECTION_WRAP;
		bounce_direction = sonic_bounce_records[current_object->wall->wall_bounce_record].direction;
		angle = (angle - bounce_direction) & DIRECTION_WRAP;
		if (angle < DIRECTION_TURN / 2)
			bounce_direction -= DIRECTION_EIGHTH;
		else
			bounce_direction += DIRECTION_EIGHTH;
		game->scroll_drift_direction = bounce_direction & DIRECTION_WRAP;
		push_player_out_of_wall_deflect();
	}
	else if (current_object->floor_type == FLOOR_SLOW || current_object->speed_int >= 512)
		push_player_out_of_wall_deflect();
	else
		halt_and_stand();
}

/* Turns the player along the wall: direction = the wall's sonic_bounce_records angle - or + 128, by the
   side the player came from, with control_lock 4; in stage 8 before scroll 16384 it is sent straight
   back instead. */
void push_player_out_of_wall_deflect(void)
{
	const uint16_t wall_direction = sonic_bounce_records[current_object->wall->wall_bounce_record].direction;
	const int16_t angle = (current_object->direction + DIRECTION_TURN / 2 - wall_direction) & DIRECTION_WRAP;

	current_object->direction = (angle < DIRECTION_TURN / 2 ? wall_direction - DIRECTION_EIGHTH : wall_direction + DIRECTION_EIGHTH) & DIRECTION_WRAP;
	current_player->control_lock = 4u;
	if (game->stage == STAGE_VOLCANIC_VAULT && game->scroll_position < VOLCANIC_FIRST_PART_END)
		current_object->direction = turned_back(current_object->wall->direction);
}

/* Steers the player in the air: speed goes to the trackball's (its length squared, at most MAX_SPEED) at
   once when higher, by 1/32 of the gap when lower; the trackball turns target_heading unless steering is
   off; then turn_player. */
void player_steer_in_air(void)
{
	int32_t input_speed = 0, speed = 0;

	read_player_trackball();
	input_speed = squared_length(current_player->trackball_x, current_player->trackball_y);
	if (input_speed > MAX_SPEED)
		input_speed = MAX_SPEED;
	speed = current_object->speed;
	if (input_speed <= speed)
		current_object->speed += (input_speed - speed) >> 5;
	else
		current_object->speed = input_speed;
	if ((current_player->trackball_x | current_player->trackball_y) != 0 && (current_object->flags & FLAG_HOLD_HEADING) == 0u)
		set_target_heading_from_trackball();
	turn_player();
}

/* The states steering does not take the player out of. */
static bool steering_keeps_state(void)
{
	return current_player->state == PLAYER_JUMPING || current_player->state == PLAYER_HOPPING || current_player->state == PLAYER_FLOOR_8_SEQUENCE || current_player->state == PLAYER_PULLED || current_player->state == PLAYER_HELD_STILL;
}

/* Steers the player on the ground: a path gives the speed (player_steer_approach_speed); else the
   trackball (zeroed while players_frozen) or a push turns target_heading (unless steering is off) and
   sets the speed (player_steer_speed_from_trackball); with no input it slows down and, under speed 32,
   stops and stands. */
void player_steer(void)
{
	const uint32_t wanted_speed = follow_player_path();

	if (current_player->path != 0u)
	{
		player_steer_approach_speed(wanted_speed);
		return;
	}
	read_player_trackball();
	if (game->players_frozen)
	{
		current_player->trackball_x = 0;
		current_player->trackball_y = 0;
	}
	if (steering_keeps_state() || (current_player->trackball_x | current_player->trackball_y) != 0 || (current_player->push_x | current_player->push_y) != 0)
	{
		if ((current_object->flags & FLAG_HOLD_HEADING) == 0u)
			set_target_heading_from_trackball();
		player_steer_speed_from_trackball();
		return;
	}
	if (current_object->speed_int >= 32)
	{
		player_steer_speed_from_trackball();
		return;
	}
	current_object->speed = 0;
	change_state_keeping_previous(PLAYER_STANDING);
	player_steer_turn_and_ground_speed();
}

/* 1.5 x the speed, at most MAX_SPEED. */
static uint32_t boosted_speed(uint32_t speed)
{
	speed += speed >> 1;
	if ((int32_t)speed > MAX_SPEED)    /* cut: a sum past 31 bits counts as negative and stays */
		speed = MAX_SPEED;
	return speed;
}

/* The wanted speed is 1.5 x the length of trackball + push squared, at most MAX_SPEED; a quarter of it
   in quicksand (none once caught), slowed by sink_depth on a quicksand floor (setting struggle_speed),
   3/8 of it on a slow floor; then player_steer_approach_speed. */
void player_steer_speed_from_trackball(void)
{
	uint32_t wanted_speed = boosted_speed(squared_length(current_player->trackball_x + current_player->push_x, current_player->trackball_y + current_player->push_y));

	if ((current_object->flags & FLAG_IN_QUICKSAND) != 0u)
	{
		wanted_speed >>= 2;
		if ((current_player->flags & PLAYER_FLAG_CAUGHT) != 0u)
		{
			wanted_speed = 0u;
			current_object->speed = 0;
		}
	}
	if (current_object->floor_block >= 0 && current_object->floor_type == FLOOR_QUICKSAND)
	{
		current_player->struggle_speed = wanted_speed >> 16;
		wanted_speed = (wanted_speed >> 10) * (256 - (current_player->sink_depth >> 8) * 6);
	}
	if (current_object->floor_type == FLOOR_SLOW)
		wanted_speed = (wanted_speed >> 8) * 96u;
	player_steer_approach_speed(wanted_speed);
}

/* Brings speed toward wanted_speed (apply_speed_scale): up at once and down 1/32 of the gap (up 1/32,
   down 1/64 on a slippery floor), sets animation_speed, and picks standing, walking, running or fast
   running by it, unless steering keeps the state; then player_steer_turn_and_ground_speed. */
void player_steer_approach_speed(int32_t wanted_speed)
{
	uint8_t next_state = 0;
	int16_t animation_speed_int = 0, run_threshold = 0;
	int32_t speed = 0, animation_speed = 0, input_animation_speed = 0;

	wanted_speed = apply_speed_scale(wanted_speed);
	speed = current_object->speed;
	if (current_object->floor_type == FLOOR_SLIPPERY && current_player->path == 0u)
		current_object->speed += (wanted_speed - speed) >> (wanted_speed <= speed ? 6 : 5);
	else if (wanted_speed <= speed)
		current_object->speed += (wanted_speed - speed) >> 5;
	else
		current_object->speed = wanted_speed;
	if (current_object->floor_type != FLOOR_SLIPPERY && (current_player->push_x | current_player->push_y) == 0 && current_player->speed_scale == 0u)
		current_player->animation_speed = current_object->speed;
	else if ((current_player->trackball_x | current_player->trackball_y) == 0 && (current_object->floor_type == FLOOR_SLIPPERY || current_player->animation_speed_int < 32))
		current_player->animation_speed = 0;
	else
	{
		input_animation_speed = boosted_speed(squared_length(current_player->trackball_x, current_player->trackball_y));
		animation_speed = current_player->animation_speed;
		if (input_animation_speed <= animation_speed)
			current_player->animation_speed += (input_animation_speed - animation_speed) >> 5;
		else
			current_player->animation_speed = input_animation_speed;
	}
	if (steering_keeps_state())
	{
		player_steer_turn_and_ground_speed();
		return;
	}
	animation_speed_int = current_player->animation_speed_int;
	next_state = PLAYER_STANDING;
	if (animation_speed_int != 0)
	{
		next_state = PLAYER_WALKING;
		run_threshold = current_object->floor_type == FLOOR_SLOW ? 192 : 512;
		if (run_threshold < animation_speed_int)
			next_state = current_object->floor_type != FLOOR_SLOW && animation_speed_int > 1264 ? PLAYER_RUNNING_FAST : PLAYER_RUNNING;
	}
	change_state_keeping_previous(next_state);
	player_steer_turn_and_ground_speed();
}

/* On a slope the ground speed, rounded down to 1/4096 (halves up), is scaled by the
   slope_speed_direction_pairs record for the slope and the direction, which also gives the direction. */
static void apply_floor_slope(void)
{
	const struct slope_speed_pair *pair = &floor_slopes[current_object->floor_slope].directions[current_object->direction / DIRECTION_SIXTEENTH];
	const uint32_t speed = current_player->ground_speed;

	current_player->ground_speed = ((speed >> 12) + ((speed >> 11) & 1u)) * pair->speed_factor;
	current_object->direction = pair->direction;
}

/* ground_speed = speed scaled by heading_speed_factors for the heading. */
static void set_heading_ground_speed(void)
{
	const uint16_t speed_factor = heading_speed_factors[direction_sixteenth(current_player->heading)];

	current_player->ground_speed = ((uint32_t)current_object->speed >> 8) * speed_factor;    /* cut: an unsigned shift */
}

/* Runs turn_player, then sets ground_speed: speed scaled by heading_speed_factors for the heading (speed
   itself in quicksand), and on a slope by the slope_speed_direction_pairs entry, which also sets
   direction (as compute_ground_speed). */
void player_steer_turn_and_ground_speed(void)
{
	turn_player();
	if ((current_object->flags & FLAG_IN_QUICKSAND) == 0u)
		set_heading_ground_speed();
	else
		current_player->ground_speed = current_object->speed;
	if (current_object->floor_slope != 0u)
		apply_floor_slope();
}

/* Sets facing_angle to the angle of the trackball (x, 1.5 y) when it moves; target_heading =
   facing_angle, or with a push the angle of trackball plus push_x/push_y (y 1.5 times unless in
   quicksand). */
void set_target_heading_from_trackball(void)
{
	int32_t push_dy = 0;

	if ((current_player->trackball_x | current_player->trackball_y) != 0)
		current_player->facing_angle = angle_of_vector((current_player->trackball_y * 384) >> 8, current_player->trackball_x);
	if ((current_player->push_x | current_player->push_y) == 0)
	{
		current_player->target_heading = current_player->facing_angle;
		return;
	}
	push_dy = current_player->trackball_y;
	if ((current_object->flags & FLAG_IN_QUICKSAND) == 0u)
		push_dy = (push_dy * 384) >> 8;
	push_dy += current_player->push_y;
	current_player->target_heading = angle_of_vector(push_dy, current_player->trackball_x + current_player->push_x);
}

/* Turns heading toward target_heading: at once at 2 pixels a frame or less, while free_turn_timer runs,
   in quicksand, falling, jumping, hopping or in the stage sequences; else by at most 24576 / speed_int a
   frame, a quarter turn or more making it skid. Then set_heading_direction. */
void turn_player(void)
{
	int16_t max_turn = 0, heading_delta = 0;
	uint16_t turn = 0;

	if (current_player->free_turn_timer != 0u || current_player->state == PLAYER_FALLING || current_player->state == PLAYER_JUMPING || current_player->state == PLAYER_HOPPING || current_player->state == PLAYER_FLOOR_8_SEQUENCE || current_player->state == PLAYER_PULLED || (current_object->flags & FLAG_IN_QUICKSAND) != 0u || current_object->speed_int <= 512)
	{
		current_player->heading = current_player->target_heading & DIRECTION_WRAP;
		set_heading_direction();
		return;
	}
	max_turn = divide_s32(24576 * 64, current_object->speed_int);
	heading_delta = turn_between(current_player->heading, current_player->target_heading);
	turn = heading_delta < 0 ? -heading_delta : heading_delta;
	if (turn >= DIRECTION_QUARTER * 64)
	{
		current_player->substate = 0u;
		change_state_keeping_previous(PLAYER_SKIDDING);
		set_heading_direction();
		return;
	}
	if (turn > max_turn)
		turn = max_turn;
	if (heading_delta < 0)
		current_player->heading = (current_player->heading - turn / 64) & DIRECTION_WRAP;
	else
		current_player->heading = (current_player->heading + turn / 64) & DIRECTION_WRAP;
	set_heading_direction();
}

/* Sets heading_snapped to heading rounded to one of 16 directions and direction to that + 128, then
   set_facing. */
void set_heading_direction(void)
{
	uint32_t snapped_heading = 0;

	snapped_heading = (current_player->heading + DIRECTION_SIXTEENTH / 2) & SNAPPED_DIRECTION;
	current_player->heading_snapped = snapped_heading;
	current_object->direction = (snapped_heading + DIRECTION_EIGHTH) & SNAPPED_DIRECTION;
	set_facing();
}

/* Sets facing to facing_angle rounded to one of 16 directions. */
void set_facing(void)
{
	current_player->facing = direction_sixteenth(current_player->facing_angle);
}

/* Turns the player to face its movement: heading, target_heading and facing_angle = direction - 160,
   then set_facing. */
void face_movement_direction(void)
{
	const uint16_t facing = (current_object->direction - 160u) & DIRECTION_WRAP;

	current_player->target_heading = facing;
	current_player->heading = facing;
	current_player->facing_angle = facing;
	set_facing();
}

/* Sets ground_speed: speed scaled by heading_speed_factors for the heading; on a slope it is scaled by
   the slope_speed_direction_pairs entry for floor_slope and direction, which also gives the direction. */
void compute_ground_speed(void)
{
	set_heading_ground_speed();
	if (current_object->floor_slope != 0u)
		apply_floor_slope();
}

/* One axis of the trackball's motion: its lowest bit dropped, times 256, the sign kept. */
static int16_t trackball_axis(int16_t motion)
{
	return motion / 2 * 512;
}

/* Reads the player's trackball motion into trackball_x and trackball_y: each axis with its lowest bit dropped
   and scaled by 256, sign kept. */
void read_player_trackball(void)
{
	const struct trackball_motion *motion = &game->trackballs[current_object->player < 2u ? current_object->player : 2u];

	current_player->trackball_x = trackball_axis(motion->x);
	current_player->trackball_y = trackball_axis(motion->y);
}

/* Player 1's shadow object starts: player = 0, then shadow_start. */
void shadow_1_start(void)
{
	current_object->player = 0u;
	shadow_start();
}

/* Player 2's shadow object starts: player = 1, then shadow_start. */
void shadow_2_start(void)
{
	current_object->player = 1u;
	shadow_start();
}

/* Player 3's shadow object starts: player = 2, then shadow_start. */
void shadow_3_start(void)
{
	current_object->player = 2u;
	shadow_start();
}

/* Sets up the player's shadow object (shadow_update) and its piece for the attack effect; in stage 9 a
   second piece for a copy of the effect on a slippery floor. */
void shadow_start(void)
{
	struct object *effect = NULL, *reflection = NULL;

	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_FROM_TOP;
	current_object->sprite_palette = PALETTE_SHADOW_UNMARKED;
	current_object->sprite_frame = PICTURE_EFFECTS_SHADOW_OVALS_2;
	current_object->sprite_scale = SCALE_FULL;
	current_object->flags = 0u;
	current_object->sprite_layer = 0u;
	current_object->z = 0;
	current_object->shadow.flicker_timer = 0;
	current_object->sprite_offset_x = 0;
	current_object->sprite_offset_y = -2;
	current_object->animation_frame = 0u;
	current_object->animation_speed = 2;
	current_object->animation_timer = 0;
	current_object->handler = shadow_update;
	current_object->child = NULL;
	effect = allocate_piece();
	if (effect == NULL)
		return;
	effect->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
	effect->parent = current_object;
	current_object->child = effect;
	effect->child = NULL;
	if (game->stage != STAGE_ICY_ISLE)
		return;
	reflection = allocate_piece();
	if (reflection == NULL)
		return;
	reflection->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_FLIP_Y | SPRITE_FROM_TOP;
	reflection->parent = effect;
	effect->child = reflection;
}

/* Gives an object's palette the priority bits of another's. */
static void take_priority_bits(struct object *object, const struct object *from)
{
	object->sprite_palette = (object->sprite_palette & (PALETTE_MARK | PALETTE_COLOURS)) | (from->sprite_palette & PALETTE_GROUP);
}

/* The states that draw neither a shadow nor an attack effect. */
static bool player_has_no_shadow(const struct player *player, const struct object *body)
{
	switch (player->state)
	{
	case PLAYER_LAUNCHED_3:
	case PLAYER_LAUNCHED_4:
	case PLAYER_HELD:
	case PLAYER_STUCK:
	case PLAYER_CLIMBING_OBJECT:
	case PLAYER_HELD_STILL:
	case PLAYER_CHOOSING_CHARACTER:
	case PLAYER_RIDING:
	case PLAYER_YOU_FAILED:
		return true;
	}
	if (player->state == PLAYER_INTRO_TURN && game->intro_character != body->kind)
		return true;
	if (player->state == PLAYER_TRAPPED && player->substate < 3)
		return true;
	if (player->state == PLAYER_FLOOR_8_SEQUENCE && ((player->sequence_step >= FLOOR_8_SINK && player->sequence_step <= FLOOR_8_STRUGGLE) || player->sequence_step == FLOOR_8_FALL_OUT))
		return true;
	return (body->flags & FLAG_WAITING) != 0u || (game->running_game_mode == GAME_MODE_STAGE_05_SWITCH && (int8_t)game->scene_step >= 6);    /* cut: SCENE_STEP_STARTED is before 6 */
}

/* Counts the shadow's flicker timer down: hidden for one frame each time it runs out. */
static void flicker_shadow(void)
{
	const int8_t timer = current_object->shadow.flicker_timer;

	current_object->shadow.flicker_timer = timer - 1;
	if (timer <= 1)
	{
		current_object->shadow.flicker_timer = 2;
		current_object->flags |= FLAG_HIDDEN;
	}
}

/* Stage 9's reflection of the player in the floor: its frame, mirrored below the floor height. */
static void draw_reflection(const struct object *body)
{
	current_object->projected_x = body->projected_x;
	current_object->projected_y = body->projected_y;
	current_object->z = body->floor_z + (body->floor_z - body->z);
	current_object->sprite_frame = body->sprite_frame;
	current_object->sprite_palette = (body->sprite_palette & PALETTE_COLOURS) | PALETTE_GROUP_1;
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_OPAQUE | SPRITE_FLIP_Y | SPRITE_FROM_TOP | (body->sprite_flags & SPRITE_FLIP_X);
	update_screen_position(current_object);
	queue_sprite_at_depth(current_object, current_object->screen_y - 24);
}

/* Animates a shadow and draws it 16 below its place. */
static void animate_and_queue_shadow(void)
{
	animate(current_object);
	update_screen_position(current_object);
	queue_sprite_at_depth(current_object, current_object->screen_y + 16);
}

/* The shadow of a player sinking into a pit. */
static void draw_pit_sinking_shadow(const struct object *body)
{
	current_object->projected_x = body->projected_x;
	current_object->projected_y = body->projected_y;
	current_object->z = body->floor_block < 0 ? body->previous_floor_z : body->floor_z;
	current_object->z_int += 8;
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
	current_object->flags &= ~FLAG_HIDDEN;
	current_object->sprite_palette = PALETTE_PIT_SINKING_SHADOW;
	take_priority_bits(current_object, body);
	current_object->animation = pit_sinking_shadow_animation;
	animate_and_queue_shadow();
}

/* The shadow on the player's floor: flickering on short-slide and slow floors (and Wild Water Ways' climb
   splash blocks), and while the player was on a platform or past step 1 of stage 8's scroll. */
static void draw_floor_shadow(const struct player *player, const struct object *body)
{
	current_object->projected_x = body->projected_x;
	current_object->projected_y = body->projected_y;
	current_object->projected_y_int -= 3;
	current_object->z = body->floor_z;
	current_object->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_FROM_TOP;
	current_object->sprite_frame = PICTURE_EFFECTS_SHADOW_OVALS_2;
	current_object->flags &= ~FLAG_HIDDEN;
	if (body->floor_type == FLOOR_SHORT_SLIDE)
	{
		current_object->sprite_palette = PALETTE_SHADOW_PLAIN;
		flicker_shadow();
	}
	else if (body->floor_type == FLOOR_SLOW || (game->stage == STAGE_WILD_WATER_WAYS && floor_block_numbered(body->floor_block)->type_index == BLOCK_CLIMB_SPLASH))
	{
		current_object->sprite_palette = PALETTE_SHADOW_PLAIN_UNMARKED;
		flicker_shadow();
	}
	else if ((game->running_game_mode != GAME_MODE_STAGE_08_SCRIPT || game->group_slot_index != 0u || player->sequence_step < 2) && (body->flags & FLAG_WAS_ON_PLATFORM) == 0u)
	{
		current_object->sprite_palette = PALETTE_SHADOW_UNMARKED;
	}
	else
	{
		current_object->sprite_palette = PALETTE_SHADOW_PLAIN;
		flicker_shadow();
	}
	take_priority_bits(current_object, body);
	update_screen_position(current_object);
	if (game->per_player_view_mode != 0u && game->scroll_position >= 42480u)
		current_object->screen_y = map_row_of(current_object->projected_y, current_object->z) - player->own_view_y + current_object->sprite_offset_y;
	if ((current_object->flags & FLAG_HIDDEN) == 0u)
		queue_sprite(current_object);
}

/* The shadow of a player in quicksand or liquid: it cuts the player at the surface on screen and
   marks it PLAYER_FLAG_CUT_AT_FLOOR. */
static void draw_sinking_shadow(struct player *player, const struct object *body)
{
	const uint32_t z = body->floor_block < 0 ? body->previous_floor_z : body->floor_z;
	uint32_t point_x = 0, point_y = 0;

	player->flags |= PLAYER_FLAG_CUT_AT_FLOOR;
	current_object->projected_x = body->projected_x;
	current_object->projected_y = body->projected_y;
	current_object->z = z;
	point_x = body->x;
	point_y = body->y;
	project_point(z, &point_x, &point_y);
	player->clips[0].clip_bottom = point_y;
	current_object->sprite_flags = 0u;
	current_object->flags &= ~FLAG_HIDDEN;
	current_object->sprite_palette = PALETTE_SINKING_SHADOW;
	current_object->sprite_scale = SCALE_FULL * 9 / 8;
	take_priority_bits(current_object, body);
	current_object->animation = sinking_shadow_animation;
	animate_and_queue_shadow();
}

/* The shadow of stage 6's opening (GAME_MODE_STAGE_06_OPENING), by scene_step. */
static void draw_scene_shadow(void)
{
	const struct object *body = NULL;
	uint16_t scale = 0;

	switch (game->scene_step)
	{
	case OPENING_START:
	case OPENING_SCENE:
	case OPENING_START_2:
		current_object->sprite_flags = 0u;
		current_object->sprite_scale = SCALE_FULL * 2;
		current_object->sprite_palette = PALETTE_SCENE_SHADOW;
		body = game->players[current_object->player].object;
		current_object->screen_x = body->screen_x;
		current_object->screen_y = body->screen_y;
		current_object->screen_y -= 8;
		queue_sprite_at_depth(current_object, current_object->screen_y - 8);
		return;
	case OPENING_LIGHTNING_START:
		current_object->sprite_flags = 0u;
		current_object->sprite_frame = PICTURE_SONIC_OPENING_SCENE_GLOVES;
		current_object->sprite_palette = PALETTE_SCENE_GLOVES;
		current_object->sprite_width = 0;
		current_object->sprite_height = 8;
		return;
	case OPENING_LIGHTNING:
		body = game->players[current_object->player].object;
		current_object->sprite_scale = body->sprite_scale;
		current_object->screen_x = body->screen_x;
		current_object->screen_y = body->screen_y;
		scale = current_object->sprite_scale;
		current_object->screen_x += (current_object->sprite_width * scale) >> 8;
		current_object->screen_y += (current_object->sprite_height * scale) >> 8;
		queue_sprite(current_object);
		return;
	}
}

/* Draws the player's shadow: on its floor, flickering on some floors, sinking in quicksand and liquid (which
   cut the player), the player's reflection in stage 9 on mirror and slippery floors, or the opening
   scene's by scene_step; none over a pit. Then draw_attack_effect. */
void shadow_update(void)
{
	struct player *player = &game->players[current_object->player];
	struct object *body = player->object;

	player->flags &= ~PLAYER_FLAG_CUT_AT_FLOOR;
	if ((player->flags & PLAYER_FLAG_NO_SHADOW) != 0u || player->state == PLAYER_WAITING_TO_JOIN || player->state == PLAYER_CONTINUE || player->state == PLAYER_OUT_OF_GAME || player->state == PLAYER_DYING || player->state == PLAYER_GAME_OVER || player->state == PLAYER_NOT_PLAYING)
		return;
	if (player->state == PLAYER_LAUNCHED_2)
	{
		draw_attack_effect(player);
		return;
	}
	if (player_has_no_shadow(player, body))
		return;
	if (game->running_game_mode == GAME_MODE_STAGE_06_OPENING)
	{
		draw_scene_shadow();
		return;
	}
	if (game->stage == STAGE_ICY_ISLE && (body->floor_type == FLOOR_MIRROR || (body->floor_type == FLOOR_SLIPPERY && (body->flags & FLAG_WAS_ON_PLATFORM) == 0u)))
	{
		if (body->floor_block >= 0)
			draw_reflection(body);
	}
	else if (player->state == PLAYER_SWEPT_AWAY || (body->floor_type != FLOOR_QUICKSAND && (body->flags & FLAG_IN_QUICKSAND) == 0u && body->floor_type != FLOOR_LIQUID))
	{
		if (player->state == PLAYER_SINKING)
		{
			draw_pit_sinking_shadow(body);
		}
		else
		{
			if (game->player_statuses[current_object->player] == STATUS_WAITING)
				return;
			if (body->floor_block >= 0)
				draw_floor_shadow(player, body);
		}
	}
	else if (player->state != PLAYER_FALLING_OFF_EDGE && player->state != PLAYER_DROPPING && player->state != PLAYER_OVER_EDGE && player->state != PLAYER_FALLING_INTO_PIT)
	{
		draw_sinking_shadow(player, body);
	}
	draw_attack_effect(player);
}

/* Draws the attack effect (the shadow's piece) over the player while it attacks with attack_power 3 or
   more: the frame for its attack_power, facing and animation_frame, its character's palette, just in
   front of it; on a slippery floor the second piece (stage 9) copies it. */
void draw_attack_effect(struct player *player)
{
	const struct object *body = player->object;
	const struct frame_animation *const *effect_animations = NULL;
	const struct flagged_step *step = NULL;
	struct object *effect = NULL, *reflection = NULL;

	if ((body->flags & FLAG_ATTACKING) == 0u || player->attack_power <= 2 || player->state == PLAYER_FALLING_INTO_PIT || player->state == PLAYER_CLIMBING || (body->flags & FLAG_IN_QUICKSAND) != 0u || (body->flags & FLAG_ON_SINKHOLE_EDGE) != 0u || current_object->child == NULL)
		return;
	effect = current_object->child;
	effect_animations = player->attack_power > 3 ? attack_power_4_effect_animations : attack_power_3_effect_animations;
	step = &flagged_steps(effect_animations[player->facing])[body->animation_frame];
	effect->sprite_flags = (effect->sprite_flags & ~SPRITE_FLIPS) | step->flags;
	effect->sprite_frame = step->frame;
	effect->sprite_palette = pick_of_three(body->kind, PALETTE_ATTACK_SONIC, PALETTE_ATTACK_RAY, PALETTE_ATTACK_MIGHTY);
	take_priority_bits(effect, body);
	effect->screen_x = body->screen_x;
	effect->screen_y = body->screen_y;
	queue_sprite_at_depth(effect, effect->screen_y + 8);
	if (body->floor_block < 0 || effect->child == NULL || body->floor_type != FLOOR_SLIPPERY || (body->flags & FLAG_WAS_ON_PLATFORM) != 0u)
		return;
	reflection = effect->child;
	reflection->screen_x = current_object->screen_x;
	reflection->screen_y = current_object->screen_y;
	reflection->sprite_frame = effect->sprite_frame;
	reflection->sprite_flags = (reflection->sprite_flags & ~SPRITE_FLIP_X) | (effect->sprite_flags & SPRITE_FLIP_X);
	reflection->sprite_palette = (effect->sprite_palette & PALETTE_COLOURS) | (current_object->sprite_palette & (PALETTE_MARK | PALETTE_GROUP));
	queue_sprite(reflection);
}

/* Puts the player's z on step_floor_z; previous_z keeps the old one. */
static void snap_to_step_floor(void)
{
	current_player->previous_z = current_object->z;
	current_object->z = game->step_floor_z;
}

/* Sets step_floor_z, the height the player stands on: its floor_z, or a flat platform's z (snapped to at
   once over a block of type 36, which carries platforms); then check_player_step_against_floor. In stage
   8 before scroll 16384 the player just snaps to its floor. */
void check_player_step(void)
{
	const struct object *platform = NULL;

	game->step_floor_z = current_object->floor_z;
	if (game->stage == STAGE_VOLCANIC_VAULT && game->scroll_position < VOLCANIC_FIRST_PART_END)
	{
		snap_to_step_floor();
		return;
	}
	if ((current_object->flags & FLAG_ON_PLATFORM) != 0u)
	{
		platform = current_object->platform;
		if (platform->floor_slope == 0u)
		{
			game->step_floor_z = platform->z;
			if (floor_block_numbered(current_object->previous_floor_block)->type_index == BLOCK_CARRIES_PLATFORMS)
			{
				snap_to_step_floor();
				return;
			}
		}
	}
	check_player_step_against_floor();
}

/* Puts the player on step_floor_z: on a path or within 8, z snaps to it (previous_z keeps the old z); a
   lower floor starts a fall; a higher one blocks it unless sloped: back to its previous place and floor,
   bouncing away from the block's side at 5 pixels a frame or more, else stopping. */
void check_player_step_against_floor(void)
{
	int16_t height_diff = 0;
	uint16_t side = 0;

	if (current_player->path != 0u)
	{
		snap_to_step_floor();
		return;
	}
	height_diff = current_object->z_int - game->step_floor_z_int;
	if (height_diff >= -8 && height_diff <= 8)
	{
		snap_to_step_floor();
		return;
	}
	if (height_diff < 0)
	{
		if (current_player->state != PLAYER_FALLING)
		{
			current_player->state = PLAYER_FALLING;
			current_player->substate = 0u;
		}
		return;
	}
	if (current_object->floor_slope != 0u)
	{
		snap_to_step_floor();
		return;
	}
	game->step_blocking_floor_block = current_object->floor_block;
	return_to_previous_floor();
	current_player->control_lock = 0u;
	if (current_object->speed_int >= BOUNCE_OFF_SPEED)
	{
		side = get_floor_block_side(floor_block_numbered(game->step_blocking_floor_block), current_object->x, current_object->y);
		start_bounce(opposite_side(side));
		return;
	}
	halt_player();
	current_player->state = PLAYER_STANDING;
	if (game->step_floor_z > current_object->z)
	{
		current_player->state = PLAYER_FALLING;
		current_player->substate = 0u;
	}
}

/* When the player has moved over a floor block at least 8 higher than its last and is below its top,
   puts it back at its previous position and floor and turns it 128 to one side of straight away from the
   side it hit (get_floor_block_side), facing that way, with control_lock 10 and no steering. */
void bounce_off_wall_in_air(void)
{
	const struct floor_block *block = NULL;
	uint16_t new_direction = 0;

	if (current_object->z_int <= current_object->floor_z_int || current_object->previous_floor_z_int - current_object->floor_z_int < 8)
		return;
	block = floor_block_numbered(current_object->floor_block);
	return_to_previous_floor();
	new_direction = turned_back(get_floor_block_side(block, current_object->x, current_object->y));
	if (turn_between(new_direction, current_object->direction) >= 0)
		new_direction += DIRECTION_TURN * 3 / 8;
	else
		new_direction -= DIRECTION_TURN * 3 / 8;
	current_object->direction = new_direction & DIRECTION_WRAP;
	face_movement_direction();
	current_player->control_lock = WALL_BOUNCE_LOCK;
	current_object->flags |= FLAG_HOLD_HEADING;
}

/* Which side of the floor block the point x, y is on (y_max is not checked: the point is taken to be outside
   the block). */
uint16_t get_floor_block_side(const struct floor_block *block, int32_t x, int32_t y)
{
	if (x < block->x_min)
		return SIDE_X_MIN;
	if (x > block->x_max)
		return SIDE_X_MAX;
	return block->y_min <= y ? SIDE_Y_MAX : SIDE_Y_MIN;
}

/* Unused: as get_floor_block_side with the corners: gives the outcode of x, y against block (1 past
   x_max, 2 before x_min, 4 before y_min, 8 past y_max) and the side from floor_block_side_codes[outcode]. */
void get_floor_block_side_or_corner(const struct floor_block *block, int32_t x, int32_t y, uint32_t *outcode, uint32_t *side_code)
{
	uint32_t bits = 0;

	if (x < block->x_min)
		bits |= 2u;
	else if (x > block->x_max)
		bits |= 1u;
	if (y < block->y_min)
		bits |= 4u;
	else if (y > block->y_max)
		bits |= 8u;
	*side_code = floor_block_side_codes[bits];
	*outcode = bits;
}

/* Puts the player at its restart point: the record at current_restart_point as a map x, y or a screen point
   on the ground, players 2 apart in x (the third on the other side); at a stage start in a game (not the
   intro) the record before the stage's list, x + player shifted by its spacing_shift. */
void place_player_at_restart_point(void)
{
	const struct restart_point *restart = NULL;
	const struct stage_start_point *start = NULL;
	int32_t offset = 0;
	uint32_t x = 0, y = 0;

	if ((current_object->flags & FLAG_STAGE_START) != 0u && game->game_in_progress && game->running_game_mode != GAME_MODE_INTRO)
	{
		start = &stage_restart_points[game->stage]->start;
		offset = current_object->player << start->spacing_shift;
		current_object->x = FIXED(start->x + offset);
		current_object->y = FIXED(start->y);
		return;
	}
	restart = game->current_restart_point;
	switch (restart->kind)
	{
	case RESTART_MAP:
	case RESTART_MAP_2:
		offset = current_object->player == 2u ? -2 : current_object->player * 2;
		current_object->x = FIXED(restart->x + offset);
		current_object->y = FIXED(restart->y_or_height);
		return;
	case RESTART_SCREEN:
		x = restart->x;
		y = restart->screen_y;
		screen_point_to_ground(FIXED(restart->y_or_height), &x, &y);
		offset = (current_object->player == 2u ? -1 : current_object->player) * FIXED(2);
		current_object->x = x + offset;
		current_object->y = y;
		return;
	}
	unreachable();
}

/* Gives in step_x and step_y a step of 2 pixels from the player toward the ground point under the
   screen's centre at its z; check_player_contacts_solid pushes the player out with it. */
void aim_at_screen_centre(int32_t *step_x, int32_t *step_y)
{
	uint32_t centre_x = 160u, centre_y = 112u;
	uint16_t dx = 0, dy = 0;

	screen_point_to_ground(current_object->z, &centre_x, &centre_y);
	dx = (centre_x - current_object->x) >> 12;
	dy = (centre_y - current_object->y) >> 12;
	polar_to_xy(angle_of_vector(dy, dx), 512u, step_x, step_y);
}

/* Every few frames swaps the player's sprite_palette between its own (from palette_list) and
   PALETTE_HURT_FLASH. */
void flash_hurt_palette(void)
{
	uint16_t palette = 0;
	int8_t flash_timer = 0;
	uint8_t flashing = 0;

	flash_timer = current_object->player_view.hurt_flash_timer;
	current_object->player_view.hurt_flash_timer = flash_timer - 1u;
	if (flash_timer > 1)
		return;
	current_object->player_view.hurt_flash_timer = current_object->player_view.hurt_flash_period;
	palette = current_object->player_view.palette_list->normal_palette;
	flashing = ~current_object->player_view.hurt_flash_on;
	current_object->player_view.hurt_flash_on = flashing;
	if (flashing != 0u)
		palette = PALETTE_HURT_FLASH;
	current_object->sprite_palette = palette;
}

/* Sets the player's sprite priority bits (the top three bits of sprite_palette) for its floor: group 2 on
   a slow floor, group 1 and the mark on a conveyor when the block it came from is one too. */
void set_floor_sprite_priority(void)
{
	if (current_object->floor_type == FLOOR_SLOW)
		current_object->sprite_palette = (current_object->sprite_palette & PALETTE_COLOURS) | PALETTE_GROUP_2;
	/* (the floor before can be none, or the last stage's, past this one's list: on a conveyor it is this stage's) */
	if (current_object->floor_type == FLOOR_CONVEYOR && current_object->previous_floor_block >= 0
	    && floor_types[floor_block_numbered(current_object->previous_floor_block)->type_index].floor_type == FLOOR_CONVEYOR)
		current_object->sprite_palette = (current_object->sprite_palette & PALETTE_COLOURS) | PALETTE_MARK | PALETTE_GROUP_1;
}

/* While the quicksand holds the player, its floor_z and z go lower the nearer its centre it is, and once
   caught it sinks: sink_depth grows by SINK_SPEED a frame, added to z; at SINK_DEATH_DEPTH it loses 8 health
   and respawns, or dies. */
void update_quicksand_object(void)
{
	uint32_t drop = 0;

	if ((current_object->flags & FLAG_IN_QUICKSAND) == 0u)
		return;
	drop = 20164u * (uint16_t)(104 - current_object->touch_distance);    /* cut: past 104 it wraps */
	current_object->floor_z += drop;
	current_object->z = current_object->floor_z;
	if ((current_player->flags & PLAYER_FLAG_CAUGHT) == 0u)
		return;
	current_player->sink_depth += SINK_SPEED;
	current_object->z += current_player->sink_depth << 8;
	if (current_player->sink_depth >= SINK_DEATH_DEPTH)
		lose_8_health();
}

/* On a quicksand floor the player sinks: sink_depth grows SINK_SPEED a frame less struggle_speed / 16 (at
   least SINK_START_DEPTH, and SINK_PULL_BACK back when past the floor's sink_depth_limits entry), z = floor_z + sink_depth <<
   8; at SINK_DEATH_DEPTH it loses 8 health and respawns, or dies. */
void update_sinking_floor(void)
{
	if (current_object->floor_type != FLOOR_QUICKSAND)
		return;
	if (current_object->floor_block >= 0)
	{
		current_player->sink_depth += SINK_SPEED;
		current_player->sink_depth -= current_player->struggle_speed >> 4;
		if (current_player->sink_depth < SINK_START_DEPTH)
			current_player->sink_depth = SINK_START_DEPTH;
		if (sink_depth_limits[current_object->floor_attribute] < current_player->sink_depth)
			current_player->sink_depth -= SINK_PULL_BACK;
		current_object->z = current_object->floor_z + (current_player->sink_depth << 8);
	}
	if (current_player->sink_depth >= SINK_DEATH_DEPTH)
		lose_8_health();
}

/* Carries the player with a moving floor: on a slippery floor whose attribute's ride is 1, x +=
   moving_floor_object's speed_x; on a conveyor, y += its platform's speed_y (not while jumping, nor
   while teetering off a block that is not one). */
void apply_moving_floor(void)
{
	if (current_object->floor_type == FLOOR_SLIPPERY && slippery_floors[current_object->floor_attribute].ride == 1u)
		current_object->x += game->moving_floor_object->speed_x;
	if (current_player->state != PLAYER_JUMPING && (current_player->state != PLAYER_TEETERING || floor_types[floor_block_numbered(current_object->previous_floor_block)->type_index].floor_type == FLOOR_CONVEYOR) && current_object->floor_type == FLOOR_CONVEYOR)
		current_object->y += object_or_first(current_object->platform)->speed_y;
}

/* When check_zones put the player in a zone (the zone its partner): a treadmill's sends it to
   PLAYER_IN_ZONE; heavy, solid, flame, roller, tornado and ram-target ones count as a touch for
   check_player_contacts. */
void check_zone_contact(void)
{
	if ((current_object->flags & FLAG_IN_ZONE) == 0u)
		return;
	switch (current_object->zone_partner->kind)
	{
	case CONTACT_TREADMILL:
		current_player->state = PLAYER_IN_ZONE;
		current_player->substate = 0u;
		break;
	case CONTACT_HEAVY:
	case CONTACT_SOLID_STURDY:
	case CONTACT_FLAME:
	case CONTACT_ROLLER:
	case CONTACT_TORNADO:
	case CONTACT_RAM_TARGET:
		current_object->flags |= FLAG_TOUCHED;
		current_object->touched_by = current_object->zone_partner;
		break;
	}
}

/* With enter_on_respawn set, a stage that has an entry path (stage_player_entries) sends the player to
   enter the stage; otherwise enter_on_respawn is cleared. */
void check_stage_entry_path(void)
{
	if (!current_player->enter_on_respawn)
		return;
	if (stage_player_entries[game->stage] != 0u)
		change_state_keeping_previous(PLAYER_ENTERING_STAGE);
	else
		current_player->enter_on_respawn = false;
}

/* Loads the stage's goal from its stage_goals record: goal_scroll_position, goal_direction, goal_line,
   goal_line_min and goal_line_max. */
void load_stage_goal(void)
{
	const struct stage_goal *goal = stage_goals[game->stage];

	game->goal_scroll_position = goal->position;
	game->goal_direction = goal->direction;
	game->goal_line = goal->line;
	game->goal_line_min = goal->line_min;
	game->goal_line_max = goal->line_max;
}

/* Whether a position along the goal line is within its range (any when goal_line_min is 0). */
static bool within_goal_line(int16_t position)
{
	return game->goal_line_min == 0 || (game->goal_line_min <= position && position <= game->goal_line_max);
}

/* Whether the player has crossed goal_line toward goal_direction, within its range. */
static bool has_crossed_goal_line(void)
{
	switch (game->goal_direction)
	{
	case SIDE_Y_MIN:
	case SIDE_NONE:
		return within_goal_line(current_object->x_int) && current_object->y_int <= game->goal_line;
	case SIDE_X_MAX:
		return within_goal_line(current_object->y_int) && game->goal_line <= current_object->x_int;
	case SIDE_Y_MAX:
		return within_goal_line(current_object->x_int) && game->goal_line <= current_object->y_int;
	case SIDE_X_MIN:
		return within_goal_line(current_object->y_int) && current_object->x_int <= game->goal_line;
	default:
		return false;
	}
}

/* Ends the stage for the player once scroll_position reaches goal_scroll_position and it crosses goal_line
   toward goal_direction (between goal_line_min and goal_line_max unless 0). The tower top goes to its scene at once;
   Landslide Limbo ends when goal_unlocked; the cage takes scene path 11, or 17 once the spiked press has stood 600
   frames. */
void check_player_reached_goal(void)
{
	if ((current_object->flags & FLAG_OUT_OF_PLAY) != 0u || current_object->health == 0 || current_player->state == PLAYER_FALLING_INTO_PIT || current_player->state == PLAYER_OUT_OF_GAME || current_object->floor_z_int == PIT_FLOOR_Z || game->running_game_mode == GAME_MODE_YOU_FAILED || current_player->state == PLAYER_SWEPT_AWAY)
		return;
	switch (game->stage)
	{
	case STAGE_TOWER_TOP:
		change_state_keeping_previous(PLAYER_STAGE_SCENE);
		return;
	case STAGE_1: case STAGE_2: case STAGE_TRAP_TOWER: case STAGE_OPENING: case STAGE_HOW_TO_PLAY:
	case STAGE_VOLCANIC_VAULT: case STAGE_ICY_ISLE: case STAGE_DESERT_DODGE:
	case STAGE_EGGMANS_TOWER_1: case STAGE_EGGMANS_TOWER_2: case STAGE_EGGMANS_TOWER_3:
	case STAGE_EGGMANS_TOWER_4: case STAGE_EGGMANS_TOWER_5: case STAGE_WILD_WATER_WAYS:
	case STAGE_ESCAPE: case STAGE_18: case STAGE_19:
		if (game->scroll_position < game->goal_scroll_position)
			return;
		if (has_crossed_goal_line())
			change_state_keeping_previous(PLAYER_STAGE_EXIT);
		return;
	case STAGE_LANDSLIDE_LIMBO:
		if (game->goal_scroll_position <= game->scroll_position && game->goal_unlocked != 0u)
			current_player->state = PLAYER_STAGE_EXIT;
		return;
	case STAGE_CAGE:
		if (game->scroll_position < game->goal_scroll_position)
			return;
		if (within_goal_line(current_object->y_int) && game->goal_line <= current_object->x_int)
		{
			change_state_keeping_previous(PLAYER_STAGE_SCENE);
			current_player->scene_path = 11u;
		}
		else if (game->spiked_press_object != NULL && game->spiked_press_object->spiked_press.stopped_frames >= 600)
		{
			change_state_keeping_previous(PLAYER_STAGE_SCENE);
			current_player->scene_path = 17u;
		}
		return;
	}
}

/* Spawns the tumble effect over the player (tumble_effect_animation, tumble_effect_update), flipped when
   the player's facing is 1 to 7. */
void spawn_tumble_effect(void)
{
	struct object *effect = allocate_object();

	if (effect == NULL)
		return;
	effect->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
	effect->sprite_palette = PALETTE_TUMBLE_EFFECT;
	effect->sprite_offset_x = 0;
	effect->sprite_offset_y = 0;
	effect->flags = 0u;
	effect->handler = tumble_effect_update;
	effect->animation = tumble_effect_animation;
	effect->parent = current_object;
	if (current_player->facing >= 1 && current_player->facing <= 7)
		effect->sprite_flags |= SPRITE_FLIP_X;
}

/* The tumble effect: at its player's screen position, deleted once the player stops tumbling or its
   animation_frame reaches its end; its frame follows the player's animation_frame (moved by
   tumble_effect_y_offsets), drawn by the player's draw_depth and facing. Not drawn before the tumble's first step. */
void tumble_effect_update(void)
{
	const struct object *body = current_object->parent;
	const struct player *player = NULL;
	uint8_t frame = 0;

	current_object->screen_x = body->screen_x;
	current_object->screen_y = body->screen_y;
	player = &game->players[body->player < 2u ? body->player : 2u];
	if (player->state != PLAYER_TUMBLING || (body->animation_frame >= TUMBLE_EFFECT_END_FRAME && body->animation_frame != FRAME_NONE))
	{
		delete_current_object();
		return;
	}
	frame = body->animation_frame;
	if (frame == FRAME_NONE)
		return;
	current_object->sprite_frame = current_object->animation->frames[frame];
	current_object->screen_y += tumble_effect_y_offsets[frame];
	queue_sprite_at_depth(current_object, player->draw_depth - 16 + tumble_effect_depth_offsets[player->facing]);
}

/* Hands back target_speed x speed_scale / 16 when speed_scale is set, else target_speed. */
uint32_t apply_speed_scale(uint32_t target_speed)
{
	if (current_player->speed_scale != 0u)
		target_speed = (target_speed * current_player->speed_scale) >> 4;
	return target_speed;
}

/* The player waits for the scene: player_place staying its handler. */
static void wait_for_scene(void)
{
	current_player->entry_status = STATUS_WAITING;
	current_object->handler = player_place;
}

/* The player starts in a scene state, playing at once. */
static void enter_in_state(uint8_t state)
{
	current_player->state = state;
	current_player->entry_status = STATUS_PLAYING;
	current_object->handler = player_update;
}

/* Lets the scene decide how the player enters: it waits in several game modes and events (a stage exit, the
   results, the collapsing rope bridge, the ride...), or starts in a scene state (the opening scene, the intro,
   the ending, the character select). */
void set_player_entry_by_scene(void)
{
	if (game->running_game_mode == GAME_MODE_STAGE_05_SWITCH && (int8_t)game->scene_step > 1)    /* cut: SCENE_STEP_STARTED is before 1 */
		wait_for_scene();
	if (game->running_game_mode == GAME_MODE_START_STAGE && game->player_statuses[current_object->player] == STATUS_WAITING)
		wait_for_scene();
	if (game->running_game_mode == GAME_MODE_STAGE_06_OPENING)
	{
		if ((current_object->flags & FLAG_STAGE_START) != 0u)
		{
			current_object->flags &= ~FLAG_STAGE_START;
			enter_in_state(PLAYER_OPENING_SCENE);
		}
		else
			wait_for_scene();
	}
	/* the intro turns a player with a floor block under it */
	if (game->running_game_mode == GAME_MODE_INTRO && current_object->floor_block >= 0)
		enter_in_state(PLAYER_INTRO_TURN);
	if (game->running_game_mode == GAME_MODE_ENDING)
		enter_in_state(PLAYER_FINAL_STAGE);
	if (game->running_game_mode == GAME_MODE_CHARACTER_SELECT && game->game_mode == GAME_MODE_CHARACTER_SELECT)
		enter_in_state(PLAYER_CHOOSING_CHARACTER);
	if (game->stage_exit_started || game->running_game_mode == GAME_MODE_RESULTS || game->running_game_mode == GAME_MODE_STAGE_08_SCRIPT || game->stage_08_ride_phase || (game->running_game_mode == GAME_MODE_ROPE_BRIDGE && game->rope_bridge_collapsing))
		wait_for_scene();
	else if ((current_object->flags & FLAG_STAGE_START) == 0u && (game->running_game_mode == GAME_MODE_STAGE_08_RUSH || game->running_game_mode == GAME_MODE_STAGE_09_WIPE || (game->running_game_mode == GAME_MODE_STAGE_09_DRIFT && game->stage_09_drift_fast != 0u)))
		wait_for_scene();
}

/* Unless the player's seat is absent: in a game, pay_and_join with the cost of a continue; with no game in
   progress it counts as joined at once. Says whether it joined. */
bool try_continue(void)
{
	if (current_player->state == PLAYER_NOT_PLAYING)
		return false;
	if (game->game_in_progress)
		return pay_and_join(1u) != 0u;
	return true;
}

/* As try_continue with the cost of a start (credits_per_start). */
bool try_join(void)
{
	if (current_player->state == PLAYER_NOT_PLAYING)
		return false;
	if (game->game_in_progress)
		return pay_and_join(game->credits_per_start) != 0u;
	return true;
}

/* Forces on a playing player the states of the current game mode and events: stage 8's opening, the
   intro, the ending, the collapsing rope bridge, stage 8's scroll and ride (spawn_player_ride first),
   the stage exit, being pulled, the sequence of STAGE_EGGMANS_TOWER_1 (y up to 1280) and YOU FAILED. */
void check_scene_states(void)
{
	if (current_player->state == PLAYER_WAITING_TO_JOIN || current_player->state == PLAYER_CONTINUE || current_player->state == PLAYER_OUT_OF_GAME || current_player->state == PLAYER_DYING || current_player->state == PLAYER_GAME_OVER || current_player->state == PLAYER_NOT_PLAYING)
		return;
	if (game->stage == STAGE_CAGE && current_object->y_int >= 1024)
		game->scroll_mode = SCROLL_FOLLOW_PLAYERS;
	if (game->running_game_mode == GAME_MODE_STAGE_08_RUSH)
		change_state_keeping_previous(PLAYER_SCENE_THROWN);
	if (game->running_game_mode == GAME_MODE_INTRO)
		change_state_keeping_previous(PLAYER_INTRO_TURN);
	if (game->running_game_mode == GAME_MODE_ENDING)
		change_state_keeping_previous(PLAYER_FINAL_STAGE);
	if (game->running_game_mode == GAME_MODE_ROPE_BRIDGE && current_player->state != PLAYER_CAUGHT && game->rope_bridge_collapsing)
	{
		current_player->substate = 0u;
		change_state_keeping_previous(PLAYER_CAUGHT);
	}
	if (game->running_game_mode == GAME_MODE_STAGE_08_SCRIPT && current_player->state != PLAYER_TRAPPED)
		change_state_keeping_previous(PLAYER_CARRIED_OFF);
	if (game->running_game_mode == GAME_MODE_STAGE_08_RIDE && game->stage_08_ride_phase)
	{
		if (!game->stage_08_riding)
		{
			spawn_player_ride();
		}
		else if (current_player->state != PLAYER_FALLING_OFF_EDGE && current_player->state != PLAYER_FALLING_INTO_PIT && current_player->state != PLAYER_CLIMBING)
		{
			change_state_keeping_previous(PLAYER_RIDING);
			if (current_player->previous_state != PLAYER_RIDING)
				current_player->substate = 0u;
		}
	}
	if (game->running_game_mode == GAME_MODE_STAGE_CLEAR || game->running_game_mode == GAME_MODE_RESULTS || game->running_game_mode == GAME_MODE_MAP)
	{
		current_player->state = PLAYER_STAGE_EXIT;
		current_player->goal_step = game->stage == STAGE_LANDSLIDE_LIMBO ? 4u : 2u;
	}
	if (current_player->state != PLAYER_PULLED && current_player->state != PLAYER_FALLING_OFF_EDGE && current_player->state != PLAYER_DROPPING && current_player->state != PLAYER_FALLING_INTO_PIT && game->players_pulled != 0u)
	{
		change_state_keeping_previous(PLAYER_PULLED);
		current_player->substate = 0u;
	}
	if (game->running_game_mode == GAME_MODE_PLAY && game->stage == STAGE_EGGMANS_TOWER_1 && current_object->health != 0 && current_player->state != PLAYER_FALLING_INTO_PIT && current_object->floor_z_int != PIT_FLOOR_Z && !current_player->ending_done && current_object->y_int <= 1280)
		change_state_keeping_previous(PLAYER_STAGE_B_SEQUENCE);
	if (game->running_game_mode == GAME_MODE_YOU_FAILED)
		change_state_keeping_previous(PLAYER_YOU_FAILED);
}

/* The half of the block the player is over: before its middle in x, or from it on. */
uint32_t half_of_block_side(const struct floor_block *block)
{
	const int32_t middle = ((block->x_max - block->x_min) >> 1) + block->x_min;

	return middle <= current_object->x ? SIDE_X_MAX : SIDE_X_MIN;
}

/* Gives the sprite the priority bits of entry 'side' of a fall_sprite_priorities row; a negative entry
   leaves them. */
static void apply_fall_priority(uint8_t row, int16_t side)
{
	const int8_t priority = fall_sprite_priorities[row][side];

	if (priority >= 0)
		current_object->sprite_palette = (current_object->sprite_palette & (PALETTE_MARK | PALETTE_COLOURS)) | (priority << 13);
}

/* Sets the player's sprite priority bits for its fall into a pit from fall_sprite_priorities: the entry
   of the block it fell from, by ledge_side (ledge_direction when inside), or by the half of the block it
   is over when the block it left is a platform's edge or end, or its current one is a diagonal or a
   two-depths block. A player off no ledge keeps its bits. */
void set_fall_sprite_priority(void)
{
	const struct floor_block *previous = floor_block_numbered(current_object->previous_floor_block);
	const struct floor_block *block = NULL;
	int16_t side = 0;

	if (previous->type_index == BLOCK_PLATFORM_END || previous->type_index == BLOCK_PLATFORM_EDGE)
	{
		apply_fall_priority(previous->fall_priorities, half_of_block_side(previous));
		return;
	}
	block = floor_block_numbered(current_object->floor_block);
	if (block->type_index == BLOCK_PLATFORM_DIAGONAL || block->type_index == BLOCK_TWO_DEPTHS)
	{
		apply_fall_priority(block->fall_priorities, half_of_block_side(block));
		return;
	}
	side = current_player->ledge_side;
	if (side == SIDE_NONE)
		side = current_player->ledge_direction;
	if (side != SIDE_NOT_USED)
		apply_fall_priority(previous->fall_priorities, side);
}

/* Starts the player's climb animation, its character's, mirrored unless the wall's axis is set. */
void set_climb_animation(void)
{
	const void *animation = sonic_climb_animation;

	if (current_object->kind != CHARACTER_SONIC)
		animation = current_object->kind == CHARACTER_RAY ? ray_climb_animation : mighty_climb_animation;
	start_animation(animation, 3, FRAME_NONE);
	current_object->sprite_flags |= SPRITE_FLIP_X;
	if (climb_wall_under(current_object)->axis != 0u)
		current_object->sprite_flags &= ~SPRITE_FLIP_X;
}

/* The climb state, from its phase on the wall. */
static void begin_climbing_on_wall(void)
{
	current_player->step_accumulator = 0;
	current_player->substate = CLIMB_ON_WALL;
	current_player->state = PLAYER_CLIMBING;
}

/* On a wall to climb a player placed there starts climbing: its character's climb animation, z raised by
   the wall's rise times how far it is into the block, climb_remaining and climb_base_z set; climbing on
   the wall. */
void start_climb_at_spawn(void)
{
	uint32_t climbed_height = 0;
	const struct climb_wall *wall = NULL;
	const struct floor_block *block = NULL;
	int32_t distance = 0;

	if (current_object->floor_type != FLOOR_CLIMB_WALL)
		return;
	set_climb_animation();
	wall = climb_wall_under(current_object);
	current_player->climb_remaining = wall->height;
	block = floor_block_numbered(current_object->floor_block);
	if (wall->axis == 0u)
		distance = current_object->x - block->x_min;
	else
		distance = block->y_max - current_object->y;
	climbed_height = (uint32_t)wall->rise * (distance >> 8);    /* cut: the product passes 31 bits */
	current_object->z -= climbed_height;
	current_player->climb_remaining -= climbed_height >> 16;
	current_player->climb_base_z = FIXED(block->height);
	begin_climbing_on_wall();
}

/* On a wall to climb starts the riding player climbing: its character's climb animation,
   x + 4 1/16, climb_base_z from the floor block, climb_remaining from its floor attribute's height less
   its height above climb_base_z; climbing on the wall. */
void start_climb(void)
{
	if (current_object->floor_type != FLOOR_CLIMB_WALL)
		return;
	set_climb_animation();
	current_object->x += FIXED(4) + FIXED(1) / 16;
	current_player->climb_base_z = FIXED(floor_block_numbered(current_object->floor_block)->height);
	current_player->climb_remaining = climb_wall_under(current_object)->height;
	current_player->climb_remaining -= current_player->climb_base_z_int - current_object->z_int;
	project_object(current_object);
	current_player->screen_x = FIXED(current_object->projected_x);
	begin_climbing_on_wall();
}

/* A 32-bit value from its two 16-bit halves. */
static uint32_t two_halves(uint16_t low, uint16_t high)
{
	return low | (uint32_t)high << 16;    /* cut: the shift fills the top bit */
}

/* Unused: the push added into the player's speed (at most MAX_SPEED) and heading, then cleared. Bug
   kept: push_x and push_y are read as 32 bits, each taking what follows it, and the clear also zeroes
   animation_speed's low part. */
void add_push_to_player_motion(void)
{
	uint32_t sum_dx = 0, sum_dy = 0;

	if ((current_player->push_x | current_player->push_y) == 0)
	{
		current_player->push_x = 0;
		current_player->push_y = 0;
		current_player->animation_speed &= ~(FIXED(1) - 1);
		return;
	}
	polar_to_xy(current_player->heading_snapped, current_object->speed_int, &game->push_motion_x, &game->push_motion_y);
	game->push_motion_x += two_halves(current_player->push_x, current_player->push_y);
	game->push_motion_y += two_halves(current_player->push_y, current_player->animation_speed);
	game->push_motion_x >>= 4;
	game->push_motion_y >>= 4;
	sum_dx = game->push_motion_x;
	sum_dy = game->push_motion_y;
	current_object->speed = square_root(sum_dx * sum_dx + sum_dy * sum_dy) << 12;
	if (current_object->speed_int < 0)
		current_object->speed = 0;
	if (current_object->speed > MAX_SPEED)
		current_object->speed = MAX_SPEED;
	current_player->heading = angle_of_vector(game->push_motion_y, game->push_motion_x);
	current_player->push_x = 0;
	current_player->push_y = 0;
	current_player->animation_speed &= ~(FIXED(1) - 1);
}

/* Sets push_x and push_y from the floor: cleared, then the floor's push added on liquid,
   pushing (not while hopping) and slippery floors, not while invulnerable.
   In quicksand it leaves the push alone. */
void apply_floor_push(void)
{
	const struct floor_push *push = NULL;

	if ((current_object->flags & FLAG_IN_QUICKSAND) != 0u)
		return;
	current_player->push_x = 0;
	current_player->push_y = 0;
	if (current_player->invulnerable_timer >= 0)
		return;
	if (current_object->floor_type == FLOOR_SLIPPERY)
		push = &slippery_floors[current_object->floor_attribute].push;
	else if (current_object->floor_type == FLOOR_LIQUID)
		push = &liquid_floors[current_object->floor_attribute];
	else if (current_object->floor_type == FLOOR_PUSHING && current_player->state != PLAYER_HOPPING)
		push = &pushing_floors[current_object->floor_attribute];
	else
		return;
	current_player->push_x += push->x;
	current_player->push_y += push->y;
}

/* For Mighty slipping off a ledge (player_state_dropping): one piece with a frame from the player's
   animation, at the player's position, that waits 16 frames before it falls (slip_piece_update). */
void spawn_slip_piece(void)
{
	struct object *piece = NULL;

	piece = allocate_object();
	if (piece == NULL)
		return;
	piece->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET | (current_object->sprite_flags & SPRITE_FLIP_X);
	piece->sprite_frame = edge_hang_record()->slip_piece_frame;
	piece->sprite_palette = current_object->sprite_palette;
	piece->sprite_offset_x = current_object->sprite_offset_x;
	piece->sprite_offset_y = current_object->sprite_offset_y;
	piece->flags = 0u;
	piece->handler = slip_piece_update;
	piece->slip_piece_wait = 16u;
	piece->speed_z = 0;
	piece->slip_side = current_player->ledge_side;
	piece->x = current_object->x;
	piece->y = current_object->y;
	piece->z = current_object->z;
	project_object(piece);
}

/* Draws a slip piece: at its base on the sides SIDE_Y_MAX and up, else under everything. */
static void queue_slip_object(void)
{
	if (current_object->slip_side >= SIDE_Y_MAX)
		queue_sprite_at_base(current_object);
	else
		queue_sprite_in_bucket(current_object, BUCKET_BACK);
}

/* Mighty's slip piece: deleted off screen; waits while slip_piece_wait counts down from
   16, then falls (GRAVITY); drawn at its base when its slip_side is SIDE_Y_MAX
   or more, else under everything. */
void slip_piece_update(void)
{
	int16_t wait = 0;

	if (is_off_screen(current_object))
	{
		delete_current_object();
		return;
	}
	wait = current_object->slip_piece_wait;
	current_object->slip_piece_wait = wait - 1;
	if (wait <= 1)
	{
		current_object->speed_z += GRAVITY;
		current_object->z += current_object->speed_z;
	}
	update_screen_position(current_object);
	queue_slip_object();
}

/* For Ray slipping off a ledge: two pieces thrown up (8 pixels a frame) and apart at half a pixel a frame in x (ledge sides SIDE_Y_MIN, SIDE_Y_MAX and SIDE_NONE) or y (SIDE_X_MAX and SIDE_X_MIN), run by slip_pieces_update;
   needs 2 free objects. */
void spawn_slip_pieces(void)
{
	struct object *piece = NULL;

	if (game->free_object_count < 2)
		return;
	game->slip_piece_speed = FIXED(1) / 2;
	for (game->slip_pieces_left = 2; game->slip_pieces_left > 0; game->slip_pieces_left--)
	{
		piece = allocate_object();
		piece->sprite_flags = VIDEO_SPRITE_UNZOOMED;
		piece->animation = edge_hang_record()->slip_pieces;
		piece->sprite_palette = current_object->sprite_palette;
		piece->sprite_offset_x = 0;
		piece->sprite_offset_y = 0;
		piece->flags = 0u;
		piece->handler = slip_pieces_update;
		piece->speed_z = -FIXED(8);
		piece->slip_side = current_player->ledge_side;
		piece->animation_frame = 0u;
		piece->animation_speed = 4;
		piece->animation_timer = 0;
		piece->x = current_object->x;
		piece->y = current_object->y;
		piece->z = current_object->z;
		switch (piece->slip_side)
		{
		case SIDE_Y_MIN:
		case SIDE_Y_MAX:
		case SIDE_NONE:
			piece->speed_x = game->slip_piece_speed;
			piece->speed_y = 0;
			break;
		case SIDE_X_MAX:
		case SIDE_X_MIN:
			piece->speed_y = game->slip_piece_speed;
			piece->speed_x = 0;
			break;
		}
		/* the second goes the other way */
		game->slip_piece_speed = -game->slip_piece_speed;
	}
}

/* Ray's two slip pieces: each moves by speed_x and speed_y, falls (GRAVITY), animates and is
   deleted off screen (margins 32 and 80); drawn at its base when its slip_side is
   SIDE_Y_MAX or more, else under everything. */
void slip_pieces_update(void)
{
	current_object->x += current_object->speed_x;
	current_object->y += current_object->speed_y;
	current_object->speed_z += GRAVITY;
	current_object->z += current_object->speed_z;
	project_object(current_object);
	if (is_off_screen_margin(current_object, 32u, 80u))
	{
		delete_current_object();
		return;
	}
	animate(current_object);
	queue_slip_object();
}

/* The player's autopilot: takes a new path from path_request or all_players_path_request
   (follow_player_path_start) or runs the current one (follow_player_path_run), and hands back the speed
   to aim for on a path (0 with none). */
uint32_t follow_player_path(void)
{
	if (current_player->path_request != 0u)
	{
		current_player->path = current_player->path_request;
		current_player->path_request = 0u;
		return follow_player_path_start();
	}
	if (game->all_players_path_request == 0u)
		return current_player->path != 0u ? follow_player_path_run() : 0u;
	if (current_player->path == game->all_players_path_request)
		return follow_player_path_run();
	current_player->path = game->all_players_path_request;
	return follow_player_path_start();
}

/* Starts path on the player: path_pointer from player_paths[path + player], speed 0, z on its
   floor, walking, not attacking, steering on and FLAG_AIM_AT_ONCE (so the first aim sets heading too); then its
   first record. */
uint32_t follow_player_path_start(void)
{
	const uint8_t path_index = current_player->path + current_object->player;

	current_player->path_pointer = player_paths[path_index];
	current_object->speed = 0;
	current_object->z = current_object->floor_z;
	current_object->speed_z = 0;
	current_player->state_timer = 0;
	use_normal_look();
	current_player->control_lock = 0u;
	current_player->state = PLAYER_WALKING;
	current_object->flags |= FLAG_AIM_AT_ONCE;
	return follow_player_path_load_record();
}

/* Whether a map coordinate is within 8 of a path record's. */
static bool is_near(int16_t coordinate, uint16_t target)
{
	const int16_t offset = coordinate - target;

	return offset >= -8 && offset <= 8;
}

/* Runs the current path: during a wait the speed to aim for is 0 (speed stopped below 32) until
   path_wait runs out; else the player heads for the record's point until within 8 in x and y (at once
   with PATH_PASS_BY), then the next record. */
uint32_t follow_player_path_run(void)
{
	const struct player_path_step *step = NULL;
	int16_t wait = 0;

	game->all_players_path_request = 0u;
	if (current_player->path_wait == 0)
	{
		step = current_player->path_pointer;
		if ((step->flags & PATH_PASS_BY) == 0u && (!is_near(current_object->x_int, step->x_or_wait) || !is_near(current_object->y_int, step->y)))
			return follow_player_path_aim_at_point();
		return follow_player_path_next_record();
	}
	wait = current_player->path_wait;
	current_player->path_wait = wait - 1;
	if (wait <= 1)
		return follow_player_path_next_record();
	if (current_object->speed_int < 32)
		current_object->speed = 0;
	return 0u;
}

/* Moves path_pointer to the next record unless its speed is negative, which ends the path (path = 0). */
uint32_t follow_player_path_next_record(void)
{
	const struct player_path_step *next = current_player->path_pointer + 1;

	if (next->speed >= 0)
	{
		current_player->path_pointer = next;
		return follow_player_path_load_record();
	}
	current_player->path = 0u;
	return follow_player_path_target_speed();
}

/* Starts the path record at path_pointer: path_speed from it; PATH_JUMP makes the player jump; a speed
   of 0 makes it wait path_wait (the record's second value) frames, else it heads for the record's point
   (follow_player_path_aim_at_point). */
uint32_t follow_player_path_load_record(void)
{
	const struct player_path_step *step = current_player->path_pointer;

	current_player->path_speed = step->speed;
	if ((step->flags & PATH_JUMP) != 0u)
	{
		start_jump();
	}
	if (current_player->path_speed != 0u)
	{
		current_player->path_wait = 0;
		return follow_player_path_aim_at_point();
	}
	current_player->path_wait = step->x_or_wait;
	return follow_player_path_target_speed();
}

/* Turns target_heading and facing_angle toward the point of the current path record (its x and y) and,
   on a path's first record (FLAG_AIM_AT_ONCE, cleared here), heading too; then
   follow_player_path_target_speed. */
uint32_t follow_player_path_aim_at_point(void)
{
	const struct player_path_step *step = current_player->path_pointer;
	const uint16_t dx = step->x_or_wait - current_object->x_int;
	const uint16_t dy = step->y - current_object->y_int;
	const uint32_t heading = (angle_of_vector(dy, dx) - 128u) & DIRECTION_WRAP;

	current_player->target_heading = heading;
	current_player->facing_angle = heading;
	if ((current_object->flags & FLAG_AIM_AT_ONCE) != 0u)
		current_player->heading = heading;
	current_object->flags &= ~FLAG_AIM_AT_ONCE;
	return follow_player_path_target_speed();
}

/* Hands back path_speed, as 16.16, the speed to aim for; a slow path (32 or less) gives 0, and stops the
   player, once its speed is under 32. */
uint32_t follow_player_path_target_speed(void)
{
	const int32_t target_speed = FIXED(current_player->path_speed);

	if (target_speed <= FIXED(32) && current_object->speed_int < 32)
	{
		current_object->speed = 0;
		return 0u;
	}
	return target_speed;
}

/* The player's state 'state', from its substate 0. */
static void set_contact_state(uint8_t state)
{
	current_player->state = state;
	current_player->substate = 0u;
}

/* Caps the player's health at its setting's maximum; then nothing holds the player. */
static void cap_player_health(void)
{
	const int8_t max_health = max_health_by_setting[current_player->joined_health_setting].max_health;

	if (current_object->health > max_health)
		current_object->health = max_health;
	check_player_contacts_clear_state();
}

/* Counts a touched ring. With the RING_IS_HEALTH settings it is a health; else a health comes every 4 rings
   (FOUR_RINGS_A_HEALTH settings) or 8 (EIGHT_RINGS_A_HEALTH), half as many with 2 or more playing. */
static void collect_ring(void)
{
	int8_t rings_for_health = 0;

	current_player->stage_rings++;
	current_player->rings++;
	current_player->flags |= PLAYER_FLAG_GOT_RING;
	switch (game->health_setting)
	{
	case RING_IS_HEALTH:
	case RING_IS_HEALTH_2:
		current_object->health++;
		cap_player_health();
		return;
	case FOUR_RINGS_A_HEALTH:
	case FOUR_RINGS_A_HEALTH_2:
		rings_for_health = 4;
		break;
	case EIGHT_RINGS_A_HEALTH:
		rings_for_health = 8;
		break;
	}
	if (game->players_in_play >= 2)
		rings_for_health /= 2;
	current_player->rings_to_health++;
	if (current_player->rings_to_health >= rings_for_health)
	{
		current_object->health++;
		current_player->rings_to_health = 0;
	}
	cap_player_health();
}

/* Puts the player in state 'state' for a hazard; a new one (not the last one) also gives its substate and
   hurt_contact_delay 2. */
static void take_hazard(struct object *toucher, uint8_t substate, uint8_t state)
{
	if (current_player->last_hazard != toucher)
	{
		current_player->substate = substate;
		current_player->last_hazard = toucher;
		current_player->hurt_contact_delay = 2;
	}
	current_player->state = state;
}

/* Takes back this frame's move, z too. */
static void return_to_previous_place(void)
{
	return_to_previous_floor();
	current_object->z = current_player->previous_z;
}

/* Bounces the player off what it ran into, toward the side its direction, half a quadrant on, falls in. */
static void bounce_off_contact(void)
{
	start_bounce(side_of_direction(current_object->direction));
}

/* Stands the player against the spiked box: stopped, its normal palette, steering again and not
   attacking. */
static void stand_against_box(void)
{
	halt_player();
	current_player->control_lock = 0u;
	current_player->state = PLAYER_STANDING;
	current_player->state_timer = -1;
	use_normal_look();
	current_object->flags &= ~FLAG_BOX_BUSY;
	current_object->flags &= ~FLAG_CANNOT_BE_HELD;
}

/* The player against a moving box: a jumping player that touched a side of it attacks it; otherwise it goes
   back to its previous place, and either stands (or bounces, at 5 pixels a frame or more) or, before the
   box in x or inside it, is carried along with the box. */
static void touch_box(struct object *box)
{
	uint16_t sides = 0;
	uint32_t carry_x = 0, carry_y = 0;

	game->contact_saved_x = current_object->x;
	game->contact_saved_y = current_object->y;
	return_to_previous_place();
	sides = side_of_box(current_object, box);
	game->contact_box_side = sides;
	if (sides != BOX_SIDE_LOW_X && sides != 0u && current_player->state == PLAYER_JUMPING)
	{
		check_player_contacts_attack(box);
		return;
	}
	current_object->flags |= FLAG_NO_EDGE_PUSH;
	if (game->contact_box_side != 0u)
	{
		if (game->contact_box_side != BOX_SIDE_LOW_X)
		{
			if (current_object->speed_int < BOUNCE_OFF_SPEED)
				stand_against_box();
			else
				bounce_off_contact();
			return;
		}
		current_object->x = game->contact_saved_x;
		current_object->y = game->contact_saved_y;
	}
	carry_x = box->speed_x;
	carry_y = box->speed_y * 2u;
	unproject_point(&carry_x, &carry_y);
	current_object->x += carry_x * 2u;
	current_player->previous_x = current_object->x;
	current_object->y += carry_y;
	current_player->previous_y = current_object->y;
	stand_against_box();
}

/* The player falls off where it is (the edge of a sinkhole), with the direction and twice the speed it had;
   heading and ledge_side come from the object. */
static void fall_from_contact(const struct object *toucher)
{
	current_object->flags |= FLAG_ON_SINKHOLE_EDGE;
	current_player->flags &= ~PLAYER_FLAG_NO_TEETER;
	current_player->flags &= ~PLAYER_FLAG_OVER_EDGE;
	if (current_player->state == PLAYER_OVER_EDGE || current_player->state == PLAYER_DROPPING)
		return;
	if (current_object->speed_x == 0 && current_object->speed_y == 0)
	{
		current_object->speed = 0;
		current_object->direction = toucher->direction;
	}
	if (current_player->state == PLAYER_SKIDDING && current_object->speed_int == 0)
	{
		current_object->speed = FIXED(256);
		set_speed_from_direction(current_object);
	}
	change_state_keeping_previous(PLAYER_OVER_EDGE);
	current_player->substate = OVER_EDGE_JUMPED;
	current_object->floor_block = -1;
	current_object->floor_z = FIXED(PIT_FLOOR_Z);
	current_player->ledge_pullback = 0;
	current_player->slip_distance = 0;
	current_player->control_lock = 0u;
	current_object->flags &= ~FLAG_AT_OBJECT_EDGE;
	use_normal_look();
	current_player->heading = toucher->direction;
	current_object->speed_x = current_object->speed_x * 2u;
	current_object->speed_y = current_object->speed_y * 2u;
	current_player->ledge_side = toucher->direction / DIRECTION_QUARTER;
	current_player->fall_draw_depth = previous_floor_depth();
}

/* Sets push_x and push_y, 24576 long, toward the object the player touches. */
static void push_toward_contact(void)
{
	const struct object *toucher = object_or_first(current_object->touched_by);
	const uint16_t dx = toucher->x_int - current_object->x_int;
	const uint16_t dy = toucher->y_int - current_object->y_int;
	const uint32_t angle = (angle_of_vector(dy, dx) - 128u) & DIRECTION_WRAP;

	current_player->push_x = (sine_table[angle] * 24576) >> 16;
	current_player->push_y = -((cosine_table[angle] * 24576) >> 16);
}

/* Quicksand: FLAG_IN_QUICKSAND (its sound on the first frame), touch_distance replaced by its square root;
   from 8 down the player is caught (a splash and a sound the first time). Pushes the player toward it. */
static void sink_into_contact(void)
{
	const bool already_in = (current_object->flags & FLAG_IN_QUICKSAND) != 0u;

	current_object->flags |= FLAG_IN_QUICKSAND;
	if (!already_in)
		play_sound(sink_voices[current_object->kind]);
	current_object->touch_distance = square_root((uint16_t)current_object->touch_distance);    /* cut: the squared distance comes as 16 bits, unsigned */
	if (current_object->touch_distance <= 8)
	{
		const bool already_caught = (current_player->flags & PLAYER_FLAG_CAUGHT) != 0u;

		current_player->flags |= PLAYER_FLAG_CAUGHT;
		if (!already_caught)
		{
			current_player->sink_depth = 0;
			current_player->mishap_flag = true;
			play_character_voice(&voice_struggle);
			spawn_sink_swirl();
		}
	}
	push_toward_contact();
}

/* The object the player touches, when there is something to do with it; else NULL: on a path (but paths
   20 to 22), untouched, an object with FLAG_NO_CONTACT, or a hazard while invulnerable. */
static struct object *contact_to_act_on(void)
{
	struct object *toucher = NULL;

	if (current_player->path_request != 0u || game->all_players_path_request != 0u || (current_player->path != 0u && (current_player->path < 20 || current_player->path > 22)) || (current_object->flags & FLAG_TOUCHED) == 0u)
		return NULL;
	toucher = object_or_first(current_object->touched_by);
	if ((toucher->flags & FLAG_NO_CONTACT) != 0u)
		return NULL;
	if (toucher->kind != CONTACT_GRAB)
		current_object->flags &= ~FLAG_GRIP;
	/* the kinds that an invulnerable player goes through */
	switch (toucher->kind)
	{
	case CONTACT_SOLID:
	case CONTACT_ELECTRIC_POLE:
	case CONTACT_FIREBALL:
	case CONTACT_MOVING_BOX:
	case CONTACT_QUICKSAND:
	case CONTACT_WHIRLWIND:
	case CONTACT_FIRE_SPAWNER:
	case CONTACT_HURT_IN_PLACE:
		if (current_player->invulnerable_timer >= 0)
			return NULL;
		break;
	}
	return toucher;
}

/* The contacts that hurt, tumble, stun or blow away the player; false when object is not one of them. */
static bool apply_hazard_contact(struct object *toucher)
{
	switch (toucher->kind)
	{
	case CONTACT_CRAWLER:
	case CONTACT_HAZARD_2:
	case CONTACT_HAZARD_3:
	case CONTACT_TREADMILL:
		check_player_contacts_hurt_unless_invulnerable(toucher);
		return true;
	case CONTACT_HEAVY:
	case CONTACT_CRAWLER_SHELL:
	case CONTACT_ROLLER:
	case CONTACT_ICICLE:
		check_player_contacts_hurt(toucher);
		return true;
	case CONTACT_PADDED_WALL:
		check_player_contacts_attack_or_hurt(HURT_PADDED_WALL, toucher);
		return true;
	case CONTACT_FENCE_POST:
	case CONTACT_ELECTRIC_POLE:
		take_hazard(toucher, HURT_ELECTRIC, PLAYER_HURT);
		return true;
	case CONTACT_HURT_IN_PLACE:
		take_hazard(toucher, 0u, PLAYER_HURT);
		return true;
	case CONTACT_FLAME:
	case CONTACT_FIREBALL:
		take_hazard(toucher, 0u, PLAYER_TUMBLING);
		return true;
	case CONTACT_SPIKE_PANEL:
		if (current_player->state != PLAYER_STUNNED)
			set_contact_state(PLAYER_STUNNED);
		return true;
	case CONTACT_FIRE_BLAST:
	case CONTACT_FIRE_SPAWNER:
		set_contact_state(PLAYER_BLOWN_AWAY);
		return true;
	case CONTACT_GEYSER:
		current_object->flags |= FLAG_NO_EDGE_PUSH;
		check_player_contacts_hurt_unless_invulnerable(toucher);
		return true;
	case CONTACT_GEYSER_FRONT:
		current_object->flags |= FLAG_NO_EDGE_PUSH;
		check_player_contacts_hurt(toucher);
		return true;
	}
	return false;
}

/* A jumping player is held by a grab or a vine. */
static void hold_jumping_player(struct object *toucher)
{
	if ((current_object->flags & FLAG_CANNOT_BE_HELD) != 0u || current_player->state != PLAYER_JUMPING)
		return;
	current_player->holder = toucher;
	set_contact_state(PLAYER_HELD);
	current_object->sprite_flags &= ~SPRITE_FLIP_X;
	current_object->sprite_frame = character_value(PICTURE_SONIC_HELD_HANGING, PICTURE_RAY_HELD_HANGING, PICTURE_MIGHTY_HELD_HANGING);
	use_normal_look();
}

/* A propped board: a jumping player attacks it, a slow one is stopped by it, a fast one sticks to it. */
static void touch_propped_board(struct object *toucher)
{
	if (current_player->state == PLAYER_JUMPING)
		check_player_contacts_attack(toucher);
	else if (current_object->speed_int < 512)
		check_player_contacts_solid(toucher);
	else
		set_contact_state(PLAYER_STUCK);
}

/* A rod's handle is grabbed once its rod is at the grabbable angle. */
static void grab_rod(const struct object *handle)
{
	const struct object *rod = handle->parent;

	if (rod->handle_rod.angle != ROD_GRABBABLE_ANGLE)
		return;
	set_contact_state(PLAYER_CLIMBING_OBJECT);
	current_player->climb_remaining = handle->rod_climb;
}

/* What touching an object does to the player, by the kind of the object in touched_by: rings give rings
   and health, hazards hurt or tumble it, solid kinds stop or bounce it, others launch, hold, catch or
   sink it. */
void check_player_contacts(void)
{
	struct object *toucher = contact_to_act_on();

	if (toucher == NULL)
	{
		check_player_contacts_clear_state();
		return;
	}
	if (apply_hazard_contact(toucher))
		return;
	switch (toucher->kind)
	{
	case CONTACT_RING:
	case CONTACT_RING_2:
		collect_ring();
		break;
	case CONTACT_SOLID:
	case CONTACT_SOLID_STURDY:
	case CONTACT_CRATE:
	case CONTACT_RAM_TARGET:
		check_player_contacts_solid(toucher);
		break;
	case CONTACT_CATAPULT:
	case CONTACT_CATAPULT_HIGH:
		if (toucher->catapult.state == CATAPULT_FIRED)
		{
			current_player->state = PLAYER_LAUNCHED;
			current_player->substate = toucher->kind == CONTACT_CATAPULT_HIGH;
		}
		break;
	case CONTACT_GRAB:
	case CONTACT_VINE:
		hold_jumping_player(toucher);
		break;
	case CONTACT_PROPPED_BOARD:
		touch_propped_board(toucher);
		break;
	case CONTACT_MOVING_BOX:
		touch_box(toucher);
		break;
	case CONTACT_ROD_HANDLE:
		grab_rod(toucher);
		break;
	case CONTACT_SINKHOLE_EDGE:
		fall_from_contact(toucher);
		break;
	case CONTACT_QUICKSAND:
		sink_into_contact();
		break;
	case CONTACT_SINKHOLE_RIM:
		current_player->flags |= PLAYER_FLAG_NO_TEETER;
		current_object->flags &= ~FLAG_ON_SINKHOLE_EDGE;
		break;
	case CONTACT_TORNADO:
		if ((current_player->flags & PLAYER_FLAG_CAUGHT) == 0u)
			set_contact_state(PLAYER_SWEPT_AWAY);
		break;
	case CONTACT_WHIRLWIND:
		if (current_player->state != PLAYER_TRIPPED && current_player->state != PLAYER_TEETERING && current_player->state != PLAYER_OVER_EDGE
		    && current_player->state != PLAYER_HURT && current_object->floor_type != FLOOR_QUICKSAND && current_object->floor_type != FLOOR_LIQUID)
			set_contact_state(PLAYER_TRIPPED);
		break;
	case CONTACT_LID_TRAP:
		set_contact_state(PLAYER_STUCK_ON_OBJECT);
		break;
	case CONTACT_GRIP:
		set_contact_state(PLAYER_HELD_STILL);
		break;
	case CONTACT_RISING_SAW:
		set_contact_state(PLAYER_KNOCKED_OFF);
		break;
	}
}

/* Nothing holds the player: not pushed out, no last hazard or damaged object (the next touch counts as
   new), not gripping, halted or in quicksand, and teetering again. */
void check_player_contacts_clear_state(void)
{
	current_player->pushed_out = 0;
	current_player->last_hazard = NULL;
	current_player->last_damaged = NULL;
	current_object->flags &= ~FLAG_GRIP;
	current_object->flags &= ~FLAG_HALTED;
	current_object->flags &= ~FLAG_IN_QUICKSAND;
	current_player->flags &= ~PLAYER_FLAG_NO_TEETER;
}

/* While invulnerable_timer runs nothing holds the player; says whether it runs. */
static bool clear_contacts_if_invulnerable(void)
{
	if (current_player->invulnerable_timer < 0)
		return false;
	check_player_contacts_clear_state();
	return true;
}

/* Ignores toucher while invulnerable_timer runs (check_player_contacts_clear_state); else
   check_player_contacts_hurt. */
void check_player_contacts_hurt_unless_invulnerable(struct object *toucher)
{
	if (!clear_contacts_if_invulnerable())
		check_player_contacts_hurt(toucher);
}

/* Hurts the player with substate 0 (check_player_contacts_attack_or_hurt), so a jumping player attacks
   instead. */
void check_player_contacts_hurt(struct object *toucher)
{
	check_player_contacts_attack_or_hurt(0u, toucher);
}

/* A jumping player attacks toucher (check_player_contacts_attack); otherwise it is hurt, taking
   new_substate and hurt_contact_delay 2 only for a new toucher. */
void check_player_contacts_attack_or_hurt(uint8_t new_substate, struct object *toucher)
{
	if (current_player->state == PLAYER_JUMPING)
		check_player_contacts_attack(toucher);
	else
		take_hazard(toucher, new_substate, PLAYER_HURT);
}

/* Sends the player out of what holds it, toward the screen centre (aimed the first frame). */
static void push_player_out_of_solid(void)
{
	int32_t step_x = 0, step_y = 0;

	if (current_player->pushed_out == 0)
	{
		aim_at_screen_centre(&step_x, &step_y);
		current_player->push_out_x = step_x;
		current_player->push_out_y = step_y;
		current_object->speed = 0;
		current_player->ground_speed = 0;
	}
	current_player->pushed_out = -1;
	current_player->previous_x = current_object->x;
	current_player->previous_y = current_object->y;
	current_object->x += current_player->push_out_x;
	current_object->y += current_player->push_out_y;
	current_player->jump_delay = 2;
	current_player->state = PLAYER_STANDING;
}

/* The solid object stops the player: back to its previous place and floor, bouncing at 5 pixels a frame or
   more (not off a crate), else standing. */
static void block_player(const struct object *toucher)
{
	current_object->flags |= FLAG_NO_EDGE_PUSH;
	return_to_previous_place();
	if (toucher->kind != CONTACT_CRATE && current_object->speed_int >= BOUNCE_OFF_SPEED)
	{
		bounce_off_contact();
		return;
	}
	halt_player();
	current_player->control_lock = 0u;
	current_player->state = PLAYER_STANDING;
}

/* The player against a solid object: jumping, it attacks it; otherwise it goes back to its previous place
   and floor and bounces at 5 pixels a frame or more (not off a crate) or stops. After 30 frames on the same
   object it is pushed out toward the screen centre (pushed_out); climbing, it undoes the climb step. */
void check_player_contacts_solid(struct object *toucher)
{
	int8_t push_out_delay = 0;

	if (current_player->state == PLAYER_JUMPING)
	{
		check_player_contacts_attack(toucher);
		return;
	}
	if (current_player->state == PLAYER_CLIMBING)
	{
		if (clear_contacts_if_invulnerable())
			return;
		if (current_player->pushed_out != 0)
			return;
		if (current_player->last_hazard != toucher)
		{
			current_player->push_out_delay = PUSH_OUT_DELAY;
			current_player->last_hazard = toucher;
		}
		push_out_delay = current_player->push_out_delay;
		current_player->push_out_delay = push_out_delay - 1;
		if (push_out_delay <= 1)
			current_player->pushed_out = -1;
		current_player->screen_x = current_player->saved_screen_x;
		current_object->projected_y = current_player->saved_screen_y;
		current_object->z = current_player->previous_z;
		current_player->climb_remaining = current_player->saved_climb_remaining;
		current_object->animation_speed = -1;
		current_object->animation_frame = 0u;
		current_player->step_accumulator = 0;
		current_player->side_step_accumulator = 0;
		return;
	}
	if (current_player->state == PLAYER_STUNNED)
		return;
	if (current_player->pushed_out < 0)
	{
		push_player_out_of_solid();
		return;
	}
	if (current_player->last_hazard != toucher)
	{
		current_player->push_out_delay = PUSH_OUT_DELAY;
		current_player->last_hazard = toucher;
		block_player(toucher);
		return;
	}
	push_out_delay = current_player->push_out_delay;
	current_player->push_out_delay = push_out_delay - 1;
	if (push_out_delay <= 1)
		push_player_out_of_solid();
	else
		block_player(toucher);
}

/* The kinds that take a hit without giving way. */
static bool is_sturdy(uint8_t kind)
{
	return kind == CONTACT_SOLID_STURDY || kind == CONTACT_HEAVY || kind == CONTACT_PADDED_WALL || kind == CONTACT_CRAWLER_SHELL || kind == CONTACT_FENCE_POST
	       || kind == CONTACT_PROPPED_BOARD || kind == CONTACT_ROLLER || kind == CONTACT_MOVING_BOX;
}

/* A jumping player hits toucher once: toucher is marked hit and loses attack_power health. If that finishes
   it and it is not sturdy, the player gets hit_stop 3; else it is thrown back with a hop, along toucher's
   direction (FLAG_SENDS_ITS_WAY) or back the way it came. */
void check_player_contacts_attack(struct object *toucher)
{
	int8_t attack_power = 0, health = 0;

	if (current_player->last_damaged == toucher)
		return;
	current_player->last_damaged = toucher;
	toucher->flags |= OBJECT_HIT;
	attack_power = current_player->attack_power;
	health = toucher->health;
	toucher->health = health - attack_power;
	if (health <= attack_power && !is_sturdy(toucher->kind))
	{
		current_player->hit_stop = 3u;
		return;
	}
	current_object->flags |= FLAG_HOLD_HEADING;
	if ((toucher->flags & FLAG_SENDS_ITS_WAY) != 0u)
		current_object->direction = toucher->direction;
	else if (current_object->speed_int != 0)
		current_object->direction = (current_object->direction + DIRECTION_TURN / 2) & DIRECTION_WRAP;
	else
		current_object->direction = toucher->direction & DIRECTION_WRAP;
	hop_back();
	current_object->x = current_player->previous_x;
	current_object->y = current_player->previous_y;
}
