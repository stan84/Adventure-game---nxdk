/*
 * Copyright (C) 2021-2022 Parallel Realities. All rights reserved.
 */

#ifdef NXDK
#include <SDL_image.h>
#else
#include <SDL2/SDL_image.h>
#endif
#ifndef NXDK
#include <SDL2/SDL_mixer.h>
#endif
#ifdef NXDK
#include <SDL_ttf.h>
#else
#include <SDL2/SDL_ttf.h>
#endif

#include "../common.h"

#include "../game/entityFactory.h"
#include "../system/atlas.h"
#include "../system/sound.h"
#include "../system/text.h"
#include "init.h"

extern App app;

#ifdef NXDK
/* logi do debuggera; bledy krytyczne takze na ekran */
static void logOutput(void *userdata, int category, SDL_LogPriority priority, const char *message)
{
	DbgPrint("%s\n", message);

	if (priority == SDL_LOG_PRIORITY_CRITICAL)
	{
		debugPrint("%s\n", message);
		Sleep(5000);
	}
}

static void fatal(const char *what)
{
	debugPrint("%s: %s\n", what, SDL_GetError());
	Sleep(5000);
	exit(1);
}
#endif

void initSDL(void)
{
	int rendererFlags, windowFlags;

#ifdef NXDK
	rendererFlags = 0;
	XVideoSetMode(640, 480, 32, REFRESH_DEFAULT);
	SDL_LogSetOutputFunction(logOutput, NULL);
#else
	rendererFlags = SDL_RENDERER_ACCELERATED;
#endif

	windowFlags = 0;

	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) < 0)
	{
#ifdef NXDK
		fatal("SDL_Init");
#endif
		printf("Couldn't initialize SDL: %s\n", SDL_GetError());
		exit(1);
	}

#ifndef NXDK
	if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 1024) == -1)
	{
		printf("Couldn't initialize SDL Mixer\n");
		exit(1);
	}

	Mix_AllocateChannels(MAX_SND_CHANNELS);
#endif

	app.window = SDL_CreateWindow("SDL2 Adventure 14", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 
#ifdef NXDK
		640, 480,
#else
		SCREEN_WIDTH, SCREEN_HEIGHT,
#endif
		windowFlags);

	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");

	app.renderer = SDL_CreateRenderer(app.window, -1, rendererFlags);

#ifdef NXDK
	if (app.renderer == NULL)
	{
		fatal("SDL_CreateRenderer");
	}

	/* obraz 1280x720 skalowany do 640x360 z pasami */
	SDL_RenderSetLogicalSize(app.renderer, SCREEN_WIDTH, SCREEN_HEIGHT);
#endif

	IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);

	if (TTF_Init() < 0)
	{
		printf("Couldn't initialize SDL TTF: %s\n", SDL_GetError());
		exit(1);
	}

	SDL_ShowCursor(0);
}

void initGameSystem(void)
{
	initAtlas();

	initFonts();

	initEntityFactory();

	initSound();

	loadMusic(DATA_PATH("music", "A tricky puzzle_1.ogg"));

	playMusic(1);
}

void cleanup(void)
{
#ifndef NXDK
	Mix_Quit();
#endif

	IMG_Quit();

	TTF_Quit();

	SDL_DestroyRenderer(app.renderer);

	SDL_DestroyWindow(app.window);

	SDL_Quit();
}
