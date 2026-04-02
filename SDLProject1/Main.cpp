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
#include "fwh.h"

Player player;
Healthbar healthbar;
GameHandler gameHandler;

int main() {
	Enemy carrot;
	SoundHandler::Instance().setup();
	FWH.init_game();
	healthbar.Setup(player.PlayerHealth, player.MaxHealth);
	auto [money, health, path, progress] = gameHandler.GameStart(player);
	player.handleInput(player, money, health, path, progress);
	healthbar.Clean();
	SoundHandler::Instance().close();
	FWH.closeGame();
	_CrtDumpMemoryLeaks();
	return 0;
}