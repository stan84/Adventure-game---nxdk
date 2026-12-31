/*
 * Copyright (C) 2021-2022 Parallel Realities. All rights reserved.
 */

#include "../common.h"

#include "input.h"

extern App app;

static void doKeyUp(SDL_KeyboardEvent *event)
{
	if (event->repeat == 0 && event->keysym.scancode < MAX_KEYBOARD_KEYS)
	{
		app.keyboard[event->keysym.scancode] = 0;
	}
}

static void doKeyDown(SDL_KeyboardEvent *event)
{
	if (event->repeat == 0 && event->keysym.scancode < MAX_KEYBOARD_KEYS)
	{
		app.keyboard[event->keysym.scancode] = 1;
	}
}

#define STICK_DEADZONE 16000

static void doButton(int button, int down)
{
	switch (button)
	{
		case SDL_CONTROLLER_BUTTON_DPAD_UP:
			app.keyboard[SDL_SCANCODE_W] = down;
			break;
		case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
			app.keyboard[SDL_SCANCODE_S] = down;
			break;
		case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
			app.keyboard[SDL_SCANCODE_A] = down;
			break;
		case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
			app.keyboard[SDL_SCANCODE_D] = down;
			break;
		case SDL_CONTROLLER_BUTTON_A:
			app.keyboard[SDL_SCANCODE_SPACE] = down;
			app.keyboard[SDL_SCANCODE_RETURN] = down;
			break;
		case SDL_CONTROLLER_BUTTON_B:
			app.keyboard[SDL_SCANCODE_ESCAPE] = down;
			break;
		case SDL_CONTROLLER_BUTTON_Y:
		case SDL_CONTROLLER_BUTTON_BACK:
			app.keyboard[SDL_SCANCODE_TAB] = down;
			break;
		default:
			break;
	}
}

/* zmieniaj klawisze tylko przy przekroczeniu progu, zeby nie kasowac krzyzaka */
static void doAxis(int value, int *state, int negKey, int posKey)
{
	int dir = value < -STICK_DEADZONE ? -1 : (value > STICK_DEADZONE ? 1 : 0);

	if (dir != *state)
	{
		if (*state != 0)
		{
			app.keyboard[*state < 0 ? negKey : posKey] = 0;
		}

		if (dir != 0)
		{
			app.keyboard[dir < 0 ? negKey : posKey] = 1;
		}

		*state = dir;
	}
}

void doInput(void)
{
	static int stickX, stickY;
	SDL_Event event;

	while (SDL_PollEvent(&event))
	{
		switch (event.type)
		{
			case SDL_QUIT:
				exit(0);
				break;

			case SDL_KEYDOWN:
				doKeyDown(&event.key);
				break;

			case SDL_KEYUP:
				doKeyUp(&event.key);
				break;

			case SDL_CONTROLLERDEVICEADDED:
				SDL_GameControllerOpen(event.cdevice.which);
				break;

			case SDL_CONTROLLERBUTTONDOWN:
				doButton(event.cbutton.button, 1);
				break;

			case SDL_CONTROLLERBUTTONUP:
				doButton(event.cbutton.button, 0);
				break;

			case SDL_CONTROLLERAXISMOTION:
				if (event.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX)
				{
					doAxis(event.caxis.value, &stickX, SDL_SCANCODE_A, SDL_SCANCODE_D);
				}
				else if (event.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY)
				{
					doAxis(event.caxis.value, &stickY, SDL_SCANCODE_W, SDL_SCANCODE_S);
				}
				break;

			default:
				break;
		}
	}
}
