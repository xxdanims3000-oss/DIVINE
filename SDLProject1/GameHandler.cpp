#pragma region INCLUDE HEADERS
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3/SDL_render.h>
#include <fstream>
#include <cstdio>
#include <random>
#include <iostream>
#include <vector>
#include <map>
#include "HandleCarrot.h"
#include "Player.h"
#include "GameHandler.h"
#include "SoundHandlerHeader.h"
#include "GlobalVariables.h"
#include "HealthBar.h"
#include "PlatformManager.h"
#include "Tin_Coin.h"
#include "LevelDatas.h"
#pragma endregion

#pragma region VARIABLES, STRUCTS, AND CONTAINERS
SDL_Renderer* ColRen;

bool debug_collision;

int NUMBER_OF_ENTITIES = 0;
int NUMBER_OF_ORES = 0;
int NUMBER_OF_TINCOINS = 0;
int previousIndexEnemy = -1;
int previousIndexDecor = -1;
int OreIndex = 0;
const int MAX_PLATFORMS = 800;
const int MAX_BPLATFORMS = 800;
int temp_d_entranceY;
int temp_d_entranceX;
int temp_u_entranceY;
int temp_u_entranceX;

int maxLoadTimer = 18;
int loadTimer = 0;

bool doneTransitioningY;
bool playerLanded;

int yChecks = 0;
int maxYChecks = 40;

int mapX = 1;
int mapY = 1;

char filePathBuffer[128];

std::map<std::string, int> enemy_ids = { {"Death Stalker", 1}, {"Rockapiller", 2} };

// Enemies
struct EnemyStruct {
	Enemy* enemy;
	int enemyHealth;
	bool enemyHurt;
	bool enemyDead;
	bool enemyCanCheckDead;
	float enemyX;
	float enemyY;
	int enemyID;
	int enemyCoinDrops;
};
std::vector<EnemyStruct> enemies;
// Other Classes
std::random_device rd;
std::mt19937 gen(rd());
TinCoin* coinInst[500];
// Healths
int OreHealths[180];
//Positions

//misc
int tinOrePositionsX[180];
int tinOrePositionsY[180];
int tinCoinPositionsX[500];
int tinCoinPositionsY[500];

// Level

//Edges
float RightEdgeX = 0.0f;
float LeftEdgeX = 0.0f;
float RightEdgeY = 0.0f;
float LeftEdgeY = 0.0f;
int LevelEnd = 0;
int LevelBegin = 0;
int LevelTop = 0;
int LevelBottom = 0;
int LevelExitBottom = 0;
int LevelExitTop = 0;
SDL_FRect levelRight;
SDL_FRect levelLeft;

//Platforms
int NUMBER_OF_PLATFORMS = 0;
int NUMBER_OF_BPLATFORMS = 0;
int platformNumber = 0;
SDL_Texture* platforms[MAX_PLATFORMS];
SDL_Texture* BPlatforms[MAX_BPLATFORMS];
SDL_Rect* BPSrc[MAX_BPLATFORMS];
SDL_Rect* PSrc[MAX_PLATFORMS];

//Ores
SDL_Texture* ores[180];
SDL_FRect* oreSrc[180];
SDL_Texture* tinCoins[500];
SDL_FRect tinCoinSrc[500];

//Camera
float cameraXOffset = 0.0f;
float cameraYOffset = 0.0f;
bool XScrollingLevel = false;
bool YScrollingLevel = false;

Healthbar HealthBar;
PManager pManager;

SDL_Texture* vignette1 = nullptr;
SDL_Texture* vignette2 = nullptr;
SDL_Texture* vignette3 = nullptr;

int enemyCount;

Player playerGame;

bool CanUpdate = false;

const float TILE_SIZE = 64.0f;

// Decoration

struct Decoration {
	int d_id;
	bool breakable;
	bool broken;
	int e_id;
	int x;
	int y;
};

std::vector<Decoration> decors;

struct DecorStruct {
	SDL_Texture* d_text;
	SDL_Texture* d_broken_text;
	float w;
	float h;
	float xOffset;
	float yOffset;
};
std::map<int, DecorStruct> decorindex;
#pragma endregion

#pragma region MISCELLANIOUS FUNCTIONS
void DebugDrawRect(SDL_Renderer* renderer, SDL_Rect rect, SDL_Color color)
{
	SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);
	SDL_FRect conv;
	conv.w = rect.w;
	conv.h = rect.h;
	conv.x = rect.x;
	conv.y = rect.y;
	SDL_RenderRect(renderer, &conv);
}

void GameHandler::addFRectToDebug(SDL_FRect frect) {
	DebugRects.push_back(frect);
}


std::tuple<std::string, int, int, int> getEnemyInfo(int enemyIndex) {
	for (int i = 0; i < all_levels.size(); i++) {
		if (std::make_pair(mapX, mapY) == std::make_pair(all_levels[i].levelX, all_levels[i].levelY)) {
			for (int i2 = 0; i2 < all_levels[i].ed.enemy_ids.size(); i2++) {
				if (i2 == enemyIndex) {
					return std::make_tuple(all_levels[i].ed.enemy_names[i2], all_levels[i].ed.enemy_ids[i2], all_levels[i].ed.enemy_healths[i2], all_levels[i].ed.enemy_coins[i2]);
				}
			}
		}
	}
}

std::tuple<int, bool, int> getDecorInfo(int decorIndex) {
	for (int i = 0; i < all_levels.size(); i++) {
		if (std::make_pair(mapX, mapY) == std::make_pair(all_levels[i].levelX, all_levels[i].levelY)) {
			for (int j = 0; j < all_levels[i].dd.decoration_ids.size(); j++) {
				if (j == decorIndex) {
					return std::make_tuple(all_levels[i].dd.decoration_ids[j], all_levels[i].dd.breakable[j], all_levels[i].dd.event_ids[j]);
				}
			}
		}
	}
}

SDL_Texture* getVignetteIntensity() {
	for (int i = 0; i < all_levels.size(); i++) {
		if (std::make_pair(mapX, mapY) == std::make_pair(all_levels[i].levelX, all_levels[i].levelY)) {
			switch (all_levels[i].vignetteIntensity) {
			case 1:
				return vignette1;
				break;
			case 2:
				return vignette2;
				break;
			case 3:
				return vignette3;
				break;
			}
		}
	}
}

void GameHandler::toggleYTrans() {
	playerLanded = true;
}
#pragma endregion

#pragma region SAVING
void saveGame(int money, int health, int path, int progress) {
	std::ofstream saveFile("saves.txt");

	saveFile << mapX << std::endl;
	saveFile << mapY << std::endl;
	if (health > 0) {
		saveFile << money << std::endl;
	}
	else {
		saveFile << "0" << std::endl;
	}
	saveFile << health << std::endl;
	saveFile << path << std::endl;
	saveFile << progress;

	saveFile.close();
}

std::tuple<int, int, int, int> loadGame() {
	std::ifstream readFile("saves.txt");

	std::string line;

	int index = 0;

	int x;
	int y;
	int money;
	int health;
	int path;
	int progress;

	if (readFile.is_open()) {
		while (std::getline(readFile, line)) {
			switch (index) {
			case 0:
				if (line != "") {
					x = std::stoi(line);
				}
				else {
					x = 1;
				}
				break;
			case 1:
				if (line != "") {
					y = std::stoi(line);
				}
				else {
					y = 1;
				}
				break;
			case 2:
				if (line != "") {
					money = std::stoi(line);
				}
				else {
					money = 0;
				}
				break;
			case 3:
				if (line != "") {
					health = std::stoi(line);
					if (health <= 0) {
						health = 100;
					}
				}
				else {
					health = 100;
				}
				break;
			case 4:
				if (line != "") {
					path = std::stoi(line);
				}
				else {
					path = -1;
				}
				break;
			case 5:
				if (line != "") {
					progress = std::stoi(line);
				}
				else {
					progress = -1;
				}
			}
			index++;
		}
	}
	else {
		x = 1;
		y = 1;
		money = 0;
		health = 100;
	}
	mapX = x;
	mapY = y;
	readFile.close();
	return std::make_tuple(money, health, path, progress);
}
#pragma endregion

#pragma region INSTANCING

void GameHandler::cleanValues() {
	CanUpdate = false;
	doneTransitioningY = false;
	levelLoading = true;
	playerLanded = false;
	loadTimer = 0;
	yChecks = 0;
	cameraYOffset = 0.0f;
	cameraXOffset = 0.0f;
	LevelExitBottom = 0;
	LevelExitTop = 0;
	RightEdgeX = 0;
	RightEdgeY = 0;
	LeftEdgeX = 0;
	LeftEdgeY = 0;
	NUMBER_OF_ENTITIES = 0;
	enemyCount = 0;
	ScrollingLevelYMaxxed = false;
	previousIndexEnemy = -1;
	previousIndexDecor = -1;
	for (size_t i = 0; i < enemies.size(); ) {
		enemies[i].enemy->cleanup();
		delete enemies[i].enemy;
		enemies.erase(enemies.begin() + i);
	}
}

void setValuesOnStart(SDL_Renderer* renderer) {
	vignette1 = IMG_LoadTexture(renderer, "assets/Vignette_intensity_1.png");
	vignette2 = IMG_LoadTexture(renderer, "assets/Vignette_intensity_2.png");
	vignette3 = IMG_LoadTexture(renderer, "assets/Vignette_intensity_3.png");
	decorindex.insert({ 1, {IMG_LoadTexture(renderer, "assets/decoration/open/Crystal1.png"), IMG_LoadTexture(renderer, "assets/decoration/open/breakables/Crystal1_Broken.png"), 100, 100, 0, 35} });
	LevelData ld;
	for (auto& data : all_levels) {
		if (std::make_pair(mapX, mapY) == std::make_pair(data.levelX, data.levelY)) {
			maxYChecks = data.maxYChecks;
		}
	}
	for (int i = 0; i < NUMBER_OF_ENTITIES; ++i) {
		if (enemies[i].enemy == nullptr) {
			continue;
		}
		enemies[i].enemy->carrotX = enemies[i].enemyX;
		enemies[i].enemy->carrotY = enemies[i].enemyY;
		enemies[i].enemy->Alive = true;
		enemies[i].enemy->SetUp(renderer, enemies[i].enemyID);
	}
	enemyCount = NUMBER_OF_ENTITIES;
	CanUpdate = true;
	return;
}

void GameHandler::setValuesNChange(SDL_Renderer* renderer) {
	LevelData ld;
	for (auto& data : all_levels) {
		if (std::make_pair(mapX, mapY) == std::make_pair(data.levelX, data.levelY)) {
			maxYChecks = data.maxYChecks;
		}
	}
	DownEntranceX = temp_d_entranceX;
	temp_d_entranceX = 0;
	DownEntranceY = temp_d_entranceY;
	temp_d_entranceY = 0;
	UpEntranceX = temp_u_entranceX;
	temp_u_entranceX = 0;
	UpEntranceY = temp_u_entranceY;
	temp_u_entranceY = 0;
	levelend = LevelEnd;
	for (int i = 0; i < NUMBER_OF_ENTITIES; ++i) {
		if (enemies[i].enemy == nullptr) {
			continue;
		}
		enemies[i].enemy->carrotX = enemies[i].enemyX;
		enemies[i].enemy->carrotY = enemies[i].enemyY;
		enemies[i].enemy->Alive = true;
		enemies[i].enemy->SetUp(renderer, enemies[i].enemyID);
	}
	enemyCount = NUMBER_OF_ENTITIES;
	CanUpdate = true;
}

#pragma endregion

#pragma region LEVEL
void CleanLevel() {
	for (int i = 0; i < MAX_PLATFORMS; ++i) {
		if (platforms[i]) { SDL_DestroyTexture(platforms[i]); platforms[i] = nullptr; }
		if (PSrc[i]) { delete PSrc[i]; PSrc[i] = nullptr; }
	}
	NUMBER_OF_PLATFORMS = 0;

	// Background platforms
	for (int i = 0; i < MAX_BPLATFORMS; ++i) {
		if (BPlatforms[i]) { SDL_DestroyTexture(BPlatforms[i]); BPlatforms[i] = nullptr; }
		if (BPSrc[i]) { delete BPSrc[i]; BPSrc[i] = nullptr; }
	}
	NUMBER_OF_BPLATFORMS = 0;

	// Enemies
	for (int i = 0; i < enemies.size(); ++i) {
		if (enemies[i].enemy) { enemies[i].enemy->cleanup(); delete enemies[i].enemy; enemies[i].enemy = nullptr; }
		enemies[i].enemyHealth = 0;
	}
	NUMBER_OF_ENTITIES = 0;

	// Ores
	for (int i = 0; i < 180; ++i) {
		if (ores[i]) { SDL_DestroyTexture(ores[i]); ores[i] = nullptr; }
		if (oreSrc[i]) { delete oreSrc[i]; oreSrc[i] = nullptr; }
		OreHealths[i] = 0;
	}
	NUMBER_OF_ORES = 0;

	// Coins
	for (int i = 0; i < 500; ++i) {
		if (tinCoins[i]) { SDL_DestroyTexture(tinCoins[i]); tinCoins[i] = nullptr; }
		if (coinInst[i]) { delete coinInst[i]; coinInst[i] = nullptr; }
		tinCoinSrc[i] = {}; // not owned
	}

	for (Decoration decor : decors) {
		decor = {};
	}
	decors.clear();
	NUMBER_OF_TINCOINS = 0;
	playerGame.CanMove = false;
	playerGame.CanJump = false;
}

void CleanLevelForScrolling() {
	for (int i = 0; i < MAX_PLATFORMS; ++i) {
		if (platforms[i]) { SDL_DestroyTexture(platforms[i]); platforms[i] = nullptr; }
		if (PSrc[i]) { delete PSrc[i]; PSrc[i] = nullptr; }
	}
	NUMBER_OF_PLATFORMS = 0;

	// Background platforms
	for (int i = 0; i < MAX_BPLATFORMS; ++i) {
		if (BPlatforms[i]) { SDL_DestroyTexture(BPlatforms[i]); BPlatforms[i] = nullptr; }
		if (BPSrc[i]) { delete BPSrc[i]; BPSrc[i] = nullptr; }
	}
	NUMBER_OF_BPLATFORMS = 0;

	// Enemies
	for (int i = 0; i < enemies.size(); ++i) {
		if (enemies[i].enemy) { enemies[i].enemy->cleanup(); delete enemies[i].enemy; enemies[i].enemy = nullptr; }
		enemies[i].enemyHealth = 0;
	}
	NUMBER_OF_ENTITIES = 0;

	// Ores
	for (int i = 0; i < 180; ++i) {
		if (ores[i]) { SDL_DestroyTexture(ores[i]); ores[i] = nullptr; }
		if (oreSrc[i]) { delete oreSrc[i]; oreSrc[i] = nullptr; }
		OreHealths[i] = 0;
	}
	NUMBER_OF_ORES = 0;

	// Coins
	for (int i = 0; i < 500; ++i) {
		if (tinCoins[i]) { SDL_DestroyTexture(tinCoins[i]); tinCoins[i] = nullptr; }
		if (coinInst[i]) { delete coinInst[i]; coinInst[i] = nullptr; }
		tinCoinSrc[i] = {}; // not owned
	}
	NUMBER_OF_TINCOINS = 0;

	// Ores
	for (int i = 0; i < 180; ++i) {
		if (ores[i]) { SDL_DestroyTexture(ores[i]); ores[i] = nullptr; }
		if (oreSrc[i]) { delete oreSrc[i]; oreSrc[i] = nullptr; }
		OreHealths[i] = 0;
	}
	NUMBER_OF_ORES = 0;
}

void LoadMap() {
	const char* format = "assets/levels/%d-%d.txt";

	int charsWritten = snprintf(
		filePathBuffer,
		sizeof(filePathBuffer),
		format,
		mapY,
		mapX
	);

	if (charsWritten < 0 || charsWritten >= sizeof(filePathBuffer)) {
		SDL_Log("LEVEL DESIGNATION %s IS INVALID", filePathBuffer);
		return;
	}

	SDL_Log("Initializing file path %s", filePathBuffer);
}
#pragma endregion

#pragma region PLATFORM COLLISION
std::pair<bool, int> GameHandler::CheckForPlayerPlatformOverlapX(SDL_FRect dest, bool flipped) {
	bool Overlapped = false;
	SDL_Rect newDestRect;
	newDestRect.w = dest.w / 2;
	if (flipped) {
		newDestRect.x = dest.x + 30;
	}
	else {
		newDestRect.x = dest.x + 27;
	}
	newDestRect.h = dest.h - 10;
	newDestRect.y = dest.y;

	SDL_FRect newerDestRect;
	newerDestRect.w = newDestRect.w;
	newerDestRect.x = newDestRect.x;
	newerDestRect.y = newDestRect.y;
	newerDestRect.h = newDestRect.h;
	DebugRects.push_back(newerDestRect);
	for (int i = 0; i < NUMBER_OF_PLATFORMS; i++) {
		SDL_Rect adjustedPlatformRect;
		adjustedPlatformRect.x = PSrc[i]->x - static_cast<int>(cameraXOffset * TILE_SIZE);
		adjustedPlatformRect.y = PSrc[i]->y + static_cast<int>(cameraYOffset * TILE_SIZE);
		adjustedPlatformRect.w = PSrc[i]->w;
		adjustedPlatformRect.h = PSrc[i]->h;
		if (SDL_HasRectIntersection(&newDestRect, &adjustedPlatformRect)) {
			Overlapped = true;
			return std::make_pair(Overlapped, adjustedPlatformRect.x);
		}
	}
	return std::make_pair(false, 0);
}

std::pair<bool, int> GameHandler::CheckForMiscPlatformOverlapX(SDL_FRect dest, bool NeedsHalved, bool flipped)
{
	bool Overlapped = false;
	SDL_Rect newDestRect;

	newDestRect.w = dest.w / 2;
	newDestRect.h = dest.h - 20;
	if (flipped) {
		newDestRect.x = (int)(dest.x + dest.w - newDestRect.w);
	}
	else {
		newDestRect.x = (int)dest.x;
	}
	newDestRect.y = dest.y;


	for (int i = 0; i < NUMBER_OF_PLATFORMS; i++) {

		SDL_Rect adjustedPlatformRect;
		adjustedPlatformRect.x = PSrc[i]->x;
		adjustedPlatformRect.y = PSrc[i]->y;
		adjustedPlatformRect.w = PSrc[i]->w;
		adjustedPlatformRect.h = PSrc[i]->h;

		if (SDL_HasRectIntersection(&newDestRect, &adjustedPlatformRect)) {
			return std::make_pair(true, adjustedPlatformRect.x);
		}
	}

	return std::make_pair(false, 0);
}


std::pair<bool, int> GameHandler::CheckForPlayerPlatformOverlap(SDL_FRect playerDest, int velocityY) {
	SDL_Rect newPDest;
	newPDest.h = playerDest.h / 2;
	newPDest.w = playerDest.w - 55;
	newPDest.x = playerDest.x + 31;
	newPDest.y = playerDest.y + newPDest.h * 2;

	SDL_FRect FPDest;
	FPDest.h = playerDest.h / 2;
	FPDest.w = playerDest.w - 55;
	FPDest.x = playerDest.x + 31;
	FPDest.y = playerDest.y + FPDest.h * 2;

	SDL_Rect headBox = {
		playerDest.x + 31,
		playerDest.y + 10,
		playerDest.w - 55,
		6
	};

	SDL_FRect FHeadBox = {
		playerDest.x + 31,
		playerDest.y + 10,
		playerDest.w - 55,
		6
	};

	DebugRects.push_back(FHeadBox);
	DebugRects.push_back(FPDest);

	bool Overlapped = false;
	int i1 = 0;
	for (int i = 0; i < NUMBER_OF_PLATFORMS; i++) {
		i1 = i;
		SDL_Rect adjustedPlatformRect;
		adjustedPlatformRect.x = PSrc[i]->x - static_cast<int>(cameraXOffset * TILE_SIZE);
		adjustedPlatformRect.y = PSrc[i]->y + static_cast<int>(cameraYOffset * TILE_SIZE);
		adjustedPlatformRect.w = PSrc[i]->w;
		adjustedPlatformRect.h = PSrc[i]->h;
		if (SDL_HasRectIntersection(&newPDest, &adjustedPlatformRect) && !SDL_HasRectIntersection(&headBox, &adjustedPlatformRect)) {
			Overlapped = true;
			return std::make_pair(true, adjustedPlatformRect.y);
		}
		else if (SDL_HasRectIntersection(&headBox, &adjustedPlatformRect)) {
			return std::make_pair(true, 1);
		}
	}
	if (!Overlapped) {
		return std::make_pair(false, 1000);
	}
}

std::pair<bool, int> GameHandler::CheckForMiscPlatformYOverlap(SDL_FRect Dest) {
	SDL_Rect newMDest;
	newMDest.h = Dest.h;
	newMDest.w = Dest.w;
	newMDest.x = Dest.x;
	newMDest.y = Dest.y + newMDest.h;

	bool overlapped = false;
	int bestY = 1000;
	for (int i = 0; i < NUMBER_OF_PLATFORMS; i++) {
		SDL_Rect adjustedPlatformRect;
		adjustedPlatformRect.x = PSrc[i]->x;
		adjustedPlatformRect.y = PSrc[i]->y;
		adjustedPlatformRect.w = PSrc[i]->w;
		adjustedPlatformRect.h = PSrc[i]->h;
		if (SDL_HasRectIntersection(&newMDest, &adjustedPlatformRect)) {
			overlapped = true;
			if (PSrc[i]->y < bestY) {
				bestY = PSrc[i]->y;
			}
		}
	}
	return std::make_pair(overlapped, bestY);
}
#pragma endregion

#pragma region LEVEL, READING, & CREATION
void PManager::CreatePlatform(int X, int Y, int XSize, int YSize, SDL_Renderer* renderer) {
	// if something goes wrong, erase all code in this function.
	if (NUMBER_OF_PLATFORMS >= MAX_PLATFORMS) return;
	int i = NUMBER_OF_PLATFORMS;

	SDL_Surface* temp_surface = nullptr;
	switch (platformNumber) {
	case 1111:
		temp_surface = IMG_Load("assets/platforms/1111.png");
		break;
	case 1011:
		temp_surface = IMG_Load("assets/platforms/1011.png");
		break;
	case 1:
		temp_surface = IMG_Load("assets/platforms/0001.png");
		break;
	case 10:
		temp_surface = IMG_Load("assets/platforms/0010.png");
		break;
	case 100:
		temp_surface = IMG_Load("assets/platforms/0100.png");
		break;
	case 111:
		temp_surface = IMG_Load("assets/platforms/0111.png");
		break;
	case 1000:
		temp_surface = IMG_Load("assets/platforms/1000.png");
		break;
	case 1101:
		temp_surface = IMG_Load("assets/platforms/1101.png");
		break;
	case 1110:
		temp_surface = IMG_Load("assets/platforms/1110.png");
		break;
	case 11:
		temp_surface = IMG_Load("assets/platforms/0011.png");
		break;
	case 101:
		temp_surface = IMG_Load("assets/platforms/0101.png");
		break;
	case 110:
		temp_surface = IMG_Load("assets/platforms/0110.png");
		break;
	case 1001:
		temp_surface = IMG_Load("assets/platforms/1001.png");
		break;
	case 1010:
		temp_surface = IMG_Load("assets/platforms/1010.png");
		break;
	case 1100:
		temp_surface = IMG_Load("assets/platforms/1100.png");
		break;
	default:
		temp_surface = IMG_Load("assets/platforms/0000.png");
	}
	platformNumber = 0;
	platforms[i] = SDL_CreateTextureFromSurface(renderer, temp_surface);
	SDL_DestroySurface(temp_surface);

	if (platforms[i] == nullptr) {
		return;
	}

	PSrc[i] = new SDL_Rect;
	PSrc[i]->x = X;
	PSrc[i]->y = Y;
	PSrc[i]->h = YSize;
	PSrc[i]->w = XSize;
	NUMBER_OF_PLATFORMS++;
}

void PManager::CreateBackgroundPlatform(int x, int y, int XSize, int YSize, SDL_Renderer* renderer) {
	if (NUMBER_OF_BPLATFORMS >= MAX_BPLATFORMS) return;
	int i = NUMBER_OF_BPLATFORMS;

	SDL_Surface* temp_Bsurface = IMG_Load("assets/BStone.png");
	BPlatforms[i] = SDL_CreateTextureFromSurface(renderer, temp_Bsurface);
	SDL_DestroySurface(temp_Bsurface);

	if (BPlatforms[i] == nullptr) {
		return;
	}

	BPSrc[i] = new SDL_Rect;
	BPSrc[i]->x = x;
	BPSrc[i]->y = y;
	BPSrc[i]->h = 64;
	BPSrc[i]->w = 64;
	NUMBER_OF_BPLATFORMS++;
}

void CreateOre(int x, int y, int XSize, int YSize, SDL_Renderer* renderer) {
	if (NUMBER_OF_ORES >= 180) return;
	int i = NUMBER_OF_ORES;

	ores[i] = IMG_LoadTexture(renderer, "assets/TinOre.png");
	if (ores[i] == nullptr) {
		SDL_Log("Problem rendering ore");
		return;
	}

	oreSrc[i] = new SDL_FRect;
	oreSrc[i]->x = x;
	oreSrc[i]->y = y;
	oreSrc[i]->h = YSize;
	oreSrc[i]->w = XSize;
	OreHealths[i] = 4;
	NUMBER_OF_ORES++;
}

void CreateCoin(int x, int y, int XSize, int YSize, SDL_Renderer* renderer) {
	for (int i = 0; i < NUMBER_OF_TINCOINS; i++) {
		coinInst[i] = nullptr;
		coinInst[i] = new TinCoin();
		coinInst[i]->CoinX = x;
		coinInst[i]->CoinY = y;
		coinInst[i]->CoinW = XSize;
		coinInst[i]->CoinH = YSize;
		tinCoins[i] = nullptr;
		tinCoins[i] = IMG_LoadTexture(renderer, "assets/TinCoin.png");
		std::uniform_int_distribution<> velX(-10, 10);
		std::uniform_int_distribution<> velY(-10, 10);
		coinInst[i]->VelocityX = velX(gen);
		coinInst[i]->VelocityY = velY(gen);
		coinInst[i]->handleCoin(coinInst[i]);
	}
}

void PManager::ProcessTileCharacter(char tileChar, int x, int y, SDL_Renderer* renderer, int verticleOffset, bool surroundingCheck, int direction) {
    float pixelX = x * TILE_SIZE;
    float pixelY = y * TILE_SIZE + verticleOffset;

    switch (tileChar) {
    case '#':
		if (!surroundingCheck) {
			CreatePlatform(pixelX, pixelY, 64, 64, renderer);
		}
		else {
			switch (direction) {
			case 1:
				platformNumber += 1000;
				break;
			case 2:
				platformNumber += 100;
				break;
			case 3:
				platformNumber += 10;
				break;
			case 4:
				platformNumber += 1;
				break;
			}
		}
        break;
	case '-':
		if (!surroundingCheck) {
			CreatePlatform(pixelX, pixelY - 32, 64, 32, renderer);
			CreateBackgroundPlatform(pixelX, pixelY, TILE_SIZE, TILE_SIZE, renderer);
		}
		else {
			switch (direction) {
			case 1:
				platformNumber += 1000;
				break;
			case 2:
				platformNumber += 100;
				break;
			case 3:
				platformNumber += 10;
				break;
			case 4:
				platformNumber += 1;
				break;
			}
		}
		break;
	case '_':
		if (!surroundingCheck) {
			CreatePlatform(pixelX, pixelY + 16, 64, 32, renderer);
			CreateBackgroundPlatform(pixelX, pixelY, TILE_SIZE, TILE_SIZE, renderer);
		}
		else {
			switch (direction) {
			case 1:
				platformNumber += 1000;
				break;
			case 2:
				platformNumber += 100;
				break;
			case 3:
				platformNumber += 10;
				break;
			case 4:
				platformNumber += 1;
				break;
			}
		}
		break;
    case '.':
		if (!surroundingCheck) {
			CreateBackgroundPlatform(pixelX, pixelY, TILE_SIZE, TILE_SIZE, renderer);
		}
        break;
    case '>':
		if (!surroundingCheck) {
			RightEdgeX = pixelX + TILE_SIZE;
			RightEdgeY = pixelY;
			levelRight.x = pixelX + TILE_SIZE * 2;
			levelRight.y = pixelY;
			levelRight.w = 64;
			levelRight.h = 64;
			gameHand.DebugRects.push_back(levelRight);
			CreateBackgroundPlatform(pixelX, pixelY, TILE_SIZE, TILE_SIZE, renderer);
		}
        break;
    case '<':
		if (!surroundingCheck) {
			LeftEdgeX = pixelX - TILE_SIZE;
			LeftEdgeY = pixelY;
			playerGame.setPosition(pixelX, pixelY);
			levelLeft.x = pixelX - TILE_SIZE * 2;
			levelLeft.y = pixelY;
			levelLeft.w = 64;
			levelLeft.h = 64;
			gameHand.DebugRects.push_back(levelLeft);
			CreateBackgroundPlatform(pixelX, pixelY, TILE_SIZE, TILE_SIZE, renderer);
		}
        break;
    case 'P':
		if (!surroundingCheck) {
			playerGame.ImageX = pixelX;
			playerGame.ImageY = pixelY - 100;
			CreateBackgroundPlatform(pixelX, pixelY, TILE_SIZE, TILE_SIZE, renderer);
		}
        break;
    case '*':
		if (!surroundingCheck) {
			CreateOre(pixelX, pixelY, 64, 64, renderer);
			CreateBackgroundPlatform(pixelX, pixelY, TILE_SIZE, TILE_SIZE, renderer);
		}
        break;
    case 'V':
		if (!surroundingCheck) {
			LevelExitBottom = pixelY;
			CreateBackgroundPlatform(pixelX, pixelY, TILE_SIZE, TILE_SIZE, renderer);
		}
        break;
    case '^':
		if (!surroundingCheck) {
			LevelExitTop = pixelY + 64;
			CreateBackgroundPlatform(pixelX, pixelY, TILE_SIZE, TILE_SIZE, renderer);
		}
        break;
    case 'D':
		if (!surroundingCheck) {
			temp_d_entranceX = pixelX;
			temp_d_entranceY = pixelY;
			CreateBackgroundPlatform(pixelX, pixelY, TILE_SIZE, TILE_SIZE, renderer);
		}
        break;
    case 'U':
		if (!surroundingCheck) {
			temp_u_entranceX = pixelX;
			temp_u_entranceY = pixelY;
			CreateBackgroundPlatform(pixelX, pixelY, TILE_SIZE, TILE_SIZE, renderer);
		}
        break;
    case '/': {
		if (!surroundingCheck) {
			int nextIndex = previousIndexDecor + 1;
			LevelData ld;
			for (int i = 0; i < all_levels.size(); i++) {
				if (std::make_pair(mapX, mapY) == std::make_pair(all_levels[i].levelX, all_levels[i].levelY)) {
					ld = all_levels[i];
				}
			}
			if (nextIndex < ld.dd.decoration_ids.size()) {
				auto [id, breakable, event] = getDecorInfo(nextIndex);
				previousIndexDecor = nextIndex;
				Decoration decor;
				decor.d_id = id;
				decor.breakable = breakable;
				decor.e_id = event;
				decor.x = static_cast<int>(pixelX);
				decor.y = static_cast<int>(pixelY);
				decor.broken = false;
				decors.push_back(decor);
			}
			CreateBackgroundPlatform(pixelX, pixelY, 64, 64, renderer);
		}
        break;
    }
    case '1': {
		if (!surroundingCheck) {
			int nextIndex = previousIndexEnemy + 1;
			auto it = std::find_if(all_levels.begin(), all_levels.end(),
				[](const LevelData& ld) { return ld.levelX == mapX && ld.levelY == mapY; });

			if (it != all_levels.end()) {
				auto& level = *it;
				if (nextIndex < level.ed.enemy_ids.size()) {
					auto [name, id, health, coins] = getEnemyInfo(nextIndex);
					previousIndexEnemy = nextIndex;
					enemies.push_back({ new Enemy, health, false, false, true, pixelX, pixelY, id, coins });
					NUMBER_OF_ENTITIES++;
				}
				else {
					SDL_Log("Warning: too many enemy tiles for defined enemies");
				}
			}
			else {
				SDL_Log("No level data found for (%d,%d)", mapX, mapY);
			}
			CreateBackgroundPlatform(pixelX, pixelY, TILE_SIZE, TILE_SIZE, renderer);
		}
        break;
    }
    }
}

void GameHandler::ReadLevelText(const char* filePath, SDL_Renderer* renderer) {
	std::fstream file(filePath);
	if (!file.is_open()) {
		SDL_Log("ERROR READING %s", filePath);
		return;
	}

	// Read file into memory so we can check neighbors (up/down/left/right).
	std::vector<std::string> lines;
	std::string line;
	while (std::getline(file, line)) {
		lines.push_back(line);
	}
	file.close();

	int numRows = static_cast<int>(lines.size());
	if (numRows == 0) {
		return;
	}

	int verticleOffset = 0;
	if (numRows * TILE_SIZE < 800) {
		verticleOffset = SCREENHEIGHT - (numRows * TILE_SIZE);
	}

	// Process each tile with proper neighbor checks to compute platformNumber.
	int tileY = 0;
	LevelTop = verticleOffset;
	for (; tileY < numRows; ++tileY) {
		const std::string& row = lines[tileY];

		// detect wide rows -> enable X scrolling
		if (row.length() > 11) {
			XScrollingLevel = true;
			ScrollingLevelX = true;
		}
		else {
			XScrollingLevel = false;
			ScrollingLevelX = false;
		}

		LevelBegin = 0;

		for (size_t i = 0; i < row.length(); ++i) {
			char tileChar = row[i];

			// Compute platformNumber from neighbors (right=1, below=10, above=100, left=1000)
			int computedPlatformNumber = 0;

			// right
			if (i + 1 < row.length() && row[i + 1] == '#') {
				computedPlatformNumber += 1;
			}
			// left
			if (i >= 1 && row[i - 1] == '#') {
				computedPlatformNumber += 1000;
			}
			// below
			if (tileY + 1 < numRows && i < lines[tileY + 1].length() && lines[tileY + 1][i] == '#') {
				computedPlatformNumber += 10;
			}
			// above
			if (tileY >= 1 && i < lines[tileY - 1].length() && lines[tileY - 1][i] == '#') {
				computedPlatformNumber += 100;
			}

			// Set global used by CreatePlatform when called.
			platformNumber = computedPlatformNumber;

			// Process the current tile normally (no surroundingCheck).
			pManager.ProcessTileCharacter(tileChar, static_cast<int>(i), tileY, renderer, verticleOffset, false, 0);
		}

		// LevelEnd uses tile count; keep previous behavior but use last processed width
		LevelEnd = (static_cast<int>(row.length()) - static_cast<int>(cameraXOffset)) * 64;
	}

	if (tileY > 8) {
		YScrollingLevel = true;
		ScrollingLevelY = true;
	}
	else {
		YScrollingLevel = false;
		ScrollingLevelY = false;
	}

	LevelBottom = tileY * 64;
}

void GameHandler::ChangeLevel(SDL_Renderer* renderer, int deltaX, int deltaY) {
	cleanValues();
	mapX += deltaX;
	mapY += deltaY;
	CleanLevel();
	LoadMap();
	ReadLevelText(filePathBuffer, renderer);
	setValuesNChange(renderer);
}

std::pair<bool, int> GameHandler::TouchingRightEdge(SDL_FRect PdestRect, SDL_Renderer* renderer) {
	if (RightEdgeX != 0 && CanUpdate) {
        // levelRight is stored in world coordinates; adjust to screen coordinates
		SDL_FRect adjustedLevel = levelRight;
		adjustedLevel.x -= cameraXOffset * TILE_SIZE;
		adjustedLevel.y += cameraYOffset * TILE_SIZE;

		if (SDL_HasRectIntersectionFloat(&PdestRect, &adjustedLevel) || PdestRect.x > adjustedLevel.x) {
			return std::make_pair(true, (int)adjustedLevel.y);
		}
		else {
			return std::make_pair(false, 0);
		}
	}
	else {
		return std::make_pair(false, 0);
	}
}

std::pair<bool, int> GameHandler::TouchingLeftEdge(SDL_FRect PdestRect, SDL_Renderer* renderer) {
	if (LeftEdgeX != 0 && CanUpdate) {
        // levelLeft is stored in world coordinates; adjust to screen coordinates
		SDL_FRect adjustedLevel = levelLeft;
		adjustedLevel.x -= cameraXOffset * TILE_SIZE;
		adjustedLevel.y += cameraYOffset * TILE_SIZE;

		if (SDL_HasRectIntersectionFloat(&PdestRect, &adjustedLevel) || PdestRect.x < adjustedLevel.x) {
			return std::make_pair(true, (int)adjustedLevel.y);
		}
		else {
			return std::make_pair(false, 0);
		}
	}
	else {
		return std::make_pair(false, 0);
	}

}

std::pair<bool, int> GameHandler::TouchingBottomEdge(SDL_FRect PdestRect) {
	if (LevelExitBottom != 0 && CanUpdate) {
		float playerBottom = PdestRect.y + PdestRect.h; // bottom of player
		float levelBottom = LevelBottom;                // bottom of level in pixels

		// Only trigger if player is at the bottom AND overlapping the exit marker
		if (playerBottom >= levelBottom && playerBottom >= LevelExitBottom) {
			return std::make_pair(true, (int)LevelExitBottom);
		}
	}
	return std::make_pair(false, 0);
}

std::pair<bool, int> GameHandler::TouchingTopEdge(SDL_FRect PdestRect) {
	if (LevelExitTop != 0 && CanUpdate) {
		float playerTop = PdestRect.y + PdestRect.h;
		// Only trigger if player is above the exit marker, not just at y=0
		if (playerTop < LevelExitTop - 12) {
			return { true, LevelExitTop };
		}
	}
	return { false, 0 };
}

void GameHandler::setOffset(int xOffset, int yOffset, std::string direction) {
	cameraXOffset = xOffset;
	cameraYOffset = yOffset;

	if (cameraXOffset < 0) cameraXOffset = 0;
	if (direction == "left") {
		if (cameraXOffset * 64 >= LevelEnd / 64 - SCREENWIDTH / 64) cameraXOffset = LevelEnd / 64 - SCREENWIDTH / 64;
	}
	if (cameraYOffset < 0) cameraYOffset = 0;
	offsetX = cameraXOffset * 64;
	offsetY = cameraYOffset * 64;
}

std::tuple<int, int, int, int> GameHandler::GameStart(SDL_Renderer* renderer, Player player) {
	cleanValues();
	auto [money, health, path, progress] = loadGame();
	LoadMap();
	ReadLevelText(filePathBuffer, renderer);
	setValuesOnStart(renderer);
	return { money, health, path, progress };
}
#pragma endregion

#pragma region CAMERA
bool GameHandler::ChangeCameraOffsetFront(SDL_Renderer* renderer, float deltaX) {
	if (XScrollingLevel == true) { 
		if (cameraXOffset * 64 >= LevelEnd - (cameraXOffset + 620)) {
			return false;
		}
		cameraXOffset += deltaX;
		return true;
	}
	else {
		return false;
	}
}

bool GameHandler::ChangeCameraOffsetBack(SDL_Renderer* renderer, float deltaX) {
	if (XScrollingLevel == true) {
		if (cameraXOffset * 64 <= 0) {
			return false;
		}
		cameraXOffset -= deltaX;
		return true;
	}
	else {
		return false;
	}
}

std::pair<bool, bool> GameHandler::ChangeCameraOffsetUp(float playerY, float deltaY) {
	if (!CanUpdate) return { false, false };
	if (!YScrollingLevel) {
		doneTransitioningY = true;
		cameraYOffset = 0.0f;
		return { false, false };
	}

	const int screenTopThreshold = 50;
	const int screenBottomThreshold = SCREENHEIGHT - 228;

	// Convert playerY to screen space
	float screenY = playerY - cameraYOffset;

	// Scroll down (player moving up)
	if (screenY < screenTopThreshold) {
		float maxOffset = (float)-LevelTop / 64;
		if (cameraYOffset < maxOffset) {
			cameraYOffset += 0.1f;
			if (cameraYOffset > maxOffset) cameraYOffset = maxOffset;
			LevelExitBottom -= cameraYOffset * 64;
			return { true, true };
		}
	}

	// Scroll up (player moving down)
	if (screenY > screenBottomThreshold) {
		if (cameraYOffset > (float)-LevelBottom) {
			cameraYOffset -= 0.1f;
			if (cameraYOffset < (float)(-LevelBottom + SCREENHEIGHT) / 64.0f) {
				cameraYOffset = (float)(-LevelBottom + SCREENHEIGHT) / 64.0f;
			}
			LevelExitBottom -= cameraYOffset * 64;
			return { true, false };
		}
		else {
			return { false, false };
		}
	}
	if (yChecks < maxYChecks) {
		yChecks++;
	}
	else {
		doneTransitioningY = true;
	}
	return { false, false };
}
#pragma endregion

#pragma region DRAWING
void GameHandler::DrawPlayer(SDL_Renderer* renderer, SDL_Texture* playerCurrentLoadedSurface, SDL_FRect playerSrc, SDL_FRect playerDest, SDL_FRect SecondHBSrc) {
	SDL_RenderTexture(renderer, playerCurrentLoadedSurface, &playerSrc, &playerDest);
	if (DEBUG_COLLISION) {
		SDL_SetRenderDrawColor(renderer, 180, 0, 0, 255);
		SDL_RenderRect(renderer, &playerDest);
	}
}

void GameHandler::DrawEnemy(SDL_Renderer* renderer, SDL_Texture* enemyCurrentLoadedSurface, SDL_FRect enemySrc, SDL_FRect enemyDest, bool flipped) {
	if (enemyCurrentLoadedSurface != nullptr) {
		SDL_RenderTextureRotated(renderer, enemyCurrentLoadedSurface, &enemySrc, &enemyDest, 0, NULL, flipped ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
	}
}
void DrawOres(SDL_Renderer* renderer) {
	for (int i = 0; i < NUMBER_OF_ORES; i++) {
		if (ores[i] == nullptr) {
			continue;
		}

		SDL_FRect oreRect = *oreSrc[i];
		oreRect.x -= cameraXOffset * 64;
		oreRect.y += cameraYOffset * 64;

		SDL_RenderTexture(renderer, ores[i], NULL, &oreRect);
		if (debug_collision) {
			SDL_SetRenderDrawColor(renderer, 255, 165, 0, 128);
			SDL_RenderRect(renderer, &oreRect);
		}
	}
}

void GameHandler::DrawHB(SDL_Renderer* renderer) {
	SDL_RenderTexture(renderer, MainHealthBar, &srcRectMain, &destRectMain);
}

void GameHandler::DrawPlatforms(SDL_Renderer* renderer) {
	for (int i = 0; i < NUMBER_OF_PLATFORMS; i++) {
		if (platforms[i] == nullptr) {
			continue;
		}

		SDL_FRect destRect;
		destRect.h = (float)PSrc[i]->h;
		destRect.w = (float)PSrc[i]->w;
		destRect.x = (float)PSrc[i]->x - cameraXOffset * 64;
		destRect.y = (float)PSrc[i]->y + cameraYOffset * 64;

		SDL_RenderTexture(renderer, platforms[i], NULL, &destRect);

		if (DEBUG_COLLISION) {
			SDL_SetRenderDrawColor(renderer, 0, 0, 144, 255);
			SDL_RenderRect(renderer, &destRect);
		}
	}
}

void GameHandler::DrawBPlatforms(SDL_Renderer* renderer) {
	for (int i = 0; i < NUMBER_OF_BPLATFORMS; i++) {
		if (BPlatforms[i] == nullptr) {
			continue;
		}

		SDL_FRect destRect;
		destRect.h = (float)BPSrc[i]->h;
		destRect.w = (float)BPSrc[i]->w;
		destRect.x = (float)BPSrc[i]->x - cameraXOffset * 64;
		destRect.y = (float)BPSrc[i]->y + cameraYOffset * 64;

		SDL_RenderTexture(renderer, BPlatforms[i], NULL, &destRect);
	}
}

void drawCoins(SDL_Renderer* renderer) {
	for (int i = 0; i < NUMBER_OF_TINCOINS; i++) {
		if (tinCoins[i] == nullptr) {
			continue;
		}

		SDL_FRect destRect;
		destRect.h = coinInst[i]->CoinDest.h;
		destRect.w = coinInst[i]->CoinDest.w;
		destRect.x = coinInst[i]->CoinDest.x - cameraXOffset * 64;
		destRect.y = coinInst[i]->CoinDest.y + cameraYOffset * 64;

		SDL_RenderTexture(renderer, tinCoins[i], NULL, &destRect);
		if (debug_collision) {
			SDL_SetRenderDrawColor(renderer, 0, 255, 0, 128);
			SDL_RenderRect(renderer, &destRect);
		}
	}
}

void DrawText(SDL_Texture* textTexture, SDL_Renderer* renderer, SDL_FRect* textDestRect, SDL_FRect* textSrcRect) {
	SDL_RenderTexture(renderer, textTexture, nullptr, textDestRect);
}

void DrawIcon(SDL_Texture* CIcon, SDL_Renderer* renderer, SDL_FRect* CIDest) {
	SDL_RenderTexture(renderer, CIcon, NULL, CIDest);
}

void DrawSecondHealthBar(SDL_Renderer* renderer, SDL_Texture* secondHB, SDL_FRect SecondHBSrc) {
	SDL_RenderTexture(renderer, secondHB, NULL, &SecondHBSrc);
}

void DrawVignette(SDL_Renderer* renderer) {
	SDL_FRect destRect;
	destRect.x = 0;
	destRect.y = 0;
	destRect.w = 640;
	destRect.h = 512;
	SDL_RenderTexture(renderer, getVignetteIntensity(), NULL, &destRect);
}

void DrawDecorations(SDL_Renderer* renderer) {
	for (int i = 0; i < decors.size(); i++) {
		SDL_FRect decorRect;
		decorRect.x = decors[i].x - cameraXOffset * 64 + decorindex[decors[i].d_id].xOffset;
		decorRect.y = decors[i].y + cameraYOffset * 64 - decorindex[decors[i].d_id].yOffset;
		decorRect.w = decorindex[decors[i].d_id].w;
		decorRect.h = decorindex[decors[i].d_id].h;
		SDL_RenderTexture(renderer, decors[i].broken ? decorindex[decors[i].d_id].d_broken_text : decorindex[decors[i].d_id].d_text, NULL, &decorRect);
	}
}

void GameHandler::MainDraw(SDL_Renderer* renderer, SDL_Texture* playerCurrentLoadedSurface, SDL_FRect playerSrc, SDL_FRect playerDest, SDL_FRect SecondHBSrc, SDL_Texture* text, SDL_FRect textDest, SDL_FRect textSrc, SDL_Texture* CIcon, SDL_FRect* CIDest) {
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
	SDL_RenderClear(renderer);
	DrawBPlatforms(renderer);
	DrawDecorations(renderer);
	DrawPlayer(renderer, playerCurrentLoadedSurface, playerSrc, playerDest, SecondHBSrc);
	for (auto& enemyInst : enemies) {

		if (enemyInst.enemy == nullptr) {
			continue;
		}

		SDL_FRect screenRect;
		screenRect.x = enemyInst.enemy->enemyDest.x - cameraXOffset * 64;
		screenRect.y = enemyInst.enemy->enemyDest.y + cameraYOffset * 64;
		screenRect.h = enemyInst.enemy->enemyDest.h;
		screenRect.w = enemyInst.enemy->enemyDest.w;
		enemyInst.enemy->enemyDest = screenRect;

		DrawEnemy(renderer, enemyInst.enemy->enemyCurrentLoadedSurface, enemyInst.enemy->enemySrc, screenRect, enemyInst.enemy->flipped);

		if (DEBUG_COLLISION) {
			SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
			SDL_RenderRect(renderer, &screenRect);
			SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
			SDL_RenderRect(renderer, &enemyInst.enemy->enemyDest);
		}
	}
	DrawPlatforms(renderer);
	DrawOres(renderer);
	drawCoins(renderer);
	DrawSecondHealthBar(renderer, SecondaryHealthBar, SecondHBSrc);
	DrawHB(renderer);
	DrawText(text, renderer, &textDest, &textSrc);
	DrawIcon(CIcon, renderer, CIDest);
	DrawVignette(renderer);
	if (DEBUG_COLLISION) {
		SDL_SetRenderDrawColor(renderer, 125, 125, 125, 255);
		for (auto& rect : DebugRects) {
			SDL_RenderRect(renderer, &rect);
		}
	}
	DebugRects.clear();
	if (levelLoading) {
		SDL_FRect boxRect;
		boxRect.x = 0;
		boxRect.y = 0;
		boxRect.w = SCREENWIDTH;
		boxRect.h = SCREENHEIGHT;
		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
		SDL_RenderFillRect(renderer, &boxRect);
	}
	SDL_RenderPresent(renderer);
}

void GameHandler::RelieveTextures(SDL_Renderer* renderer, int money, int health, int path, int progress) {
	CanUpdate = false;
	SDL_RenderClear(renderer);

	// Platforms
	for (int i = 0; i < MAX_PLATFORMS; ++i) {
		if (platforms[i]) {
			SDL_DestroyTexture(platforms[i]);
			platforms[i] = nullptr;
		}
		if (PSrc[i]) { delete PSrc[i]; PSrc[i] = nullptr; }
	}
	NUMBER_OF_PLATFORMS = 0;

	// Background platforms
	for (int i = 0; i < MAX_BPLATFORMS; ++i) {
		if (BPlatforms[i]) {
			SDL_DestroyTexture(BPlatforms[i]);
			BPlatforms[i] = nullptr;
		}
		if (BPSrc[i]) { delete BPSrc[i]; BPSrc[i] = nullptr; }
	}
	NUMBER_OF_BPLATFORMS = 0;

	// Enemies
	for (int i = 0; i < enemyCount; ++i) {
		if (enemies[i].enemy) {
			enemies[i].enemy->cleanup(); // destroys enemy textures
			delete enemies[i].enemy;
			enemies[i].enemy = nullptr;
		}
	}
	enemyCount = 0;

	// Ores
	for (int i = 0; i < 180; ++i) {
		if (ores[i]) {
			SDL_DestroyTexture(ores[i]);
			ores[i] = nullptr;
		}
		if (oreSrc[i]) { delete oreSrc[i]; oreSrc[i] = nullptr; }
	}
	NUMBER_OF_ORES = 0;

	// Coins
	for (int i = 0; i < 500; ++i) {
		if (tinCoins[i]) {
			SDL_DestroyTexture(tinCoins[i]);
			tinCoins[i] = nullptr;
		}
		if (coinInst[i]) { delete coinInst[i]; coinInst[i] = nullptr; }
		tinCoinSrc[i] = {};
	}
	NUMBER_OF_TINCOINS = 0;

	for (int i = 0; i < decorindex.size(); i++) {
		SDL_DestroyTexture(decorindex[i].d_text);
	}
	SDL_DestroyTexture(vignette1);
	SDL_DestroyTexture(vignette2);
	SDL_DestroyTexture(vignette3);
	saveGame(money, health, path, progress);
}
#pragma endregion

#pragma region ENTITY MANAGEMENT
void GameHandler::GameUpdate(SDL_Renderer* renderer) {
	if (CanUpdate) {

		playerGame = GameHandler::playergame;
		SoundHandler::Instance().updateTracks();

		offsetX = cameraXOffset * 64;
		offsetY = cameraYOffset * 64;

		ColRen = renderer;
		debug_collision = DEBUG_COLLISION;
		if (loadTimer < maxLoadTimer && levelLoading) {
			loadTimer++;
		}
		else if (doneTransitioningY && levelLoading && playerLanded) {
			levelLoading = false;
		}
		if (!levelLoading) {
			for (size_t i = 0; i < enemies.size(); /* no ++i here */) {
				if (!enemies[i].enemy) {
					++i;
					continue;
				}

				enemies[i].enemy->handleCarrot(150, 1, playerGame, renderer, enemies[i].enemyID, cameraXOffset, cameraYOffset);

				if (enemies[i].enemyHealth <= 0 && !enemies[i].enemyDead) {
					enemies[i].enemy->ResetTimer();
					enemies[i].enemy->DeadCooldown = enemies[i].enemy->MaxDeadCooldown;
					enemies[i].enemyDead = true;
				}

				if (!enemies[i].enemy->Alive) {
					NUMBER_OF_TINCOINS += enemies[i].enemyCoinDrops;
					CreateCoin(enemies[i].enemy->carrotX, enemies[i].enemy->carrotY, 25, 25, renderer);
					delete enemies[i].enemy;
					enemies[i].enemy = nullptr;
					NUMBER_OF_ENTITIES--;
					enemyCount = NUMBER_OF_ENTITIES;

					enemies.erase(enemies.begin() + i);
					// don’t increment i, because erase shifts the next element into position i
				}
				else {
					++i; // only advance if nothing was erased
				}
			}

			for (int i = 0; i < NUMBER_OF_TINCOINS; i++) {

				if (tinCoins[i] == nullptr || coinInst[i] == nullptr) {
					continue;
				}

				coinInst[i]->handleCoin(coinInst[i]);
				SDL_FRect newDestC;
				newDestC.h = coinInst[i]->CoinH;
				newDestC.w = coinInst[i]->CoinW;
				newDestC.x = coinInst[i]->CoinX - cameraXOffset;
				newDestC.y = coinInst[i]->CoinY + cameraYOffset;
				tinCoinSrc[i] = newDestC;
			}
		}
	}
}

void GameHandler::CheckForEnemyHit(SDL_FRect pDest, bool flipped, Player &player) {
	
	for (int i = 0; i < enemyCount; ++i) {
		Enemy* enemyInst = enemies[i].enemy;

		if (enemyInst == nullptr) {
			continue;
		}

		enemyInst->handler(pDest, flipped, player);
	}
	return;
}

std::pair<bool, const char*> GameHandler::CheckForPlayerHit(bool flipped, const int damage, SDL_FRect pDest, SDL_Renderer* renderer) {
	bool hit_occured = false;
	const char* hitType = "Null";

	for (int i = 0; i < enemyCount; ++i) {

		if (enemies[i].enemy == nullptr) {
			continue;
		}

		if (enemies[i].enemy->checkForHitCarrotSide(pDest, flipped, "Death Stalker")) {
			if (!enemies[i].enemy->hurt && enemies[i].enemy->HurtCooldown == 0) {
				enemies[i].enemyHealth -= damage; 
				enemies[i].enemy->HurtCooldown = enemies[i].enemy->MaxHurtCooldown;
				enemies[i].enemy->hurt = true;
				hit_occured = true;
				hitType = "enemy";
				SoundHandler::Instance().playSFX(1, 0.4f);
				if (enemies[i].enemyID == enemy_ids.at("Rockapiller")) {
					std::uniform_int_distribution<> rockapillerSound(1, 2);
					int rockapiller_sound_id = rockapillerSound(gen);
					switch (rockapiller_sound_id) {
					case 1:
						SoundHandler::Instance().playSFX(3, 0.4f);
						break;
					case 2:
						SoundHandler::Instance().playSFX(4, 0.4f);
						break;
					}
				}
				else if (enemies[i].enemyID == enemy_ids.at("Death Stalker")) {
					SoundHandler::Instance().playSFX(5, 0.4f);
				}
			}
			if (enemies[i].enemyHealth <= 0 && !enemies[i].enemyDead) {
				enemies[i].enemy->hurt = false;
				enemies[i].enemy->HurtCooldown = 0;
				continue;
			}
		}
	}
	for (int i = 0; i < NUMBER_OF_ORES; i++) {
		if (ores[i] == nullptr) {
			continue;
		}
		SDL_FRect oreRect = *oreSrc[i];
		oreRect.x -= cameraXOffset * 64;
		oreRect.y += cameraYOffset * 64;
		SDL_FRect coinRect = *oreSrc[i];
		if (SDL_HasRectIntersectionFloat(&oreRect, &pDest)) {
			OreHealths[i] -= damage;
			SoundHandler::Instance().playSFX(6, 1.0f);
			if (OreHealths[i] <= 0) {
				SDL_DestroyTexture(ores[i]);
				ores[i] = nullptr;
				delete oreSrc[i];
				oreSrc[i] = nullptr;
				std::uniform_int_distribution<> coinAMNT(3, 10);
				int coins = coinAMNT(gen);
				NUMBER_OF_TINCOINS += coins;
				CreateCoin(coinRect.x, coinRect.y, 25, 25, renderer);
			}
			hitType = "tinOre";
			hit_occured = true;
		}
	}
	for (int i = 0; i < decors.size(); i++) {
		SDL_FRect decorRect;
		decorRect.x = decors[i].x - cameraXOffset * 64 + decorindex[decors[i].d_id].xOffset;
		decorRect.y = decors[i].y + cameraYOffset * 64 - decorindex[decors[i].d_id].yOffset;
		decorRect.h = decorindex[decors[i].d_id].h;
		decorRect.w = decorindex[decors[i].d_id].w;
		if (SDL_HasRectIntersectionFloat(&pDest, &decorRect)) {
			if (!decors[i].broken) {
				decors[i].broken = true;
			}
		}
	}

	return std::make_pair(hit_occured, hitType);
}

void GameHandler::CheckForCoinOverlap(SDL_FRect* pDest, SDL_Renderer* renderer) {
	bool Overlapped = false;
	int tinCoinsPickedUp = 0;
	for (int i = 0; i < NUMBER_OF_TINCOINS; i++) {
		if (tinCoins[i] == nullptr || coinInst[i] == nullptr) {
			continue;
		}
		SDL_FRect adjustedCoinRect;
		adjustedCoinRect.h = coinInst[i]->CoinDest.h;
		adjustedCoinRect.w = coinInst[i]->CoinDest.w;
		adjustedCoinRect.x = coinInst[i]->CoinDest.x - cameraXOffset * 64;
		adjustedCoinRect.y = coinInst[i]->CoinDest.y + cameraYOffset * 64;
		if (SDL_HasRectIntersectionFloat(pDest, &adjustedCoinRect) && !coinInst[i]->Invulnerable) {
			playerGame.adjustMoney();
			tinCoinsPickedUp++;
			SoundHandler::Instance().playSFX(7, 1.0f);
			Overlapped = true;
			SDL_DestroyTexture(tinCoins[i]);
			tinCoins[i] = nullptr;
			delete coinInst[i];
			coinInst[i] = nullptr;
		}
	}
	NUMBER_OF_TINCOINS -= tinCoinsPickedUp;
	return;
}
#pragma endregion