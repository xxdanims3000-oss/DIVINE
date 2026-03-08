#pragma once
#ifndef GAMEHANDLER_H
#define GAMEHANDLER_H
#include "HandleCarrot.h"
#include <SDL3/SDL_render.h>
#include <vector>
#include <utility>
#include <string>
#include "Player.h"

const int MAX_ENEMIES = 10;
class GameHandler {
public:
	int DownEntranceY;
	int DownEntranceX;

	int UpEntranceY;
	int UpEntranceX;

	int levelend;

	float offsetX, offsetY;

	bool DEBUG_COLLISION = false;

	bool ScrollingLevelY = false;

	bool ScrollingLevelX = false;

	bool ScrollingLevelYMaxxed = false;

	bool levelLoading = true;

	Player playergame;

	std::vector<SDL_FRect> DebugRects;

	void cleanValues();

	void setValuesNChange(SDL_Renderer* renderer);

	std::pair<int, int> getDECoords() {
		return std::make_pair(DownEntranceX, DownEntranceY);
	}

	std::pair<int, int> getUECoords() {
		return std::make_pair(UpEntranceX, UpEntranceY);
	}

	void setOffset(int xOffset, int yOffset, std::string direction);
	std::tuple<int, int, int, int> GameStart(SDL_Renderer* renderer, Player player);

	void GameUpdate(SDL_Renderer* renderer);

	void CheckForEnemyHit(SDL_FRect pDest, bool flipped, Player &player);

	std::pair<bool, const char*> CheckForPlayerHit(bool flipped, const int damage, SDL_FRect pDest, SDL_Renderer* renderer);

	void CheckForCoinOverlap(SDL_FRect* pDest, SDL_Renderer* renderer);

	void ReadLevelText(const char* filePath, SDL_Renderer* renderer);

	void DrawPlayer(SDL_Renderer* renderer, SDL_Texture* playerCurrentLoadedSurface, SDL_FRect playerSrc, SDL_FRect playerDest, SDL_FRect SecondHBSrc);

	void MainDraw(SDL_Renderer* renderer, SDL_Texture* playerCurrentLoadedSurface, SDL_FRect playerSrc, SDL_FRect playerDest, SDL_FRect SecondHBSrc, SDL_Texture* text, SDL_FRect textDest, SDL_FRect textSrc, SDL_Texture* CIcon, SDL_FRect* iconDest);

	void DrawEnemy(SDL_Renderer* renderer, SDL_Texture* enemyCurrentLoadedSurface, SDL_FRect enemySrc, SDL_FRect enemyDest, bool flipped);

	void DrawHB(SDL_Renderer* renderer);

	void DrawPlatforms(SDL_Renderer* renderer);

	void DrawBPlatforms(SDL_Renderer* renderer);

	void RelieveTextures(SDL_Renderer* renderer, int money, int health, int path, int progress);

	void toggleYTrans();

	std::pair<bool, int> CheckForPlayerPlatformOverlap(SDL_FRect playerDest, int velocityY);

	std::pair<bool, int> CheckForMiscPlatformYOverlap(SDL_FRect Dest);

	std::pair<bool, int> CheckForPlayerPlatformOverlapX(SDL_FRect dest, bool NeedsHalved);

	std::pair<bool, int> CheckForMiscPlatformOverlapX(SDL_FRect dest, bool NeedsHalved, bool flipped);

	std::pair<bool, int> TouchingRightEdge(SDL_FRect PdestRect, SDL_Renderer* renderer);

	std::pair<bool, int> TouchingLeftEdge(SDL_FRect PdestRect, SDL_Renderer* renderer);

	std::pair<bool, int> TouchingBottomEdge(SDL_FRect PdestRect);

	std::pair<bool, int> TouchingTopEdge(SDL_FRect PdestRect);

	void ChangeLevel(SDL_Renderer* renderer, int deltaX, int deltaY);

	bool ChangeCameraOffsetFront(SDL_Renderer* renderer, float deltaX);

	bool ChangeCameraOffsetBack(SDL_Renderer* renderer, float deltaX);

	std::pair<bool, bool> ChangeCameraOffsetUp(float playerY, float deltaY);

	void addFRectToDebug(SDL_FRect frect);
};
#endif