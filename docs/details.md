# SegaSonic The Hedgehog — the details

How the decompilation is verified, how its C reads, the assets and the tools. The overview is in the
[README](../README.md).

## How it is verified

**Scenarios.** `tests/controls/` holds 98 control scripts: every stage walked, the players one by one and together, the
attract mode, the ending, the ranking, every page of the operator's menu, and the states and objects the game's own data
never reaches (`docs/unreachable.txt` says what no script runs, and why). A script presses, rolls and, where a rare
situation has to be made, sets a variable by its name (`3300 set game_mode = 0x8`).

**Against the original.** `s32ref` runs the original program on MAME's V60 and Z80 cores against a model of the board
(`tools/board/`), with MAME's System 32 video. While the C was the board's, every frame of the 98 scripts was compared
with it: the work RAM, the picture and the sound chips' writes. When the state became the host's own structures, each
step of the C ran frame by frame beside the step before, both saying their state by its members' names.

That is how the C of 26 December 2026 (`c01336e`) gave every frame of the 98 scripts as the original. Since then what the
original did by accident is out of the C ([below](#what-differs-from-the-original)). To know that nothing else moved, each
of those accidents was put back on purpose in a copy: 95
of the 98 scripts gave the same picture as before in every frame, and all 98 the same sound, over 1,511,437 frames. The
other three show what the copy does not put back: the lines of the CRT test and what the memory test left on the screen
(`test_mode`, `test_mode_bitmap_and_backup`), and 61 frames of the map's marker (`fast_trackball_08`).

The original still plays the same scripts (by address, in `tools/reference/controls/`), and its picture can be compared
again at any time; the frames that differ are those of that list:

```bash
python tools/check_scenarios.py --original
```

**From now on.** `tests/reference.txt` holds the result of the last of those steps: for each script, a hash of its
frames' state, picture and sound. This plays them all and compares:

```bash
python tools/check_scenarios.py
```

`--save` writes the reference again, only for a change of the game that is meant; with the lists it leaves in
`build/reference/`, a later difference is told by its first frame. `sonic_game_headless --state-send` and
`--state-compare` put two builds in step and say the first member that differs, and `--state-dump FRAME FILE` writes the
whole state of a frame as text.

**A big-endian processor.** The same C runs on PowerPC under `qemu-ppc` (`cmake/powerpc-linux-gnu.cmake`): the state of
the 98 scripts in step with the PC's, and the same picture and sound.

```bash
python tools/check_scenarios.py --bin build/ppc/bin --runner qemu-ppc --no-state
```

The data files are little-endian. The loader reads them by value, member by member (`src/records.c` says what each one
is), and makes the C's own structures, so nothing of the files' layout is left in the game on any processor.

**Other checks.** `tools/check_scope.py src` (names used and not declared), `tools/check_comments.py --src src --board`
(comments that name what the C no longer has), `tools/check_float.py` (floating point in the game's objects: MSVC 14.50
makes a wrong loop with it at `/O2`, so the game's C is built with `/O1`), `-DSONIC_ALIGNMENT_CHECK=ON` and
`-DSONIC_ASAN=ON`.

## What differs from the original

The rules, the numbers and the bugs of the game's logic are the original's, and each bug kept is said where it is. What is
not kept is what came out of the processor and its memory: a value a register or an object's memory still held from
something else, a read past the end of a table. Each has a value of its own now:

- **An object starts empty.** The original clears only some of an object's memory when it takes one, so the rest is what
  the one before left there. What went by it: the boulders of stage 8 (they start held back for 8 frames, as the
  original's do most of the time), the bob of the biting heads, the speed of the rising saws, where the sand streams are
  drawn, the step at which flames and sparks start, the part of a pixel the rings a player drops start at, and how many
  hits an icicle of stage 9 takes, which it never says: an attack always goes through it now, and in the original it
  goes through or is thrown back. In the attract mode, player 1 blinked as if hurt.
- **A place before having one.** Some objects looked at their place on the screen, or gave it to another, before they had
  worked it out: the emitters of embers and of fireballs, the lava flames, the tornado, the propeller machine, the
  sparks of the saws, the parts of the spiked roller, the arrow boards, the icicle on a piece of ice and the geyser at
  the end of stage 5, whose first frame hid the players. They have it from the start. The dust cloud of the ending is not
  drawn until it has a picture.
- **Two values in one place.** A ring's health was the scroll's position; the part of a pixel an object moves was kept in
  its depth.
- **What was drawn last.** The depth of the mines, their splash and the bubbles of stage 10 and of its raft and machine,
  and which reflections hide, came from whatever the frame drew before. They have their own depth.
- **Contacts.** The distance to what is touched was, for a box, the last one measured. The centipede of stage A turned by
  the place in memory of the object before it.
- **The player.** The tumble's effect has no frame before the tumble's first step (the original draws one far below the
  screen). The struggle in a trap has 4 animations; the original can start a fifth, which is what follows them. On a
  climb, a step sideways looks at the row the player is on, without the climb's speed; off a wall there is no lean; and
  there is no floor block before a stage's first. A player in a treadmill's zone who is cut at the floor (quicksand, a
  liquid) is still the one the zone moves; the original goes on with the entry that cuts the picture in the player's place.
- **Reads past a table.** The priority of a player who falls with no ledge behind stays as it is; a rank with no stage has
  the last label's place; the backdrop of the results' panel starts its colours over when 126 or more rings were counted;
  and a note transposed under the first one plays the first one. The original reads what follows each table.
- **Numbers the game never has.** The settings make the cabinet's configuration from 0 to 3: past 4, which only a damaged
  save could bring, the original runs nothing that frame and the C runs the frame. A spiked roller with a way that is none
  of its five, which no record has, stands still in the original and moves here.
- **The map.** A stage without a trail draws none, nor its marker, and nothing blinks for it: the original goes on with
  the first marker's object. For a stage with neither, that leaves the original's map waiting for good, and the C keeps
  that. The wipe and the blinks start from fixed values.
- **The ending.** The palette of Eggman's machine starts at its table's start; the original can start past its end, and
  shows for 6 frames what the program has after it.
- **The operator's menu.** The memory test has no board to test: it lists every chip as good and leaves nothing in the
  video memory, which the original shows at the top of the menu with MONITOR FLIP on REVERSE. The bars and
  lines of the CRT test have their own colour alone: the original mixes in what the last one left, which shows only at 4
  bits a pixel, a mode the game never uses.

Without them, 24 of the 98 scripts have the picture and the sound of before in every frame. Over the 98 together, 78% of
the frames have the same picture and 89% the same sound: a script only presses and rolls, so once something falls
elsewhere, what follows is another game.

Three scripts forced things only the board has, and no longer do, on either side: `coins_credits_and_interrupts` held the
board's interrupts, `results_and_map` wrote over a byte of an address, and `test_mode_bitmap_and_backup` drew the
crosshatch in a window smaller than the screen, where the original clips the lines with what its registers held before.
Two more give the C what the original finds in its memory, or both sides the same start: `stage_exit_entry_tables` shows a
map with no trail, whose marker the original draws with what another object left there, and `rope_bridges` lays more planks
than its bridges say they have, so both bridges are now made long enough.

## Reading the C

The game's C lives in `src/`, in files by subject. It came from the decompiler, was finished by hand, and is kept by
hand:

```
game.h  names.h          the prototypes (file by file); the numbers the code uses, by name
pictures.h               the sprite pictures the code names, by sheet
state_game.h             the game's state: struct game, its variables
state_objects.h          struct object and struct player, with what each kind of object keeps
ram.h  table.c           the structures and tables of the game's data; the variables the program shares, and the
                         functions and data the state and the data name
records.h  records.c     where the assets have each member of those structures, for the loader
system/   main.c         power-on, the frame loop, the attract mode, the controls, the frame's events
          settings.c     the settings and the bookkeeping, with their checksums
          sound.c        the sounds the game asks for
video/    video.c        the layers, the palettes, the scripts that build the layers' maps
          text.c         fonts and text, digits, strings drawn with sprites
          bitmap.c       the bitmap layer
          shapes.c       lines, circles, polygons and fills on the bitmap layer
engine/   objects.c      the object list and pools, spawning from the stage lists, what objects share
          chasers.c      what the chasing machines share: how far ahead they go and how fast
          contacts.c     contacts between objects and players
          geometry.c     between the map and the screen; square roots, angles
          sprites.c      animation and the sprite list
stage/    game_modes.c   the game modes and what a stage frame runs
          camera.c       the stage view, the scroll, the camera, the fades
          layers.c       the animated palettes and the layers
          events.c       the scripted game modes
player/   player.c       the player's update, movement, checks and contacts
          states.c       the states in play
          scene_states.c the states in scenes
          carried_states.c  the states while the stage carries or holds a player
          effects.c      the HUD and the effects around the players
objects/  stage_03.c ... stage_10.c, stages_0b_0f.c   each stage's objects
          intro.c        the opening and the how to play
          eggman.c       Eggman's booth, speeches and scene
          rings.c        rings
          shared.c       the objects several stages use: signs, scenery, walls, the chasers' zones
scenes/   title.c  map.c  character_select.c  ranking.c  ring_tally.c  ending.c
sound/    the sound program (the Z80's), decompiled the same way
arcade/   the cabinet's own: coins and credits, the operator's menu
```

- **State.** The game's variables are the members of `struct game` (`game->stage`), laid out as the compiler likes. An
  object's own variables are a member named after its kind (`current_object->tornado.path`). A number with 16 bits of
  fraction has its halves by name too (`x`, `x_int`), in the host's order.
- **Links are pointers.** Objects, players, records, tables and functions: `current_object->parent`,
  `object->handler = saw_blade_update`. No address of the original is in the C.
- **Data.** Every table is a structure or an array of the C's own (`ram.h`, `sound/sound.h`), with pointers where the
  program had addresses. `table.c` names them; `records.c` and `runtime/src/sound_data.c` say where the assets have each
  member, and the loader makes the structures from that: nothing in the game knows how the ROM had them.
- **The picture.** What the game draws it says to the video layer: `video_text_place(...)`, `video_planes_hide(...)`. A
  place (a cell, a colour, a sprite of a list) is a cursor only the layer reads.
- **The platform.** The frame's wait, the controls, the lamps and what is saved are `runtime/include/game/platform.h`; what
  a port calls is `runtime/include/game/port.h`.
- **Unused code.** What nothing in the program reaches is in the C beside the rest: its comment starts with "Unused:".
- **The original's bugs** are kept, and said where they are.

`tools/noise_report.py` counts what is left of the CPU, the board and the decompiler, against
`tools/noise_baseline.txt`. There is no `goto`, no name made from an address or a register, no function without a
comment, no memory reached by a computed address, no place of the board's memory, no record reached by a number of bytes
and no number changed by halves: of the 2,411 functions it measures, all of the game's and the sound program's but
`src/arcade/`, none has anything it counts. With it run two more, over all of `src/`:

- `tools/check_data.py`: no variable, member, structure or table without a comment, no member of the state that nothing
  reads, no result nobody uses and no parameter nobody reads.
- `tools/check_names.py`: no picture, palette, drawing option, kind, heading, stage, state or flag as a bare number, and no
  function of more than 100 lines. It also counts what still reads as the original's machine code.

What it counts, and why it is there:

| What is left | How many | Why |
|---|---|---|
| Casts that cut a value on purpose | 52 lines | the original keeps 8, 16 or 32 bits there and the game can show it: each says so on its line (`cut:`) |
| Other casts between integer types | 6 | two palette cycles that count as signed bytes, and two totals of the operator's menu, said above them |
| A part of a number read or written alone | 8 | the fraction of a place, set without moving its whole pixels |
| `spawn_arg_1`, `spawn_arg_2` | 24 | the stage lists' two parameters, whose meaning is each object's: its first function gives them a name |
| `current_object` pointed at another object | 1 | the object loop itself |
| Functions with nothing in them | 19 | empty in the original too: nine are the handler of something that does nothing, and nothing calls the other ten |

Speeds, sizes, times and places on the screen are numbers in the C, beside the name of what they set.

## The assets

The ROM set never goes into the repository and no executable holds any of it: the build extracts the assets into
`assets/` and packs them into `build/bin/segasonic.assets` (`tools/make_pack.py`), which the game loads. By hand,
`python extract_assets.py` writes them, and `--check` builds the chips back from them and compares them with the ROM set.

```
sprites/   the 6,138 sprite frames in sheets, a PNG and a JSON each: sonic/, ray/, mighty/ (walking, running, tumble,
           climb...), stage_03/ ... stage_10/, stages_0b_0f/, objects/, effects/, hud/, text/, eggman/, intro/, title/,
           map/, character_select/, ranking/, ring_tally/, ending/
tiles/     the 16,384 16x16 tiles in sheets by theme, in color, a PNG and a JSON each: stage_00/ ... stage_10/,
           stages_0b_0f/, opening/, title/, map/, select_and_ranking/, ending/, shared/ (what several stages or scenes
           use) and unused/ (what nothing shows)
data/      the program's data as text, a file a subject, a section a piece: system/, video/, engine/, objects/, player/,
           stages/ (spawn lists, floor blocks, restart points, palettes, maps), scenes/
sound/     data/: the instruments, tuning and commands, and music/, effects/, voices/, a MIDI file each; samples/: the
           PCM samples, a WAV each
```

Edit them and build again: the game takes them. A piece of data keeps its size; the songs may change length. What says
where each asset is, in positions, numbers and names only: `assets.json`, `data_formats.json`, `sound_formats.json`,
`data_links.txt` (what each link of the data leads to), `sprite_sheets.txt`, `sprite_palettes.json`,
`tile_sheets.txt`, `tile_palettes.json`.

A tile keeps its number in the sheet it is in, the one the tilemaps of `data/` name it by (2000 to 3FFF are the second
bank of the tile ROM). `tile_sheets.txt` says which stretch of numbers makes each sheet; in a sheet each stretch starts
a row, a tile at the column of its number in 32, and the JSON beside it says where every tile is and its palette.

The pack holds what the game comes to, each piece by its name: the original's code is in no file. With no pack, the
game's first run makes it from the player's ROM set (`runtime/src/extract.c`; `tools/make_pack.py --layout` writes the
list it follows).

## Tools

`tools/core/` is [arcade-decomp](https://github.com/cheviman/arcade-decomp), shared with outrunners-decomp: the V60/V70
and Z80 decoders and lifters, the static analysis, the decompiler and the data and asset formats. `tools/game_profile.py`
tells the core about SegaSonic, and the scripts of the same names in `tools/` run the core's.

| Tool | What it does |
|---|---|
| `verify_rom.py` | Checks the ROM set in `rom/` |
| `disassemble.py` | Recursive disassembly from `symbols.txt`, with no traces |
| `coverage.py` | Accounts for every byte of the program ROMs: code, data, or fill |
| `decompile.py` | The C the game's was made from, out of the ROM and `symbols.txt`, into `build/decompiled`: `src/` was finished by hand since, and it never writes there |
| `decompile_sound.py` | The same for the sound program and `sound_symbols.txt`: `src/sound/` too was finished by hand since |
| `*_rules.py`, `video_*.py`, `sound_rewrites.py`, `number_places.py`, `typed_places.py` | The decompiler's rules that are SegaSonic's |
| `recompile.py` | The translation scaffold: the program one instruction at a time, the first step before the decompiler |
| `check_scenarios.py` | The scenarios against the reference |
| `check_comments.py`, `check_data.py`, `check_names.py`, `check_scope.py`, `check_float.py`, `noise_report.py` | The checks and measures of the C |
| `make_treemap.py` | The README's map of the functions |
| `check_structure.py` | Checks that the decompiler's ifs, loops and switches do what the program's jumps do |
| `check_untimed.py`, `check_sound_arithmetic.py`, `compare_sound_events.py`, `sound_samples_report.py` | The sound program's C against the original's timing, arithmetic and events |
| `make_pack.py`, `fm_samples.py`, `palette_census.py`, `sonic_rom.py`, `formats/` | The assets: the pack, the synthesizer's patches as samples, the palettes, the formats |
| `make_walks.py`, `render_state.py`, `make_font.py` | The per-stage scripts; a saved board state's layers as PNG; the first run's letters |
| `reference/`, `board/`, `sound_reference/` | The original's side: MAME's cores and video, ymfm's YM3438, the board's model and the sound chips; never in the game |

## Layout

```
src/                 the decompiled game
runtime/             what the game runs on: the assets' loader, the platform, the video and sound layers and their PC
                     back-ends
ports/sdl2/          the window port (sonic)
ports/headless/      the headless game the scenarios run (sonic_game_headless); state/ says its state by its names
tests/               the scenarios' control scripts and their reference
tools/               the tools; tools/core/ is arcade-decomp (a git submodule)
symbols.txt          every function, table and variable of the original program, with the evidence for each name
sound_symbols.txt    the same for the sound program
```

**Video and sound go through layers, so each port writes its own back-end.** The game says what it draws to
`runtime/include/video/layer.h`, and `runtime/src/video_layer_native.c`, `video_lists.c` and `video_draw.c` keep it and
draw it into a 320 or 416 x 224 picture. The sound program says what each voice plays to `runtime/include/sound/layer.h`,
and `runtime/src/sound_layer.c` and `sampler.c` play it with the PCM samples and with the synthesizer's patches made into
looped samples from the player's ROM set. That mixer comes close to the chips by design: its level is within about 0.5 dB
of theirs, up to 2.4 dB in one band of the highs in the scenarios measured.
