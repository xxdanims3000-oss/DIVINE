#pragma once

#include <SDL3/SDL.h>
#include "sarfl.h"

class Player;

enum ATTACK_TYPES {
	GROUND,
	AIRUP,
	AIRDOWN
};

class darkMatter {
	private:
		SDL_FRect DMdest = {};
		SDL_FRect DMdestination = {};
		SDL_FRect DMdestination2 = {};
		bool alreadyLanded = false;
		bool flipped = false;
		int damage = 0;
		float lifetime = 0.0f;
		float lifetimer1 = 0.0f;
		float lifetimer2 = 0.0f;
		ATTACK_TYPES attack_type = GROUND;
	public:
		void initiateAttack(SDL_FRect playerRect, bool Pflipped, int Pdamage, ATTACK_TYPES type, float lifetimedest1, float lifetimedest2);
		void updateAttack(Player& player);
};

