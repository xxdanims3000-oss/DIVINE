#include <vector>
#include <iostream>
#include "PPaths.h"
#include "Player.h"

void PPaths::upgradePath(Player &player) {
	paths pathNum;
	pathNum = getPath();
	pathProgress += 1;
	std::vector<upgradeBlueprint> pathUpgrades = upgrades[pathNum];
	if (pathProgress <= pathUpgrades.size()) {
		float deltaAtk = pathUpgrades[pathProgress].attackMultiplierD;
		float deltaHp = pathUpgrades[pathProgress].healthMultiplierD;
		player.changeMultipliers(deltaAtk, deltaHp);
	}
	else {
		std::cout << "No available upgrade for progress " << pathProgress << std::endl;
	}
	return;
}

void PPaths::updateValues(Player& player) {
	paths pathNum;
	pathNum = getPath();
	pathProgress = getProgress();
	std::vector<upgradeBlueprint> pathUpgrades = upgrades[pathNum];
	if (pathProgress <= pathUpgrades.size()) {
		float deltaAtk = pathUpgrades[pathProgress].attackMultiplierD;
		float deltaHp = pathUpgrades[pathProgress].healthMultiplierD;
		player.changeMultipliers(deltaAtk, deltaHp);
	}
	else {
		std::cout << "No available upgrade for progress " << pathProgress << std::endl;
	}
	return;
}

void PPaths::setPath(int pathEnum, int newProgress, Player& player) {
	path = pathEnum;
	pathProgress = newProgress;
	if (pathProgress == -1) {
		upgradePath(player);
	}
	updateValues(player);
	return;
}