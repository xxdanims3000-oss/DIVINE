#pragma once
#include <string>
#include <vector>
#define LEVELDATAS_H

// A structure to hold the blueprint for all levels.
struct LevelData {
	// Background filepath
	std::string bg_fp = "";
	// Foreground filepath
	std::string fg_fp = "";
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

	// Level coords so that the GameHandler can find the proper level

	int levelX = 0;

	int levelY = 0;

	int maxYChecks = 0;
};

inline const LevelData l1_1{ "Placeholder", "Placeholder", {{1, 1}, {"Death Stalker", "Death Stalker"}, {10, 10}, {10, 10}}, {}, 2, 1, 1 , 2};
inline const LevelData l1_2{ "Placeholder", "Placeholder", {{2, 2}, {"Rockapiller", "Rockapiller"}, {5, 5}, {3, 3}}, {{1}, {true}, {0}}, 2, 2, 1 , 2};
inline const LevelData l2_2{ "Placeholder", "Placeholder", {}, {{1}, {true}, {0}}, 2, 2, 2 , 10};
inline const LevelData l1_3{ "Placeholder", "Placeholder", {}, {{1}, {true}, {0}}, 2, 3, 1, 40 };

inline const std::vector<LevelData> all_levels{ l1_1, l1_2, l2_2, l1_3 };