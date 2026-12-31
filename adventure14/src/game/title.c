/*
 * Copyright (C) 2021-2022 Parallel Realities. All rights reserved.
 */

#ifdef NXDK
#include <SDL_image.h>
#else
#include <SDL2/SDL_image.h>
#endif

#include "../common.h"

#include "../game/dungeon.h"
#include "../system/atlas.h"
#include "../system/draw.h"
#include "../system/text.h"
#include "title.h"

extern App app;

static void logic(void);
static void draw(void);
static void drawLogo(void);

static SDL_Texture *titleTexture;
static double	   logoAlpha;
static int		   gotoDungeon;
static double	   gotoDungeonTimer;
static double	   tickVal;

void initTitle(void)
{
	if (titleTexture == NULL)
	{
		titleTexture = IMG_LoadTexture(app.renderer, DATA_PATH("gfx", "title.png"));

		if (titleTexture == NULL)
		{
			SDL_LogMessage(SDL_LOG_CATEGORY_APPLICATION, SDL_LOG_PRIORITY_CRITICAL, "No title image: %s", IMG_GetError());
			exit(1);
		}
	}

	logoAlpha = 0;

	gotoDungeon = 0;

	tickVal = 0;

	gotoDungeonTimer = FPS / 2;

	app.delegate.logic = logic;
	app.delegate.draw = draw;
}

static void logic(void)
{
	if (!gotoDungeon)
	{
		logoAlpha = MIN(logoAlpha + app.deltaTime * 2, 255);

		tickVal += app.deltaTime;

		if (app.keyboard[SDL_SCANCODE_SPACE])
		{
			app.keyboard[SDL_SCANCODE_SPACE] = 0;

			gotoDungeon = 1;
		}
	}
	else
	{
		gotoDungeonTimer -= app.deltaTime;

		if (gotoDungeonTimer <= 0)
		{
			initDungeon();
		}
	}
}

static void draw(void)
{
	int c;

	if (!gotoDungeon)
	{
		drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 32, 32, 32, 255);

		drawLogo();

		c = ((int)tickVal % (int)FPS < FPS / 2) ? 255 : 192;

		drawText("Press A!", SCREEN_WIDTH / 2, 400, c, c, c, TEXT_ALIGN_CENTER, 0);

		drawText("Copyright Parallel Realities, 2021. All Rights Reserved.", SCREEN_WIDTH / 2, SCREEN_HEIGHT - 50, 128, 128, 128, TEXT_ALIGN_CENTER, 0);
	}
}

static void drawLogo(void)
{
	SDL_Rect dest;

	SDL_QueryTexture(titleTexture, NULL, NULL, &dest.w, &dest.h);

	dest.x = (SCREEN_WIDTH - dest.w) / 2;
	dest.y = 150;

	SDL_SetTextureAlphaMod(titleTexture, logoAlpha);

	SDL_RenderCopy(app.renderer, titleTexture, NULL, &dest);
}
