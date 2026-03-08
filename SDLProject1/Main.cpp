#define _CRTDBG_MAP_ALLOC
#include <crtdbg.h>
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3/SDL_render.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <stdio.h>
#include <iostream>
#include <string>
#include <SDL3_mixer/SDL_mixer.h>
#include "GlobalVariables.h"
#include "HandleCarrot.h"
#include "Player.h"
#include "HealthBar.h"
#include "GameHandler.h"
#include "SoundHandlerHeader.h"

SDL_Window* window = nullptr;
SDL_Surface* screenSurface = nullptr;
SDL_Renderer* renderer = nullptr;
MIX_Mixer* mixer = nullptr;
Player player;
Healthbar healthbar;
GameHandler gameHandler;

int main() {
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD) < 0) {
		SDL_Log("ERROR! AN ISSUE WITH INITIALIZATION HAS OCCURED!");
		return 1;
	}

	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);

	if (TTF_Init() < 0) {
		std::cout << "AN ERROR WITH TTF INITIALIZATION HAS OCCURED!\n";
		return 1;
	}

	if (!SDL_CreateWindowAndRenderer("The Masked Warrior", SCREENWIDTH, SCREENHEIGHT, 0, &window, &renderer)) {
		SDL_Quit;
	}

	if (!MIX_Init()) {
		std::cout << "An error occured whilst initializing Mixer!";
		return 1;
	}

	if (window == nullptr) {
				SDL_Log("ERROR! AN ISSUE WITH CREATING THE WINDOW HAS OCCURED!");
				return 1;
	}
	screenSurface = SDL_GetWindowSurface(window);


	int drawW, drawH;
	SDL_GetRenderOutputSize(renderer, &drawW, &drawH);
	SDL_Log("Renderer output size: %d x %d", drawW, drawH);


	SDL_SetWindowFullscreen(window, true);
	SDL_SetRenderLogicalPresentation(renderer, drawW, drawH, SDL_LOGICAL_PRESENTATION_LETTERBOX);
	Enemy carrot;

	mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
	bool quit = false;
	SoundHandler::Instance().setup();
	healthbar.Setup(player.PlayerHealth, player.MaxHealth, renderer);
	auto [money, health, path, progress] = gameHandler.GameStart(renderer, player);
	player.handleInput(player, renderer, money, health, path, progress);
	healthbar.Clean();
	SoundHandler::Instance().close();
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	MIX_DestroyMixer(mixer);
	SDL_Quit();
	TTF_Quit();
	MIX_Quit();
	_CrtDumpMemoryLeaks();
	return 0;
}