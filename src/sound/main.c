/**
 *    Name:        main.c
 *    Description: the sound program's start, its tick and its main loop; the voices' and MIDI parts' start values
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    28-12-2026
 *    Author:      Sebastian Toyos
 *
 *    SegaSonic The Hedgehog (arcade, Sega System 32): its sound program in C.
 */
#include "sound.h"

static struct sound program_state;
struct sound *sound = &program_state;

/* The sound program's start: everything it keeps cleared, the game's requests too, its tick connected
   (sound_tick_connect), then sound_init. */
void sound_reset(void)
{
	*sound = (struct sound){0};
	sound_requests_clear();
	sound_tick_connect();
	sound_init();
}

/* The sound layer's tick: taken, and the sequence players stepped (sequence_tick). */
void sound_irq(void)
{
	sound_tick_taken();
	sequence_tick();
}

/* One pass of the sound program's main loop: returns at once while the game holds it; the layer's
   turn to feed the sounding samples (sampled_stream), a voice whose sample ended freed (stop_pcm_voice);
   step_fm_vibrato on vibrato_voice when its vibrato_depth is set, vibrato_voice moving on to the next of
   the 12 FM voices; poll_sound_command, handle_midi_message. */
void sound_main_loop(void)
{
	int ended_voice = 0;

	if (sound_held())
		return;
	ended_voice = sampled_stream();
	if (ended_voice >= 0)
		stop_pcm_voice(&sound->voices[ended_voice]);
	if (sound->vibrato_voice->vibrato_depth != 0u)
		step_fm_vibrato(sound->vibrato_voice);
	sound->vibrato_voice++;
	if (sound->vibrato_voice == VOICES_END)
		sound->vibrato_voice = FM_VOICES_START;
	poll_sound_command();
	handle_midi_message();
}

/* Sets up the sound program: the sound layer opened and silenced, the MIDI queue (midi_queue_read at its last
   place, midi_queue_write 0, midi_status a note off), tick_countdown 1, music_volume full, the voice cursors at their
   first voices, number_voices, sampled_reset and init_midi_parts; then the layer's tick started. */
void sound_init(void)
{
	sound_layer_open();
	sound_layer_silence();
	sound->midi_queue_write = 0u;
	sound->midi_queue_read = sizeof sound->midi_queue - 1u;
	sound->tick_countdown = 1u;
	sound->next_fm_voice = FM_VOICES_START;
	sound->fm_voices_to_end = FM_VOICES;
	sound->music_volume = VOLUME_FULL;
	sound->midi_status = MIDI_NOTE_OFF;
	sound->vibrato_voice = FM_VOICES_START;
	number_voices();
	sampled_reset();
	init_midi_parts();
	sound_tick_start();
}

/* Numbers the 20 voices: 0-7 the sampled ones, 8-19 the synthesizer's (the 8 sample voices, then the 12
   FM voices after them). */
void number_voices(void)
{
	uint32_t i = 0;

	for (i = 0; i < VOICES; i++)
		sound->voices[i].number = i;
}

/* Starts the 13 MIDI parts: the music's 8 as part_templates[1] has them and the effects' 5 as part_templates[0], each at
   its volume (set_effective_volume). */
void init_midi_parts(void)
{
	uint32_t i = 0;

	for (i = 0; i < MIDI_PARTS; i++)
	{
		sound->midi_parts[i] = i < MUSIC_PARTS ? part_templates[1][i] : part_templates[0][i - MUSIC_PARTS];
		set_effective_volume(&sound->midi_parts[i]);
	}
}

/* Two bytes' product (the volume scalings keep its high byte). */
uint16_t multiply_bytes(uint8_t factor, uint8_t value)
{
	return value * factor;
}
