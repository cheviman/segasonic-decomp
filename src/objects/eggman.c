/**
 *    Name:        objects/eggman.c
 *    Description: Eggman: his booth that slides in during his speeches, the speech scripts (stages 3, 8, A), his scene with the button box in stage B and the sliding door, his teleport (never spawned)
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#include "game.h"

/* the colour sets of what this file draws */
#define PALETTE_BOOTH_EGGMAN     0x8200u
#define PALETTE_BOOTH_BACKDROP   0x8210u
#define PALETTE_TELEPORT_EGGMAN  0x8220u
#define PALETTE_SCENE_EGGMAN     0x81F0u
#define PALETTE_BUTTON_BOX       0x11D0u
#define PALETTE_SLIDING_DOOR     0x9070u

/* the steps of the booth's animation */
#define BOOTH_STEPS 29

/* how far above its row on the screen the sliding door is sorted */
#define SLIDING_DOOR_DEPTH_LIFT 80
/* the frame of eggman_booth_frames the booth's sound goes with */
#define BOOTH_FRAME_WITH_SOUND 11
/* the entry of eggman_teleport_steps that ends the teleport */
#define TELEPORT_END 0xFFu

/* Spawns Eggman's booth, a two-part object that slides in at the top of the screen (eggman_booth_slide_in):
   Eggman, his first step held 47 frames, and the backdrop. Does nothing more when no object is free. */
void spawn_eggman_booth(void)
{
	struct object *last = NULL;
	struct object *booth = NULL;

	game->spawn_count = 2u;
	booth = spawn_object_with_pieces(&last);
	if (booth != NULL)
	{
		booth->sprite_flags |= SPRITE_OPAQUE;
		booth->eggman_booth.step_timer = 47;
		booth->sprite_palette = PALETTE_BOOTH_EGGMAN;
		booth->screen_x = 159;
		booth->handler = eggman_booth_slide_in;

		struct object *backdrop = booth->child;

		backdrop->sprite_frame = PICTURE_EGGMAN_BOOTH_BACKDROP;
		backdrop->sprite_palette = PALETTE_BOOTH_BACKDROP;
		backdrop->screen_x = 159;
		backdrop->sprite_flags |= SPRITE_OPAQUE;
	}
}

/* Slides the booth down 4 lines a frame (slide_y, both parts' screen_y) to 44, then sets it to 47 and starts
   eggman_booth_animate at step 0. */
void eggman_booth_slide_in(void)
{
	current_object->eggman_booth.slide_y += 4u;
	if (current_object->eggman_booth.slide_y < 44)
	{
		draw_eggman_booth();
		return;
	}
	current_object->eggman_booth.slide_y = 47;
	current_object->handler = eggman_booth_animate;
	current_object->eggman_booth.step = 0u;
	eggman_booth_animate();
}

/* Plays the booth's 29 steps, each frame of eggman_booth_steps held for its eggman_booth_frame_durations,
   then slides the booth back up 4 lines a frame and deletes it with its parts once it is above the screen.
   Drawn by draw_eggman_booth. */
void eggman_booth_animate(void)
{
	if (current_object->eggman_booth.step != BOOTH_STEPS)
	{
		if (--current_object->eggman_booth.step_timer < 0)
		{
			current_object->eggman_booth.step++;
			current_object->eggman_booth.step_timer = eggman_booth_frame_durations[eggman_booth_steps[current_object->eggman_booth.step]];
		}
		draw_eggman_booth();
		return;
	}
	const uint16_t slide_y = current_object->eggman_booth.slide_y;
	current_object->eggman_booth.slide_y = slide_y - 4u;
	if (slide_y >= 4u)
	{
		draw_eggman_booth();
		return;
	}
	delete_object_and_children();
}

/* Draws the booth's two parts at screen_y = slide_y, on top: Eggman with the frame eggman_booth_steps gives
   for step (eggman_booth_frames), then the backdrop. Plays SOUND_EGGMAN_BOOTH on every frame that shows
   BOOTH_FRAME_WITH_SOUND, except on the tower top and in the cage stage. */
void draw_eggman_booth(void)
{
	current_object->screen_y = current_object->eggman_booth.slide_y;
	const uint8_t booth_frame = eggman_booth_steps[current_object->eggman_booth.step];
	current_object->sprite_frame = eggman_booth_frames[booth_frame];
	if (game->stage != STAGE_TOWER_TOP && game->stage != STAGE_CAGE && booth_frame == BOOTH_FRAME_WITH_SOUND)
		play_sound(SOUND_EGGMAN_BOOTH);
	queue_sprite_on_top(current_object);

	struct object *backdrop = current_object->child;

	backdrop->screen_y = current_object->eggman_booth.slide_y;
	queue_sprite_on_top(backdrop);
}

/* Unused: spawns a two-part object (spawn_object_with_pieces) and gives it eggman_teleport_init, without
   testing whether one was spawned. */
void spawn_eggman_teleport(void)
{
	struct object *last = NULL;

	game->spawn_count = 2u;
	struct object *teleport = spawn_object_with_pieces(&last);

	if (teleport != NULL)
		teleport->handler = eggman_teleport_init;
}

/* Sets up Eggman's teleport, a little bigger than life, its part a tall beam; then eggman_teleport_animate.
   Only spawn_eggman_teleport, which nothing calls, spawns it. */
void eggman_teleport_init(void)
{
	current_object->sprite_scale = SCALE_FULL * 3 / 2;
	current_object->sprite_flags |= SPRITE_OPAQUE;
	current_object->sprite_palette = PALETTE_TELEPORT_EGGMAN;
	current_object->handler = eggman_teleport_animate;

	struct object *beam = current_object->child;

	beam->sprite_frame = PICTURE_STAGE_0A_TORNADO_COLUMN;
}

/* Steps Eggman through eggman_teleport_steps, each frame of eggman_teleport_frames held its
   eggman_teleport_durations: he builds up in stripes, stands, works a remote and fades out; the end step
   deletes him and the beam. The beam is drawn every other frame at his floor, 8 to the right; Eggman 3
   frames out of 4. */
void eggman_teleport_animate(void)
{
	unproject_object(current_object);
	if (current_object->eggman_teleport.step_timer-- == 0u)
	{
		const uint8_t frame_index = eggman_teleport_steps[current_object->eggman_teleport.step];
		current_object->eggman_teleport.frame_index = frame_index;
		if (frame_index == TELEPORT_END)
		{
			delete_object_and_children();
			return;
		}
		current_object->sprite_frame = eggman_teleport_frames[frame_index];
		current_object->eggman_teleport.step_timer = eggman_teleport_durations[frame_index];
		current_object->eggman_teleport.step++;
	}
	current_object->eggman_teleport.beam_phase = (current_object->eggman_teleport.beam_phase + 1u) % 2u;
	if (current_object->eggman_teleport.beam_phase != 0u)
	{
		struct object *beam = current_object->child;

		place_sprite_at_current_floor(beam);
		beam->sprite_palette = 0u;
		beam->screen_x += 8u;
		queue_sprite_at_depth(beam, beam->screen_y - 2u);
	}
	current_object->eggman_teleport.flicker_phase = (current_object->eggman_teleport.flicker_phase + 1u) % 4u;
	if (current_object->eggman_teleport.flicker_phase != 0u)
		queue_sprite_at_floor(current_object);
}

/* eggman_scene.phase: nothing tests EGGMAN_TALKING; the button box waits for EGGMAN_PRESSED */
enum
{
	EGGMAN_TALKING = 1,
	EGGMAN_PRESSED = 2
};

/* Sets up Eggman's scene in stage B: Eggman (first wait 60 frames) with eggman_scene_wait, and his shadow.
   Spawns the button box beside him, 30 back in projected x and 18 on in projected y. */
void eggman_scene_init(void)
{
	current_object->sprite_frame = PICTURE_EGGMAN_SCENE_TALK;
	current_object->sprite_palette = PALETTE_SCENE_EGGMAN;
	current_object->sprite_flags |= SPRITE_OPAQUE;
	current_object->eggman_scene.step_timer = 60;
	current_object->handler = eggman_scene_wait;

	struct object *shadow = current_object->child;

	shadow->sprite_frame = PICTURE_EGGMAN_SCENE_SHADOW;
	shadow->sprite_palette = PALETTE_SHADOW;

	game->spawn_count = 1u;
	struct object *box = spawn_object_with_pieces(NULL);
	if (box == NULL)
		return;
	copy_position_to(box);
	box->projected_x -= 30;
	box->projected_y_int += 18;
	box->handler = button_box_init;
}

/* Draws Eggman until the scroll passes 4032, then pauses the camera and sets stage_trigger_bits, which the
   players' sequence of the stage waits for, and starts eggman_scene_pause. */
void eggman_scene_wait(void)
{
	if (scrolled_since(4032) <= 0)
	{
		eggman_scene_move();
		return;
	}
	game->scroll_mode = SCROLL_PAUSED;
	game->stage_trigger_bits = 1u;
	current_object->handler = eggman_scene_pause;
	eggman_scene_pause();
}

/* While step_timer counts down, moves and draws Eggman and returns true. */
static bool eggman_scene_waiting(void)
{
	if (current_object->eggman_scene.step_timer-- == 0u)
		return false;
	eggman_scene_move();
	return true;
}

/* Draws Eggman for step_timer frames (60 from eggman_scene_init), then starts eggman_scene_talk. */
void eggman_scene_pause(void)
{
	if (eggman_scene_waiting())
		return;
	current_object->eggman_scene.step_timer = 0u;
	current_object->eggman_scene.phase = EGGMAN_TALKING;
	current_object->handler = eggman_scene_talk;
	eggman_scene_talk();
}

/* Eggman's talking: every 7 frames the next of the 10 steps of eggman_talk_steps; then he moves. */
static void eggman_scene_talk_frame(void)
{
	if (current_object->eggman_scene.talk_timer-- == 0u)
	{
		current_object->eggman_scene.talk_timer = 6u;
		current_object->sprite_frame = eggman_talk_frames[eggman_talk_steps[current_object->eggman_scene.step]];
		current_object->eggman_scene.step = (current_object->eggman_scene.step + 1) % 10;
	}
	eggman_scene_move();
}

/* Eggman talks: each time step_timer runs out, the next of three message boxes, its kind, time and sound by
   lines_said, which counts them; a new talking frame every 7 frames. After the third,
   eggman_scene_press_button. */
void eggman_scene_talk(void)
{
	if (current_object->eggman_scene.step_timer-- != 0u)
	{
		eggman_scene_talk_frame();
		return;
	}
	if (current_object->eggman_scene.lines_said > 2)
	{
		current_object->eggman_scene.step = 0;
		current_object->eggman_scene.step_timer = 0u;
		current_object->handler = eggman_scene_press_button;
		eggman_scene_press_button();
		return;
	}
	const uint16_t kind = eggman_scene_texts[current_object->eggman_scene.lines_said];
	const uint16_t text_duration = eggman_scene_text_durations[current_object->eggman_scene.lines_said];
	current_object->eggman_scene.step_timer = text_duration;
	spawn_message_box(160, 128, kind, text_duration);
	play_sound(eggman_scene_sounds[current_object->eggman_scene.lines_said]);
	current_object->eggman_scene.lines_said++;
	eggman_scene_talk_frame();
}

/* eggman_scene.step while he presses: the frame whose showing puts the box's button down */
enum
{
	PRESS_STEP_BUTTON_DOWN = 5
};

/* Plays Eggman's 7 button-pressing frames (eggman_press_frames, each held its eggman_press_durations). When
   the fifth shows, the box's button goes down and the escape starts; after the last, eggman_scene_run_off
   with a 60-frame wait. */
void eggman_scene_press_button(void)
{
	if (eggman_scene_waiting())
		return;
	const uint8_t step = current_object->eggman_scene.step;
	current_object->eggman_scene.step_timer = eggman_press_durations[step];
	current_object->sprite_frame = eggman_press_frames[step];
	current_object->eggman_scene.step++;
	if (current_object->eggman_scene.step == PRESS_STEP_BUTTON_DOWN)
	{
		current_object->eggman_scene.phase = EGGMAN_PRESSED;
		game->escape_started = 1u;
	}
	if (current_object->eggman_scene.step <= 6)
	{
		eggman_scene_move();
		return;
	}
	current_object->eggman_scene.step = 0;
	current_object->eggman_scene.step_timer = 60;
	current_object->handler = eggman_scene_run_off;
	eggman_scene_run_off();
}

/* Waits step_timer frames, then runs: every 3 frames the next of the 8 eggman_run_frames, a little faster
   each time. */
void eggman_scene_run_off(void)
{
	if (eggman_scene_waiting())
		return;
	current_object->eggman_scene.step_timer = 2u;
	current_object->sprite_frame = eggman_run_frames[current_object->eggman_scene.step];
	current_object->eggman_scene.step = (current_object->eggman_scene.step + 1) % 8;
	int32_t gain_x = 0, gain_y = 0;
	direction_to_speed(32, 672, &gain_x, &gain_y);
	current_object->speed_x += gain_x;
	current_object->speed_y += gain_y;
	eggman_scene_move();
}

/* Moves Eggman, lets him fall to his floor and draws him. Once he is off screen and removed the camera
   follows the players again and stage_trigger_bits is cleared; until then his shadow is drawn every other
   frame at his floor, 4 lower, under everything. */
void eggman_scene_move(void)
{
	move_object_projected(current_object);
	fall_to_floor(current_object);
	queue_sprite_on_top(current_object);
	if (delete_if_off_screen())
	{
		game->scroll_mode = SCROLL_FOLLOW_PLAYERS;
		game->stage_trigger_bits = 0u;
		return;
	}

	struct object *shadow = current_object->child;

	if (shadow->eggman_scene_shadow.blink-- == 0u)
	{
		shadow->eggman_scene_shadow.blink = 1u;
		const uint8_t bucket = place_sprite_at_current_floor(shadow);
		shadow->screen_y += 4u;
		queue_sprite_in_bucket(shadow, bucket);
	}
}

/* button_box.step at which the box is open and at which it is gone */
enum
{
	BOX_OPEN = 19,
	BOX_GONE = 35
};

/* Sets up the button box Eggman spawns in his scene: its wait before it rises is 180 frames, then
   button_box_wait. */
void button_box_init(void)
{
	current_object->button_box.step_timer = 180;
	current_object->sprite_frame = PICTURE_EGGMAN_BUTTON_BOX_RISE;
	current_object->sprite_palette = PALETTE_BUTTON_BOX;
	current_object->handler = button_box_wait;
}

/* Draws the box until its parent, Eggman, has eggman_scene.step 1, which his first talking frame sets;
   then button_box_rise. */
void button_box_wait(void)
{
	if (current_object->parent->eggman_scene.step != 1)
	{
		draw_button_box();
		return;
	}
	current_object->handler = button_box_rise;
	button_box_rise();
}

/* The box's next step: how long it is held (button_box_durations) and its frame (button_box_steps,
   button_box_frames). */
static void button_box_next_step(void)
{
	const uint32_t step = current_object->button_box.step;

	current_object->button_box.step_timer = button_box_durations[step];
	current_object->sprite_frame = button_box_frames[button_box_steps[step]];
	current_object->button_box.step++;
}

/* Waits out step_timer, then plays the box's steps up to BOX_OPEN (button_box_steps, button_box_durations,
   button_box_frames): it rises out of the floor and its lid opens on a lit button. Then it waits for
   Eggman to press it and goes on to button_box_press. */
void button_box_rise(void)
{
	if (current_object->button_box.step != BOX_OPEN)
	{
		if (current_object->button_box.step_timer-- == 0u)
			button_box_next_step();
		draw_button_box();
		return;
	}
	if (current_object->parent->eggman_scene.phase != EGGMAN_PRESSED)
	{
		draw_button_box();
		return;
	}
	current_object->handler = button_box_press;
	button_box_press();
}

/* Plays the box's steps up to BOX_GONE: the button held down, the lid closing and the box sinking back into
   the floor; then it is left to draw_button_box. */
void button_box_press(void)
{
	if (current_object->button_box.step == BOX_GONE)
	{
		current_object->handler = draw_button_box;
		draw_button_box();
		return;
	}
	if (current_object->button_box.step_timer-- == 0u)
		button_box_next_step();
	draw_button_box();
}

/* Places the box on the screen, deletes it once it is off screen and draws it under everything, even on the
   frame it is deleted. */
void draw_button_box(void)
{
	unproject_object(current_object);
	delete_if_off_screen();
	queue_sprite_in_bucket(current_object, BUCKET_BACK);
}

/* Sets up stage B's sliding door: the main object is a clip of the sprites with a solid box 230 x 33, 256
   high; its second part the door, its third a second clip. After open_delay 10, sliding_door_wait. */
void sliding_door_init(void)
{
	current_object->sprite_flags = VIDEO_SPRITE_CLIP_INSIDE;
	current_object->clip_bottom = CLIP_EDGE_OPEN;
	current_object->clip_left = 0u;
	current_object->clip_right = CLIP_EDGE_OPEN;
	current_object->flags |= FLAG_BOX;
	current_object->hitbox_size_x = 230;
	current_object->hitbox_size_y = 33;
	current_object->hitbox_offset_x = 9;
	current_object->hitbox_offset_y = -10;
	current_object->hitbox_height = 256;
	current_object->kind = CONTACT_SOLID_STURDY;
	current_object->sliding_door.open_delay = 10;
	current_object->handler = sliding_door_wait;

	struct object *door = current_object->child;

	door->sprite_flags = SPRITE_FROM_LEFT | SPRITE_ANCHOR_FEET;
	door->sprite_frame = PICTURE_EGGMAN_SLIDING_DOOR_DOOR;
	door->sprite_palette = PALETTE_SLIDING_DOOR;

	struct object *door_clip = door->child;

	door_clip->sprite_flags = VIDEO_SPRITE_CLIP_INSIDE;
	door_clip->clip_bottom = CLIP_EDGE_OPEN;
}

/* Waits until every playing player has stage_b_path_done set, with at least one playing; then counts down
   open_delay while that holds and starts sliding_door_open. Drawn by sliding_door_draw. */
void sliding_door_wait(void)
{
	uint8_t ready_players = 0, done_players = 0;

	for (int player = 0; player < 3; player++)
	{
		if (game->player_statuses[player] < STATUS_IN_PLAY)
			ready_players++;
		else if (game->players[player].stage_b_path_done)
		{
			done_players++;
			ready_players++;
		}
	}
	if (ready_players == 3u && done_players != 0u && current_object->sliding_door.open_delay-- == 0u)
	{
		current_object->handler = sliding_door_open;
		sliding_door_open();
		return;
	}
	sliding_door_draw();
}

/* Slides the door until its projected_x reaches 1007, then stops it, marks it opened and leaves it to
   sliding_door_draw. */
void sliding_door_open(void)
{
	direction_to_speed(256, 180, &current_object->speed_x, &current_object->speed_y);
	if (current_object->projected_x < 1007)
	{
		sliding_door_draw();
		return;
	}
	current_object->speed_x = 0;
	current_object->speed_y = 0;
	game->sliding_door_opened = true;
	current_object->handler = sliding_door_draw;
	sliding_door_draw();
}

/* Moves the door and deletes it once off screen; else it is touchable and its three parts are drawn 80 up:
   the clip, the door at its place, and the second clip, whose edges follow the door. */
void sliding_door_draw(void)
{
	move_object_projected(current_object);
	if (delete_if_off_screen())
		return;
	queue_sprite_at_depth(current_object, current_object->screen_y - SLIDING_DOOR_DEPTH_LIFT);
	add_to_touchable_list(current_object);

	struct object *door = current_object->child;

	place_sprite_near_current(door, 0u, 0u);
	queue_sprite_at_depth(door, current_object->screen_y - SLIDING_DOOR_DEPTH_LIFT);

	struct object *door_clip = door->child;

	door_clip->clip_left = current_object->screen_x;
	door_clip->clip_right = 1023u - current_object->projected_x + current_object->screen_x;
	queue_sprite_at_depth(door_clip, current_object->screen_y - SLIDING_DOOR_DEPTH_LIFT);
}

/* Starts one of Eggman's speeches: the script of the object's sprite_frame (stage 3 uses 1, stage 8 0,
   stage A 3), then eggman_speech_run. */
void eggman_speech_start(void)
{
	current_object->eggman_speech.frame_count = 0;
	current_object->eggman_speech.script = eggman_speech_scripts[current_object->sprite_frame];
	current_object->handler = eggman_speech_run;
	eggman_speech_run();
}

/* Runs a speech script, except during the screen wipe: when frame_count reaches the step's delay it runs its
   command: Eggman's booth, a message box (x, y, kind, frames), a sound, each moving the script on and
   restarting frame_count; SPEECH_WAIT stays there for good; the two end commands delete the object. */
void eggman_speech_run(void)
{
	if (game->running_game_mode == GAME_MODE_SCREEN_WIPE)
		return;
	current_object->eggman_speech.frame_count++;
	const struct eggman_speech_step *step = current_object->eggman_speech.script;
	if (current_object->eggman_speech.frame_count < step->delay)
		return;
	switch (step->command)
	{
	case SPEECH_END:
	case SPEECH_END_TOO:
		delete_current_object();
		return;
	case SPEECH_BOOTH:
		current_object->eggman_speech.script = step + 1;
		current_object->eggman_speech.frame_count = 0;
		spawn_eggman_booth();
		return;
	case SPEECH_SOUND:
		current_object->eggman_speech.script = step + 1;
		current_object->eggman_speech.frame_count = 0;
		play_sound(step->arguments[0]);
		return;
	case SPEECH_WAIT:
		return;
	}
	/* SPEECH_MESSAGE, a message box of the next four arguments */
	current_object->eggman_speech.script = step + 1;
	current_object->eggman_speech.frame_count = 0;
	spawn_message_box(step->arguments[0], step->arguments[1], step->arguments[2], step->arguments[3]);
}
