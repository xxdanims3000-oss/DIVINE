#pragma warning(disable : 4244)
#pragma warning(disable : 6001)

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
#include "HealthBar.h"
#include "PlatformManager.h"
#include "Tin_Coin.h"
#include "LevelDatas.h"
#include "sarfl.h"
#include "darkMatter.h"
#include "Item.h"
#include "Shopkeeper.h"
#pragma endregion

#pragma region VARIABLES, STRUCTS, AND CONTAINERS
SDL_Renderer* ColRen;

bool debug_collision = false;

int NUMBER_OF_ENTITIES = 0;
int NUMBER_OF_ORES = 0;
int NUMBER_OF_TINCOINS = 0;
int previousIndexEnemy = -1;
int previousIndexDecor = -1;
int OreIndex = 0;
int temp_d_entranceY = 0;
int temp_d_entranceX = 0;
int temp_u_entranceY = 0;
int temp_u_entranceX = 0;

int maxLoadTimer = 18;
int loadTimer = 0;

bool doneTransitioningY = false;
bool playerLanded = false;

int yChecks = 0;
int maxYChecks = 40;

int mapX = 1;
int mapY = 1;

char filePathBuffer[128] = {};

GameHandler SARFL_globals::gameHandler;

std::map<std::string, int> enemy_ids = { {"Death Stalker", 1}, {"Rockapiller", 2} };

// Enemies
struct EnemyStruct {
	Enemy* enemy;
	int enemyHealth = 0;
	bool enemyHurt = false;
	bool enemyDead = false;
	bool enemyCanCheckDead = false;
	float enemyX = 0.0f;
	float enemyY = 0.0f;
	int enemyID = 0;
	int enemyCoinDrops = 0;
};
std::vector<EnemyStruct> enemies = {};
std::string level = "";
// Other Classes
TinCoin* coinInst[500];
// Healths
int OreHealths[180] = {};
//Positions

//misc
int tinOrePositionsX[180] = {};
int tinOrePositionsY[180] = {};
int tinCoinPositionsX[500] = {};
int tinCoinPositionsY[500] = {};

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
SDL_FRect levelRight = {};
SDL_FRect levelLeft = {};

float player_spawn_x, player_spawn_y = 0.0f;

//Platforms
//int platformNumber = 0;
bool topPlat = true;
std::vector<SDL_FRect> PDest = {};
std::vector<SDL_FRect> PSrc = {};

//Ores
SDL_Texture* ores[180] = {};
SDL_FRect* oreSrc[180] = {};
SDL_Texture* tinCoins[500] = {};
SDL_FRect tinCoinSrc[500] = {};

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

int enemyCount = 0;

Player playerGame;

bool CanUpdate = false;

const float TILE_SIZE = 64.0f;

// Decoration

struct Decoration {
	int d_id = -1;
	bool breakable = false;
	bool broken = false;
	bool dropsItem = false;
	s_item droppedItem = {};
	int quantity = 0;
	int e_id = -1;
	int x = 0;
	int y = 0;
};

std::vector<Decoration> decors = {};

struct DecorStruct {
	SDL_Texture* d_text = nullptr;
	SDL_Texture* d_broken_text = nullptr;
	bool dropsItem = false;
	s_item droppedItem = {};
	int quantity = 0;
	float w = 0.0f;
	float h = 0.0f;
	float xOffset = 0.0f;
	float yOffset = 0.0f;
	int ID = -1;
	int e_ID = -1;
	float item_yOffset = 0.0f;
};
std::map<int, DecorStruct> decoration_index = {};
std::map<std::string, s_item> item_index = {};
#pragma endregion

#pragma region MISCELLANIOUS FUNCTIONS
void DebugDrawRect(SDL_Renderer* renderer, SDL_Rect rect, SDL_Color color)
{
	SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);
	SDL_FRect conv;
	conv.w = (float)rect.w;
	conv.h = (float)rect.h;
	conv.x = (float)rect.x;
	conv.y = (float)rect.y;
	SDL_RenderRect(renderer, &conv);
}

std::tuple<std::string, int, int, int> getEnemyInfo(int enemyIndex) {
	if (all_levels.find(level) != all_levels.end()) {
		for (int i2 = 0; i2 < all_levels[level].ed.enemy_ids.size(); i2++) {
			LevelData ld = all_levels[level];
			if (i2 == enemyIndex) {
				return std::make_tuple(ld.ed.enemy_names[i2], ld.ed.enemy_ids[i2], ld.ed.enemy_healths[i2], ld.ed.enemy_coins[i2]);
			}
		}
	}
}

DecorStruct getDecorInfo(int decorIndex) {
	if (all_levels.find(level) != all_levels.end()) {
		LevelData ld = all_levels[level];
		for (auto& decor : ld.decor_ids) {
			if (decor.second == decorIndex && decoration_index.find(decor.first) != decoration_index.end()) {
				DecorStruct new_decor = decoration_index[decor.first];
				return new_decor;
			}
		}
	}
	return {};
}

SDL_Texture* getVignetteIntensity() {
	if (all_levels.find(level) != all_levels.end()) {
		switch (all_levels[level].vignetteIntensity) {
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

void GameHandler::toggleYTrans() {
	playerLanded = true;
}
#pragma endregion

#pragma region SAVING
void saveGame(saveStruct save_data) {
	std::ofstream saveFile("saves.txt");
	std::ofstream inventoryFile("inventory_data.txt");

	saveFile << mapX << std::endl;
	saveFile << mapY << std::endl;
	if (save_data.health > 0) {
		saveFile << save_data.money << std::endl;
	}
	else {
		saveFile << "0" << std::endl;
	}
	saveFile << save_data.health << std::endl;
	saveFile << save_data.path << std::endl;
	saveFile << save_data.progress;

	for (std::pair<std::string, int>& item : save_data.items) {
		inventoryFile << item.first << std::endl;
		inventoryFile << item.second << std::endl;
	}

	saveFile.close();
	inventoryFile.close();
}

void GameHandler::getInventorySaveData(Player& player) {
	std::ifstream inventoryFile("inventory_data.txt");

	std::string line = "";

	std::vector<std::pair<std::string, int>> inv_items = {};

	bool name_line = true;
	std::string name = "";
	int quant = 0;
	if (inventoryFile.is_open()) {
		while (std::getline(inventoryFile, line)) {
			if (name_line) {
				name = line;
			}
			else {
				quant = std::stoi(line);
				inv_items.push_back({ name, quant });
				name = "";
				quant = 0;
			}
			name_line = !name_line;
		}
	}
	else {
		inv_items = {};
	}

	for (std::pair<std::string, int>& item : inv_items) {
		s_item itemToAdd = {};
		if (item_index.find(item.first) != item_index.end()) {
			itemToAdd = item_index[item.first];
		}
		for (int i = 0; i < item.second; i++) {
			player.addItemToInventory(itemToAdd);
		}
	}
	inventoryFile.close();
	return;
}

std::tuple<int, int, int, int> loadGame() {
	std::ifstream readFile("saves.txt");

	std::string line = "";

	int index = 0;

	int x = 0;
	int y = 0;
	int money = 0;
	int health = 0;
	int path = -1;
	int progress = 0;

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
	doneTransitioningX = false;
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
	PS.clearParticles();
	itemHandler.clearItems();
	shopkeeper.closeShop();
	for (size_t i = 0; i < enemies.size(); ) {
		enemies[i].enemy->cleanup();
		delete enemies[i].enemy;
		enemies.erase(enemies.begin() + i);
	}
}

void setMaps() {
	s_item crystalBundle;
	crystalBundle.sprite = ARFL.findTextureMemory("Crystal Bundle");
	crystalBundle.dest = { 0, 0, 25, 25 };
	crystalBundle.price = 20;
	crystalBundle.src = { 0 };
	s_item healingEssence;
	healingEssence.sprite = ARFL.findTextureMemory("Crystal Bundle");
	healingEssence.dest = { 0, 0, 25, 25 };
	healingEssence.price = 20;
	healingEssence.src = { 0 };
	decoration_index.insert({ 1, {ARFL.findTextureMemory("Crystal1"), ARFL.findTextureMemory("Crystal1Broken"), true, crystalBundle, 1, 64, 64, 0, 0, 1, 0, 66 } });
	item_index.insert({ "CrystalBundle", crystalBundle });
	item_index.insert({ "Healing Essence", healingEssence });
}

void allocateTextureMemoryOnStart() {
	#pragma region MISC
	ARFL.allocateTextureMemory("Vignette1", "assets/Foregrounds/Vignette_intensity_1.png");
	ARFL.allocateTextureMemory("Vignette2", "assets/Foregrounds/Vignette_intensity_2.png");
	ARFL.allocateTextureMemory("Vignette3", "assets/Foregrounds/Vignette_intensity_3.png");
	ARFL.allocateTextureMemory("Crystal1", "assets/decoration/open/Crystal1.png");
	ARFL.allocateTextureMemory("Crystal1Broken", "assets/decoration/open/breakables/Crystal1_Broken.png");
	ARFL.allocateTextureMemory("CrystalBundle", "assets/Items/Collectables/crystal_bundle.png");
	ARFL.allocateTextureMemory("Tinore", "assets/decoration/TinOre.png");
	ARFL.allocateTextureMemory("TinCoin", "assets/Items/Collectables/TinCoin.png");
	ARFL.allocateTextureMemory("Healing Essence", "assets/Items/Interactables/Healing_Essence.png");
	ARFL.allocateTextureMemory("SecondaryHB", "assets/UI/HealthBarSecondary.png");
	ARFL.allocateTextureMemory("Textbox", "assets/UI/TextBox.png");
	ARFL.allocateTextureMemory("Textbox Long", "assets/UI/TextBox_Long.png");
	SDL_SetTextureBlendMode(ARFL.findTextureMemory("Textbox"), SDL_BLENDMODE_BLEND);
	#pragma endregion

	#pragma region PLATFORMS
	ARFL.allocateTextureMemory("Platforms_AM", "assets/Platforms/Platforms_AM.png");
	#pragma endregion

	#pragma region PLAYER
	ARFL.allocateTextureMemory("JumpN", "assets/Player/Normal/Normal_Jump_SS_DIVINE.png");
	ARFL.allocateTextureMemory("JumpF", "assets/Player/Flipped/Flipped_Jump_SS_DIVINE.png");
	ARFL.allocateTextureMemory("FallN", "assets/Player/Normal/Normal_Fall_SS_DIVINE.png");
	ARFL.allocateTextureMemory("FallF", "assets/Player/Flipped/Flipped_Fall_SS_DIVINE.png");
	ARFL.allocateTextureMemory("WalkN", "assets/Player/Normal/Normal_Movement_SS_DIVINE.png");
	ARFL.allocateTextureMemory("WalkF", "assets/Player/Flipped/Flipped_Movement_SS_DIVINE.png");
	ARFL.allocateTextureMemory("AttackN", "assets/Player/Normal/Normal_Attack_SS_DIVINE.png");
	ARFL.allocateTextureMemory("AttackF", "assets/Player/Flipped/Flipped_Attack_SS_DIVINE.png");
	ARFL.allocateTextureMemory("IdleN", "assets/Player/Normal/Normal_Idle_SS_DIVINE.png");
	ARFL.allocateTextureMemory("IdleF", "assets/Player/Flipped/Flipped_Idle_SS_DIVINE.png");
	ARFL.allocateTextureMemory("moneyTexture", "assets/Items/TinCoin.png");
	#pragma endregion

	#pragma region ENEMIES
	ARFL.allocateTextureMemory("DeathStalkerWalk", "assets/Enemies/Death Stalker/Normal_Movement_SS_DeathStalker.png");
	ARFL.allocateTextureMemory("DeathStalkerHurt", "assets/Enemies/Death Stalker/Normal_Hurt_SS_DeathStalker.png");
	ARFL.allocateTextureMemory("DeathStalkerDead", "assets/Enemies/Death Stalker/Normal_Dead_SS_DeathStalker.png");
	ARFL.allocateTextureMemory("DeathStalkerAttack", "assets/Enemies/Death Stalker/Normal_Attack_SS_DeathStalker.png");
	ARFL.allocateTextureMemory("RockapillerWalk", "assets/Enemies/Rockapiller/Normal_Movement_SS_Rockapiller.png");
	ARFL.allocateTextureMemory("RockapillerHurt", "assets/Enemies/Rockapiller/Normal_Hurt_SS_Rockapiller.png");
	ARFL.allocateTextureMemory("RockapillerDead", "assets/Enemies/Rockapiller/Normal_Dead_SS_Rockapiller.png");
	ARFL.allocateTextureMemory("RockapillerAttack", "assets/Enemies/Rockapiller/Normal_Attack_SS_Rockapiller.png");
	#pragma endregion

	#pragma region LEVEL
	ARFL.allocateTextureMemory("foreTCWide", "assets/foregrounds/TC_foreground_wide.png");
	ARFL.allocateTextureMemory("foreTC", "assets/foregrounds/TC_foreground_generic.png");
	ARFL.allocateTextureMemory("backTC", "assets/backgrounds/TC_background_generic.png");
	ARFL.allocateTextureMemory("backTCTall", "assets/backgrounds/TC_background_tall.png");
	ARFL.allocateTextureMemory("foreTCTall", "assets/foregrounds/TC_foreground_tall.png");
	#pragma endregion
}

void addAtlasPositions() {
	#pragma region PLATFORMS
	ARFL.addPositionToAtlas("1111", { 0, 0, 63, 62 });
	ARFL.addPositionToAtlas("1110", { 64, 0, 63, 62 });
	ARFL.addPositionToAtlas("1101", { 128, 0, 63, 62 });
	ARFL.addPositionToAtlas("1100", { 192, 0, 63, 62 });
	ARFL.addPositionToAtlas("1011", { 0, 64, 63, 62 });
	ARFL.addPositionToAtlas("1010", { 64, 64, 63, 62 });
	ARFL.addPositionToAtlas("1001", { 128, 64, 63, 62 });
	ARFL.addPositionToAtlas("1000", { 192, 64, 63, 62 });
	ARFL.addPositionToAtlas("0111", { 0, 128, 63, 62 });
	ARFL.addPositionToAtlas("0110", { 64, 128, 63, 62 });
	ARFL.addPositionToAtlas("0101", { 128, 128, 63, 62 });
	ARFL.addPositionToAtlas("0100", { 192, 128, 63, 62 });
	ARFL.addPositionToAtlas("0011", { 0, 192, 63, 62 });
	ARFL.addPositionToAtlas("0010", { 64, 192, 63, 62 });
	ARFL.addPositionToAtlas("0001", { 128, 192, 63, 62 });
	ARFL.addPositionToAtlas("0000", { 192, 192, 63, 62 });
	ARFL.addPositionToAtlas("BackPlat", { 0, 256, 63, 63 });
	#pragma endregion
}

void setValuesOnStart() {
	vignette1 = ARFL.findTextureMemory("Vignette1");
	vignette2 = ARFL.findTextureMemory("Vignette2");
	vignette3 = ARFL.findTextureMemory("Vignette3");
	if (all_levels.find(level) != all_levels.end()) {
		maxYChecks = all_levels[level].maxYChecks;
	}
	for (int i = 0; i < NUMBER_OF_ENTITIES; ++i) {
		if (enemies[i].enemy == nullptr) {
			continue;
		}
		enemies[i].enemy->carrotX = enemies[i].enemyX;
		enemies[i].enemy->carrotY = enemies[i].enemyY;
		enemies[i].enemy->Alive = true;
		enemies[i].enemy->SetUp(enemies[i].enemyID);
	}
	enemyCount = NUMBER_OF_ENTITIES;
	CanUpdate = true;
	return;
}

void GameHandler::setValuesNChange() {
	if (all_levels.find(level) != all_levels.end()) {
		maxYChecks = all_levels[level].maxYChecks;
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
		enemies[i].enemy->SetUp(enemies[i].enemyID);
	}
	enemyCount = NUMBER_OF_ENTITIES;
	CanUpdate = true;
}

#pragma endregion

#pragma region LEVEL
void CleanLevel() {
	PDest.clear();
	PSrc.clear();

	// Enemies
	for (int i = 0; i < enemies.size(); ++i) {
		if (enemies[i].enemy) { enemies[i].enemy->cleanup(); delete enemies[i].enemy; enemies[i].enemy = nullptr; }
		enemies[i].enemyHealth = 0;
	}
	NUMBER_OF_ENTITIES = 0;

	// Ores
	for (int i = 0; i < 180; ++i) {
		if (ores[i]) { ores[i] = nullptr; }
		if (oreSrc[i]) { delete oreSrc[i]; oreSrc[i] = nullptr; }
		OreHealths[i] = 0;
	}
	NUMBER_OF_ORES = 0;

	// Coins
	for (int i = 0; i < 500; ++i) {
		if (tinCoins[i]) { tinCoins[i] = nullptr; }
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
	PDest.clear();
	PSrc.clear();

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
	SDL_FRect newDestRect;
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
	for (SDL_FRect &dest : PDest) {
		SDL_FRect adjustedPlatformRect;
		adjustedPlatformRect.x = dest.x - static_cast<int>(cameraXOffset * TILE_SIZE);
		adjustedPlatformRect.y = dest.y + static_cast<int>(cameraYOffset * TILE_SIZE);
		adjustedPlatformRect.w = dest.w;
		adjustedPlatformRect.h = dest.h;
		if (SDL_HasRectIntersectionFloat(&newDestRect, &adjustedPlatformRect)) {
			Overlapped = true;
			return std::make_pair(Overlapped, adjustedPlatformRect.x);
		}
	}
	return std::make_pair(false, 0);
}

std::pair<bool, int> GameHandler::CheckForMiscPlatformOverlapX(SDL_FRect dest, bool NeedsHalved, bool flipped)
{
	bool Overlapped = false;
	SDL_FRect newDestRect;

	newDestRect.w = dest.w / 2;
	newDestRect.h = dest.h - 20;
	if (flipped) {
		newDestRect.x = dest.x + dest.w - newDestRect.w;
	}
	else {
		newDestRect.x = dest.x;
	}
	newDestRect.y = dest.y;


	for (SDL_FRect &dest : PDest) {

		SDL_FRect adjustedPlatformRect;
		adjustedPlatformRect.x = dest.x;
		adjustedPlatformRect.y = dest.y;
		adjustedPlatformRect.w = dest.w;
		adjustedPlatformRect.h = dest.h;

		if (SDL_HasRectIntersectionFloat(&newDestRect, &adjustedPlatformRect)) {
			return std::make_pair(true, adjustedPlatformRect.x);
		}
	}

	return std::make_pair(false, 0);
}


std::pair<bool, int> GameHandler::CheckForPlayerPlatformOverlap(SDL_FRect playerDest, int velocityY) {
	SDL_FRect FPDest;
	FPDest.h = playerDest.h / 2;
	FPDest.w = playerDest.w - 55;
	FPDest.x = playerDest.x + 31;
	FPDest.y = playerDest.y + FPDest.h * 2;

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
	for (SDL_FRect dest : PDest) {
		SDL_FRect adjustedPlatformRect;
		adjustedPlatformRect.x = dest.x - static_cast<int>(cameraXOffset * TILE_SIZE);
		adjustedPlatformRect.y = dest.y + static_cast<int>(cameraYOffset * TILE_SIZE);
		adjustedPlatformRect.w = dest.w;
		adjustedPlatformRect.h = dest.h;
		if (SDL_HasRectIntersectionFloat(&FPDest, &adjustedPlatformRect) && !SDL_HasRectIntersectionFloat(&FHeadBox, &adjustedPlatformRect)) {
			Overlapped = true;
			return std::make_pair(true, adjustedPlatformRect.y);
		}
		else if (SDL_HasRectIntersectionFloat(&FHeadBox, &adjustedPlatformRect)) {
			return std::make_pair(true, 1);
		}
	}
	if (!Overlapped) {
		return std::make_pair(false, 1000);
	}
}

std::pair<bool, int> GameHandler::CheckForMiscPlatformYOverlap(SDL_FRect Dest) {
	SDL_FRect newMDest;
	newMDest.h = Dest.h;
	newMDest.w = Dest.w;
	newMDest.x = Dest.x;
	newMDest.y = Dest.y + newMDest.h;

	bool overlapped = false;
	int bestY = 1000;
	for (SDL_FRect dest : PDest) {
		SDL_FRect adjustedPlatformRect;
		adjustedPlatformRect.x = dest.x;
		adjustedPlatformRect.y = dest.y;
		adjustedPlatformRect.w = dest.w;
		adjustedPlatformRect.h = dest.h;
		if (SDL_HasRectIntersectionFloat(&newMDest, &adjustedPlatformRect)) {
			overlapped = true;
			if (dest.y < bestY) {
				bestY = (int)dest.y;
			}
		}
	}
	return std::make_pair(overlapped, bestY);
}
#pragma endregion

#pragma region LEVEL, READING, & CREATION
void PManager::CreatePlatform(int X, int Y, int XSize, int YSize) {
	if (topPlat) {
		PSrc.push_back({ 78, 0, 64, 64 });
	}
	else {
		PSrc.push_back({ 0, 0, 64, 64 });
	}
	SDL_FRect dest;
	dest.x = (float)X;
	dest.y = (float)Y;
	dest.w = (float)XSize;
	dest.h = (float)YSize;
	PDest.push_back(dest);
}

void CreateOre(int x, int y, int XSize, int YSize) {
	if (NUMBER_OF_ORES >= 180) return;
	int i = NUMBER_OF_ORES;

	ores[i] = ARFL.findTextureMemory("Tinore");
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

void CreateCoin(int x, int y, int XSize, int YSize) {
	for (int i = 0; i < NUMBER_OF_TINCOINS; i++) {
		coinInst[i] = nullptr;
		coinInst[i] = new TinCoin();
		coinInst[i]->CoinX = x;
		coinInst[i]->CoinY = y;
		coinInst[i]->CoinW = XSize;
		coinInst[i]->CoinH = YSize;
		tinCoins[i] = nullptr;
		tinCoins[i] = ARFL.findTextureMemory("TinCoin");
		std::uniform_int_distribution<> velX(-10, 10);
		std::uniform_int_distribution<> velY(-10, 10);
		coinInst[i]->VelocityX = velX(gen);
		coinInst[i]->VelocityY = velY(gen);
		coinInst[i]->handleCoin(coinInst[i]);
	}
}

void PManager::ProcessTileCharacter(char tileChar, int x, int y, int verticleOffset, bool surroundingCheck) {
    float pixelX = x * TILE_SIZE;
    float pixelY = y * TILE_SIZE + verticleOffset;

	switch (tileChar) {
	case '#':
		if (!surroundingCheck) {
			CreatePlatform(pixelX, pixelY, 64, 64);
		}
		else {
			topPlat = false;
		}
		break;
	case '-':
		if (!surroundingCheck) {
			CreatePlatform(pixelX, pixelY - 32, 64, 32);
		}
		else {
			topPlat = false;
		}
		break;
	case '_':
		if (!surroundingCheck) {
			CreatePlatform(pixelX, pixelY + 16, 64, 32);
		}
		else {
			topPlat = false;
		}
		break;
	case '.':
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
		}
		break;
	case 'P':
		if (!surroundingCheck) {
			player_spawn_x = pixelX;
			player_spawn_y = pixelY;
		}
		break;
	case '*':
		if (!surroundingCheck) {
			CreateOre(pixelX, pixelY, 64, 64);
		}
		break;
	case 'V':
		if (!surroundingCheck) {
			LevelExitBottom = pixelY;
		}
		break;
	case '^':
		if (!surroundingCheck) {
			LevelExitTop = pixelY + 64;
		}
		break;
	case 'D':
		if (!surroundingCheck) {
			temp_d_entranceX = pixelX;
			temp_d_entranceY = pixelY;
		}
		break;
	case 'U':
		if (!surroundingCheck) {
			temp_u_entranceX = pixelX;
			temp_u_entranceY = pixelY;
		}
		break;
	case 'S':
		if (!surroundingCheck) {
			shopkeeper.openShop({ pixelX, pixelY - 200 + 64, 100, 200 });
		}
		break;
	case '/': {
		if (!surroundingCheck && all_levels.find(level) != all_levels.end()) {
			int nextIndex = previousIndexDecor + 1;
			LevelData ld;
			ld = all_levels[level];
			if (nextIndex < ld.decor_ids.size()) {
				DecorStruct decor_info;
				if (getDecorInfo(nextIndex).ID != -1) {
					decor_info = getDecorInfo(nextIndex);
				}
				previousIndexDecor = nextIndex;
				Decoration decor;
				decor.d_id = decor_info.ID;
				decor.breakable = decor_info.d_broken_text ? true : false;
				decor.e_id = decor_info.e_ID;
				decor.dropsItem = decor_info.dropsItem;
				decor.droppedItem = decor_info.droppedItem;
				decor.x = static_cast<int>(pixelX);
				decor.y = static_cast<int>(pixelY);
				decor.broken = false;
				decors.push_back(decor);
			}

		}
		else if (all_levels.find(level) == all_levels.end()) {
			std::cout << "ERROR FINDING " << level << " IN ALL_LEVELS!\n";
		}
		break;
	}
	case '1': {
		if (!surroundingCheck && all_levels.find(level) != all_levels.end()) {
			int nextIndex = previousIndexEnemy + 1;
			LevelData ld = all_levels[level];
			if (nextIndex < ld.ed.enemy_ids.size()) {
				auto [name, id, health, coins] = getEnemyInfo(nextIndex);
				previousIndexEnemy = nextIndex;
				enemies.push_back({ new Enemy, health, false, false, true, pixelX, pixelY, id, coins });
				NUMBER_OF_ENTITIES++;
			}
			else {
				SDL_Log("Warning: too many enemy tiles for defined enemies");
			}

		}
		else if (all_levels.find(level) == all_levels.end()) {
			std::cout << "ERROR FINDING " << level << " IN ALL_LEVELS!\n";
		}
		break;
	}
	}
}

void GameHandler::ReadLevelText(const char* filePath) {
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
			topPlat = true;
			char upTileChar;
			if (tileY > 0) {
				upTileChar = lines[tileY - 1][i];
			}

			if (upTileChar) {
				pManager.ProcessTileCharacter(upTileChar, static_cast<int>(i), tileY, verticleOffset, true);
			}
			// Process the current tile normally (no surroundingCheck).
			pManager.ProcessTileCharacter(tileChar, static_cast<int>(i), tileY, verticleOffset, false);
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

void GameHandler::ChangeLevel(int deltaX, int deltaY) {
	cleanValues();
	mapX += deltaX;
	mapY += deltaY;
	level = std::to_string(mapY) + "-" + std::to_string(mapX);
	CleanLevel();
	LoadMap();
	ReadLevelText(filePathBuffer);
	std::cout << level << std::endl;
	setValuesNChange();
}

std::pair<bool, int> GameHandler::TouchingRightEdge(SDL_FRect PdestRect) {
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

std::pair<bool, int> GameHandler::TouchingLeftEdge(SDL_FRect PdestRect) {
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
#pragma endregion

#pragma region CAMERA
bool GameHandler::ChangeCameraOffsetFront(float deltaX) {
	if (XScrollingLevel == true) { 
		if (cameraXOffset * 64 >= LevelEnd - (cameraXOffset + 620)) {
			doneTransitioningX = true;
			return false;
		}
		cameraXOffset += deltaX * delta_time;
		return true;
	}
	else {
		doneTransitioningX = true;
		return false;
	}
}

bool GameHandler::ChangeCameraOffsetBack(float deltaX) {
	if (XScrollingLevel == true) {
		if (cameraXOffset * 64 <= 0) {
			doneTransitioningX = true;
			return false;
		}
		cameraXOffset -= deltaX * delta_time;
		return true;
	}
	else {
		doneTransitioningX = true;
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
			cameraYOffset += 6.0f * delta_time;
			if (cameraYOffset > maxOffset) cameraYOffset = maxOffset;
			LevelExitBottom -= cameraYOffset * 64;
			return { true, true };
		}
	}

	// Scroll up (player moving down)
	if (screenY > screenBottomThreshold) {
		if (all_levels.find(level) != all_levels.end()) {
			if (all_levels[level].zero_scroll) {
				if (cameraYOffset > 0.0f) {
					cameraYOffset -= 6.0f * delta_time;
					if (cameraYOffset < 0.0f) {
						cameraYOffset = 0.0f;
					}
					LevelExitBottom -= cameraYOffset * 64;
					return { true, false };
				}
				else {
					return { false, false };
				}
			}
			else {
				if (cameraYOffset > (float)-LevelBottom) {
					cameraYOffset -= 6.0f * delta_time;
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
void GameHandler::DrawPlayer(SDL_Texture* playerCurrentLoadedSurface, SDL_FRect playerSrc, SDL_FRect playerDest, SDL_FRect SecondHBSrc) {
	ARFL.addTextureToRenderList({ playerCurrentLoadedSurface, playerDest, playerSrc }, MIDDLE);
	if (DEBUG_COLLISION) {
		SDL_SetRenderDrawColor(renderer, 180, 0, 0, 255);
		SDL_RenderRect(renderer, &playerDest);
	}
}

void GameHandler::DrawEnemy(SDL_Texture* enemyCurrentLoadedSurface, SDL_FRect enemySrc, SDL_FRect enemyDest, bool flipped) {
	if (enemyCurrentLoadedSurface != nullptr) {
		ARFL.addTextureToRenderList({ enemyCurrentLoadedSurface, enemyDest, enemySrc, flipped ? true : false }, MIDDLE);
	}
}

void DrawOres() {
	for (int i = 0; i < NUMBER_OF_ORES; i++) {
		if (ores[i] == nullptr) {
			continue;
		}

		SDL_FRect oreRect = *oreSrc[i];
		oreRect.x -= cameraXOffset * 64;
		oreRect.y += cameraYOffset * 64;

		ARFL.addTextureToRenderList({ ores[i], oreRect, {} }, MIDDLE);
		if (debug_collision) {
			SDL_SetRenderDrawColor(renderer, 255, 165, 0, 128);
			SDL_RenderRect(renderer, &oreRect);
		}
	}
}

void GameHandler::DrawHB() {
	ARFL.addTextureToRenderList({ MainHealthBar, destRectMain, srcRectMain }, TOP);
}

void GameHandler::DrawPlatforms() {
	int i = 0;
	for (SDL_FRect dest : PDest) {

		SDL_FRect destRect;
		destRect.h = dest.h;
		destRect.w = dest.w;
		destRect.x = dest.x - cameraXOffset * 64;
		destRect.y = dest.y + cameraYOffset * 64;

		ARFL.addTextureToRenderList({ ARFL.findTextureMemory("Platforms_AM"), destRect, PSrc[i]}, MIDDLE);

		if (DEBUG_COLLISION) {
			SDL_SetRenderDrawColor(renderer, 0, 0, 144, 255);
			SDL_RenderRect(renderer, &destRect);
		}
		i++;
	}
}

void drawCoins() {
	for (int i = 0; i < NUMBER_OF_TINCOINS; i++) {
		if (tinCoins[i] == nullptr) {
			continue;
		}

		SDL_FRect destRect;
		destRect.h = coinInst[i]->CoinDest.h;
		destRect.w = coinInst[i]->CoinDest.w;
		destRect.x = coinInst[i]->CoinDest.x - cameraXOffset * 64;
		destRect.y = coinInst[i]->CoinDest.y + cameraYOffset * 64;

		ARFL.addTextureToRenderList({ tinCoins[i], destRect, {} }, MIDDLE);
		if (debug_collision) {
			SDL_SetRenderDrawColor(renderer, 0, 255, 0, 128);
			SDL_RenderRect(renderer, &destRect);
		}
	}
}

void DrawText(SDL_Texture* textTexture, SDL_FRect textDestRect, SDL_FRect* textSrcRect) {
	ARFL.addTextureToRenderList({ textTexture, textDestRect, {}}, TOP);
}

void DrawIcon(SDL_Texture* CIcon, SDL_FRect CIDest) {
	ARFL.addTextureToRenderList({ CIcon, CIDest, {} }, TOP);
}

void DrawSecondHealthBar(SDL_Texture* secondHB, SDL_FRect SecondHBSrc) {
	ARFL.addTextureToRenderList({ secondHB, SecondHBSrc, {} }, MIDDLETOP);
}

void DrawVignette() {
	SDL_FRect destRect;
	destRect.x = 0;
	destRect.y = 0;
	destRect.w = 640;
	destRect.h = 512;
	ARFL.addTextureToRenderList({ getVignetteIntensity(), destRect, {} }, TOP);
}

void DrawDecorations() {
	for (Decoration& decor : decors) {
		SDL_FRect decorRect;
		decorRect.x = decor.x - cameraXOffset * 64 + decoration_index[decor.d_id].xOffset;
		decorRect.y = decor.y + cameraYOffset * 64 - decoration_index[decor.d_id].yOffset;
		decorRect.w = decoration_index[decor.d_id].w;
		decorRect.h = decoration_index[decor.d_id].h;
		ARFL.addTextureToRenderList({ decor.broken ? decoration_index[decor.d_id].d_broken_text : decoration_index[decor.d_id].d_text , decorRect, {} }, MIDDLE);
	}
}

void drawLevel() {
	if (all_levels.find(level) != all_levels.end()) {
		std::pair<std::string, SDL_FRect> fg = all_levels.at(level).fg;
		std::pair<std::string, SDL_FRect> bg = all_levels.at(level).bg;
		SDL_Texture* fgT = ARFL.findTextureMemory(fg.first);
		SDL_Texture* bgT = ARFL.findTextureMemory(all_levels.at(level).bg.first);
		SDL_FRect FGdest = fg.second;
		FGdest.x -= cameraXOffset * 78;
		if (YScrollingLevel) {
			FGdest.y = (FGdest.y - FGdest.h + SCREENHEIGHT) + cameraYOffset * 50;
		}
		SDL_FRect BGdest = bg.second;
		BGdest.x -= cameraXOffset * 20;
		if (YScrollingLevel) {
			BGdest.y = (BGdest.y - BGdest.h + SCREENHEIGHT) + cameraYOffset * 32;
		}
		ARFL.addTextureToRenderList({ fgT, FGdest, {} }, MIDDLETOP);
		ARFL.addTextureToRenderList({ bgT, BGdest, {} }, BOTTOM);
	}
}

void GameHandler::MainDraw(SDL_Texture* playerCurrentLoadedSurface, SDL_FRect playerSrc, SDL_FRect playerDest, SDL_FRect SecondHBSrc, SDL_Texture* text, SDL_FRect textDest, SDL_FRect textSrc, SDL_Texture* CIcon, SDL_FRect CIDest) {
	drawLevel();
	DrawDecorations();
	DrawPlayer(playerCurrentLoadedSurface, playerSrc, playerDest, SecondHBSrc);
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

		DrawEnemy(enemyInst.enemy->enemyCurrentLoadedSurface, enemyInst.enemy->enemySrc, screenRect, enemyInst.enemy->flipped);

		if (DEBUG_COLLISION) {
			SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
			SDL_RenderRect(renderer, &screenRect);
			SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
			SDL_RenderRect(renderer, &enemyInst.enemy->enemyDest);
		}
	}
	DrawPlatforms();
	DrawOres();
	drawCoins();
	if (shopkeeper.OnLevel) {
		shopkeeper.handleKeeper();
	}
	DrawSecondHealthBar(SecondaryHealthBar, SecondHBSrc);
	DrawHB();
	DrawText(text, textDest, &textSrc);
	DrawIcon(CIcon, CIDest);
	DrawVignette();
	itemHandler.HandleItem(cameraXOffset, cameraYOffset);
	if (DEBUG_COLLISION) {
		for (auto& rect : DebugRects) {
			ARFL.addFRectToRenderList(rect, { 125, 125, 125, 125 }, TOP);
		}
	}
	DebugRects.clear();
	if (levelLoading) {
		SDL_FRect boxRect;
		boxRect.x = 0;
		boxRect.y = 0;
		boxRect.w = SCREENWIDTH;
		boxRect.h = SCREENHEIGHT;
		ARFL.addFRectToRenderList(boxRect, { 0, 0, 0, 255 }, TOP);
	}
	ARFL.renderAll();
}
#pragma endregion

#pragma region ENTITY MANAGEMENT

void GameHandler::CheckForEnemyHit(SDL_FRect pDest, bool flipped, Player &player) {
	if (CanUpdate && !levelLoading) {
		for (int i = 0; i < enemyCount; ++i) {
			Enemy* enemyInst = enemies[i].enemy;

			if (enemyInst == nullptr) {
				continue;
			}

			enemyInst->handler(pDest, flipped, player);
		}
		return;
	}
}

std::pair<bool, const char*> GameHandler::CheckForPlayerHit(bool flipped, const int damage, SDL_FRect pDest) {
	bool hit_occured = false;
	const char* hitType = "Null";
	if (CanUpdate && !levelLoading) {
		for (int i = 0; i < enemyCount; ++i) {

			if (enemies[i].enemy == nullptr) {
				continue;
			}

			if (enemies[i].enemy->checkForHitCarrotSide(pDest, flipped, "Death Stalker")) {
				if (!enemies[i].enemy->hurt && enemies[i].enemy->HurtCooldown <= 0) {
					enemies[i].enemyHealth -= damage;
					enemies[i].enemy->HurtCooldown = enemies[i].enemy->MaxHurtCooldown;
					enemies[i].enemy->Frametimer = 0.0f;
					enemies[i].enemy->Currentframe = 0;
					enemies[i].enemy->hurt = true;
					hit_occured = true;
					hitType = "enemy";
					SH.playSFX(1, 0.4f * SARFL_globals::volumeMultiplier);
					if (enemies[i].enemyID == enemy_ids.at("Rockapiller")) {
						std::uniform_int_distribution<> rockapillerSound(1, 2);
						int rockapiller_sound_id = rockapillerSound(gen);
						switch (rockapiller_sound_id) {
						case 1:
							SH.playSFX(3, 0.2f * SARFL_globals::volumeMultiplier);
							break;
						case 2:
							SH.playSFX(4, 0.2f * SARFL_globals::volumeMultiplier);
							break;
						}
					}
					else if (enemies[i].enemyID == enemy_ids.at("Death Stalker")) {
						SH.playSFX(5, 0.4f);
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
				SH.playSFX(6, 1.0f * SARFL_globals::volumeMultiplier);
				if (OreHealths[i] <= 0) {
					ores[i] = nullptr;
					delete oreSrc[i];
					oreSrc[i] = nullptr;
					std::uniform_int_distribution<> coinAMNT(3, 10);
					int coins = coinAMNT(gen);
					NUMBER_OF_TINCOINS += coins;
					CreateCoin(coinRect.x, coinRect.y, 25, 25);
				}
				hitType = "tinOre";
				hit_occured = true;
			}
		}
		for (Decoration& decor: decors) {
			if (decor.breakable && !decor.broken) {
				SDL_FRect decorRect = {0};
				decorRect.x = decor.x - cameraXOffset * 64 + decoration_index[decor.d_id].xOffset;
				decorRect.y = decor.y + cameraYOffset * 64 - decoration_index[decor.d_id].yOffset;
				decorRect.h = decoration_index[decor.d_id].h;
				decorRect.w = decoration_index[decor.d_id].w;
				if (SDL_HasRectIntersectionFloat(&pDest, &decorRect)) {
					decor.broken = true;
					hitType = "decoration";
					hit_occured = true;
					if (decor.dropsItem) {
						std::cout << "dropping item!\n";
						SDL_FRect new_item_pos = decor.droppedItem.dest;
						new_item_pos.w = decor.droppedItem.dest.w;
						new_item_pos.h = decor.droppedItem.dest.h;
						new_item_pos.x = decor.x + decoration_index[decor.d_id].xOffset;
						new_item_pos.y = decor.y - new_item_pos.h + decoration_index[decor.d_id].item_yOffset;
						decor.droppedItem.dest = new_item_pos;
						s_item new_item;
						new_item.dest = new_item_pos;
						new_item.sprite = decor.droppedItem.sprite;
						new_item.src = decor.droppedItem.src;
						new_item.price = decor.droppedItem.price;
						itemHandler.AddNewItem(new_item);
					}
				}
			}
			else {
				continue;
			}
		}
	}
	return std::make_pair(hit_occured, hitType);
}

void GameHandler::CheckForCoinOverlap(SDL_FRect* pDest) {
	bool Overlapped = false;
	int tinCoinsPickedUp = 0;
	for (int i = 0; i < NUMBER_OF_TINCOINS; i++) {
		if (tinCoins[i] == nullptr || coinInst[i] == nullptr) {
			continue;
		}
		SDL_FRect adjustedCoinRect = {};
		adjustedCoinRect.h = coinInst[i]->CoinDest.h;
		adjustedCoinRect.w = coinInst[i]->CoinDest.w;
		adjustedCoinRect.x = coinInst[i]->CoinDest.x - cameraXOffset * 64;
		adjustedCoinRect.y = coinInst[i]->CoinDest.y + cameraYOffset * 64;
		if (SDL_HasRectIntersectionFloat(pDest, &adjustedCoinRect) && !coinInst[i]->Invulnerable) {
			playerGame.adjustMoney();
			tinCoinsPickedUp++;
			SH.playSFX(7, 0.6f * SARFL_globals::volumeMultiplier);
			Overlapped = true;
			tinCoins[i] = nullptr;
			delete coinInst[i];
			coinInst[i] = nullptr;
		}
	}
	NUMBER_OF_TINCOINS -= tinCoinsPickedUp;
	return;
}
#pragma endregion

#pragma region GAME MANAGEMENT
void GameHandler::GameUpdate(darkMatter& darkmatter, Player& player) {
	if (CanUpdate) {

		playerGame = GameHandler::playergame;
		SH.updateTracks();

		offsetX = cameraXOffset * 64;
		offsetY = cameraYOffset * 64;

		ColRen = renderer;
		debug_collision = DEBUG_COLLISION;
		if (loadTimer < maxLoadTimer && levelLoading) {
			loadTimer++;
		}
		else if (doneTransitioningY && levelLoading && playerLanded && doneTransitioningX) {
			levelLoading = false;
		}
		if (!levelLoading) {
			darkmatter.updateAttack(player);
			PS.UpdateParticlePositions();
			for (size_t i = 0; i < enemies.size();) {
				if (!enemies[i].enemy) {
					++i;
					continue;
				}

				enemies[i].enemy->handleCarrot(150, 1, playerGame, enemies[i].enemyID, cameraXOffset, cameraYOffset);

				if (enemies[i].enemyHealth <= 0 && !enemies[i].enemyDead) {
					enemies[i].enemy->ResetTimer();
					enemies[i].enemy->DeadCooldown = enemies[i].enemy->MaxDeadCooldown;
					enemies[i].enemyDead = true;
				}

				if (!enemies[i].enemy->Alive) {
					NUMBER_OF_TINCOINS += enemies[i].enemyCoinDrops;
					CreateCoin(enemies[i].enemy->carrotX, enemies[i].enemy->carrotY, 25, 25);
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

void GameHandler::closeGame(saveStruct save_details) {
	CanUpdate = false;
	SDL_RenderClear(renderer);

	PDest.clear();
	PSrc.clear();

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
	/*for (int i = 0; i < 180; ++i) {
		if (ores[i]) {
			ores[i] = nullptr;
		}
		if (oreSrc[i]) { delete oreSrc[i]; oreSrc[i] = nullptr; }
	}*/
	NUMBER_OF_ORES = 0;

	// Coins
	for (int i = 0; i < 500; ++i) {
		/*if (tinCoins[i]) {
			tinCoins[i] = nullptr;
		}*/
		if (coinInst[i]) { delete coinInst[i]; coinInst[i] = nullptr; }
		tinCoinSrc[i] = {};
	}
	NUMBER_OF_TINCOINS = 0;
	saveGame(save_details);
}

void sarfl_core::gameUpdate() {
	auto [leftClick, rightClick, MouseX, MouseY] = mouseDown(true);
	if (leftClick && !SARFL_globals::gameHandler.playergame.inventoryToggled) {
		itemHandler.HandleClick(MouseX.value(), MouseY.value());
		shopkeeper.OnClick(MouseX.value(), MouseY.value());
		shopkeeper.handleClick(MouseX.value(), MouseY.value());
	}

	SH.handleMusic();
	itemHandler.handleHover(MouseX.value(), MouseY.value());
	SARFL_globals::gameHandler.playergame.updatePlayer();
}

void sarfl_core::gameSetup() {
	auto [money, health, path, progress] = SARFL_globals::gameHandler.GameStart();
	SARFL_globals::gameHandler.playergame.setupPlayer(SARFL_globals::gameHandler.playergame, money, health, path, progress, player_spawn_x, player_spawn_y);
	HealthBar.Setup(SARFL_globals::gameHandler.playergame.PlayerHealth, SARFL_globals::gameHandler.playergame.MaxHealth);
	shopkeeper.setupShop();
	TTF_SetFontWrapAlignment(font, TTF_HORIZONTAL_ALIGN_CENTER);
}

void sarfl_core::gameClose() {
	SARFL_globals::gameHandler.playergame.cleansePlayer();
	HealthBar.Clean();
	shutdown();
}

std::tuple<int, int, int, int> GameHandler::GameStart() {
	cleanValues();
	allocateTextureMemoryOnStart();
	setMaps();
	auto [money, health, path, progress] = loadGame();
	level = std::to_string(mapY) + "-" + std::to_string(mapX);
	LoadMap();
	addAtlasPositions();
	ReadLevelText(filePathBuffer);
	std::cout << level << std::endl;
	setValuesOnStart();
	return { money, health, path, progress };
}
#pragma endregion