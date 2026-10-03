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

class Player;

struct attackEffectStruct {
	bool doesKnockback = false;
	int knockY = 0;
	int knockX = 0;
	int damage = 0;
	int maxCooldown = 0;
};

struct EnemyAnimStruct {
	int frames = 0;
	int frame_width = 0;
	int frame_height = 0;
	SDL_Texture* animation_fp = nullptr;
	float frame_delay = 0.0f;
};

struct specialAttackStruct {
	SDL_FRect hitBox = {};
	EnemyAnimStruct animation = {};
	attackEffectStruct effect = {};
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
	private:
		enum ENEMY_STATES {
			WALKING,
			DEAD,
			HURT,
			ATTACKING,
			SPECIALATTACKING
		};
	public:
		float carrotY = 0.0f;
		float carrotX = 0.0f;
		bool hurt = false;
		bool flipped = false;
		float HurtCooldown = 0.0f;
		const float MaxHurtCooldown = 16.0f / 60.0f;
		float DeadCooldown = 0.0f;
		const float MaxDeadCooldown = 1.5f;
		bool DoesKnockback = false;
		bool Alive = true;
		bool isDead = false;
		float Health = 100.0f;
		float velocityX = 0.0f;
		SDL_Texture* enemyCurrentLoadedSurface = nullptr;
		SDL_FRect enemySrc = {};
		SDL_FRect enemyDest = {};

		// Animation
		float Frametimer = 0;
		int Currentframe = 0;
		int FrameWidth = 0;
		int FrameHeight = 0;
		float Delay = 300;
		EnemyAnims animations = {};
		ENEMY_STATES state = WALKING;

		// Attack
		int attackCooldown = 75;
		int attackTimer = 0;
		int s_attackTimer = 0;
		bool tryingToNormalAttack = false;
		bool tryingToSpecialAttack = false;
		bool hasSpecialAttack = false;
		int damage = 0;
		float followThreshold = 1.0f;
		int KVelX = 0;
		int KVelY = 0;

		void handleCarrot(int GroundY, int Gravity, Player& player, int EnemyID, int xOffset, int yOffset);

		void HandleSM(int EnemyID);

		bool checkForHitCarrotSide(SDL_FRect playerDest, bool flipped, std::string EnemyType);

		bool checkForHitPlayerSide(SDL_FRect playerRect, bool flipped, Player& player);

		void handler(SDL_FRect playerRect, bool flipped, Player& player);

		void updateCooldown();

		void StateMachine(const int frames, const int Frame_Width, const int Frame_Height, SDL_Texture* filepath, const int Frame_Delay);

		void ResetTimer();

		void SetUp(int EnemyID);

		void SetDead();

		void cleanup();
};
#endif