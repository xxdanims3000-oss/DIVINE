#pragma once
#include <string>
#include <vector>
#include <map>

class Player;

class PPaths {
public:
    #pragma region VARIABLES
    // An integer so that the cpp file can reference the enum
    int path = -1;

    // just an index so that the cpp file knows what upgrade to apply
    int pathProgress = -1;

    enum paths {
        NONE = -1,
        DEFENSIVE = 0,
        OFFENSIVE = 1,
        EFFECTIVE = 2,
        PROTECTIVE = 3
    };

    struct upgradeBlueprint {
        // not everything is free ;)
        int pointCost;

        // these are needed so that the cpp file knows what to change for the player
        float attackMultiplierD;
        float healthMultiplierD;

        // Just so that the player knows what they're getting
        std::string upgradeName;
    };
    // the first value of all of these vectors is the automatically awarded upgrade; all values with the cost of 0 are automatically awarded to the player
    std::vector<upgradeBlueprint> upgrades_def = { {0, 0, 1, "Getting healthy"} };
    std::vector<upgradeBlueprint> upgrades_off = { {0, 1, 0, "Protein, anyone?"} };
    std::vector<upgradeBlueprint> upgrades_eff = { {0, 1, -0.5, "Getting spicy!"} };
    std::vector<upgradeBlueprint> upgrades_pro = { {0, -0.5, 1, "Weak but strong."} };

    std::map<int, std::vector<upgradeBlueprint>> upgrades = { {0, upgrades_def}, {1, upgrades_off}, {2, upgrades_eff}, {3, upgrades_pro} };
    #pragma endregion

    #pragma region FUNCTIONS
    int getProgress() {
        return pathProgress;
    }

    paths getPath() {
        paths pathNum;
        pathNum = NONE;
        switch (path) {
        case 0:
            pathNum = DEFENSIVE;
            break;
        case 1:
            pathNum = OFFENSIVE;
            break;
        case 2:
            pathNum = EFFECTIVE;
            break;
        case 3:
            pathNum = PROTECTIVE;
            break;
        }
        return pathNum;
    }

    void updateValues(Player& player);
    void upgradePath(Player &player);

    void setPath(int pathEnum, int newProgress, Player& player);
    #pragma endregion
};