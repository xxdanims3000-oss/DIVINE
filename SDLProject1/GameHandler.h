#pragma once
#ifndef GAMEHANDLER_H
#define GAMEHANDLER_H
#include "HandleCarrot.h"
#include <SDL3/SDL_render.h>
#include <vector>
#include <utility>
#include <string>
#include "Player.h"

class darkMatter;

struct saveStruct {
	int money = 0;
	int path = -1;
	int progress = -1;
	int health = 100;
	std::vector<std::pair<std::string, int>> items = {};
};

class exitScreen {
	private:

	public:

};

const int MAX_ENEMIES = 10;
class GameHandler {
public:
	int DownEntranceY = 0;
	int DownEntranceX = 0;

	int UpEntranceY = 0;
	int UpEntranceX = 0;

	int levelend = 0;

	float offsetX = 0.0f;
	float offsetY = 0.0f;

	bool DEBUG_COLLISION = false;

	bool ScrollingLevelY = false;

	bool ScrollingLevelX = false;

	bool ScrollingLevelYMaxxed = false;

	bool doneTransitioningX = false;

	bool levelLoading = true;

	Player playergame;

	std::vector<SDL_FRect> DebugRects = {};

	void cleanValues();

	void setValuesNChange();

	std::pair<int, int> getDECoords() {
		return std::make_pair(DownEntranceX, DownEntranceY);
	}

	std::pair<int, int> getUECoords() {
		return std::make_pair(UpEntranceX, UpEntranceY);
	}

	void setOffset(int xOffset, int yOffset, std::string direction);
	std::tuple<int, int, int, int> GameStart();

	void getInventorySaveData(Player& player);

	void GameUpdate(darkMatter& darkmatter, Player& player);

	void CheckForEnemyHit(SDL_FRect pDest, bool flipped, Player &player);

	std::pair<bool, const char*> CheckForPlayerHit(bool flipped, const int damage, SDL_FRect pDest);

	void CheckForCoinOverlap(SDL_FRect* pDest);

	void ReadLevelText(const char* filePath);

	void DrawPlayer(SDL_Texture* playerCurrentLoadedSurface, SDL_FRect playerSrc, SDL_FRect playerDest, SDL_FRect SecondHBSrc);

	void MainDraw(SDL_Texture* playerCurrentLoadedSurface, SDL_FRect playerSrc, SDL_FRect playerDest, SDL_FRect SecondHBSrc, SDL_Texture* text, SDL_FRect textDest, SDL_FRect textSrc, SDL_Texture* CIcon, SDL_FRect iconDest);

	void DrawEnemy(SDL_Texture* enemyCurrentLoadedSurface, SDL_FRect enemySrc, SDL_FRect enemyDest, bool flipped);

	void DrawHB();

	void DrawPlatforms();

	void DrawBPlatforms();

	void closeGame(saveStruct save_details);

	void toggleYTrans();

	std::pair<bool, int> CheckForPlayerPlatformOverlap(SDL_FRect playerDest, int velocityY);

	std::pair<bool, int> CheckForMiscPlatformYOverlap(SDL_FRect Dest);

	std::pair<bool, int> CheckForPlayerPlatformOverlapX(SDL_FRect dest, bool NeedsHalved);

	std::pair<bool, int> CheckForMiscPlatformOverlapX(SDL_FRect dest, bool NeedsHalved, bool flipped);

	bool CheckForMiscPlatformOverlap(SDL_FRect MDest);

	std::pair<bool, int> TouchingRightEdge(SDL_FRect PdestRect);

	std::pair<bool, int> TouchingLeftEdge(SDL_FRect PdestRect);

	std::pair<bool, int> TouchingBottomEdge(SDL_FRect PdestRect);

	std::pair<bool, int> TouchingTopEdge(SDL_FRect PdestRect);

	void ChangeLevel(int deltaX, int deltaY);

	bool ChangeCameraOffsetFront(float deltaX);

	bool ChangeCameraOffsetBack(float deltaX);

	std::pair<bool, bool> ChangeCameraOffsetUp(float playerY, float deltaY);

	void addFRectToDebug(SDL_FRect frect);
};
#endif