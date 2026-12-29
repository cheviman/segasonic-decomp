/*
 *    Name:        pictures.h
 *    Description: the pictures the code names: the first of a row of a sheet of assets/sprites, or the one that many after it
 *    Version:     0.1.0
 *    Created:     28-12-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, 1993): the game in C.
 */
#ifndef SONIC_PICTURES_H
#define SONIC_PICTURES_H

/* sonic/standing */
#define PICTURE_SONIC_STANDING_DOWN                          0x0CF0u

/* sonic/attack_jump */
#define PICTURE_SONIC_ATTACK_JUMP_SPIN_BALL                  0x1120u

/* sonic/stuck */
#define PICTURE_SONIC_STUCK_START                            0x1A40u

/* effects/stuck_impact */
#define PICTURE_EFFECTS_STUCK_IMPACT_HOLE                    0x1AA8u
#define PICTURE_EFFECTS_STUCK_IMPACT_HOLE_1                  0x1AB0u

/* sonic/held */
#define PICTURE_SONIC_HELD_HANGING                           0x1B10u

/* sonic/dying */
#define PICTURE_SONIC_DYING_ANGEL                            0x1B50u

/* sonic/opening_scene */
#define PICTURE_SONIC_OPENING_SCENE_FISTS_ON_HIPS            0x1B58u
#define PICTURE_SONIC_OPENING_SCENE_GLOVES                   0x1B60u

/* mighty/stuck */
#define PICTURE_MIGHTY_STUCK_START                           0x35C8u

/* mighty/held */
#define PICTURE_MIGHTY_HELD_HANGING                          0x3678u

/* mighty/dying */
#define PICTURE_MIGHTY_DYING_ANGEL                           0x36B8u

/* mighty/opening_scene */
#define PICTURE_MIGHTY_OPENING_SCENE_FISTS_ON_HIPS           0x36C0u

/* ray/stuck */
#define PICTURE_RAY_STUCK_START                              0x5180u

/* ray/held */
#define PICTURE_RAY_HELD_HANGING                             0x5230u

/* ray/dying */
#define PICTURE_RAY_DYING_ANGEL                              0x5270u

/* ray/opening_scene */
#define PICTURE_RAY_OPENING_SCENE_FISTS_ON_HIPS              0x5278u

/* title/sonic */
#define PICTURE_TITLE_SONIC_RISE                             0x5300u

/* title/sega_logo */
#define PICTURE_TITLE_SEGA_LOGO_SPIN_IN                      0x53D0u

/* eggman/booth */
#define PICTURE_EGGMAN_BOOTH_BACKDROP                        0x5718u

/* map/eggman */
#define PICTURE_MAP_EGGMAN_IDLE                              0x5760u
#define PICTURE_MAP_EGGMAN_PUFFS                             0x5798u
#define PICTURE_MAP_EGGMAN_TURN_AROUND                       0x57C8u

/* effects/shadow */
#define PICTURE_EFFECTS_SHADOW_OVALS                         0x5D80u
#define PICTURE_EFFECTS_SHADOW_OVALS_1                       0x5D88u
#define PICTURE_EFFECTS_SHADOW_OVALS_2                       0x5D90u

/* stage_10/geyser */
#define PICTURE_STAGE_10_GEYSER_BURST                        0x5DA0u

/* objects/rings */
#define PICTURE_OBJECTS_RINGS_SPIN                           0x5E70u

/* stage_04/flame_machine */
#define PICTURE_STAGE_04_FLAME_MACHINE_CANNON                0x61C8u
#define PICTURE_STAGE_04_FLAME_MACHINE_CANNON_1              0x61D0u
#define PICTURE_STAGE_04_FLAME_MACHINE_HOUSING               0x6258u
#define PICTURE_STAGE_04_FLAME_MACHINE_HOUSING_1             0x6260u
#define PICTURE_STAGE_04_FLAME_MACHINE_BACK_WALL             0x6268u

/* stage_04/spiked_disc */
#define PICTURE_STAGE_04_SPIKED_DISC_SPIN                    0x6278u

/* objects/signs */
#define PICTURE_OBJECTS_SIGNS_SMALL_ARROWS                   0x6388u

/* stage_08/treadmill */
#define PICTURE_STAGE_08_TREADMILL_GATE_CHAIN                0x6460u

/* map/markers */
#define PICTURE_MAP_MARKERS_SONIC_HEAD_MARKER                0x64E0u

/* stage_03/exit_gate */
#define PICTURE_STAGE_03_EXIT_GATE_GATE                      0x6520u

/* map/stage_pictures */
#define PICTURE_MAP_STAGE_PICTURES_BLINK_BLANK               0x6538u
#define PICTURE_MAP_STAGE_PICTURES_FLIP_STATIC               0x65C8u

/* stage_03/end_pillar */
#define PICTURE_STAGE_03_END_PILLAR_PILLAR                   0x6600u

/* stage_03/electric_pole */
#define PICTURE_STAGE_03_ELECTRIC_POLE_RISE                  0x67D8u
#define PICTURE_STAGE_03_ELECTRIC_POLE_SIDE_SPARK            0x6850u

/* stage_03/machine */
#define PICTURE_STAGE_03_MACHINE_WRECKED                     0x68E8u

/* effects/flame_jet */
#define PICTURE_EFFECTS_FLAME_JET_FLICKER                    0x6910u

/* stage_03/push_crate */
#define PICTURE_STAGE_03_PUSH_CRATE_CRATE                    0x6968u

/* stage_04/flame_machine */
#define PICTURE_STAGE_04_FLAME_MACHINE_SHADOWS               0x6970u

/* stage_04/spiked_disc */
#define PICTURE_STAGE_04_SPIKED_DISC_SHADOW                  0x6988u

/* effects/flame_jet */
#define PICTURE_EFFECTS_FLAME_JET_SHADOW                     0x6990u

/* stage_03/fire_vent */
#define PICTURE_STAGE_03_FIRE_VENT_GRILLE                    0x6A48u
#define PICTURE_STAGE_03_FIRE_VENT_GRILLE_1                  0x6A50u

/* stage_03/ram_target */
#define PICTURE_STAGE_03_RAM_TARGET_PANEL_RISE               0x6A58u
#define PICTURE_STAGE_03_RAM_TARGET_MACHINE_TRENCH           0x6A88u

/* stage_04/flame_machine */
#define PICTURE_STAGE_04_FLAME_MACHINE_CAPSULE               0x6B18u
#define PICTURE_STAGE_04_FLAME_MACHINE_CAPSULE_SPARK         0x6B20u

/* stage_03/spike_panel */
#define PICTURE_STAGE_03_SPIKE_PANEL_BASE_PLATE              0x6B58u

/* stage_04/pebble */
#define PICTURE_STAGE_04_PEBBLE                              0x6C60u

/* stage_04/electric_fence */
#define PICTURE_STAGE_04_ELECTRIC_FENCE_ARC                  0x6C88u
#define PICTURE_STAGE_04_ELECTRIC_FENCE_POST                 0x6CA8u

/* stage_04/vine */
#define PICTURE_STAGE_04_VINE_SEGMENT                        0x6E68u
#define PICTURE_STAGE_04_VINE_BAR                            0x6E70u

/* stage_04/propped_board */
#define PICTURE_STAGE_04_PROPPED_BOARD_BOARD                 0x6EA8u

/* stage_04/door_wall */
#define PICTURE_STAGE_04_DOOR_WALL_WALL                      0x6EB0u

/* stage_04/arrow_board */
#define PICTURE_STAGE_04_ARROW_BOARD_BOARD                   0x6EB8u

/* stage_04/propped_board */
#define PICTURE_STAGE_04_PROPPED_BOARD_PROP                  0x6EC0u

/* stage_00/geyser */
#define PICTURE_STAGE_00_GEYSER_TOP                          0x6F38u

/* stage_00/platform */
#define PICTURE_STAGE_00_PLATFORM_STAND                      0x6FF8u

/* stage_05/floor_patch */
#define PICTURE_STAGE_05_FLOOR_PATCH_TILES                   0x7050u

/* stage_05/cage */
#define PICTURE_STAGE_05_CAGE_BAR_BREAK                      0x7058u

/* stage_05/spiked_press */
#define PICTURE_STAGE_05_SPIKED_PRESS_PRESS                  0x7070u

/* intro/opening_machine */
#define PICTURE_INTRO_OPENING_MACHINE_SHADOW                 0x7078u
#define PICTURE_INTRO_OPENING_MACHINE_MOUTH                  0x7198u

/* stage_05/exit_door */
#define PICTURE_STAGE_05_EXIT_DOOR_DOOR_PANEL                0x71A0u

/* intro/how_to_play */
#define PICTURE_INTRO_HOW_TO_PLAY_TRACKBALL_3                0x71C0u
#define PICTURE_INTRO_HOW_TO_PLAY_TRACKBALL_HAND             0x71C8u
#define PICTURE_INTRO_HOW_TO_PLAY_PANEL                      0x71F0u

/* stage_08/treadmill */
#define PICTURE_STAGE_08_TREADMILL_BELT                      0x72B0u
#define PICTURE_STAGE_08_TREADMILL_ROLLER                    0x72F0u
#define PICTURE_STAGE_08_TREADMILL_CHAIN                     0x7310u
#define PICTURE_STAGE_08_TREADMILL_GATE                      0x7340u

/* stage_05/exit_door */
#define PICTURE_STAGE_05_EXIT_DOOR_DOOR_FRAME                0x7348u

/* stage_09/spear_trap */
#define PICTURE_STAGE_09_SPEAR_TRAP_SOCKET                   0x7388u
#define PICTURE_STAGE_09_SPEAR_TRAP_SOCKET_1                 0x7390u
#define PICTURE_STAGE_09_SPEAR_TRAP_RIM_BACK                 0x7398u
#define PICTURE_STAGE_09_SPEAR_TRAP_SPEAR                    0x73A0u
#define PICTURE_STAGE_09_SPEAR_TRAP_RIM_FRONT                0x73A8u

/* stage_03/push_crate */
#define PICTURE_STAGE_03_PUSH_CRATE_STOP_POST                0x73B0u

/* stage_09/handle_rod */
#define PICTURE_STAGE_09_HANDLE_ROD_HANDLE                   0x73B8u

/* stage_09/ice_launcher */
#define PICTURE_STAGE_09_ICE_LAUNCHER_ICE_CUBE               0x7418u
#define PICTURE_STAGE_09_ICE_LAUNCHER_LAUNCH                 0x7420u

/* stage_09/ice_floor */
#define PICTURE_STAGE_09_ICE_FLOOR_CUBE                      0x7490u

/* stage_09/ice_block */
#define PICTURE_STAGE_09_ICE_BLOCK_BLOCK                     0x7498u

/* stage_09/icicle */
#define PICTURE_STAGE_09_ICICLE                              0x74A0u

/* stage_09/handle_rod */
#define PICTURE_STAGE_09_HANDLE_ROD_POSTS                    0x74C8u
#define PICTURE_STAGE_09_HANDLE_ROD_POSTS_1                  0x74D0u
#define PICTURE_STAGE_09_HANDLE_ROD_POSTS_2                  0x74D8u

/* stage_0a/quicksand */
#define PICTURE_STAGE_0A_QUICKSAND_PIT                       0x74E0u

/* stage_0a/rimmed_sinkhole */
#define PICTURE_STAGE_0A_RIMMED_SINKHOLE_OPEN                0x7518u

/* stage_0a/sand_patch */
#define PICTURE_STAGE_0A_SAND_PATCH_PATCH                    0x7530u

/* stage_0a/rimmed_sinkhole */
#define PICTURE_STAGE_0A_RIMMED_SINKHOLE_HOLE                0x7538u

/* stage_0a/shaking_block */
#define PICTURE_STAGE_0A_SHAKING_BLOCK_SHADOW                0x7570u

/* effects/sand_puff */
#define PICTURE_EFFECTS_SAND_PUFF_PUFF                       0x75A8u

/* effects/struggle_hands */
#define PICTURE_EFFECTS_STRUGGLE_HANDS_HANDS                 0x77A0u

/* stage_09/padded_wall */
#define PICTURE_STAGE_09_PADDED_WALL_PAD                     0x77A8u
#define PICTURE_STAGE_09_PADDED_WALL_WALL                    0x77D0u

/* stage_0a/cactus */
#define PICTURE_STAGE_0A_CACTUS_STANDING                     0x77D8u
#define PICTURE_STAGE_0A_CACTUS_LIFTED                       0x77E0u

/* stages_0b_0f/static_triangle */
#define PICTURE_STAGES_0B_0F_STATIC_TRIANGLE_RED_TRIANGLE    0x7828u

/* eggman/sliding_door */
#define PICTURE_EGGMAN_SLIDING_DOOR_DOOR                     0x7830u

/* stages_0b_0f/railing */
#define PICTURE_STAGES_0B_0F_RAILING_CORNER                  0x7838u

/* stage_0a/centipede */
#define PICTURE_STAGE_0A_CENTIPEDE_HEAD                      0x7940u
#define PICTURE_STAGE_0A_CENTIPEDE_SEGMENT                   0x7980u

/* stage_0a/tornado */
#define PICTURE_STAGE_0A_TORNADO_COLUMN                      0x79A8u

/* stage_0a/centipede */
#define PICTURE_STAGE_0A_CENTIPEDE_TAIL                      0x7A08u

/* stage_0a/shaking_block */
#define PICTURE_STAGE_0A_SHAKING_BLOCK_TALL_BLOCK_SIDE       0x7AA0u

/* stage_09/snow_mound */
#define PICTURE_STAGE_09_SNOW_MOUND_MOUND                    0x7B30u

/* stage_0a/sand_rock */
#define PICTURE_STAGE_0A_SAND_ROCK_ROCK                      0x7BA8u

/* stage_08/rock_wall */
#define PICTURE_STAGE_08_ROCK_WALL_WALL                      0x7C18u

/* stages_0b_0f/brick_wall */
#define PICTURE_STAGES_0B_0F_BRICK_WALL_WALL                 0x7D90u

/* stage_10/turtle */
#define PICTURE_STAGE_10_TURTLE_SHELL                        0x7F28u
#define PICTURE_STAGE_10_TURTLE_HEAD                         0x7F70u

/* stages_0b_0f/rising_saw */
#define PICTURE_STAGES_0B_0F_RISING_SAW_BLADE                0x7F98u
#define PICTURE_STAGES_0B_0F_RISING_SAW_SHAFT                0x7FB8u
#define PICTURE_STAGES_0B_0F_RISING_SAW_SHAFT_1              0x7FC0u
#define PICTURE_STAGES_0B_0F_RISING_SAW_SHAFT_6              0x7FE8u

/* stages_0b_0f/grate_steps */
#define PICTURE_STAGES_0B_0F_GRATE_STEPS_CUT                 0x7FF0u
#define PICTURE_STAGES_0B_0F_GRATE_STEPS_CUT_2               0x8000u

/* mighty/object_climb */
#define PICTURE_MIGHTY_OBJECT_CLIMB_HAND                     0x8258u

/* ray/object_climb */
#define PICTURE_RAY_OBJECT_CLIMB_HAND                        0x82C0u
#define PICTURE_RAY_OBJECT_CLIMB_HAND_1                      0x82C8u

/* sonic/object_climb */
#define PICTURE_SONIC_OBJECT_CLIMB_HAND                      0x8300u

/* stage_04/flame_machine_wreck */
#define PICTURE_STAGE_04_FLAME_MACHINE_WRECK_SCORCHED_GROUND 0x8360u
#define PICTURE_STAGE_04_FLAME_MACHINE_WRECK_PIECES          0x8368u
#define PICTURE_STAGE_04_FLAME_MACHINE_WRECK_PIECES_1        0x8370u

/* stages_0b_0f/rising_saw */
#define PICTURE_STAGES_0B_0F_RISING_SAW_SPARKS               0x8378u

/* mighty/stunned */
#define PICTURE_MIGHTY_STUNNED                               0x83D0u

/* sonic/stunned */
#define PICTURE_SONIC_STUNNED                                0x8410u

/* ray/stunned */
#define PICTURE_RAY_STUNNED                                  0x8450u

/* stage_10/mine */
#define PICTURE_STAGE_10_MINE_SPLASH_SPRAY                   0x8570u
#define PICTURE_STAGE_10_MINE_SINK                           0x8610u

/* stage_10/lid_trap */
#define PICTURE_STAGE_10_LID_TRAP_PAD                        0x8840u
#define PICTURE_STAGE_10_LID_TRAP_PAD_1                      0x8848u
#define PICTURE_STAGE_10_LID_TRAP_LID_OPEN                   0x8850u

/* eggman/scene */
#define PICTURE_EGGMAN_SCENE_TALK                            0x88A8u

/* eggman/button_box */
#define PICTURE_EGGMAN_BUTTON_BOX_RISE                       0x8928u

/* hud/game_over_banner */
#define PICTURE_HUD_GAME_OVER_BANNER_GAME_OVER               0x89A0u

/* hud/gauge */
#define PICTURE_HUD_GAUGE_BAR                                0x89E0u

/* stage_10/stone_block */
#define PICTURE_STAGE_10_STONE_BLOCK_BLOCK                   0x8A00u

/* map/stage_pictures */
#define PICTURE_MAP_STAGE_PICTURES_AFTER_STAGE_10            0x8DB8u

/* stage_10/river_raft */
#define PICTURE_STAGE_10_RIVER_RAFT_RAFT                     0x8DF0u

/* stage_03/breakable_panel */
#define PICTURE_STAGE_03_BREAKABLE_PANEL_INTACT              0x9278u
#define PICTURE_STAGE_03_BREAKABLE_PANEL_GLOW                0x9308u

/* ending/credits */
#define PICTURE_ENDING_CREDITS_HEADINGS                      0x97C0u
#define PICTURE_ENDING_CREDITS_HEADINGS_1                    0x97C8u
#define PICTURE_ENDING_CREDITS_HEADINGS_2                    0x97D0u
#define PICTURE_ENDING_CREDITS_HEADINGS_4                    0x97E0u
#define PICTURE_ENDING_CREDITS_HEADINGS_5                    0x97E8u
#define PICTURE_ENDING_CREDITS_HEADINGS_6                    0x97F0u
#define PICTURE_ENDING_CREDITS_TEAM_LOGO_1                   0x9850u

/* ending: each player's run across */
#define PICTURE_ENDING_MIGHTY_RUN_ACROSS_BODY                0xA7B0u
#define PICTURE_ENDING_MIGHTY_RUN_ACROSS_LEGS                0xA7C0u
#define PICTURE_ENDING_RAY_RUN_ACROSS_BODY                   0xA7E0u
#define PICTURE_ENDING_RAY_RUN_ACROSS_LEGS                   0xA7F0u
#define PICTURE_ENDING_SONIC_RUN_ACROSS_BODY                 0xA810u
#define PICTURE_ENDING_SONIC_RUN_ACROSS_LEGS                 0xA820u

/* ending/name_plates */
#define PICTURE_ENDING_NAME_PLATES_STARRING                  0x9800u

/* ending/portraits */
#define PICTURE_ENDING_PORTRAITS_BACKDROP                    0x9880u

/* ending/eggman */
#define PICTURE_ENDING_EGGMAN_EXHAUST_FLAME                  0x9AB0u
#define PICTURE_ENDING_EGGMAN_EXHAUST_FLAME_1                0x9AB8u

/* ending/horizon */
#define PICTURE_ENDING_HORIZON                               0x9AC0u

/* ending/eggman */
#define PICTURE_ENDING_EGGMAN_CRAFT_CLOSE_UP                 0x9AD0u
#define PICTURE_ENDING_EGGMAN_EGGMAN_CLOSE_UP                0x9AD8u
#define PICTURE_ENDING_EGGMAN_TURN                           0x9AE0u
#define PICTURE_ENDING_EGGMAN_TWINKLE_1                      0x9B50u
#define PICTURE_ENDING_EGGMAN_SMOKE_PUFFS_3                  0x9B80u
#define PICTURE_ENDING_EGGMAN_SMOKE_PUFFS_4                  0x9B88u

/* stage_10/rope_bridge */
#define PICTURE_STAGE_10_ROPE_BRIDGE_ROPE                    0x9D18u
#define PICTURE_STAGE_10_ROPE_BRIDGE_SLACK_ROPE              0x9D20u

/* ring_tally/total */
#define PICTURE_RING_TALLY_TOTAL_PERCENT_BOX                 0x9DE0u
#define PICTURE_RING_TALLY_TOTAL_TOTAL_RINGS_LABEL           0x9E38u

/* stage_10/barred_gate */
#define PICTURE_STAGE_10_BARRED_GATE_CLOSE                   0x9F00u

/* intro/player_marker */
#define PICTURE_INTRO_PLAYER_MARKER_TWINKLE                  0xA0C0u

/* stage_0a/sand_arch */
#define PICTURE_STAGE_0A_SAND_ARCH_BALL                      0xA1C0u

/* stages_0b_0f/spike_gate */
#define PICTURE_STAGES_0B_0F_SPIKE_GATE_BEAM                 0xA1E8u
#define PICTURE_STAGES_0B_0F_SPIKE_GATE_BEAM_1               0xA1F0u
#define PICTURE_STAGES_0B_0F_SPIKE_GATE_BEAM_2               0xA1F8u
#define PICTURE_STAGES_0B_0F_SPIKE_GATE_PILLARS              0xA200u
#define PICTURE_STAGES_0B_0F_SPIKE_GATE_PILLARS_1            0xA208u

/* ranking/letters */
#define PICTURE_RANKING_LETTERS_END_KEY                      0xA230u
#define PICTURE_RANKING_LETTERS                              0xA238u
#define PICTURE_RANKING_LETTERS_14                           0xA2A8u
#define PICTURE_RANKING_LETTERS_15                           0xA2B0u
#define PICTURE_RANKING_LETTERS_19                           0xA2D0u
#define PICTURE_RANKING_LETTERS_33                           0xA340u
#define PICTURE_RANKING_LETTERS_37                           0xA360u

/* stage_08/collapsing_bridge_plank */
#define PICTURE_STAGE_08_COLLAPSING_BRIDGE_PLANK_ROLL        0xA788u

/* stage_10/eel */
#define PICTURE_STAGE_10_EEL_SEGMENT                         0xA898u
#define PICTURE_STAGE_10_EEL_HEAD                            0xAA38u

/* eggman/scene */
#define PICTURE_EGGMAN_SCENE_SHADOW                          0xAA50u

/* stage_08/burning_boulder */
#define PICTURE_STAGE_08_BURNING_BOULDER_ROLL                0xAA58u

/* stage_10/eel_den */
#define PICTURE_STAGE_10_EEL_DEN_COLLAPSE                    0xAC70u

/* stage_08/metal_platform */
#define PICTURE_STAGE_08_METAL_PLATFORM_BASE                 0xAFB8u
#define PICTURE_STAGE_08_METAL_PLATFORM_DECK                 0xAFC0u
#define PICTURE_STAGE_08_METAL_PLATFORM_FAR_RAILING          0xAFC8u
#define PICTURE_STAGE_08_METAL_PLATFORM_LIFT_OFF             0xAFD0u
#define PICTURE_STAGE_08_METAL_PLATFORM_LIFT_OFF_1           0xAFD8u
#define PICTURE_STAGE_08_METAL_PLATFORM_LIFT_OFF_3           0xAFE8u

/* stage_08/fire_trench */
#define PICTURE_STAGE_08_FIRE_TRENCH_TRENCH                  0xB200u

/* ray/riding */
#define PICTURE_RAY_RIDING                                   0xB288u

/* sonic/riding */
#define PICTURE_SONIC_RIDING                                 0xB2B8u

/* mighty/riding */
#define PICTURE_MIGHTY_RIDING                                0xB2E8u

/* mighty/trapped */
#define PICTURE_MIGHTY_TRAPPED_ESCAPE                        0xB468u

/* sonic/trapped */
#define PICTURE_SONIC_TRAPPED_ESCAPE                         0xB4E8u

/* effects/trap */
#define PICTURE_EFFECTS_TRAP_FLASH                           0xB4F0u
#define PICTURE_EFFECTS_TRAP_HOLE                            0xB4F8u
#define PICTURE_EFFECTS_TRAP_HOLE_1                          0xB500u

/* ray/trapped */
#define PICTURE_RAY_TRAPPED_ESCAPE                           0xB580u

/* stage_0a/stepped_wall */
#define PICTURE_STAGE_0A_STEPPED_WALL_WALL                   0xB670u

/* title/emblem */
#define PICTURE_TITLE_EMBLEM_HALVES                          0x52E0u
#define PICTURE_TITLE_EMBLEM_HALVES_1                        0x52E8u
#define PICTURE_TITLE_EMBLEM_BANNER_HALVES                   0x52F0u
#define PICTURE_TITLE_EMBLEM_BANNER_HALVES_1                 0x52F8u

/* title/clouds */
#define PICTURE_TITLE_CLOUDS                                 0xB6D8u

/* title/land */
#define PICTURE_TITLE_LAND                                   0xB6D0u

/* character_select/heading */
#define PICTURE_CHARACTER_SELECT_HEADING                     0xB708u

/* character_select/panel */
#define PICTURE_CHARACTER_SELECT_PANEL                       0xB740u

/* title/flying_craft */
#define PICTURE_TITLE_FLYING_CRAFT_CRAFT                     0xBB58u
#define PICTURE_TITLE_FLYING_CRAFT_SMOKE_PUFF                0xBB60u

#endif
