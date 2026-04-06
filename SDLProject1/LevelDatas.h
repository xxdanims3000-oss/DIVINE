#pragma once
#include <string>
#include <unordered_map>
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

	struct DecorData {
		std::vector<int> decoration_ids = {};
		std::vector<bool> breakable = {};
		std::vector<int> event_ids = {};
	} dd;

	int vignetteIntensity = 0;

	int maxYChecks = 0;
};

inline const LevelData l1_1{ {"backTC", {0, 0, 640, 480}}, { "foreTC", {0, 0, 640, 480} }, { { 1, 1 }, {"Death Stalker", "Death Stalker"}, {10, 10}, {10, 10} }, {}, 2 , 20 };
inline const LevelData l1_2{ {"back1-2", {0, 0, 2432, 768}}, { "fore1-2", {0, 0, 2432, 768} }, {{2, 2}, {"Rockapiller", "Rockapiller"}, {5, 5}, {3, 3}}, {{1}, {true}, {0}}, 2, 20};
inline const LevelData l2_2{ {"backTC", {0, 0, 640, 480}}, { "foreTC", {0, 0, 640, 480} }, {}, {{1}, {true}, {0}}, 2, 10};
inline const LevelData l1_3{ {"back1-3", {0, 128, 640, 832}}, { "fore1-3", {0, 206, 640, 832} }, {}, {{1}, {true}, {0}}, 2, 40 };
inline const LevelData l2_3{ {"back1-2", {0, 0, 2432, 768}}, { "fore1-2", {0, 0, 2432, 768} }, {}, {}, 2, 10 };

inline std::unordered_map<std::string, LevelData> all_levels = { {"1-1", l1_1}, {"1-2", l1_2}, {"2-2", l2_2}, {"1-3", l1_3}, {"2-3", l2_3} };