/*
 *    Name:        state_objects.h
 *    Description: the game's state: the objects and the players
 *    Version:     0.1.0
 *    Created:     25-12-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
/* two members that are the halves of a wider one, the low half first */
#if HOST_BIG_ENDIAN
#define LOW_HIGH(low, high) high; low;
#else
#define LOW_HIGH(low, high) low; high;
#endif
#define WHOLE_AND_HALVES(whole, low, high) union { whole; struct { LOW_HIGH(low, high) }; }

/* anything on the stage or screen: a player, enemy, prop, effect or HUD piece */
struct object
{
	struct object *draw_next;    /* next object drawn at the same depth; the list is rebuilt every frame */
	/* drawing options: flipping, anchor point, shadow, 8-bit colour, how the palette is read */
	uint16_t sprite_flags;
	union
	{
		/* for a sprite made of several pieces: the list of them, in place of its frame and palette */
		const struct sprite_part_list *part_list;
		const uint16_t *whirlwinds;    /* a tornado's: up to the end of the list */
	};
	/* some objects are listed with, or a clip entry keeps, another thing where the picture goes */
	union
	{
		uint16_t sprite_frame;    /* which picture it shows: its record among the sprite frames */
		uint16_t clip_bottom;    /* a clip entry: its bottom line */
		uint16_t tornado_number;    /* a tornado before it starts: which of tornado_records it is */
		uint16_t quicksand_undrawn;    /* quicksand before it starts: not 0, it is never drawn */
		uint16_t listed_sinkhole;    /* sinkhole or sand patch before it starts: its growth record and flip */
	};
	union
	{
		uint16_t sprite_palette;    /* its colours; the upper bits also set its priority in front of the background */
		uint16_t clip_left;    /* a clip entry: its left edge */
	};
	union
	{
		int16_t sprite_scale;    /* drawing size, 256: actual size; less draws it smaller */
		int16_t clip_right;    /* a clip entry: its right edge */
		uint16_t sized_pixels;    /* a resizable sprite: where its picture starts */
	};
	uint16_t sprite_layer;    /* which depth list it is drawn in when queued by layer; HUD pieces use 0 to 9 */
	int16_t screen_y;    /* where it is drawn on the screen, down from the top */
	int16_t screen_x;    /* where it is drawn on the screen, from the left */
	uint16_t hitbox_size_x;    /* width of its contact box, or the radius when it is touched by its circle */
	uint8_t shadow_blink;    /* a shadow under a carried parent: flips every frame, to draw it every other one */
	/* depth of its contact box along y */
	WHOLE_AND_HALVES(uint16_t hitbox_size_y, int8_t hitbox_centre_x, int8_t hitbox_centre_y);
	int16_t anchor_x;    /* fixed point its animation steps are offset from, across the screen */
	struct object *zone_partner;    /* the hitter or zone it was matched with when one was inside the other's box */
	int16_t anchor_y;    /* fixed point its animation steps are offset from, down the screen */
	int16_t sprite_height;    /* height on screen of a resizable sprite; some keep a vertical offset here instead */
	int16_t sprite_width;    /* width on screen of a resizable sprite; some keep a horizontal offset here instead */
	handler_function handler;    /* what it runs each frame */
	struct object *previous;    /* the object before it in the list of live objects */
	struct object *next;    /* the object after it in the list of live objects */
	/* a sprite's part has no direction: it counts its frames here */
	union
	{
		uint32_t arc_angle;    /* angle of a swinging or bobbing path, 1024 to a turn */
		struct
		{
			LOW_HIGH(
			union
			{
				uint16_t direction;    /* heading, 1024 to a turn: 0 towards -y, 256 towards +x */
				uint16_t piece_step_timer;    /* 0 or 1: makes a part act every other frame */
				uint16_t spray_timer;    /* sand arch ball's shadow: frames to its next spray picture */
				int16_t slip_side;    /* a slip effect or piece: the side of the ledge the player slipped off */
				struct
				{
					LOW_HIGH(
					union
					{
						/* a byte of its own where it is no heading: a short wait, or which bounce record */
						uint8_t direction_low;
						uint8_t wall_bounce_record;    /* a wall: which sonic_bounce_records entry turns a player along it */
						uint8_t flicker_frame;    /* which of the 7 frames of an electric or flame spark it shows */
						int8_t hud_health_shown;    /* health the gauge was last drawn with, to notice when it drops */
					},
					union
					{
						/* upper half of direction's two bytes; nothing reads it by this name */
						uint8_t arc_angle_low_high;
						int8_t hud_sparkle_state;    /* -1: the ring sparkle is over; 0: it is playing */
						uint8_t hud_animation_step;    /* current step of a HUD piece's palette or tile animation */
						int8_t flicker_toggle;    /* alternates 0 and 1 so the spark changes every other frame */
					})
				};
			},
				uint16_t arc_angle_high)    /* upper half of arc_angle; nothing reads it by this name */
		};
	};
	struct object *parent;    /* the object that created it */
	struct object *child;    /* first of the objects it owns, such as its shadow or its parts */
	/* its place across the isometric view, before the camera is taken off */
	int16_t projected_x;
	/* neither has a sprite's part a place on the map */
	union
	{
		int32_t projected_y;    /* 16.16 screen row of its spot on the ground, before height and camera */
		struct
		{
			LOW_HIGH(
			struct
			{
				/* runs left of a HUD piece's palette animation; -1: none started */
				LOW_HIGH(int8_t hud_anim_repeats, union { int8_t piece_frame; int8_t hud_covered; })
			},
			union
			{
				int16_t projected_y_int;    /* whole pixels of projected_y */
				/* a byte of a screen part that is never on the map: a flag, step or character */
				struct { LOW_HIGH(uint8_t piece_value, uint8_t piece_value_unused) };
			})
		};
	};
	uint8_t scene_started;    /* 1: the title or ending object has started */
	/* what it is doing this frame: contacts, platform and wall, hidden, blinking and more */
	WHOLE_AND_HALVES(uint32_t flags, int16_t flags_low, uint16_t flags_high);
	uint8_t step;    /* 1: the ending has started its music */
	/* frames counted by the title, ending and timed spawner objects */
	WHOLE_AND_HALVES(int16_t timer, uint8_t timer_low, uint8_t timer_high);
	/* height a bridge plank is at now, 16.16, easing towards where it sags to */
	WHOLE_AND_HALVES(int32_t bridge_plank_height, uint16_t bridge_plank_height_low, int16_t bridge_plank_height_int);
	uint16_t slip_piece_wait;    /* frames Mighty's slip piece waits before it falls, from 16 */
	/* movement along x each frame, 16.16 */
	WHOLE_AND_HALVES(int32_t speed_x, uint16_t speed_x_low, int16_t speed_x_int);
	/* movement along y each frame, 16.16 */
	WHOLE_AND_HALVES(int32_t speed_y, uint16_t speed_y_fraction, int16_t speed_y_int);
	/* vertical speed, 16.16, positive falls; gravity adds to it each frame */
	WHOLE_AND_HALVES(int32_t speed_z, int16_t speed_z_fraction, int16_t speed_z_int);
	/* its height, 16.16; a larger value is lower down */
	WHOLE_AND_HALVES(int32_t z, uint16_t z_fraction, int16_t z_int);
	int8_t animation_speed;    /* frames each animation step lasts */
	int8_t animation_timer;    /* frames left before the animation moves to its next step */
	uint8_t animation_frame;    /* which step of its animation it is on */
	uint8_t kind;    /* what it is to contacts: 0 to 2 the players, 3 a ring, then solids, hazards and so on */
	/* its animation, or what some have in its place */
	union
	{
		const struct frame_animation *animation;    /* the list of pictures it is playing */
		const struct part_list_animation *part_animation;    /* the animation of a sprite made of several pieces */
		const struct propeller_machine_animation *propeller_animation;    /* the animation of the propeller machine */
		const struct tornado_hazard *next_hazard;    /* next entry of a tornado's list of hazards still to come */
	};
	/* position on the map along one isometric axis, 16.16 */
	WHOLE_AND_HALVES(int32_t x, uint16_t x_fraction, int16_t x_int);
	/* position on the map along the other isometric axis, 16.16 */
	WHOLE_AND_HALVES(int32_t y, uint16_t y_fraction, int16_t y_int);
	/* height of the floor under it, same units as z; 2048 in the whole part: no floor */
	WHOLE_AND_HALVES(int32_t floor_z, uint16_t floor_z_fraction, int16_t floor_z_int);
	int32_t bridge_plank_sag_height;    /* height a bridge plank sags towards under the weight on it, 16.16 */
	/* floor_z of the frame before, to go back to when it steps back */
	WHOLE_AND_HALVES(int32_t previous_floor_z, uint16_t previous_floor_z_low, int16_t previous_floor_z_int);
	int16_t geyser_row_z;    /* z at which the geyser front last raised a row; the next one 48 units of rise later */
	/* which floor block is under it; -1: none */
	WHOLE_AND_HALVES(int32_t floor_block, int16_t floor_block_low, int16_t floor_block_high);
	int32_t previous_floor_block;    /* floor_block of the frame before, to go back to when it steps back */
	uint16_t cycle_count;    /* ending: frames of the circle that opens, and the counts of the runners, road and fades */
	int8_t sprite_offset_x;    /* pixels added to where it is drawn, across */
	int8_t sprite_offset_y;    /* pixels added to where it is drawn, down */
	uint16_t hitbox_height;    /* how far its contact box reaches up from z */
	uint8_t tally_gets_bonus;    /* ring tally panel: 0 or not, whether that player gets the bonus */
	struct object *hit_list_next;    /* next in this frame's list of hitters, touchables or zones */
	struct object *touched_by;    /* the object it touched in the last contact found */
	int16_t touch_distance;    /* squared distance between the centres at that contact; 0 with a box */
	/* a member of a group has no speed of its own, and what reads the one it never set finds the other */
	union
	{
		int32_t speed;    /* speed along direction, 16.16; 0x10000 is one pixel a frame */
		struct
		{
			LOW_HIGH(
			union
			{
				int16_t chase_speed;    /* speed of a chaser climbing or rolling after the players */
				struct
				{
					/* state of one member of a group (a plank, a rock, a piece of floor) */
					LOW_HIGH(uint8_t member_state, uint8_t member_number)
				};
			},
				int16_t speed_int)    /* whole part of speed; 256 is one pixel a frame */
		};
	};
	union
	{
		int8_t fireball_lane_timer_0;    /* cleared in a new object; nothing reads it by this name */
		int8_t machine_fire_sound_timer;    /* frames until the machine fire's sound plays again, 60 apart */
	};
	struct object *platform_list_next;    /* next in this frame's list of riders, platforms or walls */
	union
	{
		int8_t fireball_lane_timer_1;    /* cleared in a new object; nothing reads it by this name */
		uint8_t machine_fire_off_screen;    /* not 0: the machine fire is off the screen */
	};
	int8_t fireball_lane_timer_2;    /* cleared in a new object; nothing reads it by this name */
	struct object *platform;    /* on a rider, the platform it stands on; on a platform, its rider */
	uint8_t floor_slope;    /* which slope the floor under it has */
	uint8_t floor_type;    /* kind of floor under it, such as a climbing wall */
	struct object *wall;    /* the wall it is against; on a wall, what is against it */
	uint16_t floor_attribute;    /* extra value of that floor kind, such as which climbing wall it is */
	int8_t hitbox_offset_x;    /* where its contact box starts, from x */
	int8_t hitbox_offset_y;    /* where its contact box starts, from y */
	int8_t health;    /* hits it can still take; it dies or breaks at 0 */
	uint16_t draw_depth;    /* depth it was drawn at, kept so that others draw in front or behind it */
	union
	{
		uint16_t spawn_arg_1;    /* first parameter from the stage's object list; its meaning depends on the kind */
		uint16_t turtle_ring_timer;    /* frames until the turtle drops another ring, 48 apart */
		uint16_t wave_amplitude;    /* eel: how wide its pieces wave */
		uint16_t cactus_flipped;    /* cactus: not 0, it is drawn flipped */
		uint16_t wall_variant;    /* wall piece: which picture and box */
		uint16_t block_variant;    /* shaking block: which box and pictures; 0: with a shadow strip */
		uint16_t leave_position;    /* centipede: scroll position past which it goes off */
		uint16_t spear_rest_frames;    /* spear trap: frames between one rise and the next */
		uint16_t wall_end_position;    /* padded wall and pads: scroll position at which they go */
		uint16_t sign_number;    /* a sign from the stage's list: its record in object_kinds */
		struct
		{
			LOW_HIGH(
			union
			{
				uint8_t spawn_arg_1_low;    /* low byte of spawn_arg_1, a parameter of its own for several kinds */
				uint8_t extra_posts;    /* electric fence: how many posts follow the first one */
				uint8_t crawler_variant;    /* which of the crawler's shapes it is: its head, box and walk */
				uint8_t handle_count;    /* how many handles the rod has */
				uint8_t rock_takes_slot;    /* a row's member, as it is made: not 0, its group takes a slot; a lava rock erupts when it fires, a column at 1 is thrown up */
				uint8_t push_quadrant;    /* push crate: which of 4 headings pushes it, 0 to 3 */
				uint8_t arch_row_direction;    /* sand arch: heading of its row, in steps of 64 (16 to a turn) */
				uint8_t icicle_landed;    /* not 0: the icicle has landed on this ice platform piece */
				uint8_t crawler_head_variant;    /* 0: the crawler notices players within 40; otherwise 53 */
				uint8_t eel_anchor_den_kept;    /* 0: its den collapses again if the chaser is within 16 */
				uint8_t cube_speed_index;    /* which of the ice cube speeds the launcher gives its cubes */
				uint8_t last_health;    /* health of the frame before, to notice a hit */
				uint8_t sand_ring_count;    /* rings released when a player touches the sand rock and it crumbles */
				uint8_t snow_mound_ring_count;    /* rings released when the snow mound bursts */
				uint8_t eel_init_facing;    /* which of two headings the eel starts with */
			},
			union
			{
				uint8_t on_platform;    /* not 0: the crawler walks on a platform */
				uint8_t drops_players;    /* handle rod: not 0, it drops the players and bounces back */
				uint8_t post_distance;    /* push crate: how far off its stop post stands */
				uint8_t ball_count;    /* number of balls in the sand arch */
				uint8_t start_step;    /* spike panel: step it is held at until a player comes near; 0: none */
				uint8_t eel_anchor_den_number;    /* which den the eel lives in, a bit of the stage's trigger bits */
				uint8_t step_duration_index;    /* ice launcher: which of its frame durations it uses */
				uint8_t random_scatter;    /* snow mound: random spread of the rings it drops */
				uint8_t segment_count;    /* vine: number of segments it is made of */
			})
		};
	};
	union
	{
		int32_t row_projected_x;    /* grating steps builder: projected_x of the next row, 16.16 */
		struct
		{
			LOW_HIGH(
			union
			{
				/* second parameter from the stage's object list; its meaning depends on the kind */
				uint16_t spawn_arg_2;
				/* rings the turtle has dropped; it swims on for good after the fifth */
				uint16_t turtle_rings_dropped;
				uint16_t end_position;    /* scroll position at which the object ends */
				uint16_t leave_direction;    /* centipede: heading it goes off along */
				uint16_t rock_ring_angle;    /* sand rock: heading its rings fly off in */
				uint16_t bob_spread;    /* sand arch: how much of a bob its row is spread over */
				int16_t push_crate_ring_count;    /* rings still inside the push crate */
				uint16_t rod_climb;    /* rod handle: on the grip, the x its player climbs to */
				uint16_t spear_first_wait;    /* spear trap: frames before its first rise */
				uint16_t sign_duration;    /* a sign from the stage's list: frames it shows */
				uint16_t crawl_direction;    /* crawler: the direction it steps along */
				uint16_t snow_mound_ring_angle;    /* snow mound: angle its rings scatter around */
				struct
				{
					LOW_HIGH(
					union
					{
						/* low byte of spawn_arg_2; on an eel anchor, its pieces still to explode */
						uint8_t spawn_arg_2_low;
						uint8_t phase_step;    /* vine: how fast it swings */
						uint8_t fence_row_direction;    /* electric fence: which way its row of posts runs */
						int8_t eel_anchor_piece_count;    /* eel pieces still to explode; at 0 the anchor is removed */
						uint8_t eel_head_facing;    /* 0 or not: which way the eel's head looks, choosing its frames */
						uint8_t flipped;    /* not 0: the metal wall is mirrored */
						uint8_t eel_init_piece_count;    /* number of body pieces the eel is built with */
					},
					union
					{
						/* on a hazard: which way a hurt player is thrown (0 and 4: -y, 1: +y, 2: +x, 3: -x) */
						uint8_t spawn_arg_2_high;
						uint8_t bridge;    /* which of the two rope bridges a plank belongs to (0 or 1) */
						uint8_t curl_scale;    /* vine: how much it curls as it swings */
						uint8_t arc_phase;    /* electric fence: angle its spark arcs start from */
						/* which den the eel's head lives in, a bit of the stage's trigger bits */
						uint8_t eel_head_den_number;
						uint8_t wall_ring_count;    /* rings scattered when the metal wall breaks */
						uint8_t wave_step;    /* eel: wave width of the first piece, and how much each next one adds */
						/* which den an eel's body piece lives in, a bit of the stage's trigger bits */
						uint8_t eel_segment_den_number;
					})
				};
			},
				uint16_t row_projected_x_high)    /* upper half of row_projected_x; nothing reads it by this name */
		};
	};
	uint8_t player;    /* which player it belongs to, 0 to 2 */
	/* what each member of a group of floor pieces, rocks or planks keeps */
	struct
	{
		uint16_t group_slot;    /* which slot remembers its group's state */
		uint8_t silent_row;    /* not 0: this crumbling floor block falls without sound */
		int8_t takes_slot;    /* not 0: its group takes a slot; negative: marks the half a heavy rider is on */

		int16_t depth_offset;    /* added to its depth, to set which pieces are drawn in front */
		uint16_t normal_palette;    /* its own palette, to go back to after the grey screen */
		struct object *previous_member;    /* the plank before it in the same row */
	} group_member;
	/* what a thrown fireball or a flame keeps */
	struct
	{
		uint8_t state;    /* stage of its life: appearing, flying, landed and so on */
		uint8_t off_screen;    /* not 0: the flame has left the screen and is removed */
		int16_t flight_timer;    /* frames of flight left: 54, or 36 on stage 12 */
		int16_t target_x;    /* whole map x it flies to */
		int16_t target_y;    /* whole map y it flies to */
		handler_function next_handler;    /* what it is once it has landed */
	} fireball;
	/* a palette that changes through a list */
	struct
	{
		const struct sprite_palette_cycle *palette_list;    /* the palettes to go through and the last one's index */
		uint8_t palette_index;    /* which palette of the list is showing */
		uint8_t palette_delay;    /* frames each palette lasts */
		uint8_t palette_timer;    /* frames left before the next palette */
	} palette_cycle;

	/* what several kinds of objects have */
	struct
	{
		/* part of speed_x still short of a whole pixel, 16.16 */
		WHOLE_AND_HALVES(int32_t projected_x_carry, uint16_t growth_rate_high, int16_t projected_x_carry_int);
	} projected_motion;
	/* the hazard that chases the players along a script */
	struct
	{
		int16_t screen_threshold;    /* screen position it has to be past to keep just its base speed */
		uint16_t catch_up_factor;    /* share of the camera's speed it takes when behind, 256: all of it */
		int16_t base_speed;    /* its least speed, from its script */
		int16_t saved_threshold;    /* screen_threshold from before it held back */
		int16_t saved_base_speed;    /* base_speed from before it held back */
		uint8_t holding_back;    /* not 0: it holds back after a mishap of the players */
		uint8_t hold_timer;    /* frames left holding back, from 255 */
		int16_t wait_timer;    /* frames before it takes the next step of its script */
		uint16_t hold_start_position;    /* scroll position when it began to hold back; ends 768 further on */
	} chaser;
	/* what an explosion keeps */
	struct
	{
		/* frame_index and last_frame read as one value */
		WHOLE_AND_HALVES(int16_t frame_index_word, int8_t frame_index, int8_t last_frame);
		uint16_t frame_toggle;    /* alternates 0 and 1: the frame advances every other frame */
	} explosion;

	/* what each kind of object has of its own */
	union
	{
		struct sprite_part_list parts;    /* one taken only to hold another's parts, or its own */
		/* the objects that make up the title screen's emblem */
		struct
		{
			struct object *pieces[11];    /* the 11 parts of the emblem */
		} title_pieces;
		/* a HUD piece's palette or tile animation */
		struct
		{
			uint8_t anim_delay;    /* frames each step of the HUD animation lasts */
			int8_t anim_timer;    /* frames left before the next step of the HUD animation */
			union
			{
				const struct hud_step_list *anim;    /* the list of palettes a HUD piece flashes through */
				const struct frame_animation *frames;    /* the ring sparkle's frames */
			};
		} hud_piece;
		/* what the biting head keeps for its chase and its jaw */
		struct
		{
			uint8_t bite_step;    /* which step of the bite the jaw is on; step 5 starts the shake */
			int8_t bite_timer;    /* frames left on this step of the bite */
			uint8_t bob_counter;    /* counts 0 to 3; the head moves a pixel up each time round */
			int8_t bounce_index;    /* place in the list of the head's shake; -1: not shaking */
			const struct biting_head_path_entry *path;    /* next entry of the head's path */
		} biting_head_view;
		/* what a board's prop keeps */
		struct
		{
			uint16_t draw_depth;    /* depth it was drawn at, for others to sort against */
		} board_prop;
		/* what the boulder ahead of the bridge collapse keeps */
		struct
		{
			int16_t wait_timer;    /* frames it still waits once the scroll is near, from 120 */
		} boulder;
		/* the breakable wall panel's crack-open animation */
		struct
		{
			int8_t frame_index;    /* which of the 17 breaking frames; 0: still unbroken */
			uint16_t frame_timer;    /* frames left before the next breaking frame */
			uint16_t ring_angle;    /* angle its rings scatter around, from the object list */
			uint16_t ring_count;    /* rings it releases when broken, from the object list */
		} breakable_panel;
		/* the glowing outline on the unbroken panel */
		struct
		{
			uint16_t glow_timer;    /* frames left on this colour of the glow */
			int8_t glow_step;    /* which colour step of the glow, with pauses midway and at the end */
		} breakable_panel_outline;
		/* a puff of brick dust */
		struct
		{
			int16_t wait_timer;    /* frames before the puff appears */
		} brick_dust;
		/* a lava bubble, or the lava column that turns into one */
		struct
		{
			uint16_t pop_base_x;    /* map x its pops scatter around */
			uint16_t pop_base_y;    /* map y its pops scatter around */
			uint16_t draw_depth;    /* depth the bubble is drawn at */
			uint16_t variant;    /* kind of bubble; 6 stays put, the others move at each pop */
			uint16_t side;    /* lava column: which of the two sides it stands on, 0 or 1 */
			int8_t standing;    /* lava column: -1 once it has risen and stands */
			int16_t depth_offset;    /* tossed lava column: added to the depth it is drawn at */
		} bubble;
		/* a column of bubbles rising from a mine */
		struct
		{
			uint8_t frame_index;    /* which of the 20 bubble frames */
			uint16_t frame_timer;    /* frames left before the next bubble frame */
			uint16_t frame_set;    /* which run of the bubble frames it loops over */
		} bubble_column;
		/* what the builder of a saw's shaft keeps */
		struct
		{
			/* projected_x of the shaft's next piece, 16.16 */
			WHOLE_AND_HALVES(int32_t fixed_projected_x, uint16_t projected_x_fraction, int16_t projected_x_whole);
		} saw_shaft_base;
		/* what a burning rolling boulder keeps */
		struct
		{
			const struct chase_step_with_limit *path;    /* the leading boulder's path; none: it follows that one */
			uint8_t state;    /* stage of its life: dropping in, rolling, following and so on */
			int16_t rumble_timer;    /* frames until its rumble sounds again */
			int16_t start_delay;    /* frames before it drops in */
			uint16_t draw_depth;    /* depth it is drawn at; its flames go just above */
			uint16_t depth_offset;    /* taken from its screen y to get its draw depth */
			int16_t slow_timer;    /* frames it rolls slowly after holding back, from 120 */
		} burning_boulder;
		/* a flame riding on a burning boulder */
		struct
		{
			struct object *boulder;    /* the boulder it burns on */
			uint8_t number;    /* which of the boulder's four flames */
			int16_t offset_x;    /* pixels from the boulder on the screen, across */
			int16_t offset_y;    /* pixels from the boulder on the screen, down */
			int16_t pause_timer;    /* frames it stays out between flickers, 0 to 63 */
		} burning_boulder_flame;
		/* the box with a button that Eggman presses */
		struct
		{
			uint8_t step;    /* which step of rising or sinking it is on */
			uint16_t step_timer;    /* frames left on this step */
		} button_box;
		/* a cactus that the tornado can lift */
		struct
		{
			uint8_t lifted;    /* not 0: the tornado has lifted it */
			uint16_t angle;    /* heading of its spiral, 1024 to a turn */
			uint16_t spiral_speed;    /* speed of its spiral, growing every frame */
		} cactus;
		/* what a catapult keeps */
		struct
		{
			uint8_t state;    /* first which setup it uses, then whether it waits, is ready and so on */
			uint16_t launch_position;    /* scroll position at which it throws */
			uint8_t launch_kind;    /* contact kind it takes when ready: which way it throws a player */
			uint8_t rides_platform;    /* not 0: it stands on a platform */
		} catapult;
		/* what each piece of a centipede keeps */
		struct
		{
			int8_t path_write_index;    /* head: place in the path where its next position is written */
			uint16_t wobble_angle;    /* head: angle of its side-to-side weave, 1024 to a turn */
			int16_t path_index;    /* body: frames to wait before following, then its place in the head's path */
			uint16_t hop_timer;    /* frames left going up in a hop, from 90; 0: coming down */
			struct object *segment_ahead;    /* tail: the piece it turns to face */
		} centipede;
		/* a player's chooser on the character select screen */
		struct
		{
			struct player *player_block;    /* that player's data */
			uint8_t name_changed;    /* not 0: the name label has to be redrawn */
			int8_t turn_direction;    /* which way the portraits turn, and by how many */
			uint8_t player_number;    /* which player is choosing, 0 to 2 */
			uint8_t idle_step;    /* step of the middle portrait's idle animation, 0 to 3 */
			uint8_t character;    /* character shown in the middle: 0 Sonic, 1 Ray, 2 Mighty */
			int16_t step_timer;    /* frames left on this pose of the idle animation */
			uint16_t turn_timer;    /* frames left of the turn of the portraits */
			uint16_t right_count;    /* trackball movement to the right added up; 256 turns one place */
			uint16_t left_count;    /* trackball movement to the left added up; 256 turns one place */
		} character_chooser;
		/* a portrait of a chooser or of a TOP15 row, or the name under a joining player's chooser */
		struct
		{
			uint8_t character;    /* character it shows: 0 Sonic, 1 Ray, 2 Mighty */
			uint8_t step;    /* TOP15: step of its animation, 0 to 19 */
			uint8_t frame_delay;    /* TOP15: frames to the next step */
		} character_portrait;
		/* the PLAYER SELECT heading, whose palette goes up and down a list */
		struct
		{
			uint16_t palette_delay;    /* frames to the next palette */
			int8_t palette;    /* place in player_select_title_palettes, 0 to 12 */
			int8_t palette_step;    /* 1 up, -1 down */
		} select_heading;
		/* a letter, or the end mark, of a player's ranking entry */
		struct
		{
			/* what the trackball has turned, 256 to a letter: the letter's code and how far into it */
			WHOLE_AND_HALVES(int16_t dial, uint8_t dial_fraction, int8_t code);
			int8_t shown_code;    /* code of the step before, to centre the dial on a new letter */
			uint8_t chosen;    /* 1: the cursor is on it */
			uint16_t blink_count;    /* frames of its blink while chosen */
		} ranking_letter;

		/* the countdown of the character select screen */
		struct
		{
			uint8_t shown_seconds;    /* seconds on screen, to redraw only when they change */
		} character_select_countdown;
		/* the zone behind a chaser */
		struct
		{
			uint16_t end_position;    /* scroll position at which the zone ends */
		} chaser_back_zone;
		/* a checkered pad's animation */
		struct
		{
			int16_t frame_index;    /* picture of its animation, 0 to 4 */
			uint16_t frame_timer;    /* frames left before the next frame */
		} checker_pad;
		/* an unused sprite drawn cut at the floor, with a copy */
		struct
		{
			struct object *copy_object;    /* the copy drawn with it */
		} clipped_copy_sprite;
		/* what a plank of the collapsing bridge keeps */
		struct
		{
			/* angle it hangs at, 16.16, 1024 to a turn in the whole part */
			WHOLE_AND_HALVES(uint32_t angle, uint16_t angle_low, int16_t angle_whole);
			int32_t angle_speed;    /* how fast the first plank falls */
			uint8_t swing_count;    /* swings done; the bridge stops after 6 */
			uint16_t roll_frames;    /* frames this plank keeps rolling from the third swing */
			uint16_t roll_timer;    /* frames it has rolled so far */
		} collapsing_bridge_plank;
		/* what each piece of a crawler keeps */
		struct
		{
			int8_t walk_step;    /* which of the six walking frames; -1 at the start */
			uint8_t over_pit;    /* not 0: there is a pit under it */
			uint8_t moving;    /* alternates: it moves for 4 frames, then stands for 4 */
			int16_t frame_timer;    /* frames counted toward the next walking frame */
			uint16_t step_timer;    /* frames left before it switches between moving and standing */
			uint16_t triggered;    /* not 0: a player has come near and it walks */
		} crawler;
		/* what a flying piece of debris keeps */
		struct
		{
			int8_t frame_index;    /* which debris frame it shows */
			int8_t last_frame;    /* last frame of its set; it then goes back 9 */
			uint16_t frame_timer;    /* 0 to 3: the frame advances every fourth */
			uint16_t lifetime;    /* frames it blinks on the floor before it goes */
		} debris;
		/* the roller that bursts out of a door */
		struct
		{
			uint8_t state;    /* waiting, dropping, rolling out or riding */
			int16_t roll_out_timer;    /* frames it rolls out before the floor gives way, from 8 */
			bool off_screen;    /* it has ridden out of sight and is removed */
		} door_roller;
		/* the wall of a door until it bursts */
		struct
		{
			const struct door_fragment *fragment;    /* the next fragment to throw out */
			int8_t pieces_left;    /* fragments still to throw, from 16 */
		} door_wall;
		/* what each piece of an eel keeps */
		struct
		{
			uint8_t frame_index;    /* which frame of the head's animation */
			int8_t stretch_step;    /* its anchor's stretch step; negative: drawing back */
			union
			{
				uint16_t explode_delay;    /* frames to wait before it explodes */
				uint16_t wave_angle;    /* phase of its wave, 1024 to a turn */
			};
			uint16_t piece_frame_timer;    /* frames left before the next frame of its explosion */
			uint16_t head_frame_timer;    /* frames left before the head's next frame */
			uint32_t height_offset;    /* how far above its anchor this piece rides, 16.16 */
		} eel;
		/* what an eel's anchor keeps: it stretches the eel out and back */
		struct
		{
			uint8_t pausing;    /* not 0: resting at one end of the stretch */
			int8_t stretch_step;    /* added to speed each frame: positive stretches out, negative draws back */
			uint16_t pause_timer;    /* frames left resting, from 60 */
		} eel_anchor;
		/* an eel's den as it collapses */
		struct
		{
			uint8_t frame_index;    /* which frame of the collapse, up to 44 */
			uint16_t number;    /* its bit of the stage's trigger bits, shared with its eel */
			uint16_t frame_timer;    /* frames left before the next collapse frame */
		} eel_den;
		/* Eggman's booth that slides down from the top of the screen */
		struct
		{
			uint8_t step;    /* which of its 29 animation steps it is on */
			int16_t step_timer;    /* frames left on this step */
			int16_t slide_y;    /* lines it has slid down from the top, up to 47 */
		} eggman_booth;
		/* Eggman in his scene: he talks, presses the button and runs off */
		struct
		{
			uint16_t lines_said;    /* message boxes he has said, of 3 */
			int8_t step;    /* which step of the talking, pressing or running frames */
			uint8_t phase;    /* 1: talking; EGGMAN_PRESSED once the button is down */
			uint16_t step_timer;    /* frames left before the next thing he does */
			uint16_t talk_timer;    /* frames left before the next talking frame */
		} eggman_scene;
		/* the shadow of Eggman in his scene */
		struct
		{
			uint16_t blink;    /* alternates so the shadow is drawn every other frame */
		} eggman_scene_shadow;
		/* one of Eggman's speeches, run from a script */
		struct
		{
			int16_t frame_count;    /* frames since the last script step, against that step's delay */
			const void *script;    /* the next step of the script */
		} eggman_speech;
		/* Eggman's teleport effect */
		struct
		{
			uint8_t step;    /* which step of the effect */
			uint8_t frame_index;    /* frame of that step; 255: the effect is over */
			uint16_t step_timer;    /* frames left on this step */
			uint16_t flicker_phase;    /* 0 to 3: it is left out one frame in four */
			uint16_t beam_phase;    /* alternates: the beam is drawn every other frame */
		} eggman_teleport;
		/* what an electric pole keeps */
		struct
		{
			uint16_t draw_offset_y;    /* pixels lower it is drawn once it has risen */
			uint8_t rise_step;    /* step of its rise, 0 to 10 (risen) */
			uint8_t rise_toggle;    /* alternates 0 and 1: it rises a step every other frame */
		} electric_pole;
		/* a source of falling embers that moves along the course */
		struct
		{
			uint8_t travel_direction;    /* which way it moves: 0 or 4: -y, 1: +x, 2: +y, 3: -x */
			int16_t spawn_timer;    /* frames before the next ember, 0 to 63 */
			uint16_t end_position;    /* scroll position at which it goes */
			uint8_t number;    /* which source it is: number 3 does not follow its floor */
		} ember_emitter;
		/* what the objects of the ending and the credits keep */
		struct
		{
			const struct credit_part *next_part;    /* credits page: the next part to make */
			const struct dust_cloud_frame *frame;    /* dust cloud: the list of frames it goes through */
			const uint16_t *body_frames;    /* running character: the frames of the body */
			const uint16_t *leg_frames;    /* running character: the frames of the legs */
			uint8_t frame_index;    /* which frame of an explosion or blast it shows; a runner's, 0 to 11 */
			uint8_t list_index;    /* place in the timed list of things to spawn */
			int16_t run_frames;    /* frames Sonic has run across; at 120 the ending is over */
			struct object *parts[8];    /* the other pieces of the same picture */
		} ending;
		/* Eggman's machine flying in during the ending */
		struct
		{
			uint8_t started;    /* 1 once the flame and the smoke are made */
			struct object *exhaust_flame;    /* the jet flame behind the machine */
			const struct screen_point *path;    /* next screen point of its flight */
			struct object *puffs[8];    /* the 8 smoke puffs it trails */
		} ending_eggman;
		/* the flashing colours of the escape's alarm */
		struct
		{
			uint8_t started;    /* 0: the colours are still to be set up */
			int16_t step_timer;    /* counts 2 frames for each step of the colour */
			uint8_t counting_up;    /* 1: green and blue are rising; 0: falling */
		} escape_alarm;
		/* an ember falling from above */
		struct
		{
			uint8_t state;    /* raised above the screen, falling or bursting */
			uint8_t travel_direction;    /* direction taken from its source */
		} falling_ember;
		/* a grate that rattles and falls */
		struct
		{
			int16_t rattle_step;    /* 1 or -1: the pixel it moves up or down while rattling */
		} falling_grate;
		/* an electric fence post */
		struct
		{
			uint16_t arc_toggle;    /* 0 or 1: the arc changes frame every other frame */
			uint8_t arc_frame;    /* on the arc, which of its 4 pictures shows */
		} fence_post;
		/* the front of fire that advances along a path */
		struct
		{
			const struct chase_step_with_limit *path;    /* next step of its script */
		} fire_front;
		/* a trench that throws flames */
		struct
		{
			int16_t flame_timer;    /* frames before it throws flames again, 300 apart */
		} fire_trench;
		/* a vent that blasts fire */
		struct
		{
			uint8_t burst_state;    /* whether it is shut, has blasted or the burst is over */
			int16_t blast_delay;    /* frames on screen left before it blasts; -1: it has */
		} fire_vent;
		/* what throws fireballs as the scroll advances */
		struct
		{
			const struct fireball_shot *shot;    /* next shot of its list */
		} fireball_emitter;
		/* a jet of flame from a nozzle */
		struct
		{
			int8_t frame_index;    /* which of the 5 flame frames */

			uint16_t angle;    /* direction the jet points, 1024 to a turn */
			int16_t growth_rate;    /* added to the jet's length each frame; negative: it shrinks */
			uint16_t mirrored;    /* nozzle and flame: not 0, the jet points the other way */
			uint16_t full_scale;    /* size of the flame once it fires */
		} flame_jet;
		/* the flame machine's box, stage 4 */
		struct
		{
			int8_t previous_health;    /* health of the frame before, to notice a hit */
			uint16_t flash_frame_count;    /* frames it has been flashing from hits */
			uint16_t time_left;    /* frames of play before it breaks by itself, from 3600 */
			uint16_t destroyed_frames;    /* frames since it broke; at 304 only the wreck is left */
		} flame_machine;
		/* one of the flame machine's arms */
		struct
		{
			int8_t side;    /* sign of its sway, mirrored between the two arms */
			uint8_t arm_index;    /* which arm it is, 0 or 1 */
			uint8_t frame_index;    /* place in the arm's reaching-out move */
			uint8_t sway_step;    /* place in the sway's offsets, 0 to 40 */
			uint16_t frame_toggle;    /* alternates: the move advances every other frame */
			int16_t rest_timer;    /* frames the arm rests after swaying, from 30 */
			uint8_t sway_toggle;    /* alternates: the sway advances every other frame */
			int8_t sway_count;    /* counts the sway: past 38 the arm drops its disc and rests */
			int16_t offset_x;    /* from the back wall's projected place, across the view */
			int16_t offset_y;    /* from the back wall's projected place, down the view */
		} flame_machine_arm;
		/* one of the flame machine's two cannons */
		struct
		{
			uint8_t number;    /* which cannon it is, 0 or 1 */
		} flame_machine_cannon;
		/* the invisible scroll stop at stage 4's vines */
		struct
		{
			uint16_t stop_position;    /* scroll position at which the scroll stops */
			uint16_t release_position;    /* past it the camera follows again and the vines let go */
		} vine_scroll_stop;
		/* the flame machine's back wall, which loads the arms */
		struct
		{
			uint8_t frame;    /* which wall picture shows; at 5 the arms start */
			int8_t frame_index;    /* place in the wall's cycle, 0 to 9 */
			uint16_t frame_phase;    /* 1 to 3: the cycle advances every third frame */
			int16_t pause_timer;    /* frames it waits between cycles, from 30 */
		} flame_machine_back_wall;
		/* a flame shot by the flame machine */
		struct
		{
			uint8_t frame_index;    /* which flame frame */
			uint16_t frame_toggle;    /* alternates: the frame advances every other frame */
			uint8_t flame_frame;    /* which picture of the flame shows */
		} flame_machine_flame;
		/* an unused ring that hops into a player's gauge */
		struct
		{
			uint16_t turn_speed;    /* added to direction each frame, for its arc */
			uint16_t base_y;    /* screen row its arc is drawn from */
			int8_t hop_timer;    /* frames it rises before it falls, from 30 */
			uint8_t step;    /* rising or falling */
			uint8_t gauge;    /* which player's gauge it hops into */
			int32_t drop_height;    /* height of the arc it falls along */
		} gauge_ring;
		/* a geyser of water */
		struct
		{
			union
			{
				uint16_t erupt_position;    /* a listed geyser: the scroll position it erupts at */
				int16_t erupt_delay;    /* a geyser of a row: frames left before it erupts */
			};
			uint16_t draw_depth;    /* depth it is drawn at, from 239, one back with each new row */
		} geyser;
		/* the advancing front of geysers */
		struct
		{
			const struct listed_geyser *next_listed_geyser;    /* next geyser its list places */
			int16_t sound_timer;    /* frames before its wind sounds again, 50 apart */
			const struct chase_step_with_limit *path;    /* next step of its script */
			const uint8_t *row_pattern;    /* which delays the next rows of five use */
			/* projected_x with its fraction, 16.16 */
			WHOLE_AND_HALVES(int32_t fixed_projected_x, uint16_t projected_x_fraction, int16_t projected_x_whole);
			int16_t top_height;    /* z at which it gives way to the geyser line; 0: done */
		} geyser_front;
		/* an unseen line of geyser bursts that runs a script */
		struct
		{
			const struct geyser_line_step *path;    /* next step of its script */
			uint16_t speed;    /* how fast it moves up, in sixteenths of a pixel a frame */
			int16_t travel;    /* distance gone since the last burst; one every 768 */
		} geyser_line;
		/* a rope of a rope bridge's plank */
		struct
		{
			int16_t offset_x;    /* where it hangs from its plank, across the screen */
			int16_t offset_y;    /* where it hangs from its plank, down the screen */
		} plank_rope;
		/* a grating step that the rising saws cut through */
		struct
		{
			int16_t cut_z;    /* height the step is cut at, lowered 7 with each cut */
			uint8_t column;    /* which of the three saws cuts it, 0 to 2 */
		} grate_step;
		/* a piece flying off a cut grating step */
		struct
		{
			/* projected_x with its fraction, 16.16 */
			WHOLE_AND_HALVES(int32_t fixed_projected_x, uint16_t projected_x_fraction, int16_t projected_x_whole);
		} grate_step_debris_view;
		/* the builder of the grating steps */
		struct
		{
			int16_t rows_left;    /* rows of steps still to build, from 15 */
			int32_t row_projected_y;    /* projected_y of the next row to build */
		} grate_steps;
		/* a marker that keeps group leaders waiting */
		struct
		{
			uint8_t leader;    /* which leader it watches */
			int16_t coordinate;    /* x or y that leader has to reach to be released */
			uint16_t end_position;    /* scroll position at which it releases anyway */
			uint16_t which_flag;    /* 0: holds leader 0; otherwise leaders 1 to 3 */
		} group_leader_hold;
		/* a group leader moving along its script */
		struct
		{
			const struct chase_step_at_scroll *path;    /* next step of the leader's script */
		} group_leader;
		/* fires the slots of groups as the scroll advances */
		struct
		{
			const struct group_slot_trigger_record *next_trigger;    /* next entry of its list */
		} group_slot_trigger;
		/* a swinging rod with handles */
		struct
		{
			uint16_t draw_depth;    /* depth it was drawn at, which its handles take */
			uint8_t swing_side;    /* which half of the swing it is in, 0 or 1 */
			uint16_t angle;    /* where the rod points, 1024 to a turn; 0 hangs straight down */
			int16_t angle_speed;    /* the turn it makes each frame, in 256ths of an angle step */
			/* added to the turn speed each frame; its sign flips as the swing passes the bottom */
			int16_t swing_accel;
		} handle_rod;
		/* one handle of the handle rod; the two posts use it too */
		struct
		{
			uint8_t index;    /* its place along the rod, from 1 */
			uint8_t grip;    /* 1: the handle a player holds */
			/* on a post: 1 once it has no floor under it; the far post has it from the start */
			uint8_t fallen;
			/* the rod's angle when the handle was made: 802, so the test for 768 on it never holds */
			uint16_t start_angle;

		} handle_rod_handle;
		/* the how to play hand that presses the button */
		struct
		{
			const struct how_to_play_button_press *next_press;    /* next entry of the list of timed presses */
		} how_to_play_button_hand;
		/* the how to play hand that rubs the trackball */
		struct
		{
			int16_t rest_x;    /* screen x it starts from and returns to */
			uint8_t step;    /* 0 and 3: rubbing down-left, 1: resting, 2: going back */
			int8_t pause_timer;    /* frames left of its rest after a rub */
		} how_to_play_trackball_hand;
		/* one ice block of the row, which slides off when touched */
		struct
		{
			uint8_t state;    /* 0: starting, 1: resting, 2: sliding, 3: starts like 0 */
		} ice_block;
		/* the object that lays the row of ice blocks and then goes */
		struct
		{
			int16_t blocks_left;    /* ice blocks still to lay, from 14 */
		} ice_block_row;
		/* one cube of the crumbling ice floor */
		struct
		{
			uint8_t state;    /* 0: starting, 1: holding, 2: shaking, 3: falling, 4: starts like 0 */
			uint8_t shake_timer;    /* frames to the next jolt of the shake */
			int16_t shake_duration;    /* frames it shakes before falling: 30, or 300 under an invulnerable player */
			int16_t shake_offset;    /* how far the next jolt moves it in z, 1 or -1 */
		} ice_floor_block;
		/* the launcher that sends ice cubes over the floor */
		struct
		{
			int8_t step;    /* step of its frame cycle; a cube leaves at step 12 */
			int8_t last_step;    /* highest step of the cycle, after which it starts over */
			uint16_t step_timer;    /* frames left on the current step */
		} ice_launcher;
		/* the unseen object that moves the ice platform to and fro */
		struct
		{
			int16_t travel;    /* distance from the middle of its run; it turns back past 135 either way */
			uint16_t end_position;    /* scroll position at which it is removed */
		} ice_platform_leader;
		/* the cracks spreading round a stabbed icicle */
		struct
		{
			int16_t next_depth;    /* how deep the icicle must sink for the cracks to take their next step */
		} icicle_cracks;
		/* the unseen chaser that drops rows of icicles along a path */
		struct
		{
			const struct icicle_dropper_step *path;    /* next step of its path */
			int16_t travel;    /* distance since the last row, in 16ths; a row each 1024, or 768 over the platform */
			/* flags of its record: it rides the ice platform, it is the last dropper */
			WHOLE_AND_HALVES(uint16_t record_flags, uint8_t rides_platform, uint8_t last_dropper);
			/* total distance it has moved, 16.16; its place behind the ice platform */
			WHOLE_AND_HALVES(int32_t platform_offset, uint16_t platform_offset_low, int16_t platform_offset_int);
			uint16_t finish_timer;    /* frames the last dropper waits once the goal count reaches 3 */
		} icicle_dropper;
		/* the shadow on the floor under an icicle */
		struct
		{
			uint8_t blink_timer;    /* frames to its next hidden frame while over the ice platform */
			/* its icicle's, as it last saw them: the shadow may outlive it */
			uint8_t rides_platform;
			uint8_t icicle_state;    /* copy of its icicle's state */
			int16_t icicle_timer;    /* copy of its icicle's timer; the shadow grows once it is 50 or less */
		} icicle_shadow;
		/* an icicle: it falls and stabs the floor or a piece of the ice platform */
		struct
		{
			int16_t timer;    /* frames it waits before falling */
			/* 0: start, 1: fall, 2: stab, 3: sink, 4: aim, 5: on platform, 6: in a piece, 7: lined-up sink, 8: as 0
			   */
			uint8_t state;
			/* x or y its wall stands on, for an icicle lined up at the end of a path leg */
			uint16_t line_coordinate;
			/* the dropper's flags: rides the ice platform, counts towards the goal */
			WHOLE_AND_HALVES(uint16_t dropper_flags, uint8_t rides_platform, uint8_t counts_goal);
		} icicle;
		/* the character chooser of a player who joins mid game */
		struct
		{
			int8_t turn_direction;    /* way the trackball last turned it, used to skip taken characters */
			uint8_t player_number;    /* which player is choosing, 0 to 2 */
			uint8_t portrait_changed;    /* 1: set the portrait's picture again */
			uint8_t character;    /* character shown: 0 Sonic, 1 Ray, 2 Mighty */
			uint16_t countdown;    /* frames left to choose, from 540 */
			uint16_t right_count;    /* trackball turning to the right so far; each 256 is one character on */
			uint16_t left_count;    /* trackball turning to the left so far; each 256 is one character back */
		} join_character_chooser;
		/* the lava flow that chases the players */
		struct
		{
			const struct chase_step_with_limit *path;    /* next record of its chase script */
			int16_t flame_timer;    /* frames to the next flame on the flow or a trailing sheet of it */
		} lava_flow;
		/* a steam puff on the lava flow */
		struct
		{
			int16_t wait;    /* frames before it rises again */
		} steam_puff;
		/* a lava rock bobbing in the lava until it erupts */
		struct
		{
			int16_t erupt_delay;    /* frames to its eruption, from its group slot */
			uint16_t rise_limit;    /* how far above its old floor it may be and still push its floor up: 0, 16 or 32 */
		} lava_rock;
		/* a trap whose lid snaps shut over a pad once touched */
		struct
		{
			uint8_t sprung;    /* 1: it was touched, the lid is closing */
		} lid_trap;
		/* stage 3's machine fire that becomes a climbing wall of fire; also the bridge fire */
		struct
		{
			int16_t move_frames;    /* frames it has advanced along x, until 128 */
			uint8_t off_screen;    /* 1: below the screen; its sound timer restarts when it comes back */
			uint8_t state;    /* 0: small, 1: set up, 2: climb, 3, 4: advance, 5, 6: leave, 7: gone or out, 8: as 0 */
			union
			{
				const struct machine_fire_script_step *path;    /* next step of its climb script */
				const struct bridge_fire_script_entry *bridge_path;    /* next record of the bridge fire's script */
			};
			/* its screen plane x with a 16-bit fraction */
			WHOLE_AND_HALVES(int32_t fixed_projected_x, uint16_t projected_x_fraction, int16_t projected_x_whole);
			uint8_t sound_timer;    /* frames to the bridge fire's next sound, every 60 */
			uint8_t triggered;    /* the bridge fire has set the stage's trigger bits */
		} machine_fire;
		/* Eggman seen from behind on the map screen */
		struct
		{
			uint16_t timer;    /* frames left of the current wait, of the gestures or of the current pose */
			uint8_t pose;    /* place in the gesture list, then the number of the closing pose */
			uint16_t hold_frames;    /* frames the closing pose is still held, from 80 */
			const int8_t *gesture_list;    /* gesture numbers shown one every 4 frames; a negative one ends the list */
			uint8_t sound_step;    /* 0: no sound yet, 1: the held pose's sound played, 2: the last one too */
		} map_eggman;
		/* Eggman's hands on the map screen */
		struct
		{
			uint16_t timer;    /* frames left of the hands' animation, from 240 */
			uint8_t frame_step;    /* picture of the hands, 0 to 5, one every 4 frames */
		} map_eggman_hands;
		/* the map screen's objects: the icon's flight, the markers and the trail */
		struct
		{
			/* frames of the current wait; its bit 1 mirrors the flipping icon, and while the trail grows it is the
			   stage name's blinking, which shows every other 8 */
			int16_t timer;
			int16_t base_x;    /* screen x the flight or trail segment starts from */
			int16_t base_y;    /* screen y the flight or trail segment starts from */
			int32_t step_x;    /* x the icon or dot moves each frame, 16.16 */
			int32_t step_y;    /* y the icon or dot moves each frame, 16.16 */
			/* x moved so far from base_x, 16.16 */
			WHOLE_AND_HALVES(int32_t offset_x, uint16_t offset_x_fraction, int16_t offset_x_int);
			/* y moved so far from base_y, 16.16 */
			WHOLE_AND_HALVES(int32_t offset_y, uint16_t offset_y_fraction, int16_t offset_y_int);
			int16_t blink_frames;    /* frames the current marker blinks once the trail is done, from 340 */
			int8_t trail_done;    /* -1: the trail is finished or the stage has none */
			bool dot_shown;    /* the trail has started: its dot is on the map */
			uint16_t segment_frames;    /* frames the dot takes over each segment of the trail */
			int16_t target_x;    /* screen x the icon or dot is heading to */
			int16_t target_y;    /* screen y the icon or dot is heading to */
			const struct screen_point *next_trail_point;    /* trail point where the current segment ends */
			uint16_t segment_timer;    /* frames left of the current segment */
			uint16_t marker_blink_count;    /* counts frames of the stage's badge, hidden every other 8 */
			int8_t blink_phase;    /* picture counter of the icon's blink (0, 1) or flip (0 to 2) */
		} map_screen;
		/* a message box that opens, stays and closes */
		struct
		{
			uint16_t frames_left;    /* frames before it starts to close */
			int16_t full_width;    /* width in pixels it opens to, 24 a frame */
		} message_box;
		/* stage 8's metal platform and its railing, which fly up */
		struct
		{
			uint8_t state;    /* 0: waiting, 1: lifting off, 2: flying, 3: railing waiting, 4: as 0, never set */
			int16_t timer;    /* frames before the next move: lift off, or start to speed up */
			uint16_t frame;    /* sprite it changes to once high on the screen */
		} metal_platform;
		/* stage 7's breakable wall that rises from the floor */
		struct
		{
			int8_t frame_index;    /* picture of the wall: it steps up as it rises and follows its damage */
			int8_t rise_limit;    /* last picture of the rise: 3, then set to 7 once risen */
			int16_t frame_count;    /* frames on the current picture of the rise, a new one every 4 */
			uint16_t dust_timer;    /* frames the dust puffs still show, from 20 */
		} metal_wall;
		/* one of the metal wall's four dust puffs */
		struct
		{
			uint16_t frame;    /* picture of the puff, 0 to 7 and over again */
		} metal_wall_dust_puff;
		/* stage 10's water mine */
		struct
		{
			uint8_t sink_step;    /* step of its 8-step spin as it sinks */
			int8_t frame_index;    /* next picture of its explosion, 0 to 22 */
			uint8_t flash_step;    /* step of its 12-step palette flash */
			/* place in its bobbing while afloat, 1024 to a cycle; then frames left of an explosion picture */
			uint16_t timer;
			uint16_t flash_timer;    /* frames to the next palette of its flash, every 5 */
			int16_t water_z;    /* height of the water it floats over */
		} mine;
		/* the water column and spray where a mine hits the water */
		struct
		{
			uint8_t frame_index;    /* next picture of the water column, 0 to 25, then it goes */
			uint16_t frame_timer;    /* frames left on the column's picture, 3 each */
		} mine_splash;
		/* stage 6's opening machine, a giant head that leaps at the players and flies off */
		struct
		{
			uint8_t scene_step_seen;    /* last scene step it was set up for */
			int32_t zoom;    /* the head's size: its scale in the upper 16 bits */
			int32_t distance;    /* how far it has flown away */
			int32_t zoom_speed;    /* added to zoom each frame */
			/* 0, 6: leaping in, 1: coming closer, 2: lunge, 3: shows its mouth, 4: engulfs, 5: holds */
			int8_t phase;
			uint16_t draw_depth;    /* depth it is drawn at: its screen y, or 16 while it leaps up */
		} opening_machine;
		/* the shadow under the machine as it flies away */
		struct
		{
			int16_t offset_x;    /* from the machine across the screen, at full size */
			int16_t offset_y;    /* from the machine down the screen, at full size */
		} opening_machine_shadow;
		/* a one time effect spawned at a player */
		struct
		{
			int16_t depth_offset;    /* added to its screen y for its drawing depth */
		} player_effect;
		/* the object that slows the players in front so the others keep up */
		struct
		{
			uint16_t end_position;    /* scroll position at which it is removed */
		} player_pacer;
		/* the data of a player's own object: its palettes, hurt flash and player */
		struct
		{
			uint16_t sway_turn;    /* turn of the dying sway's angle each frame, 7 or -7 */
			const struct player_palette_list *palette_list;    /* the palettes of this character in this stage */
			uint8_t hurt_flash_on;    /* not 0: the hurt palette is showing */
			uint8_t hurt_flash_period;    /* frames between the changes of the hurt flash, 3; -1: not flashing */
			uint8_t hurt_flash_timer;    /* frames to the next change of the hurt flash */
			struct player *block;    /* the player this object is the character of */
		} player_view;
		/* the propeller machine that chases the players down the river */
		struct
		{
			const struct chase_step_with_limit *path;    /* next step of its chase path */
			int16_t sound_timer;    /* frames to its next rumble, every 60 while on screen */
		} propeller_machine;
		/* stage 4's board on two props, which shakes when touched and falls with the bridge */
		struct
		{
			int16_t shake_strength;    /* strength of the shake: 60 when touched, 2 less a frame */
			uint8_t shake_step;    /* its low bit picks the side of the next shake */
			int16_t shake_dx;    /* x the shake moves it this frame; the props follow it */
			uint16_t draw_depth;    /* depth the board is drawn at, kept while it falls */
		} propped_board;
		/* stage 3's crate of rings that can be pushed and broken */
		struct
		{
			uint8_t break_frame;    /* picture of the crate as it breaks; at the last one it is broken */
			uint8_t stopped;    /* 1: it reached its stop post and can't be pushed any more */
			uint16_t break_toggle;    /* 0 or 1 while it breaks: a new picture every other frame */
			int16_t ring_timer;    /* frames to the next ring it drops while sliding */
		} push_crate;
		/* the unseen object that lays railing segments ahead of the scroll */
		struct
		{
			uint16_t last_spawn_position;    /* scroll position of the last ten segments laid; a new ten each 2048 */
		} railing_spawner;
		/* unused: stage 3's target for the roller to ram, and its parts */
		struct
		{
			int8_t appear_state;    /* -1: appearing, 0: not seen yet, 1: up */
			uint16_t variant;    /* which of the two sprites a part has; with 0 a broken one stays */
			int8_t hit_count;    /* hits taken; 4 destroy it */
			/* next step of its damage: the hits needed and the animation */
			const struct ram_target_damage_step *damage_script;
		} ram_target;
		/* the TOP15 screen's object */
		struct
		{
			uint8_t rows_animate;    /* 1: the rows' portraits play their animation */
			uint8_t rows_remove;    /* 1: the rows remove themselves */
			int16_t hold_timer;    /* frames the screen has been held, up to 300 */
			/* how far the background has drifted, 16.16 */
			WHOLE_AND_HALVES(int32_t drift_x, uint16_t drift_x_fraction, int16_t drift_x_int);
			/* the same up and down */
			WHOLE_AND_HALVES(int32_t drift_y, uint16_t drift_y_fraction, int16_t drift_y_int);
			uint16_t drift_direction;    /* heading of the drift, swinging from 384 to 640 */
			uint8_t drift_turning_back;    /* 1: the heading goes down */
			uint8_t swing_falling;    /* 1: swing goes down */
			uint16_t swing;    /* goes from 0 up to past 768 and back; nothing uses it */
		} ranking_display;
		/* a player's entry of initials for the ranking */
		struct
		{
			struct player *player_block;    /* the player who is entering */
			uint32_t out_of_rank;    /* not 0: the rings don't reach the ranking, only OUT OF RANK! shows */
			uint16_t rank;    /* place reached, 0 the best */
			int16_t rings;    /* rings held at game over, the score of the ranking */
			uint8_t character;    /* 0 Sonic, 1 Ray, 2 Mighty */
			uint8_t stages_reached;    /* stages the player reached, for the ranking record */
			union
			{
				uint32_t initials;    /* the three letters and the byte after them as one word */
				struct
				{
					LOW_HIGH(
					struct
					{
						LOW_HIGH(
						uint8_t first_initial,
						uint8_t second_initial)    /* letter code of the second initial */
					},
					struct
					{
						LOW_HIGH(
						uint8_t third_initial,
						uint8_t initials_end)    /* the byte after the three letters, saved with them */
					})
				};
			};
			uint8_t player_number;    /* which player is entering, 0 to 2; picks the trackball */
			uint8_t button_bit;    /* bit of the player's button in the inputs pressed */
			uint16_t out_of_rank_timer;    /* frames left of the OUT OF RANK! message, from 120 */
			uint16_t time_left;    /* frames left to enter the initials, from 1200; then they are saved */
			/* cursor among the letters and the end mark: place 0 to 3 and fraction, 256 to a place */
			WHOLE_AND_HALVES(uint16_t cursor, uint8_t cursor_fraction, uint8_t cursor_place);
			/* copy of the cursor, kept to tell when it moves to another place */
			WHOLE_AND_HALVES(uint16_t last_cursor, uint8_t last_cursor_low, uint8_t last_cursor_place);
		} ranking_entry;
		/* one row of the TOP15 list */
		struct
		{
			uint8_t animate;    /* 1: its portrait is animating, copied from the display */
			uint16_t row;    /* line of the row, 1 at the top; 23 pixels each */
		} ranking_row;
		/* the TOP15 title */
		struct
		{
			int16_t pause_timer;    /* frames it holds still before rising, from 28 */
			uint16_t spin_angle;    /* direction of the letters' spread, 1024 to a turn */
			/* from the middle letter to the next one, 16.16 */
			WHOLE_AND_HALVES(int32_t spread_x, uint16_t spread_x_fraction, int16_t spread_x_int);
			/* the same up and down */
			WHOLE_AND_HALVES(int32_t spread_y, uint16_t spread_y_fraction, int16_t spread_y_int);
		} ranking_title;
		/* a sinkhole with a rim that opens when the scroll reaches it */
		struct
		{
			uint16_t zoom_step;    /* scale added each frame as it opens, up to 256 */
			uint16_t open_position;    /* scroll position at which it starts to open */
			struct object *edge_zone;    /* the object of its edge, removed when the hole goes */
			uint16_t unscaled_hitbox_size_x;    /* hitbox width at full size, scaled as it opens */
		} rimmed_sinkhole;
		/* the total rings percentage of the stage results */
		struct
		{
			uint8_t started;    /* 1: its sprites are built */
			uint16_t roll_delay;    /* frames to the next random number while the count goes on */
			struct object *tens_digit;    /* sprite of the tens digit */
			uint16_t results_timer;    /* frames the percentage stays before the results end, from 300 */
			uint8_t blink_index;    /* which of the 4 palettes the digits' backing shows */
			uint16_t blink_delay;    /* frames to the next blink palette, every 2 */
			uint16_t percent;    /* the stage's ring percentage to show */
			struct object *background;    /* sprite behind the digits */
			struct object *ones_digit;    /* sprite of the ones digit */
			struct object *hundreds_digit;    /* sprite of the hundreds digit */
		} ring_tally_percent;
		/* one player's panel of the stage results */
		struct
		{
			uint8_t started;    /* 1: the panel is built and counting */
			uint16_t step_delay;    /* frames to the next ring counted, every 2 */
			struct object *bonus_label;    /* sprite of the panel's bonus label */
			struct object *backdrop;    /* sprite of the concentric squares behind the portrait */
			struct object *ring_icon;    /* sprite of the ring icon */
			struct object *units_digit;    /* sprite of the ones digit of the ring count */
			struct object *tens_digit;    /* sprite of the tens digit of the ring count */
			struct object *hundreds_digit;    /* sprite of the hundreds digit of the ring count */
			/* pictures of the portrait with and without the bonus */
			const struct ring_tally_result_faces *result_frames;
			union
			{
				int8_t rings_counted;    /* rings shown so far */
				/* backdrop palette shown, 0 to 6; the first one follows from where the count ended */
				int8_t palette_index;
			};
			uint8_t step;    /* 0: counting, 1: bonus, 2: bonus shown, 3, 4: no bonus, 5: as 1, never set */
			uint16_t palette_delay;    /* frames to the next backdrop palette, every 2 */
			int8_t ring_total;    /* rings to count to */
			uint8_t character;    /* portrait shown: 0 Sonic, 1 Ray, 2 Mighty */
			struct player *player;    /* the player who gets the bonus */
		} ring_tally_player;
		/* stage saw that climbs a slope, chasing the players */
		struct
		{
			const struct chase_step_with_limit *path;    /* next record of its chase path */
			/* its screen plane x with a 16-bit fraction */
			WHOLE_AND_HALVES(int32_t fixed_projected_x, uint16_t projected_x_fraction, int16_t projected_x_whole);
		} rising_saw;
		/* the unseen object that launches rafts down the river */
		struct
		{
			const struct river_raft_entry *entry;    /* next raft of its list */
			uint16_t end_position;    /* scroll position at which it is removed */
			const struct river_raft_entry *list_start;    /* first raft of the list, to start over */
			int32_t last_raft_y;    /* y the last launched raft has drifted to, 16.16 */
			uint32_t last_raft_speed;    /* speed of the last launched raft, 256 times what its y gains a frame */
		} river_raft_spawner;
		/* a wooden raft that drifts down the river and goes over the waterfall */
		struct
		{
			uint8_t state;    /* 0: start, 1: drifting, 2: at the edge, 3: falling, 4: starts like 0 */
		} river_raft;
		/* a flying piece of broken rock or brick */
		struct
		{
			int16_t x_16;    /* screen x in 16ths of a pixel */
			int16_t y_16;    /* screen y in 16ths of a pixel */
			uint16_t speed_x_16;    /* x speed in 16ths of a pixel a frame */
			uint16_t speed_y_16;    /* y speed in 16ths of a pixel a frame */
		} rock_debris;
		/* a breakable rock wall */
		struct
		{
			int8_t break_frame;    /* picture of the wall as it crumbles, 0 whole, up to 13 */
			uint8_t breaking;    /* 1: an attacking player touched it, it is crumbling */
			int16_t frame_count;    /* frames on the current crumbling picture, a new one every 3 */
			uint16_t twinkle_delay;    /* frames without sparkle or glint left after a glint, from 30 */
			uint16_t ring_count;    /* rings it drops as it crumbles; 0: none */
			uint16_t ring_angle;    /* direction they are thrown in */
		} rock_wall;
		/* the hurting zone that trails behind a chaser */
		struct
		{
			int16_t limit;    /* coordinate along the chaser's way; once it gets there the zone goes */
		} roller_back_zone;
		/* a ring laid in a row */
		struct
		{
			uint16_t hover_height;    /* how high it floats above its floor */
		} row_ring;
		/* a row of balls bobbing through the sand, its unseen leader and each ball */
		struct
		{
			int8_t balls_gone;    /* leader: balls that have fallen into a pit */
			uint8_t row_position;    /* ball: its place along the row, 6 per ball; the leader's value is never read */
			int16_t bob_phase;    /* ball: place in its bobbing, 1024 to a cycle; first it counts up to its turn */
		} sand_arch;
		/* a sand block that breaks open and is eaten as its leader gets into it */
		struct
		{
			struct object *face_object;    /* the cut face it opens, told to fall when the block is used up */
		} sand_block;
		/* the unseen leader that eats the sand blocks along its path */
		struct
		{
			const struct chase_step_at_scroll *path;    /* next step of its path */
		} sand_block_leader;
		/* the cut face of a sand block, with sand streaming under it */
		struct
		{
			int16_t depth_offset;    /* taken from its screen y for its drawing depth: 112, then 56 as it falls */
		} sand_face;
		/* a short lived cloud of sand */
		struct
		{
			uint16_t lifetime;    /* frames left of the puff, from 45 */
			int16_t frame_index;    /* picture of the puff, 0 to 2 and over again */
		} sand_puff;
		/* a boulder of sand that gives out rings and crumbles when touched */
		struct
		{
			int8_t crumble_frame;    /* next crumbling picture, 0 to 13; 0 while whole */
			uint8_t crumbling;    /* 1: it was touched and is crumbling */
			int16_t frame_count;    /* frames since the last picture, a new one every 2 */
		} sand_rock;
		/* the blade of the rising saw */
		struct
		{
			int16_t next_shaft_z;    /* z the last shaft piece was left at; another each 29 it rises */
			uint8_t state;    /* 0: place, 1: slides in, 2: frees its clips, 3: follows the saw, 4: as 0 */
			int16_t sound_timer;    /* frames to the next saw sound, every 60 */
		} saw_blade;
		/* a piece of shaft left under the rising blade */
		struct
		{
			int16_t next_step_z;    /* z of the blade at its last animation step; another each 5 it rises */
			uint8_t state;    /* 0: stepping its animation, 1: still, 2: as 0 */
		} saw_shaft_piece;
		/* a ring thrown or released that can be picked up again for a while */
		struct
		{
			int16_t pickup_delay;    /* frames before it can be taken, from 30 */
			int16_t lifetime;    /* frames it stays before it shrinks away, from 300 */
			uint16_t release_delay;    /* frames it waits unseen before it comes out, 16 more for each ring */
			int32_t bounce_speed;    /* z speed of its bounce, 3 quarters plus 1 of the last on each landing */
		} scattered_ring;
		/* an unseen point that stays at one screen height, the one players drift toward */
		struct
		{
			uint16_t end_position;    /* scroll position at which it is removed */
		} scene_anchor;
		/* an invisible carrier that moves at set speeds */
		struct
		{
			uint16_t end_position;    /* scroll position at which it is removed */
			uint8_t number;    /* 0: the scene's object; 1 to 3: the carrier of that player, counting from 1 */
		} scene_carrier;
		/* the unseen scene object that circles with a growing radius */
		struct
		{
			uint16_t end_position;    /* scroll position at which it is removed */
			uint16_t radius_x4;    /* radius of its circle in quarters, 4 more each frame */
		} scene_object_view;
		/* a static scenery sprite of a stage */
		struct
		{
			int16_t depth_offset;    /* added to its screen y for its drawing depth */
		} scenery_sprite;
		/* unused: a sign at a screen position whose palette cycles */
		struct
		{
			const struct sprite_palette_cycle *palette_list;    /* the cycle of palettes it goes through */
			uint8_t palette_index;    /* place in the palette cycle */
			uint8_t palette_delay;    /* frames each palette shows, 4 */
			uint8_t palette_timer;    /* frames left of the current palette */
		} screen_sign;
		/* an object's shadow */
		struct
		{
			int8_t flicker_timer;    /* frames to the next hidden frame of a flickering shadow */
		} shadow;
		/* a block that shakes through three pictures */
		struct
		{
			int8_t frame_index;    /* picture of the shake, 0 to 2 */
			uint16_t frame_timer;    /* frames left of the current picture, 3 each */
		} shaking_block;
		/* a sign shown for a set time */
		struct
		{
			uint16_t frames_left;    /* frames before the sign is removed */
		} sign;
		/* the swirl of sand where a player starts to sink */
		struct
		{
			int16_t depth_offset;    /* added to its screen y for its drawing depth */
		} sink_swirl;
		/* a sinkhole that opens when the scroll reaches it */
		struct
		{
			uint16_t zoom_step;    /* scale added each frame as it opens, up to 256 */
			uint16_t open_position;    /* scroll position at which it starts to open */
			int8_t unscaled_offset_x;    /* sprite x offset at full size, scaled as it opens */
			int8_t unscaled_offset_y;    /* sprite y offset at full size, scaled as it opens */
			uint16_t unscaled_hitbox_size_x;    /* hitbox width at full size, scaled as it opens */
		} sinkhole;
		/* the door that slides open once the players are done */
		struct
		{
			uint16_t open_delay;    /* frames it waits, once they are all ready, before opening */
		} sliding_door;
		/* a mound of snow that bursts into pieces at a touch */
		struct
		{
			int8_t burst_frame;    /* next picture of the burst, 0 to 14 */
			uint8_t bursting;    /* 1: it was touched and is bursting */
			int16_t frame_count;    /* frames on the current picture of the burst, a new one every 2 */
			int16_t third_piece_count;    /* frames on the third piece's picture, a new one every 3 */
			uint16_t third_piece_frame;    /* picture of the third piece, from 4 */
		} snow_mound;
		/* spears that rise from the floor, stay up and fall back */
		struct
		{
			uint16_t phase_timer;    /* frames left of the wait, the rise or the stay */
			int32_t spear_z;    /* the spears' height, kept apart from z which is the floor's while drawing */
		} spear_trap;
		/* the spike gate: its pillars, and its beam that rises and drops */
		struct
		{
			int8_t bounce_count;    /* the beam's bounces since it dropped, at most 3 */
			uint16_t pause_timer;    /* frames the beam holds still, at the top or on the ground */
			uint16_t break_scroll_position;    /* past this scroll position it breaks up by itself */
		} spike_gate;
		/* a spiked panel that swings through 9 steps */
		struct
		{
			int8_t frame_index;    /* picture of the panel at its step; 5 and up has the wider box */
			int8_t step;    /* step of its cycle, 0 to 8 */
			int16_t step_timer;    /* frames left of the step */
			uint16_t trigger_delay;    /* frames before it starts to move, from 30 */
			uint16_t start_step_time;    /* frames step 0 lasts when the cycle comes round, from the object list */
		} spike_panel;
		/* a spiked disc of the flame machine, held by an arm, then rolling */
		struct
		{
			uint8_t spin_frame;    /* picture of its spin, 0 to 3 */
			uint8_t arm_frame;    /* picture of the arm that holds it, which places the disc */
			uint16_t spin_started;    /* 0 on its first frame, 1 from then on: it spins */
			uint8_t arm_index;    /* which arm handed it out, 0 or 1 */
		} spiked_disc;
		/* stage 5's spiked press that creeps toward the caged character */
		struct
		{
			int16_t sound_timer;    /* frames to its next crumbling sound, every 60 */
			int16_t frame_count;    /* frames of play since it appeared; 200 sets it moving */
			int16_t stopped_frames;    /* frames it has been at the end of its way; the player code acts at 600 */
			uint8_t holding_back;    /* not 0: it waits for the players */
			uint8_t hold_timer;    /* frames left of the wait, from 255 */
		} spiked_press;
		/* stage 3's spiked roller, the leader and its four other parts */
		struct
		{
			uint16_t event_number;    /* next event of its way */
			uint16_t roller_kind;    /* which roller it is: its parts, path, events and back zone */
			uint8_t state;    /* what it is doing (enum roller_state, objects/stage_03.c) */
			struct object *leader;    /* the first part, which the other four follow */
			const struct spiked_roller_chase_step *path;    /* next step of its chase */
			uint16_t path_direction;    /* way it rolls: 0 y down, 1 x up, 2 y up, 3 x down, 4 y up leading left */
			uint8_t rumble_timer;    /* frames to the next rumble */
			uint8_t rumble_off_screen;    /* not 0: the rumble starts over when it is back on screen and moving */
			uint8_t substate;    /* step of the ram: 0 charge, 1 pause, 2 back off, 3 spin and wait, 4 charge */
			uint8_t pause_timer;    /* frames of the current pause of the ram, to 60 */
			uint8_t removed;    /* not 0: the part is deleted */
		} spiked_roller;
		/* stage 0's geyser that rises with the platform */
		struct
		{
			uint16_t segments_left;    /* column segments still to add, from 8 */
			int16_t rise_to_segment;    /* rise left before the next column segment, in z units */
			uint16_t step_frames;    /* frames left of the current rise speed */
			const struct geyser_rise_step *speed_step;    /* next entry of its table of rise speeds */
		} stage_05_geyser;
		/* a stone block of the floor that falls in stage 3's finale */
		struct
		{
			uint16_t fall_mark;    /* which of the two fall signals of the stage it waits for, 0 or 1 */
			int16_t kind;    /* which block it is; kinds 0 to 3 lose their sprite offsets as they fall */
			uint16_t depth_offset;    /* taken from its screen y for its drawing depth */
		} stage_03_floor_block;
		/* the stage clear banner that appears step by step */
		struct
		{
			uint16_t sparkle_offset;    /* offset of the next sparkle, 16 further at each step */
		} stage_clear_banner;
		/* a triangle shaped scenery piece with a three picture animation */
		struct
		{
			int8_t frame_index;    /* picture of its animation, 0 to 2 */
			uint16_t frame_timer;    /* frames left of the current picture, 3 each */
		} static_triangle;
		/* a stone block of scenery */
		struct
		{
			int16_t depth_offset;    /* added to its screen y for its drawing depth */
		} stone_block;
		/* the effect shown while a player is stuck */
		struct
		{
			uint16_t draw_depth;    /* depth it is drawn at, set when it starts */
		} stuck_effect;
		/* the title's object that spawns others from a timed list */
		struct
		{
			uint8_t list_index;    /* next entry of the list */
		} timed_spawner;
		/* the title's strip of land and its waving sky */
		struct
		{
			int32_t x;    /* 16.16: where the land is, or how far the far layer has scrolled */
		} title_scroll;
		/* a puff on the title screen */
		struct
		{
			uint8_t frame_index;    /* picture of the puff */
		} title;
		/* stage 10's tornado, which chases the players */
		struct
		{
			uint8_t sound_timer;    /* frames to the next wind sound, every 40 */
			uint8_t off_screen;    /* not 0: off screen, the wind sound starts over when it is back */
			const struct tornado_path_step *path;    /* next step of its path */
			uint16_t rotation_angle;    /* turn of its columns, 1024 to a circle, 4 less each frame */
			struct object *columns[5];    /* its five columns, told to go with it */
		} tornado;
		/* one column of the tornado */
		struct
		{
			uint16_t radius_step;    /* added to the radius each frame; a new random one at each limit */
			int16_t radius;    /* distance from the tornado's centre, swinging from 4096 to 26624 */
			int16_t angle_offset;    /* its place round the tornado, 204 apart */
		} tornado_column;
		/* the trap that shuts a player in */
		struct
		{
			struct player *player_block;    /* the player caught in it */
		} trap;
		/* one half of the gate the treadmill lifts */
		struct
		{
			uint8_t move_sound_timer;    /* frames to the next gate moving sound, every 60 */
			uint8_t clank_timer;    /* frames to the next clank, every 20 */
			uint32_t reached_top;    /* 1: the clank at the top has sounded */
		} treadmill_gate;
		/* the treadmill that players run on to lift the gate */
		struct
		{
			uint8_t belt_phase;    /* turn of the belt, 0 to 127; 16 to a picture */
			uint16_t lift_threshold;    /* pixels a frame of the players' summed speed that lift nothing */
		} treadmill;
		/* a sea turtle that surfaces when touched and drops rings */
		struct
		{
			uint8_t stroke_step;    /* step of its stroke cycle, 0 to 15 */
			uint16_t stroke_timer;    /* frames to the next step of the stroke; 60 in the glide */
		} turtle;
		/* the bar at the tip of a swinging vine, which players hold */
		struct
		{
			struct object *vine;    /* the vine it hangs from */
			uint8_t holding;    /* copy of the vine's holding: 0 lets the players go */

		} vine_bar;
		/* a swinging vine */
		struct
		{
			/* x of the vine's top, 16.16; x itself walks down to the tip */
			WHOLE_AND_HALVES(int32_t base_x, uint16_t base_x_low, int16_t base_x_int);
			uint16_t segments_left;    /* segments still to place while laying them out */
			int16_t segments;    /* number of segments of the vine */
			int32_t curl;    /* angle each segment bends past the one above, 16.16 */
			/* place in the swing, 16.16, 1024 to a cycle */
			WHOLE_AND_HALVES(int32_t phase, uint16_t phase_low, int16_t phase_int);
			/* angle of the segment being placed, 16.16 */
			WHOLE_AND_HALVES(uint32_t segment_angle, uint16_t segment_angle_low, int16_t segment_angle_int);
			uint8_t holding;    /* 1: players on the bar keep holding it */
			int16_t depth_offset;    /* added to the drawing depth of its segments, 8 per segment */
		} vine;
		/* unused: the data of a wall placing tool */
		struct
		{
			uint8_t depth_from_next;    /* not 0: the tool labels the wall as far, else as near */
		} wall_editor;
		/* a pad of the padded wall, which bounces when touched */
		struct
		{
			uint8_t frame_step;    /* step of its bounce, 0 to 10; 0 at rest */
			uint16_t frame_timer;    /* frames left of the current step */
		} wall_pad;
		/* a wall of the course: its boxes and its strip of sprites */
		struct
		{
			uint16_t part_count;    /* number of parts in the strip */
			uint8_t depth_from_next;    /* 1: each part sorts just behind the next one's line */
			union
			{
				int32_t seen_flags;    /* which of its two ends have been on screen and have left */
				struct
				{
					LOW_HIGH(
					struct
					{
						LOW_HIGH(
						uint8_t edge_flags,
							uint8_t seen_flags_low_high)    /* second byte of seen_flags; nothing uses it */
					},
						uint16_t seen_flags_high)    /* upper half of seen_flags; nothing uses it */
				};
			};
			int16_t far_corner_x;    /* screen x of its far end, from its own */
			int16_t far_corner_y;    /* screen y of its far end, from its own */
			uint8_t invisible;    /* not 0: it collides but draws nothing */
			bool no_second_sprite;    /* each part is a single sprite */
			uint16_t end_position;    /* scroll position at which it goes; 0: once both ends leave the screen */
		} built_wall;
		/* the waterfall that chases the players up the river */
		struct
		{
			const struct chase_step_at_scroll *path;    /* next step of its path */
			int16_t sound_timer;    /* frames to its next roar, every 60 */
		} waterfall;
		/* a small whirlwind sent after the farthest player */
		struct
		{
			int8_t frame_index;    /* picture of its spin, 0 to 3, then of its vanishing, 0 to 7 */
			uint16_t spin_angle;    /* angle of the circle it makes as it goes, 1024 to a turn */
			int16_t timer;    /* frames left, from 240; vanishing, it counts 0 and 1 */
			uint16_t spin_step;    /* what spin_angle turns each frame */
		} whirlwind;
		/* a white puff that animates now and then */
		struct
		{
			uint8_t frame_index;    /* picture of the puff, 0 to 9 */
			uint16_t frame_timer;    /* frames left of the picture, 4 each; the last of the ten holds 91 */
		} white_puff;
	};
};

/* a clip window of the sprite list, as an object the lists take */
struct join_chooser_block
{
	struct object chooser;    /* the character chooser itself */
	struct object pieces;    /* the piece that shows the character's name */
};
/* the objects of one player's initials entry */
struct ranking_entry_block
{
	struct object entry;    /* the entry itself, which holds its data */
	struct object pieces[4];    /* the three letters and the end mark */
};

/* one player's own state besides its object: movement, the state it is in, health, camera help */
struct player
{
	uint8_t facing;    /* which of 16 directions the sprite faces; picks the animation */
	uint8_t substate;    /* step inside the current state, back to 0 on most state changes */
	int16_t state_timer;    /* frames or ticks the current state counts down or up, its meaning set by the state */
	uint8_t control_lock;    /* frames the trackball and the jump button are ignored, counted down in normal play */
	int8_t jump_delay;    /* frames before the jump button is read again; 2 also stops a spring floor's hop */
	uint8_t standing_started;    /* set on the frame the standing animation starts, so its first frame lasts longer */
	uint8_t is_joining;    /* set from the credit until the join sequence is over */
	int16_t trackball_x;    /* this frame's trackball movement along x, in 8.8 */
	int16_t trackball_y;    /* this frame's trackball movement along y, in 8.8 */
	int16_t invulnerable_timer;    /* frames hazards don't hurt it, counted down to -1; also makes it blink */
	uint16_t heading;    /* angle it moves toward, 0 to 1023, turning toward target_heading */
	struct object *object;    /* the player's object in the object list */
	struct object *last_hazard;    /* the object that last hurt it; a hit from another one restarts the hurt state */
	/* height added to z while it hops in place in a scene */
	WHOLE_AND_HALVES(int32_t scene_hop_z, uint16_t scene_hop_z_fraction, int16_t scene_hop_z_int);
	/* trackball movement back toward the floor while teetering or slipping; enough of it recovers */
	int16_t ledge_pullback;
	int16_t ledge_side;    /* side of the floor block it went off, 0 to 3; 4: still inside; -1: not used */
	int32_t slip_distance;    /* distance slid off a ledge so far; the slide ends past a limit set by the floor */
	uint16_t target_heading;    /* angle asked for by the trackball or the scripted path; heading follows it */
	int16_t climb_remaining;    /* height left to the top of the wall being climbed, or the x that ends that climb */
	/* it reached the wall at or above its top: it climbs down, or falls if it came jumping */
	uint8_t climb_from_top;
	uint8_t hit_stop;    /* frames it stays still after a jump kills an enemy */
	/* movement added up while climbing; each full step moves it one step on the wall */
	WHOLE_AND_HALVES(int32_t step_accumulator, uint16_t step_accumulator_fraction, int16_t step_accumulator_int);
	/* x on screen when the game places the sprite itself: climbing, dying, scenes, riding */
	WHOLE_AND_HALVES(int32_t screen_x, uint16_t screen_x_fraction, int16_t screen_x_int);
	int8_t in_game;    /* 1 while it has a game going, 0 when out */
	int32_t skid_slowdown;    /* taken from ground_speed every frame while skidding */
	int32_t skid_speed_slowdown;    /* taken from the object's speed every frame while skidding, until it stops */
	uint8_t free_turn_timer;    /* frames it turns at once to target_heading, without skidding */
	int8_t skid_dust_timer;    /* frames to the next dust puff while skidding */
	uint8_t bounce_direction;    /* which of 4 ways it bounced, picks the bounce animation */
	int32_t bounce_speed_z;    /* height speed the bounce animation is paced by: a frame each time speed_z passes it */
	int32_t bounce_step;    /* added to bounce_speed_z for the next animation frame */
	uint8_t previous_state;    /* state to go back to after a forced one (stage events, ledges, scenes) */
	uint8_t ignore_screen_edges;    /* the screen edges don't push it back; only ever cleared */
	uint8_t drift_turned_back;    /* while pulled and carried by the scroll: it got far enough and now drifts back */
	uint8_t drift_done;    /* its carried drift is over; the game mode counts the players still drifting */
	const struct player_path_step *path_pointer;    /* current step of the scripted path it is following */
	/* 16.16 speed along heading after the slopes, split into speed_x and speed_y */
	WHOLE_AND_HALVES(int32_t ground_speed, uint16_t ground_speed_fraction, uint16_t ground_speed_int);
	int16_t walk_cycle;    /* walking distance added up; every 512 the walk animation steps and it moves */
	int32_t walk_pending_x;    /* x movement saved up at low speed until the next walk animation step */
	int32_t walk_pending_y;    /* y movement saved up at low speed until the next walk animation step */
	int8_t attack_power;    /* health a jump takes from an enemy: 0 until the jump starts attacking, then 4 */
	/* on some floors counts up to switch between two run animations, each half the cycle */
	uint8_t alternate_run_toggle;
	uint8_t joined_health_setting;    /* health setting when it joined; picks its maximum health */
	int32_t previous_x;    /* x before this frame's movement, put back when blocked */
	int32_t previous_y;    /* y before this frame's movement, put back when blocked */
	/* height before this frame's movement, put back when blocked */
	WHOLE_AND_HALVES(int32_t previous_z, uint16_t previous_z_fraction, int16_t previous_z_int);
	uint16_t screen_edge;    /* which screen edge, 0 to 3, is pushing it back */
	struct object *hud_portrait;    /* the sprite of its portrait on the hud */
	struct object *hud_gauge;    /* the sprite of its health gauge on the hud */
	uint16_t heading_snapped;    /* heading rounded to 16 directions */
	int16_t push_x;    /* push from the floor or quicksand along x, added to the trackball */
	int16_t push_y;    /* push from the floor or quicksand along y, added to the trackball */
	/* smoothed trackball speed: picks standing, walking, running or running fast */
	WHOLE_AND_HALVES(int32_t animation_speed, uint16_t animation_speed_fraction, int16_t animation_speed_int);
	struct object *holder;    /* the object holding it (vine bar and the like) */
	uint8_t grey_screen_request;    /* any player with it set greys the screen; nothing ever sets it */
	int8_t pushed_out;    /* set while it is stuck in a solid object and being pushed out: no jumping */
	int8_t push_out_delay;    /* frames of pressing against the same solid object before it is pushed out */
	int32_t push_out_x;    /* speed along x that pushes it out of the object, toward the middle of the screen */
	int32_t push_out_y;    /* speed along y that pushes it out of the object, toward the middle of the screen */
	uint16_t fall_draw_depth;    /* draw depth it keeps while falling into a pit */
	uint16_t jump_first_frame;    /* sprite frame the jump starts on; it rises once the animation leaves it */
	uint16_t path_speed;    /* speed of the current step of the scripted path; 0: it waits path_wait frames */
	uint8_t path;    /* scripted path it is following, 0: the trackball controls it */
	uint8_t mishap_flag;    /* set when it is hurt, falls, joins and the like, until the game takes note */
	uint16_t facing_angle;    /* angle the sprite faces, 0 to 1023, from the trackball */
	uint8_t scene_step_seen;    /* last scene step it handled, so each step is set up once */
	uint8_t path_request;    /* scripted path asked for, taken up as path; 0: none */
	/* grows in the stage scenes to zoom its sprite */
	WHOLE_AND_HALVES(int32_t scene_zoom, uint16_t scene_zoom_fraction, uint16_t scene_zoom_int);
	int8_t hud_blink_timer;    /* frames to the next blink of its hud message */
	uint8_t hud_blink_on;    /* flips each blink: the hud message is drawn or erased */
	int16_t path_wait;    /* frames left to wait at a path step with no speed */
	uint8_t entry_status;    /* playing, dropping in from above or waiting for the stage */
	int8_t hurt_contact_delay;    /* frames a hurt player ignores new contacts and can't take rings */
	uint16_t speed_scale;    /* sixteenths of the target speed it gets, to hold it back; 0: no scaling */
	struct object *last_damaged;    /* the enemy its jump last hit, so it isn't hit twice in a row */
	int16_t floor_8_struggle;    /* trackball shaking added up while caught in the floor type 8 scene; 1024 gets out */
	/* trackball shaking added up toward breaking free */
	WHOLE_AND_HALVES(int32_t escape_progress, uint16_t escape_progress_fraction, int16_t escape_progress_int);
	uint16_t draw_depth;    /* depth its sprite is sorted by when drawn */
	/* sideways movement added up on a wall; each full step moves it one step along */
	WHOLE_AND_HALVES(int32_t side_step_accumulator, uint16_t side_step_accumulator_fraction, int16_t side_step_accumulator_int);
	int32_t saved_screen_x;    /* screen_x before the last step on a wall, put back when blocked */
	int32_t saved_screen_y;    /* screen y before the last step on a wall, put back when blocked */
	uint16_t saved_climb_remaining;    /* climb_remaining before the last step on a wall */
	uint8_t goal_step;    /* step of the stage exit: path not started, walking it, done */
	uint8_t zone_sign_spawned;    /* set once the zone sign has been spawned */
	uint16_t own_view_y;    /* view y used instead of the game's late in a stage with a view per player; never set */
	struct object *last_wall;    /* the wall that last pushed it back */
	int8_t wall_timer;    /* frames left of being pushed back by the same wall */
	uint8_t drift_anim_step;    /* how it is drawn while drifting: the step of its turn */
	int8_t continue_frames;    /* frames left of the current continue second, the button cuts it short */
	int8_t continue_seconds;    /* seconds left to continue, 9 down to 0, then the game is over */
	int16_t pull_angle;    /* direction of the object pulling it; low enough and it is thrown */
	uint8_t sequence_step;    /* step of the long scripted states, which don't use substate */
	int8_t ledge_direction;    /* side from the floor block's slope, 0 to 3, used when ledge_side is 4 */
	uint16_t struggle_speed;    /* trackball speed in quicksand, which slows the sinking */
	int16_t sink_depth;    /* how deep it sank in quicksand, in 1/256 pixels; too deep costs 8 health */
	/* bits: cut off at the floor, no teetering, caught, no shadow, just joined, voice, ring, over an edge */
	uint32_t flags;
	uint16_t swirl_turn_rate;    /* divides the turn toward what it circles: the bigger, the slower */
	uint8_t enter_on_respawn;    /* set after a stage start: on respawn it walks in along the stage's entry path */
	uint16_t object_climb_steps;    /* steps climbed on an object, from 1; used for its draw depth */
	/* which hand leads while climbing an object, 1 or -1; 0 for characters that don't alternate */
	int8_t climb_hand;
	uint8_t entry_step;    /* walking into the stage: start the path, then wait for it to end */
	uint8_t hud_message_shown;    /* the joining closed message is on screen */
	int16_t jump_frames;    /* frames since the jump started; past 80 it ends */
	struct object *hud_ring_effect;    /* the sprite of its ring sparkle on the hud */
	uint8_t scene_path;    /* scripted path it takes when the stage scene reaches its step */
	uint8_t ending_step;    /* step of the last stage's ending sequence */
	struct object *edge_object;    /* the object whose moving edge it is teetering on */
	uint16_t stage_rings_shown;    /* stage_rings last drawn on the hud; that drawing is unused */
	uint8_t fast_climb;    /* high up on one kind of wall: steps need 4 times the movement */
	uint8_t sequence_bounced;    /* it landed and bounced in the floor type 8 scene; the game mode checks it */
	/* floor height at the foot of the wall it climbs */
	WHOLE_AND_HALVES(int32_t climb_base_z, uint16_t climb_base_z_fraction, int16_t climb_base_z_int);
	uint8_t ending_done;    /* the ending sequence is over and doesn't start again */
	uint8_t game_over_done;    /* set by the ranking when the player's game over is finished */
	uint8_t stages_reached;    /* stage it has reached, 1 when joining; kept in the ranking */
	struct object *ridden_object;    /* the object it is riding, or none */
	uint16_t rings;    /* rings taken in the whole game; shown on the hud and ranked */
	uint16_t stage_rings;    /* rings taken in this stage, for the stage result */
	uint8_t splash_zone;    /* it is climbing within the height that splashes */
	uint8_t was_in_splash_zone;    /* splash_zone on the previous frame */
	/* it has walked its path in front of the sliding door, which waits for every player */
	uint8_t stage_b_path_done;
	int8_t rings_to_health;    /* rings since the last point of health */
	uint32_t join_time;    /* frame count when it joined, to know its play time */
	uint16_t last_scroll;    /* stage scroll seen last frame */
	int16_t stall_frames;    /* frames without the stage scrolling; at 7200 (2 minutes) it dies */
	uint8_t state;    /* what it is doing: standing, running, jumping, hurt and so on */
	handler_function handler;    /* what it runs each frame */
	handler_function next_handler;    /* handler kept to switch to later */
	/* the hud sprites' own memory: health gauge, portrait and ring sparkle */
	struct object hud_gauge_record, hud_portrait_record, hud_ring_effect_record;
	struct object clips[2];    /* its two full-screen clip entries, moved to cut its sprite */
};
