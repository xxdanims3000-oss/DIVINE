#pragma once
#ifndef PLAYER_H
#define PLAYER_H
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3/SDL_render.h>
#include <stdio.h>
#include <string>
#include "HandleCarrot.h"
#include "Item.h"

class Player {
public:
	bool Alive = true;
	bool Attacking = false;
	float ImageX = 72.0f;
	float ImageY = 0.0f;
	float PlayerHealth = 100.0f;
	float MaxHealth = 100.0f;
	float healthMultiplier = 1.0f;
	float attackMultiplier = 1.0f;
	int playerPath = -1;
	int pathProgress = -1;
	bool CanMove = true;
	bool CanJump = true;
	void updatePlayer();
	void setupPlayer(Player& player, int money, int health, int path, int progress, float spawnX, float spawnY);
	void cleansePlayer();
	void ActivateKnockback(int x, int y);
	void adjustMoney();
	void takeDamage(int damage);
	void attackFinished();
	void setPosition(int x, int y) {
		ImageX = (float)x;
		ImageY = (float)y;
	}
	void changeMultipliers(float deltaAtk, float deltaHp) {
		attackMultiplier += deltaAtk;
		healthMultiplier += deltaHp;
	}
	void addItemToInventory(s_item item);
	void openInventoryinSellMode();
	void freezePlayerInput();
	void unfreezePlayerInput();
	void freezePlayerMovement();
	void unfreezePlayerMovement();
	bool inventoryToggled = false;
};
#endif