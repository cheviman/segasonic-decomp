/**
 *    Name:        player/scene_states.c
 *    Description: the player's states in scenes and stage events: out of the game, continue, entering and leaving a stage, tumbling, blown away, the intro and opening scenes, stunned, choosing a character, YOU FAILED, held, stuck
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"


static const struct character_voice voice_surprise = {
	SOUND_SONIC_CRY, SOUND_RAY_CRY, SOUND_MIGHTY_SCREAM
};
static const struct character_voice voice_tumble = {
	SOUND_SONIC_TUMBLE, SOUND_RAY_TUMBLE, SOUND_MIGHTY_TUMBLE
};
static const struct character_voice voice_stage_b = {
	SOUND_SONIC_STAGE_B, SOUND_RAY_STAGE_B, SOUND_MIGHTY_STAGE_B
};

/* sprite_palette: the colour sets of what these states draw */
#define PALETTE_SET_BITS            0xFFFu     /* the bits of a sprite_palette that pick the set */
#define PALETTE_SONIC_KNOCKED_OUT   0xA90u
#define PALETTE_RAY_KNOCKED_OUT     0xAA0u
#define PALETTE_MIGHTY_KNOCKED_OUT  0xA80u
#define PALETTE_BLOWN_AWAY_PUFF     0x8360u
#define PALETTE_STUCK_EFFECT        0x8380u    /* over a player stuck in a board */
#define PALETTE_STUCK_HOLE          0x8390u    /* the hole, while the player shakes */

/* queue_sprite_at_depth's screen line of depth 0, drawn first, behind everything */
#define DEPTH_BEHIND_ALL            (-16)

/* scene_step_seen in the game intro: the player's turn has begun and its path was asked for */
#define INTRO_TURN_BEGUN            0xFFu

/* The character's tumbling animations. */
static const struct frame_animation *const *tumble_animations(void)
{
	return character_table(sonic_tumble_animations, ray_tumble_animations, mighty_tumble_animations);
}

/* Erases the player's GAME OVER. */
static void erase_game_over_text(void)
{
	const uint8_t *text = hud_game_over_text;
	video_text_place place = player_text_place(hud_game_over_positions_2p, hud_game_over_positions_3p, current_object->player);

	erase_text_here(0u, &text, &place);
}

/* Erases the player's message. */
static void erase_message_text(void)
{
	const uint8_t *text = hud_message_blank_text;
	video_text_place place = player_text_place(hud_text_positions_2p, hud_text_positions_3p, current_object->player);

	erase_text_lines(&text, &place);
}

/* A start was taken: the player joins the game again (player_join) */
static void join_again(void)
{
	current_object->handler = player_join;
	current_player->substate = 0u;
	current_player->is_joining = true;
	current_player->in_game = 1;
}

/* Takes 4 of the player's health, not below 0 */
void lose_4_health(void)
{
	if (current_object->health <= 4)
		current_object->health = 0;
	else
		current_object->health -= 4;
}

/* Out of the game, on to the continue countdown: 9 seconds */
void leave_for_continue(void)
{
	current_player->previous_z &= ~(FIXED(1) / 256 - 1);
	current_player->in_game = 0;
	current_player->continue_seconds = 9;
	current_player->continue_frames = 0;
	current_player->state = PLAYER_CONTINUE;
}

/* PLAYER_OUT_OF_GAME: on its first frame clears its status and stage_rings, erases its name and prints GAME
   OVER in its HUD. A start with credits joins again, unless joining is closed; else after 120 frames it waits
   to join. GAME OVER is erased either way. */
void player_state_out_of_game(void)
{
	video_text_place place = {0};
	const uint8_t *text = NULL;

	if (current_player->state_timer == 0)
	{
		game->player_statuses[current_object->player] = STATUS_OUT;
		place = player_text_place(hud_name_positions_2p, hud_name_positions_3p, current_object->player);
		text = hud_mighty_name_text;
		erase_text_here(0u, &text, &place);
		text = hud_game_over_text;
		place = player_text_place(hud_game_over_positions_2p, hud_game_over_positions_3p, current_object->player);
		print_text_here(&text, &place);
		current_player->stage_rings = 0u;
	}
	if (!game->joining_closed && try_join())
	{
		join_again();
		current_player->rings = 0u;
		current_player->stages_reached = 1u;
	}
	else
	{
		if (++current_player->state_timer < 120)
			return;
		current_player->state = PLAYER_WAITING_TO_JOIN;
	}
	erase_game_over_text();
}

/* The countdown is over: game over */
static void end_continue(void)
{
	current_player->state = PLAYER_GAME_OVER;
	current_player->continue_frames = 0;
	current_player->continue_seconds = 0;
	current_player->state_timer = 0;
	erase_message_text();
}

/* First frame of the countdown: out of play, CONTINUE in the HUD, the game recorded and the character
   free to be chosen again */
static void start_continue(void)
{
	video_text_place place = {0};
	const uint8_t *text = NULL;

	game->player_statuses[current_object->player] = STATUS_CONTINUE;
	current_object->flags |= FLAG_OUT_OF_PLAY;
	text = hud_ring_count_blank_text;
	place = player_text_place(hud_ring_count_positions_2p, hud_ring_count_positions_3p, current_object->player);
	erase_text_here(0u, &text, &place);
	place = player_text_place(hud_continue_positions_2p, hud_continue_positions_3p, current_object->player);
	text = hud_continue_text;
	print_text_here(&text, &place);
	record_player_game();
	if (current_object->player == 0u)
		platform_lamps_set(0u);
	else
		platform_lamps_set(current_object->player == 1u ? 2u : 4u);
	game->characters_taken &= ~(1u << current_object->kind);
}

/* The credit counts and the seconds left, with the "press start" prompt of a single credit */
static void draw_continue_countdown(void)
{
	video_text_place place = {0};
	uint16_t saved_credits_per_start = 0;

	draw_player_credits();
	place = player_text_place(hud_continue_positions_2p, hud_continue_positions_3p, current_object->player);
	video_text_move(&place, 10u);
	draw_hex_2(current_player->continue_seconds, 0u, place);
	saved_credits_per_start = game->credits_per_start;
	game->credits_per_start = 1u;
	draw_player_start_prompt();
	game->credits_per_start = saved_credits_per_start;
}

/* object->player of a player: which side of the cabinet it plays at */
enum { SEAT_1P = 0, SEAT_2P = 1, SEAT_3P = 2, SEAT_1P_TOO = 3 };

/* The bit of inputs_pressed that is this player's jump button */
static uint32_t jump_input(void)
{
	switch (current_object->player)
	{
	case SEAT_1P:
	case SEAT_1P_TOO:
		return INPUT_1P_JUMP;
	case SEAT_2P:
		return INPUT_2P_JUMP;
	case SEAT_3P:
		return INPUT_3P_JUMP;
	}
	return INPUT_SERVICE;    /* no such player */
}

/* PLAYER_CONTINUE, the continue countdown: on entry, at 9 seconds, start_continue. Each frame it shows the
   credits and the seconds left; a credit joins again, the jump button below 7 seconds skips a second, and past
   0, or with joining closed, it is game over. */
void player_state_continue(void)
{
	if (current_player->continue_seconds == 9 && current_player->continue_frames == 0)
		start_continue();
	if (game->joining_closed)
	{
		end_continue();
		return;
	}
	draw_continue_countdown();
	if (current_player->continue_seconds < 7 && (game->inputs_pressed & jump_input()) != 0u)
		current_player->continue_frames = 60;
	if (try_continue())
	{
		join_again();
		erase_message_text();
		return;
	}
	current_player->continue_frames++;
	if (current_player->continue_frames >= 60)
	{
		current_player->continue_frames = 0;
		if (current_player->continue_seconds-- <= 1)
			end_continue();
	}
}

/* player_state_in_zone's substate */
enum { ZONE_ENTER = 0, ZONE_STEER, ZONE_RESTART };

/* PLAYER_IN_ZONE, on a treadmill: on entry it stands on its floor with its normal look and controls, the first
   time with a sign over it; then each frame check_player_contacts and, unless that hurt it,
   player_in_zone_steer. */
void player_state_in_zone(void)
{
	switch (current_player->substate)
	{
	case ZONE_ENTER:
	case ZONE_RESTART:
		current_player->substate++;
		current_object->z = current_object->floor_z;
		use_normal_look();
		current_player->control_lock = 0u;
		current_object->direction = DIRECTION_PLUS_X;
		face_movement_direction();
		add_player_to_lists();
		if (!current_player->zone_sign_spawned)
		{
			spawn_listed_sign(current_object->x_int, current_object->y_int, SIGN_ZONE, current_object->z_int);
			current_player->zone_sign_spawned = true;
		}
		queue_sprite_at_base(current_object);
		return;
	case ZONE_STEER:
		check_player_contacts();
		if (current_player->state == PLAYER_HURT || current_player->state == PLAYER_TUMBLING)
		{
			player_dispatch_state_again();
			return;
		}
		player_in_zone_steer();
		return;
	}
}

/* Steering in a zone: the speed follows the square of the trackball's speed (raised at once, lowered by 1/32
   of the gap each frame); with no input below speed 32 the player stands. Picks the standing, walking or running
   state for player_animate to draw, then goes back to PLAYER_IN_ZONE while the zone holds the player. */
void player_in_zone_steer(void)
{
	int32_t target_speed = 0;

	read_player_trackball();
	if ((current_player->trackball_x | current_player->trackball_y) == 0 && current_object->speed_int < 32)
	{
		current_object->speed = 0;
		current_player->state = PLAYER_STANDING;
	}
	else
	{
		target_speed = squared_trackball_speed();
		if (target_speed <= current_object->speed)
			current_object->speed += (target_speed - current_object->speed) >> 5;
		else
			current_object->speed = target_speed;
		current_player->animation_speed = current_object->speed;
		if (current_player->animation_speed_int == 0)
			current_player->state = PLAYER_STANDING;
		else if (current_player->animation_speed_int <= 512)
			current_player->state = PLAYER_WALKING;
		else
			current_player->state = current_player->animation_speed_int <= 1264 ? PLAYER_RUNNING : PLAYER_RUNNING_FAST;
	}
	update_screen_position(current_object);
	update_player_blink();
	player_animate();
	current_player->free_turn_timer = 16;
	if ((current_object->flags & FLAG_IN_ZONE) != 0u)
		current_player->state = PLAYER_IN_ZONE;
	add_player_to_lists();
}

/* player_state_entering_stage's entry_step */
enum { ENTRY_START = 0, ENTRY_WALKING, ENTRY_RESTART };

/* PLAYER_ENTERING_STAGE, walking in on the stage's entry path (stages 3, 4 and 10-16; others return at once):
   asks for the stage's scripted path (stage 4 adds the character's cry) and goes on moving as previous_state
   until it ends. */
void player_state_entering_stage(void)
{
	switch (game->stage)
	{
	case STAGE_TRAP_TOWER:
	case STAGE_LANDSLIDE_LIMBO:
	case STAGE_DESERT_DODGE:
	case STAGE_EGGMANS_TOWER_1:
	case STAGE_EGGMANS_TOWER_2:
	case STAGE_EGGMANS_TOWER_3:
	case STAGE_EGGMANS_TOWER_4:
	case STAGE_EGGMANS_TOWER_5:
	case STAGE_WILD_WATER_WAYS:
		break;
	default:
		return;
	}
	switch (current_player->entry_step)
	{
	case ENTRY_START:
	case ENTRY_RESTART:
		current_player->path_request = stage_player_entries[game->stage];
		current_object->flags |= FLAG_ON_PATH;
		current_player->entry_step++;
		if (game->stage == STAGE_LANDSLIDE_LIMBO)
			play_character_voice(&voice_climb_step);
		break;
	case ENTRY_WALKING:
		if (current_player->path == 0u)
		{
			current_object->flags &= ~FLAG_ON_PATH;
			current_player->enter_on_respawn = false;
			/* replaced by previous_state at once */
			current_player->state = PLAYER_STANDING;
			current_player->substate = 0u;
		}
		break;
	default:
		return;
	}
	current_player->state = current_player->previous_state;
	player_move();
}

/* player_stage_4_exit's goal_step */
enum { EXIT4_START = 0, EXIT4_WAIT, EXIT4_RUN, EXIT4_JUMP, EXIT4_GONE, EXIT4_RESTART };

/* where the player jumps from */
enum { STAGE_4_EXIT_X = 4645, STAGE_4_EXIT_Y = 5177 };

/* The exit of stage 4 starts: the player lands and heads for the way out. */
static void stage_4_exit_start(void)
{
	current_player->goal_step++;
	current_player->state_timer = 360;
	game->stage_exit_started = true;
	current_object->z = current_object->floor_z;
	use_normal_look();
	current_object->flags &= ~FLAG_HIDDEN;
	current_object->flags &= ~FLAG_BLINKING;
	current_player->stages_reached++;
	current_object->direction = angle_of_vector(STAGE_4_EXIT_Y - current_object->y_int, STAGE_4_EXIT_X - current_object->x_int);
	face_movement_direction();
	current_object->speed = FIXED(1024);
	current_player->animation_speed = current_object->speed;
	set_speed_from_direction(current_object);
	current_object->animation_timer = 0;
	player_animate_standing();
}

/* Runs until within 160 of the jumping place */
static void stage_4_exit_run(void)
{
	int32_t dx = 0, dy = 0;

	current_object->x += current_object->speed_x;
	current_object->y += current_object->speed_y;
	project_object(current_object);
	dx = STAGE_4_EXIT_X - current_object->x_int;
	dy = STAGE_4_EXIT_Y - current_object->y_int;
	if (dy * dy + dx * dx <= 160 * 160)
	{
		current_player->goal_step++;
		current_object->speed_z = -FIXED(4);
		current_player->flags |= PLAYER_FLAG_NO_SHADOW;
		play_sound(SOUND_SLIP);
	}
	player_animate_running();
}

/* Jumps and falls out of the screen */
static void stage_4_exit_jump(void)
{
	current_object->speed_z += GRAVITY;
	current_object->z += current_object->speed_z;
	current_object->x += current_object->speed_x;
	current_object->y += current_object->speed_y;
	project_object(current_object);
	if (current_object->screen_y >= 184)
	{
		current_player->goal_step++;
		game->players_finished[current_object->player] = true;
	}
	if (current_object->speed_z_int >= 0)
	{
		queue_sprite_at_depth(current_object, DEPTH_BEHIND_ALL);
		return;
	}
	queue_sprite_at_base(current_object);
}

/* Stage 4's exit: stands, runs to the jumping place, jumps and falls out of the screen */
static void player_stage_4_exit(void)
{
	switch (current_player->goal_step)
	{
	case EXIT4_START:
	case EXIT4_RESTART:
		stage_4_exit_start();
		return;
	case EXIT4_WAIT:
		if (current_player->state_timer-- <= 1)
			current_player->goal_step++;
		update_screen_position(current_object);
		current_object->animation_timer = 2;
		player_animate_standing();
		return;
	case EXIT4_RUN:
		stage_4_exit_run();
		return;
	case EXIT4_JUMP:
		stage_4_exit_jump();
		return;
	case EXIT4_GONE:
		current_player->flags |= PLAYER_FLAG_NO_SHADOW;
		return;
	}
}

/* player_state_stage_exit's goal_step */
enum { EXIT_START = 0, EXIT_WALKING, EXIT_GONE, EXIT_RESTART };

/* PLAYER_STAGE_EXIT: walks its goal's exit path (one more stage reached, except after stages 5 and 11-15),
   then has finished and has no shadow. Stage 4 has its own (player_stage_4_exit). */
void player_state_stage_exit(void)
{
	if (game->stage == STAGE_LANDSLIDE_LIMBO)
	{
		player_stage_4_exit();
		return;
	}
	if (game->stage > STAGE_19)
		return;
	switch (current_player->goal_step)
	{
	case EXIT_START:
	case EXIT_RESTART:
		current_player->goal_step++;
		current_object->flags |= FLAG_ON_PATH;
		current_player->control_lock = 0u;
		current_player->path_request = stage_goals[game->stage]->exit_path;
		game->stage_exit_started = true;
		if (game->stage != STAGE_CAGE && (game->stage < STAGE_EGGMANS_TOWER_1 || game->stage > STAGE_EGGMANS_TOWER_5))
			current_player->stages_reached++;
		current_object->z = current_object->floor_z;
		player_move();
		return;
	case EXIT_WALKING:
		if (current_player->path_request != 0u || current_player->path != 0u)
		{
			current_player->state = current_player->previous_state;
			player_move();
			return;
		}
		current_player->goal_step++;
		game->players_finished[current_object->player] = true;
		return;
	case EXIT_GONE:
		current_player->flags |= PLAYER_FLAG_NO_SHADOW;
		return;
	}
}

/* A frame of the tumble after its first flight: flashing, on its floor, queued at it */
static void draw_tumbling_player(void)
{
	place_flashing_player();
	current_player->draw_depth = queue_sprite_at_floor(current_object);
}

/* The tumbled player lying, and about to walk off */
static void draw_lying_player(void)
{
	update_player_blink();
	find_floor(current_object);
	current_object->z = current_object->floor_z;
	project_object(current_object);
	keep_player_on_screen();
	add_player_to_lists();
	if ((current_object->flags & FLAG_HIDDEN) == 0u)
		queue_sprite_at_base(current_object);
}

/* player_state_tumbling's substate */
enum
{
	TUMBLE_START = 0,        /* costs health */
	TUMBLE_START_FREE,
	TUMBLE_FLY,
	TUMBLE_LANDED,
	TUMBLE_FIRST_BOUNCE,
	TUMBLE_LANDED_AGAIN,
	TUMBLE_SECOND_BOUNCE,
	TUMBLE_LIE,
	TUMBLE_KNOCKED_OUT,
	TUMBLE_RESTART
};

/* A moment on the floor, then up again with half the push */
static void tumble_landed(void)
{
	if (current_player->state_timer-- <= 1)
	{
		current_player->substate++;
		current_object->speed_z = -FIXED(4);
		current_object->animation_timer = 0;
		current_object->animation_speed = 6;
		current_object->animation_frame = 8u;
		current_object->speed_x >>= 1;
		current_object->speed_y >>= 1;
	}
	place_flashing_player();
	current_player->draw_depth = queue_sprite_at_base(current_object);
}

/* Falls until its first bounce. */
static void tumble_first_bounce(void)
{
	fly_a_frame(GRAVITY);
	if (current_object->floor_z_int <= current_object->z_int)
	{
		current_player->substate++;
		current_object->z = current_object->floor_z;
		current_object->speed_z = -FIXED(4);
		current_object->animation_timer = 0;
		current_object->animation_frame = 7u;
		animate_flagged_step(current_object);
	}
	else if (current_object->animation_speed >= 0)
	{
		animate_flagged_steps(current_object);
		if (current_object->animation_frame == 9u)
			current_object->animation_frame = 5u;
		if (current_object->animation_frame == 7u)
			current_object->animation_speed = -1;
	}
	draw_tumbling_player();
}

/* Out of health: the knocked-out animation for the way it faced, in its own colours */
static void tumble_knock_out(void)
{
	const struct knocked_out_entry *knocked_out_animations = NULL, *knocked_out = NULL;

	current_player->substate = TUMBLE_KNOCKED_OUT;
	knocked_out_animations = character_table(sonic_knocked_out_animations, ray_knocked_out_animations, mighty_knocked_out_animations);
	current_object->sprite_palette &= ~PALETTE_SET_BITS;
	current_object->sprite_palette |= character_value(PALETTE_SONIC_KNOCKED_OUT, PALETTE_RAY_KNOCKED_OUT, PALETTE_MIGHTY_KNOCKED_OUT);
	knocked_out = &knocked_out_animations[current_player->facing >> 2];
	current_object->sprite_flags &= ~SPRITE_FLIP_X;
	current_object->sprite_flags |= knocked_out->sprite_flags;
	start_animation(knocked_out->animation, 3, FRAME_NONE);
}

/* The second bounce; on the floor it lies, or is knocked out without health */
static void tumble_second_bounce(void)
{
	fly_a_frame(GRAVITY);
	if (current_object->z_int < current_object->floor_z_int)
	{
		if (current_object->animation_frame != FRAME_NONE && animate_flagged_steps(current_object).at_last_step)
			current_object->animation_frame = FRAME_NONE;
		draw_tumbling_player();
		return;
	}
	current_player->substate++;
	current_object->z = current_object->floor_z;
	end_hit_reaction();
	if (current_object->health <= 0)
		tumble_knock_out();
	draw_tumbling_player();
}

/* Lies until it walks off: after state_timer, or at once on a jump or the trackball */
static void tumble_lie(void)
{
	if (current_player->state_timer-- > 1)
	{
		start_jump_if_pressed();
		if (current_player->state != PLAYER_JUMPING)
		{
			read_player_trackball();
			if ((current_player->trackball_x | current_player->trackball_y) == 0)
			{
				draw_lying_player();
				return;
			}
			current_player->state = PLAYER_WALKING;
		}
	}
	else
		current_player->state = PLAYER_WALKING;
	current_object->flags &= ~FLAG_TOUCHED;
	current_player->substate = 0u;
	current_object->speed = 0;
	current_player->animation_speed = 0;
	draw_lying_player();
}

/* The knocked out animation, then the player dies. */
static void tumble_knocked_out(void)
{
	if (animate(current_object).at_last_step)
	{
		current_player->state = PLAYER_DYING;
		current_player->substate = 0u;
		current_object->sprite_palette = current_object->player_view.palette_list->normal_palette;
	}
	project_object(current_object);
	keep_player_on_screen();
	queue_sprite_at_floor(current_object);
}

/* PLAYER_TUMBLING, hurt: it costs 4 health (not at the start of stage 8, nothing from TUMBLE_START_FREE) and
   600 frames invulnerable; knocked flying, it lands, bounces twice and lies until it walks off. Out of health:
   knocked-out animation, then dying. */
void player_state_tumbling(void)
{
	if (current_player->hurt_contact_delay-- <= 1)
	{
		current_player->hurt_contact_delay = 0;
		check_player_contacts();
	}
	if (game->stage != STAGE_VOLCANIC_VAULT || game->scroll_position >= 14336u)
		push_player_out_of_wall();
	current_player->state = PLAYER_TUMBLING;
	switch (current_player->substate)
	{
	case TUMBLE_START:
	case TUMBLE_RESTART:
		if (game->stage != STAGE_VOLCANIC_VAULT || game->scroll_position >= 16384u)
			lose_4_health();
		current_player->invulnerable_timer = 600;
		current_object->flags &= ~FLAG_UNHARMED;
		player_tumbling_start();
		return;
	case TUMBLE_START_FREE:
		current_object->flags |= FLAG_UNHARMED;
		player_tumbling_start();
		return;
	case TUMBLE_FLY:
		player_tumbling_fly();
		return;
	case TUMBLE_LANDED:
	case TUMBLE_LANDED_AGAIN:
		tumble_landed();
		return;
	case TUMBLE_FIRST_BOUNCE:
		tumble_first_bounce();
		return;
	case TUMBLE_SECOND_BOUNCE:
		tumble_second_bounce();
		return;
	case TUMBLE_LIE:
		tumble_lie();
		return;
	case TUMBLE_KNOCKED_OUT:
		tumble_knocked_out();
		return;
	}
}

/* Starts the tumble (flying): the push along the toucher's direction (toward +x on a deep floor), none from a
   fireball; then the launch. */
void player_tumbling_start(void)
{
	uint16_t knock_direction = 0;
	struct object *toucher = NULL;

	current_object->flags &= ~FLAG_TOUCHED;
	current_object->flags &= ~FLAG_ATTACKING;
	current_object->flags &= ~FLAG_HOLD_HEADING;
	current_player->control_lock = 0u;
	current_player->mishap_flag = true;
	current_player->hurt_contact_delay = 120;
	current_player->substate = TUMBLE_FLY;
	current_object->sprite_flags &= ~SPRITE_ANCHOR;
	current_object->sprite_flags |= SPRITE_ANCHOR_FEET;
	if (current_object->health == 0)
		game->player_statuses[current_object->player] = STATUS_LAST_HEALTH;
	current_object->speed_z = -FIXED(8);
	toucher = object_or_first(current_object->touched_by);
	if (toucher->kind == CONTACT_FIREBALL)
	{
		current_object->speed = 0;
		current_object->speed_x = 0;
		current_object->speed_y = 0;
		player_tumbling_launch(toucher);
		return;
	}
	knock_direction = current_object->floor_type != FLOOR_DEEP ? toucher->direction : DIRECTION_PLUS_X;
	switch (knock_direction)
	{
	case DIRECTION_MINUS_Y:
		current_object->speed_x = 0;
		current_object->speed_y = -FIXED(4);
		break;
	case DIRECTION_PLUS_X:
		current_object->speed_x = FIXED(4);
		current_object->speed_y = 0;
		break;
	case DIRECTION_PLUS_Y:
		current_object->speed_x = 0;
		current_object->speed_y = FIXED(4);
		break;
	default:
		current_object->speed_x = -FIXED(4);
		current_object->speed_y = 0;
		break;
	}
	player_tumbling_set_launch_speed(toucher);
}

/* Unused: takes twice the toucher's speed in place of player_tumbling_start's fixed push, then
   player_tumbling_set_launch_speed. */
void player_tumbling_knock_with_toucher_speed(struct object *toucher)
{
	current_object->speed_x = toucher->speed_x * 2;
	current_object->speed_y = toucher->speed_y * 2;
	player_tumbling_set_launch_speed(toucher);
}

/* The speed of a knocked-back tumble, then player_tumbling_launch. */
void player_tumbling_set_launch_speed(struct object *toucher)
{
	current_object->speed = FIXED(1024);
	player_tumbling_launch(toucher);
}

/* Turns the player to the toucher's direction (toward +x on a deep floor) and starts the character's tumble
   animation for its facing, with a hurt flash every 3 frames, its cry and spawn_tumble_effect; then the first
   frame of player_tumbling_fly. */
void player_tumbling_launch(struct object *toucher)
{
	current_object->direction = current_object->floor_type != FLOOR_DEEP ? toucher->direction : DIRECTION_PLUS_X;
	face_movement_direction();
	set_animation_for_facing(tumble_animations());
	restart_animation(4, 0u);
	current_object->sprite_palette = current_object->player_view.palette_list->normal_palette;
	current_object->player_view.hurt_flash_period = HURT_FLASH_FRAMES;
	current_object->player_view.hurt_flash_timer = HURT_FLASH_FRAMES;
	current_object->player_view.hurt_flash_on = 0u;
	play_character_voice(&voice_tumble);
	spawn_tumble_effect();
	player_tumbling_fly();
}

/* The tumble's flight: moves, and steps back where the floor is 8 or more above it; tumble frames while
   hurt_contact_delay is above 80 or it is in the air (frames 5 and 6 when falling fast). On landing frame
   7 and a sound. Sorted at its floor (the previous one where there is none). */
void player_tumbling_fly(void)
{
	fly_a_frame(GRAVITY);
	find_floor(current_object);
	step_back_from_high_floor();
	if (current_player->hurt_contact_delay > 80 || current_object->z_int < current_object->floor_z_int)
	{
		if (current_object->speed_z_int < 6)
		{
			animate_flagged_steps(current_object);
			if (current_object->animation_frame == 5u)
				current_object->animation_frame = FRAME_NONE;
		}
		else
		{
			current_object->animation_frame = current_object->speed_z_int >= 7 ? 6u : 5u;
			animate_flagged_step(current_object);
		}
	}
	else
	{
		current_player->substate++;
		current_player->state_timer = 2;
		current_object->z = current_object->floor_z;
		current_object->animation_frame = 7u;
		animate_flagged_step(current_object);
		play_sound(SOUND_LANDING);
	}
	add_player_to_lists();
	project_object(current_object);
	keep_player_on_screen();
	if (current_object->floor_block >= 0)
		current_player->draw_depth = queue_sprite_at_floor(current_object);
	else
		current_player->draw_depth = queue_sprite_at_previous_floor(current_object);
}

/* The puff over a blown-away player */
static void spawn_blown_away_effect(void)
{
	struct object *effect = allocate_object();

	if (effect == NULL)
		return;
	effect->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
	effect->sprite_palette = PALETTE_BLOWN_AWAY_PUFF;
	effect->sprite_offset_x = 0;
	effect->sprite_offset_y = 0;
	effect->flags = 0u;
	effect->handler = blown_away_effect_update;
	effect->animation = blown_away_effect_animation;
	effect->animation_frame = 0u;
	effect->animation_speed = 4;
	effect->animation_timer = 0;
	effect->parent = current_object;
}

/* PLAYER_BLOWN_AWAY: on its first frame the character's tumble animation, a push up and back, its cry and a
   puff over it. It flies under gravity out of the screen, then loses 8 health. */
void player_state_blown_away(void)
{
	const struct frame_animation *const *animations = NULL;

	if (current_player->substate == 0u)
	{
		current_player->substate = SUBSTATE_STARTED;
		animations = tumble_animations();
		start_animation(animations[2], 4, 0u);
		current_object->speed_z = -FIXED(8);
		current_object->speed_x = -FIXED(1);
		current_object->speed_y = 0;
		current_player->mishap_flag = true;
		play_character_voice(&voice_tumble);
		spawn_blown_away_effect();
	}
	animate_flagged_steps(current_object);
	if (current_object->animation_timer == current_object->animation_speed && current_object->animation_frame == 5u)
		current_object->animation_frame = FRAME_NONE;
	current_object->x += current_object->speed_x;
	current_object->y += current_object->speed_y;
	current_object->speed_z += GRAVITY;
	current_object->z += current_object->speed_z;
	project_object(current_object);
	if (current_object->screen_y >= 264)
		lose_8_health();
	queue_sprite(current_object);
}

/* The puff over a blown-away player: at its parent's screen place, removed once that reaches screen y 256;
   cycles steps 0-2 of its animation, drawn 16 nearer. */
void blown_away_effect_update(void)
{
	const struct object *owner = current_object->parent;

	current_object->screen_x = owner->screen_x;
	current_object->screen_y = owner->screen_y;
	if (current_object->screen_y >= 256)
	{
		delete_current_object();
		return;
	}
	animate(current_object);
	if (current_object->animation_timer == current_object->animation_speed && current_object->animation_frame == 2u)
		current_object->animation_frame = FRAME_NONE;
	queue_sprite_at_depth(current_object, current_object->screen_y + 16);
}

/* PLAYER_INTRO_TURN, the game intro: waits until intro_character is its character, then asks for its path once
   and moves as previous_state. */
void player_state_intro_turn(void)
{
	if (game->intro_character != current_object->kind)
		return;
	if (current_player->scene_step_seen == 0u)
	{
		current_player->scene_step_seen = INTRO_TURN_BEGUN;
		current_player->path_request = PLAYER_PATH_INTRO;
	}
	current_player->state = current_player->previous_state;
	player_move();
}

/* Puts the player where its run toward the screen starts: the table has a row for one, two and three players
   playing, with a place in it for each of them */
static void opening_run_start(void)
{
	const struct opening_scene_position *place = NULL;
	int32_t row = -1;
	uint32_t i = 0;

	start_animation(character_table(sonic_opening_run_animation, ray_opening_run_animation, mighty_opening_run_animation), 2, 0u);
	for (i = 0; i < 3; i++)
		if (game->player_statuses[i] == STATUS_PLAYING)
			row++;
	place = &opening_scene_player_positions[row][current_object->player];
	current_object->screen_x = place->screen_x;
	current_object->projected_y = FIXED(place->projected_y);
	current_player->scene_zoom = FIXED(place->zoom);
	spawn_intro_marker();
}

/* Runs toward the screen, growing until scene_timer 300 and shaken by the stage 6 quake; at 320 it cries
   out */
static void opening_run(void)
{
	uint16_t shake = 0, depth = 0;

	if (game->scene_timer < 300)
	{
		current_player->scene_zoom += FIXED(3) / 8;
		current_object->projected_y += FIXED(3) / 16;
	}
	current_object->sprite_scale = current_player->scene_zoom_int;
	current_object->screen_y = current_object->projected_y_int;
	shake = game->stage_06_shake >> 8;
	if (game->stage_06_shake_sign < 0)
		shake = -shake;
	current_object->screen_y += shake;
	if (game->scene_timer == 320)
	{
		current_object->animation = character_table(sonic_opening_voice_animation, ray_opening_voice_animation, mighty_opening_voice_animation);
		play_character_voice(&voice_surprise);
	}
	animate(current_object);
	depth = current_object->screen_y;
	if (current_object->player != 1u && current_object->screen_y >= 237)
		depth = 237u;
	queue_sprite_at_depth(current_object, depth);
}

/* A still frame on the machine, each player at its own place, scaled with it */
static void opening_on_machine(void)
{
	const struct object *machine = game->opening_machine_object;
	uint16_t scale = 0;

	current_object->sprite_scale = machine->sprite_scale;
	current_object->screen_x = machine->screen_x;
	current_object->screen_y = machine->screen_y;
	scale = current_object->sprite_scale;
	current_object->screen_x += current_object->sprite_width * scale >> 8;
	current_object->screen_y += current_object->sprite_height * scale >> 8;
	queue_sprite_at_depth(current_object, machine->screen_y - 8);
}

/* PLAYER_OPENING_SCENE, by scene_step: the players run toward the screen, later stand on
   opening_machine_object; hidden in between. */
void player_state_opening_scene(void)
{
	switch (game->scene_step)
	{
	case OPENING_START:
	case OPENING_LIGHTNING_START:
		return;
	case OPENING_SCENE:
	case OPENING_START_2:
		if (current_player->scene_step_seen != game->scene_step)
		{
			current_player->scene_step_seen = game->scene_step;
			opening_run_start();
		}
		opening_run();
		return;
	case OPENING_LIGHTNING:
		if (current_player->scene_step_seen != game->scene_step)
		{
			current_player->scene_step_seen = game->scene_step;
			current_object->sprite_flags = 0u;
			current_object->sprite_palette = current_object->player_view.palette_list->normal_palette;
			current_object->sprite_frame = character_value(PICTURE_SONIC_OPENING_SCENE_FISTS_ON_HIPS, PICTURE_RAY_OPENING_SCENE_FISTS_ON_HIPS, PICTURE_MIGHTY_OPENING_SCENE_FISTS_ON_HIPS);
			current_object->sprite_width = current_object->player == 0u ? 0 : current_object->player == 1u ? -32 : 32;
			current_object->sprite_height = current_object->player == 0u ? 48 : 46;
		}
		opening_on_machine();
		return;
	}
}

/* Unused: does nothing; left over after player_state_opening_scene. */
void player_state_opening_scene_spare_return(void)
{
}

/* Unused: does nothing; left over after what shadow_update does during the opening scene. */
void shadow_update_spare_return(void)
{
}

/* The shrinking player's place on the screen: its distance from the centre by the sprite's scale */
static void draw_shrinking_player(void)
{
	const int32_t scale = current_object->sprite_scale;

	current_object->screen_x = (current_player->screen_x * scale >> 11) + 160;
	current_object->screen_y = (current_object->projected_y * scale >> 11) + 112;
	animate(current_object);
	queue_sprite(current_object);
}

/* player_state_stage_scene's scene_step */
enum
{
	SCENE_MOVE = 0,
	SCENE_WALK_PATH,
	SCENE_WAIT_FOR_SWITCH,
	SCENE_STAND,
	SCENE_WALK_PATH_5,
	SCENE_GEYSER_START,
	SCENE_GEYSER_RIDE,
	SCENE_SHRINK_AWAY,
	SCENE_WALK_PATH_AGAIN
};

/* Walks its scene_path, then has finished */
static void scene_walk_path(void)
{
	if (game->scene_step == current_player->scene_step_seen)
	{
		if (current_player->path_request != 0u || current_player->path != 0u)
		{
			current_player->state = current_player->previous_state;
			player_move();
			return;
		}
		game->players_finished[current_object->player] = true;
		return;
	}
	current_player->scene_step_seen = game->scene_step;
	current_object->flags |= FLAG_ON_PATH;
	current_player->control_lock = 0u;
	current_player->path_request = current_player->scene_path;
	game->stage_exit_started = true;
	current_object->z = current_object->floor_z;
	current_player->state = current_player->previous_state;
	player_move();
}

/* Waits for stage 5's switch to finish, then takes its path */
static void scene_wait_for_switch(void)
{
	if (game->scene_step != current_player->scene_step_seen)
	{
		current_player->scene_step_seen = game->scene_step;
		current_player->heading = 640u;
		current_object->speed = 0;
		current_player->path_request = PLAYER_PATH_PAST_SWITCH;
		current_player->control_lock = 0u;
		current_object->x = FIXED(448);
		current_object->y = FIXED(5453);
	}
	if (game->stage_05_switch_step < 0)
		player_move();
}

/* Stands in the scene, facing anew at each step of it. */
static void scene_stand(void)
{
	if (game->scene_step != current_player->scene_step_seen)
	{
		current_player->scene_step_seen = game->scene_step;
		set_animation_for_facing(character_table(sonic_standing_animations, ray_standing_animations, mighty_standing_animations));
		current_object->animation_frame = FRAME_NONE;
		animate_flagged_step(current_object);
	}
	project_object(current_object);
	queue_sprite_at_base(current_object);
}

/* Jumps onto stage 0's geyser, the three side by side */
static void scene_geyser_start(void)
{
	start_animation(character_table(sonic_geyser_hop_animation, ray_geyser_hop_animation, mighty_geyser_hop_animation), 4, 0u);
	current_object->sprite_palette = current_object->player_view.palette_list->normal_palette;
	current_player->scene_hop_z = 0;
	current_object->speed_z = -FIXED(3);
	current_object->x = FIXED(381);
	current_object->y = FIXED(5453);
	if (current_object->player == 1u)
		current_object->y_int += 32;
	else if (current_object->player != 0u)
		current_object->y_int -= 32;
	play_character_voice(&voice_surprise);
	project_object(current_object);
	current_player->screen_x = FIXED(current_object->projected_x);
	queue_sprite(current_object);
}

/* Hops on the geyser while it rises, then is thrown up */
static void scene_geyser_ride(void)
{
	if (game->scene_timer <= 144)
	{
		current_object->floor_z = object_or_first(game->stage_05_geyser)->z;
		current_object->floor_z_int -= 32;
		current_object->z = current_object->floor_z;
		current_object->speed_z += GRAVITY + current_object->kind * (FIXED(1) / 16);
		current_player->scene_hop_z += current_object->speed_z;
		current_object->z += current_player->scene_hop_z;
		if (current_player->scene_hop_z_int >= 0)
		{
			current_object->speed_z = -FIXED(3);
			current_player->scene_hop_z = 0;
		}
	}
	else
	{
		/* Ray drifts to one side, Mighty to the other */
		if (current_object->kind == CHARACTER_RAY)
			current_player->screen_x += FIXED(1);
		else if (current_object->kind != CHARACTER_SONIC)
			current_player->screen_x -= FIXED(1);
		current_object->projected_x = current_player->screen_x_int;
		current_object->z_int -= 13;
	}
	animate(current_object);
	update_screen_position(current_object);
	queue_sprite(current_object);
}

/* Shrinks away to the screen's centre, after a delay by character */
static void scene_shrink_away(void)
{
	const struct screen_point *start = NULL;

	if (game->scene_step != current_player->scene_step_seen)
	{
		current_player->scene_step_seen = game->scene_step;
		start_animation(character_table(sonic_shrink_away_animation, ray_shrink_away_animation, mighty_shrink_away_animation), 4, 0u);
		current_object->sprite_flags &= ~SPRITE_ANCHOR_VERTICAL;
		start = &shrink_away_positions[current_object->kind];
		current_player->screen_x = start->x - 160;
		current_object->projected_y = start->y - 112;
		current_player->scene_zoom = 0;
		current_player->state_timer = current_object->kind * 30 + 60;
	}
	if (current_player->state_timer == 1)
	{
		play_sound(SOUND_SLIP);
		play_character_voice(&voice_yell);
	}
	if (current_player->state_timer-- > 1)
		return;
	current_player->state_timer = 0;
	if (current_object->sprite_scale > 32)
	{
		current_player->scene_zoom += 8;
		current_object->sprite_scale = divide_s32(32768, current_player->scene_zoom + 16);
		draw_shrinking_player();
		return;
	}
	if (current_object->sprite_scale-- <= 1)
		return;
	draw_shrinking_player();
}

/* PLAYER_STAGE_SCENE, the stage 0 and 5 scenes by scene_step: moving as usual, walking a path, waiting for a
   switch, standing, the ride up stage 0's geyser and shrinking away. */
void player_state_stage_scene(void)
{
	switch (game->scene_step)
	{
	case SCENE_MOVE:
		player_move();
		return;
	case SCENE_WALK_PATH:
	case SCENE_WALK_PATH_AGAIN:
		scene_walk_path();
		return;
	case SCENE_WAIT_FOR_SWITCH:
		scene_wait_for_switch();
		return;
	case SCENE_STAND:
		scene_stand();
		return;
	case SCENE_WALK_PATH_5:
		if (game->scene_step != current_player->scene_step_seen)
		{
			current_player->scene_step_seen = game->scene_step;
			current_player->path_request = PLAYER_PATH_SCENE_WALK;
		}
		player_move();
		return;
	case SCENE_GEYSER_START:
		scene_geyser_start();
		return;
	case SCENE_GEYSER_RIDE:
		scene_geyser_ride();
		return;
	case SCENE_SHRINK_AWAY:
		scene_shrink_away();
		return;
	}
}

/* Standing on its floor */
static void draw_standing_player(void)
{
	find_floor(current_object);
	current_object->z = current_object->floor_z;
	update_screen_position(current_object);
	add_player_to_lists();
	queue_sprite_at_base(current_object);
}

/* player_state_stunned's substate */
enum { STUNNED_START = 0, STUNNED_WAIT, STUNNED_RECOVER, STUNNED_RESTART };

/* Starts the stun: the stunned frame for 60 frames, at the cost of 4 health. */
static void stunned_start(void)
{
	current_player->substate++;
	current_object->sprite_flags &= ~SPRITE_FLIP_X;
	use_normal_look();
	current_object->speed = 0;
	current_player->animation_speed = 0;
	current_player->mishap_flag = true;
	current_player->state_timer = 60;
	current_object->sprite_frame = character_value(PICTURE_SONIC_STUNNED, PICTURE_RAY_STUNNED, PICTURE_MIGHTY_STUNNED);
	if (current_object->kind == CHARACTER_RAY)
		start_animation(ray_stunned_animation, 4, 0u);
	lose_4_health();
}

/* PLAYER_STUNNED: unless contacts hurt it, it loses 4 health and shows its stunned frame (Ray animated) for 60
   frames on its floor, then dies with no health left, or plays its recovery animation and stands facing -x. */
void player_state_stunned(void)
{
	check_zone_contact();
	check_player_contacts();
	if (current_player->state == PLAYER_HURT)
	{
		player_dispatch_state_again();
		return;
	}
	switch (current_player->substate)
	{
	case STUNNED_START:
	case STUNNED_RESTART:
		stunned_start();
		break;
	case STUNNED_WAIT:
		break;
	case STUNNED_RECOVER:
		if (animate(current_object).at_last_step)
		{
			current_player->state = PLAYER_STANDING;
			current_player->substate = 0u;
			current_player->control_lock = 4u;
			current_object->direction = DIRECTION_MINUS_X;
			face_movement_direction();
		}
		draw_standing_player();
		return;
	}
	if (current_player->state_timer-- <= 1)
	{
		current_player->substate++;
		if (current_object->health <= 0)
		{
			current_player->state = PLAYER_DYING;
			current_player->substate = 0u;
		}
		else
			start_animation(character_table(sonic_stun_recover_animation, ray_stun_recover_animation, mighty_stun_recover_animation), 3, FRAME_NONE);
	}
	if (current_object->kind == CHARACTER_RAY)
		animate(current_object);
	draw_standing_player();
}

/* The chooser is closed: the stage starts, and the first player to have chosen is the intro's */
static void start_stage_after_choosing(void)
{
	current_object->handler = player_start_stage;
	current_player->is_joining = false;
	if (game->intro_character < 0)
		game->intro_character = current_object->kind;
}

/* PLAYER_CHOOSING_CHARACTER: on its first frame keeps the time it joined and, during the character select,
   opens its chooser. Once that is over it starts the stage, its character becoming the intro's if none is set
   yet. */
void player_state_choosing_character(void)
{
	if (current_player->substate != 0u)
	{
		if (game->game_mode != GAME_MODE_CHARACTER_SELECT)
			start_stage_after_choosing();
		return;
	}
	current_player->substate = SUBSTATE_STARTED;
	current_player->join_time = game->game_frames;
	if (game->game_mode == GAME_MODE_CHARACTER_SELECT)
	{
		start_character_chooser();
		if (game->game_mode == GAME_MODE_CHARACTER_SELECT)
			return;
	}
	start_stage_after_choosing();
}

/* PLAYER_YOU_FAILED: once YOU FAILED is over it starts the continue countdown with 9 seconds; drawn for its
   first 60 frames. */
void player_state_you_failed(void)
{
	if (game->you_failed_done)
	{
		game->player_statuses[current_object->player] = STATUS_PLAYING;
		leave_for_continue();
	}
	if (game->game_mode_timer < 60)
		queue_sprite(current_object);
}

/* PLAYER_HELD, held by its holder (a grab or a vine): on its first frame, and while the holder is holding, it
   hangs at the holder's place, 8 back along y and 32 below, counted as a rider and drawn behind. When the holder
   lets go it hops, without speed, at once. */
void player_state_held(void)
{
	const struct object *holder = NULL;

	current_object->flags |= FLAG_HELD;
	if (current_player->substate == 0u || current_player->holder->vine_bar.holding != 0u)
	{
		current_player->substate = 1u;
		holder = current_player->holder;
		current_object->x = holder->x;
		current_object->y = holder->y;
		current_object->y_int -= 8u;
		current_object->z = holder->z;
		current_object->z_int += 32;
		update_player_blink();
		remember_platform();
		add_to_rider_list(current_object);
		project_object(current_object);
		queue_sprite_at_depth(current_object, 255u);
		return;
	}
	current_player->state = PLAYER_HOPPING;
	current_object->flags |= FLAG_CANNOT_BE_HELD;
	current_object->flags &= ~FLAG_HELD;
	current_player->substate = 0u;
	current_object->speed_x = 0;
	current_object->speed_y = 0;
	current_object->speed = 0;
	current_player->animation_speed = 0;
	player_dispatch_state_again();
}

/* player_state_stuck's substate */
enum { STUCK_BEGIN = 0, STUCK_WAIT_RELEASE, STUCK_SHAKE, STUCK_JUMP_OUT, STUCK_RESTART };

/* PLAYER_STUCK, stuck in a propped board: runs its substate, then moves with the board (touched_by): its
   speed_z and its shake; drawn at draw_depth, which follows only while the board is still. */
void player_state_stuck(void)
{
	const struct object *trap = NULL;

	switch (current_player->substate)
	{
	case STUCK_BEGIN:
	case STUCK_RESTART:
		player_stuck_begin();
		break;
	case STUCK_WAIT_RELEASE:
		player_stuck_wait_release();
		break;
	case STUCK_SHAKE:
		player_stuck_shake();
		break;
	case STUCK_JUMP_OUT:
		player_stuck_jump_out();
		break;
	}
	remember_platform();
	trap = object_or_first(current_object->touched_by);
	if (trap->speed_z == 0)
		current_player->draw_depth = current_object->screen_y - current_object->sprite_offset_y;
	else
		current_object->z += trap->speed_z;
	update_screen_position(current_object);
	current_object->screen_x += object_or_first(current_object->touched_by)->propped_board.shake_dx;
	find_floor(current_object);
	keep_player_on_screen();
	queue_sprite_at_depth(current_object, current_player->draw_depth);
}

/* Spawns the impact effect on a stuck player, 10 lower on screen and 5 along x */
static void spawn_stuck_effect(void)
{
	struct object *effect = allocate_object();

	if (effect == NULL)
		return;
	effect->sprite_flags = VIDEO_SPRITE_UNZOOMED | SPRITE_ANCHOR_FEET;
	effect->sprite_palette = PALETTE_STUCK_EFFECT;
	effect->flags = 0u;
	effect->sprite_offset_x = 0;
	effect->sprite_offset_y = 0;
	effect->projected_y = current_object->projected_y;
	effect->projected_y_int += 10;
	effect->projected_x = current_object->projected_x;
	effect->projected_x += 5;
	effect->z = current_object->z;
	effect->handler = stuck_effect_update;
	effect->animation = stuck_effect_animation;
	effect->animation_frame = 0u;
	effect->animation_timer = 0;
	effect->animation_speed = 2;
	effect->kind = current_object->kind;
	effect->player = current_object->player;
	effect->parent = current_object;
}

/* The character's stuck frame with its normal look, escape_progress 0, an effect over the player, a sign above
   it and a sound. */
void player_stuck_begin(void)
{
	current_player->substate++;
	current_object->sprite_frame = character_value(PICTURE_SONIC_STUCK_START, PICTURE_RAY_STUCK_START, PICTURE_MIGHTY_STUCK_START);
	current_object->sprite_flags &= ~SPRITE_FLIP_X;
	use_normal_look();
	current_player->control_lock = 0u;
	current_player->escape_progress = 0;
	spawn_stuck_effect();
	spawn_listed_sign(current_object->x_int, current_object->y_int, SIGN_STUCK, current_object->z_int - 40);
	play_sound(SOUND_STUCK);
	project_object(current_object);
}

/* Waits until the object it is stuck in (touched_by) stops shaking, then restarts its animation with the
   character's voice. */
void player_stuck_wait_release(void)
{
	if (object_or_first(current_object->touched_by)->propped_board.shake_dx != 0)
		return;
	current_player->substate++;
	restart_animation(4, 0u);
	play_character_voice(&voice_struggle);
}

/* Shaking free: escape_progress grows while a fast trackball pushes the right way, back to 0 otherwise; the
   stuck animation at 0, else one of three struggle animations by progress. At 1 (16.16) the escape animation
   and a sound. */
void player_stuck_shake(void)
{
	int32_t struggle = 0;
	const struct frame_animation *const *struggle_animations = NULL;

	read_player_trackball();
	current_object->speed = squared_trackball_speed();
	current_player->target_heading = angle_of_vector(current_player->trackball_y, current_player->trackball_x);
	if (current_object->speed_int < 256 || current_player->target_heading < 384 || current_player->target_heading > 896)
		current_player->escape_progress = 0;
	else
		current_player->escape_progress += current_object->speed_int;
	if (current_player->escape_progress == 0)
	{
		current_object->animation = character_table(sonic_stuck_animation, ray_stuck_animation, mighty_stuck_animation);
		animate(current_object);
		return;
	}
	struggle = current_player->escape_progress / 21845;
	if (struggle > 2)
		struggle = 2;
	struggle_animations = character_table(sonic_stuck_struggle_animations, ray_stuck_struggle_animations, mighty_stuck_struggle_animations);
	current_object->animation = struggle_animations[struggle];
	animate(current_object);
	if (current_player->escape_progress < FIXED(1))
		return;
	current_player->substate++;
	start_animation(character_table(sonic_stuck_escape_animation, ray_stuck_escape_animation, mighty_stuck_escape_animation), 3, FRAME_NONE);
	play_sound(SOUND_BREAK_FREE);
}

/* Once the escape animation ends, bounces out by the character's bounce record 1. */
void player_stuck_jump_out(void)
{
	if (!animate(current_object).at_last_step)
		return;
	current_player->bounce_direction = 1u;
	set_off_bounce(FIXED(1024), -(FIXED(13) / 4), 1u);
	current_player->state = PLAYER_BOUNCING;
	current_player->substate = BOUNCE_OUT;
}

/* The effect over a stuck player: follows the propped board down and its shake, drawn at its draw_depth (32
   over it while the board is still); removed off screen. Animated while its player struggles, still while it
   shakes, gone limp once the player bounces out. */
void stuck_effect_update(void)
{
	const struct player *player = NULL;

	current_object->z += game->propped_board_object->speed_z;
	update_screen_position(current_object);
	if (game->propped_board_object->speed_z == 0)
		current_object->stuck_effect.draw_depth = current_object->screen_y - 32;
	if (check_left_screen(current_object))
	{
		delete_current_object();
		return;
	}
	if (current_object->animation_frame != FRAME_NONE)
	{
		player = &game->players[current_object->player];
		switch (player->substate)
		{
		case STUCK_BEGIN:
		case STUCK_WAIT_RELEASE:
		case STUCK_RESTART:
			animate(current_object);
			break;
		case STUCK_SHAKE:
			current_object->sprite_frame = PICTURE_EFFECTS_STUCK_IMPACT_HOLE;
			current_object->sprite_palette = PALETTE_STUCK_HOLE;
			break;
		}
		if (player->state == PLAYER_BOUNCING)
		{
			current_object->sprite_frame = PICTURE_EFFECTS_STUCK_IMPACT_HOLE_1;
			current_object->animation_frame = FRAME_NONE;
		}
	}
	current_object->screen_x += game->propped_board_object->propped_board.shake_dx;
	queue_sprite_at_depth(current_object, current_object->stuck_effect.draw_depth);
}

/* Draws the player where it is. */
static void redraw_player(void)
{
	update_screen_position(current_object);
	queue_sprite(current_object);
}

/* player_state_stage_b_sequence's ending_step */
enum
{
	STAGE_B_START = 0,
	STAGE_B_WALK_IN,
	STAGE_B_WAIT_DOOR,
	STAGE_B_WALK_ON,
	STAGE_B_WAIT_TRIGGER,
	STAGE_B_WAIT_CLEAR,
	STAGE_B_RESTART
};

/* The sliding door is open: the scroll restarts and the player walks on (the first one to do it sounds the
   door and cries out) */
static void stage_b_walk_on(void)
{
	current_player->ending_step++;
	current_player->path_request = PLAYER_PATH_TOWER_THROUGH_DOOR;
	game->scroll_mode = SCROLL_AT_SPEED;
	game->scroll_speed = 5u;
	if (!game->stage_b_sound_done)
	{
		game->stage_b_sound_done = true;
		play_sound(SOUND_STOP_ALL);
		play_character_voice(&voice_stage_b);
	}
}

/* PLAYER_STAGE_B_SEQUENCE (stage 11), by ending_step: walks in, then stands; once the sliding door opens,
   walks on; once the trigger is set and cleared it runs off, and the escape countdown starts. */
void player_state_stage_b_sequence(void)
{
	for (;;)
	{
		switch (current_player->ending_step)
		{
		case STAGE_B_START:
		case STAGE_B_RESTART:
			current_player->ending_step++;
			current_player->path_request = PLAYER_PATH_TOWER_WALK_IN;
			current_player->control_lock = 0u;
			current_object->z = current_object->floor_z;
			player_move();
			return;
		case STAGE_B_WALK_IN:
		case STAGE_B_WALK_ON:
			break;
		case STAGE_B_WAIT_DOOR:
			if (game->sliding_door_opened)
				stage_b_walk_on();
			redraw_player();
			return;
		case STAGE_B_WAIT_TRIGGER:
			if (game->stage_trigger_bits != 0u)
				current_player->ending_step++;
			redraw_player();
			return;
		case STAGE_B_WAIT_CLEAR:
			if (game->stage_trigger_bits == 0u)
			{
				current_player->ending_done = true;
				game->escape_countdown_running = true;
				current_player->state = PLAYER_RUNNING;
				current_player->path_request = PLAYER_PATH_TOWER_RUN_OFF;
			}
			redraw_player();
			return;
		}
		if (current_player->path_request != 0u || current_player->path != 0u)
		{
			current_player->state = current_player->previous_state;
			player_move();
			return;
		}
		/* the path is over: stand, and take the next step in this same frame */
		current_player->ending_step++;
		current_player->control_lock = 0u;
		current_object->direction = 0u;
		face_movement_direction();
		set_animation_for_facing(character_table(sonic_standing_animations, ray_standing_animations, mighty_standing_animations));
		current_player->stage_b_path_done = true;
		current_object->animation_frame = 0u;
		animate_flagged_step(current_object);
	}
}
