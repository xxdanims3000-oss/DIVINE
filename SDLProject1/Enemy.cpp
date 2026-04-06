#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3/SDL_render.h>
#include <math.h>
#include <stdio.h>
#include <iostream>
#include <string>
#include <map>
#include "Tools.h"
#include "HandleCarrot.h"
#include "Player.h"
#include "GlobalVariables.h"
#include "GameHandler.h"
#include "SoundHandlerHeader.h"
#include "arfl.h"

GameHandler GamehAndler;
// X movement
std::string XDirection;
std::string barDirection;
// Y movement
float velocityY = 1.0f;

void addTexturesToARFL() {
	ARFL.allocateTextureMemory("DeathStalkerWalk", "assets/Normal_Movement_SS_DeathStalker.png");
	ARFL.allocateTextureMemory("DeathStalkerHurt", "assets/Normal_Hurt_SS_DeathStalker.png");
	ARFL.allocateTextureMemory("DeathStalkerDead", "assets/Normal_Dead_SS_DeathStalker.png");
	ARFL.allocateTextureMemory("DeathStalkerAttack", "assets/Normal_Attack_SS_DeathStalker.png");
	ARFL.allocateTextureMemory("RockapillerWalk", "assets/Normal_Movement_SS_Rockapiller.png");
	ARFL.allocateTextureMemory("RockapillerHurt", "assets/Normal_Hurt_SS_Rockapiller.png");
	ARFL.allocateTextureMemory("RockapillerDead", "assets/Normal_Dead_SS_Rockapiller.png");
	ARFL.allocateTextureMemory("RockapillerAttack", "assets/Normal_Attack_SS_Rockapiller.png");
}

void Enemy::SetUp(int EnemyID) {
	enemyCurrentLoadedSurface = nullptr;
	addTexturesToARFL();
	hurt = false;
	HurtCooldown = 0;
	enemySrc = { 0, 0, (float)FrameWidth, (float)FrameHeight };
	if (EnemyID == 1) {
		DoesKnockback = true;
		followThreshold = 100.0f;
		velocityX = 1;
		hasSpecialAttack = true;
		damage = 10;
		KVelX = 13;
		KVelY = 7;
		animations.na.Dead = {
			3,
			200,
			300,
			ARFL.findTextureMemory("DeathStalkerDead"),
			30
		};
		animations.na.Hurt = {
			3,
			200,
			300,
			ARFL.findTextureMemory("DeathStalkerHurt"),
			13
		};
		animations.na.Walk = {
			4,
			200,
			300,
			ARFL.findTextureMemory("DeathStalkerWalk"),
			7
		};
		animations.sa.Attack = {
			4,
			200,
			300,
			ARFL.findTextureMemory("DeathStalkerWalk"),
			10
		};
		animations.sa.specialAttacks = {
			{
				{0, 0, 200, 200},
				animations.sa.Attack,
				{true, 12, 20, 20, 160}
			}
		};
		s_attackTimer = animations.sa.specialAttacks[0].effect.maxCooldown;
	}
	else if (EnemyID == 2) {
		DoesKnockback = false;
		followThreshold = 150.0f;
		velocityX = 3;
		hasSpecialAttack = false;
		damage = 2;
		animations.na.Dead = {
			3,
			200,
			100,
			ARFL.findTextureMemory("RockapillerDead"),
			30
		};
		animations.na.Hurt = {
			3,
			200,
			100,
			ARFL.findTextureMemory("RockapillerHurt"),
			16
		};
		animations.na.Walk = {
			5,
			200,
			100,
			ARFL.findTextureMemory("RockapillerWalk"),
			7
		};
		animations.sa.Attack = {
			3,
			200,
			100,
			ARFL.findTextureMemory("RockapillerAttack"),
			16
		};
	}
}


void Enemy::ResetTimer() {
	Frametimer = 0;
	Currentframe = 0;
}

void Enemy::SetDead() {
	isDead = true;
}

void Enemy::StateMachine(const int Frames, const int Frame_Width, const int Frame_Heigth, SDL_Texture* Desired_Texture, const int Frame_Delay) {
	if (Alive == true) {
		Delay = Frame_Delay;
		enemyCurrentLoadedSurface = Desired_Texture;
		FrameWidth = Frame_Width;
		FrameHeight = Frame_Heigth;
		Frametimer++;
		if (Frametimer >= Delay) {
			Frametimer = 0;
			if (isDead) {
				if (Currentframe < Frames - 1) {
					Currentframe++;
				}
				else {
					Currentframe = Frames - 1;
				}
			}
			else {
				Currentframe++;
				if (Currentframe >= Frames) {
					if (this->hurt == true) {
						this->hurt = false;
					}
					if (CarrotAttacking == true) {
						CarrotAttacking = false;
					}
					if (specialAttacking == true) {
						specialAttacking = false;
					}
					Currentframe = 0;
				}
			}

		}
	}
}

void Enemy::HandleSM(int EnemyID) {
	if (isDead) {
		if (Currentframe < 3 - 1) {
			this->StateMachine(animations.na.Dead.frames, animations.na.Dead.frame_width, animations.na.Dead.frame_height, animations.na.Dead.animation_fp, animations.na.Dead.frame_delay);
		}
	}
	else if (CarrotAttacking) {
		this->StateMachine(animations.sa.Attack.frames, animations.sa.Attack.frame_width, animations.sa.Attack.frame_height, animations.sa.Attack.animation_fp, animations.sa.Attack.frame_delay);
	}
	else if (this->hurt) {
		this->StateMachine(animations.na.Hurt.frames, animations.na.Hurt.frame_width, animations.na.Hurt.frame_height, animations.na.Hurt.animation_fp, animations.na.Hurt.frame_delay);
	}
	else if (this->specialAttacking && hasSpecialAttack) {
		this->StateMachine(animations.sa.specialAttacks[0].animation.frames, animations.sa.specialAttacks[0].animation.frame_width, animations.sa.specialAttacks[0].animation.frame_height, animations.sa.specialAttacks[0].animation.animation_fp, animations.sa.specialAttacks[0].animation.frame_delay);
	}
	else {
		this->StateMachine(animations.na.Walk.frames, animations.na.Walk.frame_width, animations.na.Walk.frame_height, animations.na.Walk.animation_fp, animations.na.Walk.frame_delay);
	}
}

void Enemy::handleCarrot(int groundY, int Gravity, Player &player, int EnemyID, int xOffset, int yOffset) {
	if (!Alive) {
		return;
	}

	HandleSM(EnemyID);
	
	if (HurtCooldown > 0) {
		HurtCooldown--;
	}
	else {
		hurt = false;
	}

	if (DeadCooldown > 0) {
		DeadCooldown--;
		isDead = true;
		if (DeadCooldown == 0) {
			Alive = false;
		}
	}

	SDL_FRect srcRect;
	srcRect.x = Currentframe * FrameWidth;
	srcRect.y = 0;
	srcRect.w = FrameWidth;
	srcRect.h = FrameHeight;

	SDL_FRect destRect = { 0 }; // sets all members to 0
	destRect.x = carrotX;
	destRect.y = carrotY;
	destRect.w = FrameWidth;
	destRect.h = FrameHeight;

	enemyDest = destRect;

	// Initialize destRect before using it

	auto [XOverlapped, XBarrier] = GamehAndler.CheckForMiscPlatformOverlapX(enemyDest, false, flipped);

	float chaseX = carrotX;
	float playerX = player.ImageX + xOffset * 64;


	// Calculate direction
	// 1) Intended horizontal step from chase
	float dx = playerX - chaseX;
	int step = 0;

	if (abs(dx) < followThreshold) {
		if (dx < -1) {
			step = -velocityX;
			flipped = false;
		}
		else if (dx > 1) {
			step = velocityX;
			flipped = true;
		}
	}
	else {
		step = 0;
	}
	// 2) Build a probe at the next position on the facing side
	SDL_FRect probe = enemyDest;          // current world-space rect
	probe.x = carrotX + step;             // test next X
	probe.y = carrotY;

	auto [hit, barrierX] = GamehAndler.CheckForMiscPlatformOverlapX(probe, false, flipped);
	if (hit) {
		barDirection = flipped ? "Right" : "Left";
		step = 0;                         // block movement into the wall
	}

	// 3) Apply the (possibly blocked) step
	if (!isDead) carrotX += step;
	enemySrc = srcRect;

	velocityY += Gravity;
	carrotY += velocityY;
	bool hasPlatformOverlap = GamehAndler.CheckForMiscPlatformYOverlap(enemyDest).first;
	int GroundY = GamehAndler.CheckForMiscPlatformYOverlap(enemyDest).second;
	if (hasPlatformOverlap) {
		if (GroundY > 0 && GroundY > carrotY) {
			carrotY = GroundY - destRect.h + 15;
		}
		else if (GroundY <= carrotY) {
			velocityY = 0;
			carrotY = destRect.y;
		}
	}
}

bool Enemy::checkForHitCarrotSide(SDL_FRect playerRect, bool flipped, std::string EnemyType) {
	if (Alive && !isDead) {
		SDL_FRect carrotHitBox;
		if (EnemyType == "Rockapiller") {
			carrotHitBox = { (float)enemyDest.x, (float)enemyDest.y, (float)enemyDest.h, (float)enemyDest.w };
		}
		else if (EnemyType == "Death Stalker") {
			carrotHitBox = { (float)enemyDest.x + 5, (float)enemyDest.y - 20, (float)enemyDest.h / 2, (float)enemyDest.w / 2 };
		}
		if (SDL_HasRectIntersectionFloat(&playerRect, &carrotHitBox)) {
			return true;
		}
		else {
			return false;
		}
	}
	return false;
}

bool Enemy::checkForHitPlayerSide(SDL_FRect playerRect, bool flipped, Player &player) {
	if (Alive && !isDead) {
		SDL_FRect carrotHitBox;
		if (tryingToNormalAttack) {
			carrotHitBox = { (float)enemyDest.x, (float)enemyDest.y, (float)enemyDest.h, (float)enemyDest.w };
		}
		else if (tryingToSpecialAttack && hasSpecialAttack) {
			carrotHitBox = { (float)enemyDest.x, (float)enemyDest.y, (float)animations.sa.specialAttacks[0].hitBox.h, (float)animations.sa.specialAttacks[0].hitBox.w};
		}
		if (SDL_HasRectIntersectionFloat(&playerRect, &carrotHitBox)) {
			if (tryingToNormalAttack) {
				if (DoesKnockback) {
					player.ActivateKnockback(KVelX, KVelY);
				}
				player.takeDamage(damage);
			}
			else if (tryingToSpecialAttack) {
				if (animations.sa.specialAttacks[0].effect.doesKnockback) {
					player.ActivateKnockback(animations.sa.specialAttacks[0].effect.knockX, animations.sa.specialAttacks[0].effect.knockY);
				}
				player.takeDamage(animations.sa.specialAttacks[0].effect.damage);
				SoundHandler::Instance().playSFX(8, 1.0f);
			}
			return true;
		}
		else {
			return false;
		}
	}
	return false;
}

void Enemy::updateCooldown() {
	if (attackTimer < attackCooldown) {
		attackTimer++;
	}
	if (hasSpecialAttack) {
		if (s_attackTimer < animations.sa.specialAttacks[0].effect.maxCooldown) {
			s_attackTimer++;
		}
	}
}

void Enemy::handler(SDL_FRect playerRect, bool flipped, Player &player) {
	tryingToNormalAttack = false;
	tryingToSpecialAttack = false;
	if (!hurt) {
		if (hasSpecialAttack) {
			if (s_attackTimer >= animations.sa.specialAttacks[0].effect.maxCooldown) {
				tryingToSpecialAttack = true;
				if (checkForHitPlayerSide(playerRect, flipped, player)) {
					specialAttacking = true;
					s_attackTimer = 0;
				}
			}
			else if (attackTimer >= attackCooldown) {
				tryingToNormalAttack = true;
				if (checkForHitPlayerSide(playerRect, flipped, player)) {
					CarrotAttacking = true;
					attackTimer = 0;
				}
			}
			else {
				Enemy::updateCooldown();
			}
		}
		else if (attackTimer >= attackCooldown) {
			tryingToNormalAttack = true;
			if (checkForHitPlayerSide(playerRect, flipped, player)) {
				CarrotAttacking = true;
				attackTimer = 0;
			}
		}
		else {
			Enemy::updateCooldown();
		}
	}
	return;
}

void Enemy::cleanup() {
	enemyCurrentLoadedSurface = nullptr;
}

