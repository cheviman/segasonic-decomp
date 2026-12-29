/**
 *    Name:        sound.h
 *    Description: the sound program's variables, tables, structures and functions
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    26-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, Sega System 32): its sound program in C.
 */
#ifndef SONIC_SOUND_H
#define SONIC_SOUND_H

#include "sound/layer.h"
#include "sound/requests.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SAMPLED_VOICES     8u      /* the first voices play samples, */
#define FM_VOICES          12u     /* and those after them are the synthesizer's */
#define VOICES             (SAMPLED_VOICES + FM_VOICES)
#define MUSIC_PARTS        8u      /* the first MIDI parts are the music's */
#define MIDI_PARTS         13u
#define MIDI_CHANNELS      16u
#define SEQUENCE_PLAYERS   8u
#define SOUND_GROUPS       4u

#define FM_VOICES_START    (&sound->voices[SAMPLED_VOICES])
#define VOICES_END         (&sound->voices[VOICES])

/* a voice's flags */
#define VOICE_MARKED       0x01u    /* by CC 0x51: nothing reads it */
#define VOICE_HELD         0x02u    /* its note is off, the sustain pedal keeps it */
#define VOICE_DRUM         0x10u
#define VOICE_SOUNDING     0x40u

/* a part's flags */
#define PART_OWN_VOLUME    0x01u    /* music_volume is not for it */
#define PART_ON            0x80u

#define INSTRUMENT_FM      0x02u    /* an instrument's flag: a patch of the synthesizer, and not a sample */

/* a channel's controls: the depth of its vibrato (CC 1), and the sustain pedal down (CC 0x40) */
#define MODULATION_DEPTH   0x07u
#define CHANNEL_PEDAL      0x80u

#define SYNTH_BOTH_SIDES   0xC0u    /* with the depth, what the synthesizer takes: left and right */

/* the sound program's structures */
struct voice
{
	uint8_t flags;    /* VOICE_ bits: sounding, a drum, held by the pedal, marked; 0: free */
	uint8_t number;    /* its place among the voices: 0 to 7 play samples, 8 to 19 are the synthesizer's */
	uint8_t note;    /* code of the note it plays: semitone in the low four bits, octave over them */
	uint8_t midi_channel;    /* MIDI channel of its note, 0 when freed */
	uint8_t level;    /* how loud its note was struck, before the part's volume */
	uint8_t allocation_order;    /* how many sample voices sounded before it: the lowest is taken when all are busy */
	uint8_t vibrato_delay;    /* turns left before the vibrato starts */
	uint8_t vibrato_wait;    /* turns left to the next move of the vibrato */
	uint8_t vibrato_range;    /* bits 0 to 2: high part of the reach; bits 4 to 6: octaves the vibrato may cross into */
	uint8_t vibrato_depth;    /* low part of the vibrato's reach from the note; 0: no vibrato */
	uint8_t vibrato_rise;    /* how much the pitch goes up at each move */
	uint8_t vibrato_fall;    /* how much the pitch goes down at each move */
	uint8_t vibrato_phase;    /* bit 0: going down; bits 4 to 6: the octaves given back to vibrato_range at each turn */
	uint8_t vibrato_rate;    /* what vibrato_wait is loaded with after each move */
	uint16_t vibrato_offset;    /* what the vibrato adds to the note's frequency now */
	uint8_t vibrato_block;    /* octaves the vibrato has moved away from the note's, in steps of 8 */
};

/* one instrument part of the music or the effects: it plays the messages of its channel */
struct midi_part
{
	uint8_t flags;    /* PART_ bits: on, and a volume of its own that music_volume leaves alone */
	uint8_t midi_channel;    /* MIDI channel it listens to */
	uint8_t volume;    /* its volume, 0 to 0xFF */
	uint8_t program;    /* instrument it plays; from 0xF0 on, a drum kit */
	int8_t transpose;    /* semitones added to every note */
	int8_t fm_detune;    /* fine pitch offset of its synthesizer notes, in steps of the frequency table */
	uint8_t effective_volume;    /* volume after music_volume, what scales every note */
};

/* plays one sequence of events, a song or an effect, into the MIDI queue */
struct sequence_player
{
	uint8_t flags;    /* on, next event at once, playlist, reports its end; the low four bits: the sound's priority */
	const uint8_t *position;    /* next event of the sequence */
	uint16_t delta_time;    /* ticks left to the next event */
	uint8_t running_status;    /* last status byte, used again by events that leave it out */
	uint8_t fade_volume;    /* volume of the music, lowered step by step while it fades */
	uint8_t fade_speed;    /* ticks between fade steps, 0: no fade; nothing ever sets it */
	uint8_t fade_wait;    /* ticks left to the next fade step */
	uint8_t fade_channel_volume;    /* volume of player 1's fade, sent to channel 10 */
	const struct playlist_step *playlist;    /* next step of the playlist it plays */
};

/* how one program sounds: a sample or a patch of the synthesizer */
struct instrument
{
	uint8_t flags;    /* INSTRUMENT_FM: it is a synthesizer patch, not a sample */
	uint8_t sample_or_fm_patch;    /* number of its sample, or of its synthesizer patch */
	uint8_t pan;    /* left and right levels of a sample */
	int8_t detune;    /* fine pitch offset of a sample, in steps of the rate table */
};

/* what one note of a drum kit plays */
struct drum_note
{
	uint16_t pitch;    /* rate its sample plays at */
	uint8_t pan;    /* left and right levels */
	uint8_t sample;    /* number of its sample; 0xFF: the note is silent */
};

/* a drum for each note */
struct drum_kit
{
	struct drum_note notes[128];    /* indexed by MIDI note number */
};

/* a vibrato a channel can choose, copied into each of its synthesizer voices */
struct vibrato_preset
{
	uint8_t delay;    /* turns before the vibrato starts */
	uint8_t wait;    /* turns between moves of the vibrato */
	uint8_t range;    /* high part of the reach, and the octaves it may cross into */
	uint8_t depth;    /* low part of the reach from the note */
	uint8_t rise;    /* how much the pitch goes up at each move */
	uint8_t fall;    /* how much the pitch goes down at each move */
	uint8_t phase;    /* which way it starts, and the octaves given back at each turn */
};

/* a playlist's step: a song, or from 0xF0 on a command (playlist_command) and the step it jumps to */
struct playlist_step
{
	uint8_t song;    /* song number; from 0xF0 on, a command */
	const struct playlist_step *jump;    /* step a jump command goes to */
};

/* a sound the game asks for: the events of a sequence, or a playlist of songs */
struct sound_header
{
	uint8_t flags;    /* effect or music, how it picks its player, and its priority */
	const uint8_t *events;    /* its sequence of events, when it is not a playlist */
	const struct playlist_step *playlist;    /* its list of songs, when it is one */
};

/* the sounds of one group the game can ask for */
struct sound_list
{
	uint8_t last_number;    /* highest sound number in the group */
	const struct sound_header *sounds;    /* indexed by the sound number asked for */
};

/* the sound's data: sound_data_attach (runtime/src/sound_data.c) reads the assets into it */
extern const uint8_t *pcm_channel_bits;
extern const uint8_t *note_codes;    /* code of each MIDI note number: semitone and octave */
extern const uint8_t *velocity_levels;    /* level for each velocity of a note on */
extern const uint8_t *pitch_bend_steps;    /* bend steps for each distance of the pitch wheel from its middle */
extern const uint16_t *fm_fnumbers;                    /* 16 steps of bend a semitone, from the lowest */
extern const uint16_t *pcm_rates;                      /* the same, a sample's rates */
/* ready made sets of parts: the effects' and the music's starting values */
extern const struct midi_part *const *part_templates;
extern const struct instrument *instruments;    /* indexed by program number */
extern const struct drum_kit *drum_kits;    /* indexed by program number less 0xF0 */
extern const struct vibrato_preset *vibrato_presets;    /* indexed by the number controller 0x11 asks for; 0: none */
extern const struct sound_list *sound_groups;    /* indexed by the group of the sound asked for */
extern const uint8_t *const *songs;                    /* each one's events */

/* the program's state: its own, no place of the board's */
struct sound
{
	uint8_t midi_queue_read;    /* place of the last byte read from midi_queue */
	uint8_t midi_status;    /* status byte of the message being played */
	uint8_t sample_or_patch;    /* sample or synthesizer patch of the note being started */
	uint8_t note_code;    /* note code of the note being started or stopped */
	uint8_t note_level;    /* level of the note being started, or of the voice being set again */
	int16_t pitch_bend;    /* last pitch bend, in steps of the pitch tables */
	uint8_t note_pan;    /* left and right levels of the sample being started */
	uint8_t fm_pan_modulation;    /* sides and vibrato depth given to the synthesizer voice */
	uint8_t music_volume;    /* volume over the music's parts, 0 to 0xFF */
	uint16_t kit_pitch;    /* rate of the drum being started */
	uint8_t pcm_voices_used;    /* sample voices sounding, what gives the next one its allocation_order */
	uint8_t pcm_note_channel;    /* sample voice taken for the note being started */
	uint8_t pcm_channels_on;    /* bit of each sample voice that sounds */
	uint8_t fm_voices_to_end;    /* notes left until next_fm_voice goes back to the first */
	struct voice *next_fm_voice;    /* where the search for a free synthesizer voice starts */
	int8_t sample_detune;    /* fine pitch offset of the sample being started */
	struct voice *vibrato_voice;    /* synthesizer voice whose vibrato moves on this pass, each in turn */
	uint16_t vibrato_center;    /* frequency of the note the vibrato swings around */
	uint16_t channel_pitch_bends[MIDI_CHANNELS];    /* pitch bend of each MIDI channel */
	/* for each MIDI channel, its vibrato depth and whether the pedal is down */
	uint8_t channel_controls[MIDI_CHANNELS];
	uint8_t channel_vibrato_presets[MIDI_CHANNELS];    /* vibrato preset of each MIDI channel, 0: none */
	uint8_t midi_queue[0x100];    /* MIDI bytes waiting to be played, a ring of 256 */
	struct midi_part midi_parts[MIDI_PARTS];    /* the 8 parts of the music, then the 5 of the effects */
	struct voice voices[VOICES];    /* the 8 sample voices, then the 12 synthesizer voices */
	uint8_t playlist_song_choice_1;    /* picks one of 8 songs for a playlist command; nothing sets it */
	uint8_t playlist_song_choice_2;    /* the same for a second playlist command; nothing sets it */
	uint8_t tick_countdown;    /* counts 4 to 1: effects play on the wrap, the music halfway */
	uint8_t midi_queue_write;    /* place in midi_queue for the next byte */
	uint8_t midi_queue_count;    /* messages waiting in midi_queue; at 64 the players wait */
	struct sequence_player sequence_players[SEQUENCE_PLAYERS];    /* 0: the music; 2 to 7: the effects */
};
extern struct sound *sound;    /* the sound program's state */

/* main.c: the sound program's frame: the reset, the timer interrupt (the players' tick), the main loop and sound_init; the sound layer opened and its tick started; the tracks' and MIDI parts' start values; multiply_bytes */
void sound_reset(void);
void sound_irq(void);
void sound_main_loop(void);
void sound_init(void);
void number_voices(void);
void init_midi_parts(void);
uint16_t multiply_bytes(uint8_t factor, uint8_t value);

/* midi.c: the MIDI messages of the queue for each part on their channel: note on and off, pitch bend, control and program changes, picking a sample voice, retuning, FM modulation */
void handle_midi_message(void);
void skip_midi_data(uint8_t first_byte);
void set_effective_volume(struct midi_part *part);
void play_midi_message(uint8_t first_byte, struct midi_part *part);
void allocate_sample_voice(const struct midi_part *part);
void note_off(struct midi_part *part);
struct voice *find_note_voice(struct voice *first, const struct voice *end);
void retune_voice(const struct midi_part *part, const struct voice *voice);
void update_fm_modulation(const struct voice *voice);
uint8_t read_midi_byte(void);

/* sequences.c: the sequence players stepped at every tick (their events into the MIDI queue, the playlist commands) and the game's sound commands (songs and sequences started on players, volume fades) */
void sequence_tick(void);
uint8_t playlist_command(struct sequence_player *player, const struct playlist_step *command, const struct playlist_step **playlist);
void step_player_if_playing(struct sequence_player *player);
void step_player(struct sequence_player *player);
uint8_t chain_next_event(struct sequence_player *player, uint8_t data_byte);
void poll_sound_command(void);
void start_song(struct sequence_player *player, uint8_t song_number);
void start_sequence(const uint8_t *events, struct sequence_player *player);
struct sequence_player *select_channel_player(const struct sound_header *header);
void clear_player(struct sequence_player *player);
void fade_music_volume(void);
void fade_player_volume(struct sequence_player *player);

/* voices.c: the voices: the sample voices (stopping one) and the synthesizer's FM voices (note off, release with the sustain pedal, volumes, patches, the vibrato) */
uint16_t fm_fnumber(uint8_t semitone, int16_t bend);
uint16_t pcm_pitch_step(uint8_t semitone, int16_t bend);
void stop_pcm_voice(struct voice *voice);
void fm_note_off(void);
void stop_fm_voice(struct voice *voice);
void release_held_fm_voice(struct voice *voice);
uint8_t fm_attenuation(const struct midi_part *part, const struct voice *voice);
void apply_fm_volume(const struct voice *voice, const struct midi_part *part);
void step_fm_vibrato(struct voice *voice);
uint16_t load_fixed_fm_frequency(void);

/* MIDI: a status byte has its top bit set, its command in the high nibble and its channel in the low one */
#define MIDI_STATUS_BIT        0x80u
#define MIDI_COMMAND           0xF0u
#define MIDI_CHANNEL           0x0Fu
#define MIDI_NOTE_OFF          0x80u
#define MIDI_NOTE_ON           0x90u
#define MIDI_CONTROL_CHANGE    0xB0u
#define MIDI_PROGRAM_CHANGE    0xC0u
#define MIDI_CHANNEL_PRESSURE  0xD0u
#define MIDI_PITCH_BEND        0xE0u
#define MIDI_SYSTEM_EXCLUSIVE  0xF0u
#define MIDI_EXCLUSIVE_END     0xF7u

/* the controllers the sound program knows and sends: modulation, volume and sustain do what MIDI says, the rest are its own */
#define CC_MODULATION          0x01u
#define CC_VOLUME              0x07u
#define CC_MUSIC_VOLUME        0x10u
#define CC_VIBRATO_PRESET      0x11u
#define CC_MUSIC_PARTS         0x20u
#define CC_SUSTAIN_PEDAL       0x40u
#define CC_STOP_VOICES         0x50u
#define CC_MARK_NOTE           0x51u
#define CC_ALL_NOTES_OFF       0x7Bu
#define CC_FM_NOTES_OFF        0x80u
#define STOP_FOR_FADE          0x7Eu    /* CC_STOP_VOICES: the sample voices stay but the first */
#define MIDI_DATA              0x7Fu    /* a data byte's bits */
#define VOLUME_FULL            0xFFu
#define DRUM_SILENT            0xFFu    /* a drum note's sample: none */

/* what a note code is: a semitone in its low four bits, an octave over them */
#define NOTE_SEMITONE(note)    ((note) & 0x0Fu)
#define NOTE_OCTAVE            0xF0u
#define FM_BLOCK_OF(note)      (((note) & 0x70u) << 7)    /* the octave as the synthesizer takes it over an F-number */
#define VIBRATO_RANGE_HIGH     0xF0u    /* of a vibrato's range: the octaves it may cross into, and the bit over them */

#define PEDAL_DOWN             0x40u    /* CC_SUSTAIN_PEDAL: from here on the pedal is down */
#define CC_RESET_CONTROLLERS   0x79u

#endif
