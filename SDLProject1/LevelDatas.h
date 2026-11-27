#pragma once
#include <string>
#include <unordered_map>
#include "sarfl.h"
#define LEVELDATAS_H

// A structure to hold the blueprint for all levels.
struct LevelData {
	// Background filepath
	std::pair<std::string, SDL_FRect> bg = { "", {} };
	// Foreground filepath
	std::pair<std::string, SDL_FRect> fg = { "", {} };
	// An enemy struct for organization and blueprints
	struct EnemyData {
		std::vector<int> enemy_ids = {};
		std::vector<std::string> enemy_names = {};
		std::vector<int> enemy_healths = {};
		std::vector<int> enemy_coins = {};
	} ed;

	std::vector<std::pair<int, int>> decor_ids = {};

	int vignetteIntensity = 0;

	int maxYChecks = 0;

	bool zero_scroll = true;
};

inline const LevelData l1_1{ {"backTC", {0, 0, 640, 480}}, { "foreTC", {0, 0, 640, 480} }, { { 1, 1 }, {"Death Stalker", "Death Stalker"}, {10, 10}, {10, 10} }, {}, 2 , 20, true };
inline const LevelData l1_2{ {"backTC", {0, 0, 2432, 768}}, { "foreTCWide", {0, 0, 2432, 768} }, {{2, 2, 2}, {"Rockapiller", "Rockapiller", "Rockapiller"},{5, 5, 5},{3, 3 ,3}},{{1, 0}}, 2, 20, true};
inline const LevelData l2_2{ {"backTC", {0, 0, 640, 480}}, { "foreTC", {0, 0, 640, 480} }, {}, {{1, 0}}, 2, 10, true };
inline const LevelData l1_3{ {"backTCTall", {0, 128, 640, 832}}, { "foreTCTall", {0, 206, 640, 832} }, {}, {{1, 0}}, 2, 40, false };
inline const LevelData l2_3{ {"backTC", {0, 0, 640, 480}}, { "fore1-2", {0, 0, 2432, 768} }, {}, {}, 2, 10, true};

inline std::unordered_map<std::string, LevelData> all_levels = { {"1-1", l1_1}, {"1-2", l1_2}, {"2-2", l2_2}, {"1-3", l1_3}, {"2-3", l2_3} };