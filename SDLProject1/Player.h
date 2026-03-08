#pragma once
#ifndef PLAYER_H
#define PLAYER_H
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3/SDL_render.h>
#include <stdio.h>
#include <string>
#include "GlobalVariables.h"
#include "HandleCarrot.h"

class Player {
public:
	bool quit = false;
	bool Alive = true;
	bool Attacking = false;
	float ImageX = 72.0f;
	float ImageY = 0.0f;
	int PlayerHealth = 100;
	int MaxHealth = 100;
	bool CanMove = true;
	bool CanJump = true;
	void handleInput(Player player, SDL_Renderer* renderer, int money, int health);
	void ActivateKnockback(int x, int y);
	void adjustMoney();
	void takeDamage(int damage);
	void setPosition(int x, int y) {
		ImageX = (float)x;
		ImageY = (float)y;
	}
};
#endif