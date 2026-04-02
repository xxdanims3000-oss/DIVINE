#pragma once
#ifndef PLATFORMMANAGER_H
#define PLATFORMMANAGER_H
#include "GameHandler.h"

class PManager {
public:

	void ProcessTileCharacter(char tileChar, int x, int y, int verticleOffset, bool surroundingCheck, int direction);

	void CreatePlatform(int X, int Y, int XSize, int YSize);

	void CreateBackgroundPlatform(int x, int y, int XSize, int YSize);

private:
	GameHandler gameHand;
};
#endif