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
#include "HandleCarrot.h"
#include "Player.h"
#include "HealthBar.h"
#include "GameHandler.h"
#include "sarfl.h"

Player player;
Healthbar healthbar;
GameHandler gameHandler;

int main() {
	Enemy carrot;

	if (!SCore.init()) {
		return 1;
	}
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
	healthbar.Setup(player.PlayerHealth, player.MaxHealth);
	auto [money, health, path, progress] = gameHandler.GameStart(player);
	player.handleInput(player, money, health, path, progress);
	healthbar.Clean();
	SCore.shutdown();
	_CrtDumpMemoryLeaks();
	return 0;
}