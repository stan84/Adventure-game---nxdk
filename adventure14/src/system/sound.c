/*
 * Copyright (C) 2021-2022 Parallel Realities. All rights reserved.
 */

#ifndef NXDK
#include <SDL2/SDL_mixer.h>
#endif

#include "../common.h"

#include "sound.h"

#ifdef NXDK
/* nxdk nie ma SDL_mixer: maly mikser na SDL Audio + stb_vorbis */
#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"

#define MIX_RATE     48000
#define NUM_CHANNELS 2
#define CHUNK_FRAMES 1024

typedef struct
{
	Uint8 *data;
	Uint32 length;
} Sound;

typedef struct
{
	Sound *sound;
	Uint32 pos;
} Channel;

static Sound             sounds[SND_MAX];
static Channel           channels[NUM_CHANNELS];
static SDL_AudioDeviceID device;
static stb_vorbis       *music;
static SDL_AudioStream  *musicStream;
static unsigned char    *musicData;
static char              vorbisMemory[512 * 1024];
static int               musicPlaying;
static int               musicLoop;

static void mixMusic(Uint8 *out, int len)
{
	short pcm[CHUNK_FRAMES * 2];
	Uint8 buffer[4096];
	int   frames, n, rewound;

	rewound = 0;

	while (len > 0)
	{
		n = SDL_AudioStreamGet(musicStream, buffer, MIN(len, (int)sizeof(buffer)));

		if (n > 0)
		{
			SDL_MixAudioFormat(out, buffer, AUDIO_S16SYS, n, SDL_MIX_MAXVOLUME * 3 / 4);
			out += n;
			len -= n;
			continue;
		}

		frames = stb_vorbis_get_samples_short_interleaved(music, 2, pcm, CHUNK_FRAMES * 2);

		if (frames > 0)
		{
			rewound = 0;
			SDL_AudioStreamPut(musicStream, pcm, frames * 2 * sizeof(short));
		}
		else if (musicLoop && !rewound)
		{
			rewound = 1;
			stb_vorbis_seek_start(music);
		}
		else
		{
			musicPlaying = 0;
			break;
		}
	}
}

static void audioCallback(void *userdata, Uint8 *out, int len)
{
	int      i;
	Uint32   n;
	Channel *c;

	SDL_memset(out, 0, len);

	if (musicPlaying)
	{
		mixMusic(out, len);
	}

	for (i = 0; i < NUM_CHANNELS; i++)
	{
		c = &channels[i];

		if (c->sound != NULL)
		{
			n = MIN((Uint32)len, c->sound->length - c->pos);

			SDL_MixAudioFormat(out, c->sound->data + c->pos, AUDIO_S16SYS, n, SDL_MIX_MAXVOLUME);

			c->pos += n;

			if (c->pos >= c->sound->length)
			{
				c->sound = NULL;
			}
		}
	}
}

/* dekoduje caly efekt i przelicza go na format wyjscia */
static void loadSound(int id, const char *filename)
{
	SDL_AudioCVT cvt;
	short       *pcm;
	int          numChannels, rate, frames, bytes;

	frames = stb_vorbis_decode_filename(filename, &numChannels, &rate, &pcm);

	if (frames <= 0 || SDL_BuildAudioCVT(&cvt, AUDIO_S16SYS, numChannels, rate, AUDIO_S16SYS, 2, MIX_RATE) < 0)
	{
		SDL_Log("Nie mozna wczytac %s", filename);
		return;
	}

	bytes = frames * numChannels * sizeof(short);

	cvt.len = bytes;
	cvt.buf = malloc(bytes * cvt.len_mult);

	if (cvt.buf != NULL)
	{
		memcpy(cvt.buf, pcm, bytes);

		cvt.len_cvt = bytes;

		if (!cvt.needed || SDL_ConvertAudio(&cvt) == 0)
		{
			sounds[id].data = cvt.buf;
			sounds[id].length = cvt.len_cvt & ~3;
		}
	}

	free(pcm);
}

void initSound(void)
{
	SDL_AudioSpec want;

	SDL_zero(want);
	want.freq = MIX_RATE;
	want.format = AUDIO_S16SYS;
	want.channels = 2;
	want.samples = 2048;
	want.callback = audioCallback;

	if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0 || (device = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0)) == 0)
	{
		SDL_Log("Brak dzwieku: %s", SDL_GetError());
		return;
	}

	loadSound(SND_WALK, DATA_PATH("sound", "166506__footstep.ogg"));
	loadSound(SND_DOOR, DATA_PATH("sound", "117415__joedeshon__wooden-door-close.ogg"));
	loadSound(SND_CHEST, DATA_PATH("sound", "391947__chest-open.ogg"));
	loadSound(SND_COIN, DATA_PATH("sound", "368203__kermite607__coin-dropped.ogg"));
	loadSound(SND_ITEM, DATA_PATH("sound", "571629__ugila__item-pickup.ogg"));
	loadSound(SND_SECRET, DATA_PATH("sound", "195486__qubodup__nice-game-find.ogg"));
	loadSound(SND_CHAT, DATA_PATH("sound", "273833__alienxxx__micro-clicks-001.ogg"));
	loadSound(SND_BAT, DATA_PATH("sound", "468442__breviceps__video-game-squeak.ogg"));

	SDL_PauseAudioDevice(device, 0);
}

/* plik trzymany w RAM, zeby callback nie czytal z dysku */
void loadMusic(char *filename)
{
	stb_vorbis_alloc alloc;
	stb_vorbis_info  info;
	FILE            *file;
	long             length;
	int              error;

	if (device == 0 || music != NULL)
	{
		return;
	}

	file = fopen(filename, "rb");

	if (file == NULL)
	{
		SDL_Log("Brak muzyki: %s", filename);
		return;
	}

	fseek(file, 0, SEEK_END);
	length = ftell(file);
	fseek(file, 0, SEEK_SET);

	musicData = malloc(length);

	if (musicData != NULL && fread(musicData, 1, length, file) == (size_t)length)
	{
		alloc.alloc_buffer = vorbisMemory;
		alloc.alloc_buffer_length_in_bytes = sizeof(vorbisMemory);

		music = stb_vorbis_open_memory(musicData, length, &error, &alloc);
	}

	fclose(file);

	if (music != NULL)
	{
		info = stb_vorbis_get_info(music);

		musicStream = SDL_NewAudioStream(AUDIO_S16SYS, 2, info.sample_rate, AUDIO_S16SYS, 2, MIX_RATE);
	}
}

void playMusic(int loop)
{
	if (musicStream != NULL)
	{
		SDL_LockAudioDevice(device);
		musicLoop = loop;
		musicPlaying = 1;
		SDL_UnlockAudioDevice(device);
	}
}

void playSound(int id, int channel)
{
	if (device != 0 && sounds[id].data != NULL && channel >= 0 && channel < NUM_CHANNELS)
	{
		SDL_LockAudioDevice(device);
		channels[channel].sound = &sounds[id];
		channels[channel].pos = 0;
		SDL_UnlockAudioDevice(device);
	}
}
#else
static void loadSounds(void);

static Mix_Chunk *sounds[SND_MAX];
static Mix_Music *music;

void initSound(void)
{
	memset(sounds, 0, sizeof(Mix_Chunk *) * SND_MAX);

	music = NULL;

	loadSounds();
}

void loadMusic(char *filename)
{
	if (music != NULL)
	{
		Mix_HaltMusic();
		Mix_FreeMusic(music);
		music = NULL;
	}

	music = Mix_LoadMUS(filename);
}

void playMusic(int loop)
{
	Mix_PlayMusic(music, (loop) ? -1 : 0);
}

void playSound(int id, int channel)
{
	Mix_PlayChannel(channel, sounds[id], 0);
}

static void loadSounds(void)
{
	sounds[SND_WALK] = Mix_LoadWAV(DATA_PATH("sound", "166506__footstep.ogg"));
	sounds[SND_DOOR] = Mix_LoadWAV(DATA_PATH("sound", "117415__joedeshon__wooden-door-close.ogg"));
	sounds[SND_CHEST] = Mix_LoadWAV(DATA_PATH("sound", "391947__chest-open.ogg"));
	sounds[SND_COIN] = Mix_LoadWAV(DATA_PATH("sound", "368203__kermite607__coin-dropped.ogg"));
	sounds[SND_ITEM] = Mix_LoadWAV(DATA_PATH("sound", "571629__ugila__item-pickup.ogg"));
	sounds[SND_SECRET] = Mix_LoadWAV(DATA_PATH("sound", "195486__qubodup__nice-game-find.ogg"));
	sounds[SND_CHAT] = Mix_LoadWAV(DATA_PATH("sound", "273833__alienxxx__micro-clicks-001.ogg"));
	sounds[SND_BAT] = Mix_LoadWAV(DATA_PATH("sound", "468442__breviceps__video-game-squeak.ogg"));
}
#endif
