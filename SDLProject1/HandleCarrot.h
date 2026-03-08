#pragma once
#ifndef HANDLECARROT_H
#define HANDLECARROT_H
#include <SDL3/SDL.h>
#include <SDL3/SDL_render.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3/SDL_rect.h>
#include <string>
#include <vector>
#include <map>
#include "GlobalVariables.h"

class Player;
class GameHandler;

struct attackEffectStruct {
	bool doesKnockback;
	int knockY;
	int knockX;
	int damage;
	int maxCooldown;
};

struct EnemyAnimStruct {
	int frames;
	int frame_width;
	int frame_height;
	SDL_Texture* animation_fp;
	int frame_delay;
};

struct specialAttackStruct {
	SDL_FRect hitBox;
	EnemyAnimStruct animation;
	attackEffectStruct effect;
};
struct EnemyAnims {
	struct NormalAnims {
		EnemyAnimStruct Walk = {};
		EnemyAnimStruct Hurt = {};
		EnemyAnimStruct Dead = {};
	} na;
	struct SpecialAnims {
		EnemyAnimStruct Attack = {};
		std::vector<specialAttackStruct> specialAttacks = {};
	} sa;
};

class Enemy {
public:
	int carrotY = -10;
	int carrotX = 300;
	bool hurt;
	bool flipped = false;
	int HurtCooldown = 0;
	const int MaxHurtCooldown = 16;
	int DeadCooldown = 0;
	const int MaxDeadCooldown = 90;
	bool DoesKnockback = false;
	bool Alive = true;
	bool isDead = false;
	float Health = 100;
	int velocityX = 0;
	SDL_Texture* enemyCurrentLoadedSurface;
	SDL_FRect enemySrc;
	SDL_FRect enemyDest;

	// Animation
	int Frametimer = 0;
	int Currentframe = 0;
	int FrameWidth;
	int FrameHeight;
	int Delay = 5;
	EnemyAnims animations;

	// Attack
	int attackCooldown = 75;
	int attackTimer = 0;
	int s_attackTimer = 0;
	bool CarrotAttacking = false;
	bool tryingToNormalAttack = false;
	bool specialAttacking = false;
	bool tryingToSpecialAttack = false;
	bool hasSpecialAttack = false;
	int damage = 0;
	float followThreshold = 1.0f;
	int KVelX = 0;
	int KVelY = 0;

	void handleCarrot(int GroundY, int Gravity, Player &player, SDL_Renderer* Renderer, int EnemyID, int xOffset, int yOffset);

	void HandleSM(int EnemyID, SDL_Renderer* renderer);

	bool checkForHitCarrotSide(SDL_FRect playerDest, bool flipped, std::string EnemyType);

	bool checkForHitPlayerSide(SDL_FRect playerRect, bool flipped, Player &player);

	void handler(SDL_FRect playerRect, bool flipped, Player &player);

	void updateCooldown();

	void StateMachine(const int frames, const int Frame_Width, const int Frame_Height, SDL_Texture* filepath, const int Frame_Delay, SDL_Renderer* renderer);

	void ResetTimer();

	void SetUp(SDL_Renderer* renderer, int EnemyID);

	void SetDead();

	void cleanup();
};
#endif