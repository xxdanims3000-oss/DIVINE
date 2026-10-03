#include <SDL3/SDL.h>
#include "darkMatter.h"
#include "Player.h"
#include "sarfl.h"
#include "GameHandler.h"

void darkMatter::initiateAttack(SDL_FRect playerDest, bool Pflipped, int Pdamage, ATTACK_TYPES type, float lifetimedest1, float lifetimedest2) {
	flipped = Pflipped;
	damage = Pdamage;
	attack_type = type;
	lifetimer1 = lifetimedest1;
	lifetimer2 = lifetimedest2;
	lifetime = 0.0f;
	switch (type) {
		case GROUND:
			DMdest = { playerDest.x, playerDest.y - 150, 100, 100 };
			if (Pflipped) {
				DMdestination = { playerDest.x - 75, playerDest.y + playerDest.h / 2 + 70, 100, 300 };
			}
			else {
				DMdestination = { playerDest.x + 50, playerDest.y + playerDest.h / 2 + 70, 100, 300 };
			}
			break;
		case AIRDOWN:
			if (Pflipped) {
				DMdest = { playerDest.x + 150, playerDest.y, 100, 100 };
				DMdestination = { playerDest.x, playerDest.y + playerDest.h, 100, 100 };
				DMdestination2 = { playerDest.x - 100, playerDest.y, 100, 100 };
			}
			else {
				DMdest = { playerDest.x - 150, playerDest.y, 100, 100 };
				DMdestination = { playerDest.x, playerDest.y + playerDest.h, 100, 100 };
				DMdestination2 = { playerDest.x + 100, playerDest.y, 100, 100 };
			}
			break;
		case AIRUP:
			if (Pflipped) {
				DMdest = { playerDest.x + 150, playerDest.y, 100, 100 };
				DMdestination = { playerDest.x, playerDest.y - playerDest.h, 100, 100 };
				DMdestination2 = { playerDest.x - 100, playerDest.y, 100, 100 };
			}
			else {
				DMdest = { playerDest.x - 150, playerDest.y, 100, 100 };
				DMdestination = { playerDest.x, playerDest.y - playerDest.h, 100, 100 };
				DMdestination2 = { playerDest.x + 100, playerDest.y, 100, 100 };
			}
			break;
	}
}

void darkMatter::updateAttack(Player& player) {
	lifetime += delta_time;
	if (lifetime * 60 > lifetimer1 && lifetimer1 != -1) {
		if (lifetimer2 == -1) {
			player.attackFinished();
			DMdest = { 0 };
		}
		else if (lifetime * 60 > lifetimer2) {
			player.attackFinished();
			DMdest = { 0 };
		}
	}
	if (DMdest.h != 0.0f) {
		SDL_FRect visual_dest = DMdest;
		visual_dest.y = DMdest.y + 70;
		if (SARFL_globals::gameHandler.CheckForMiscPlatformOverlap(DMdest) && lifetime > delta_time * 10) {
			DMdest = { 0 };
		}
		if (DMdestination.h != 0.0f) {
			if (DMdest.x > DMdestination.x) {
				DMdest.x -= 600.0f * delta_time;
			}
			if (DMdest.x < DMdestination.x) {
				DMdest.x += 600.0f * delta_time;
			}
			if (DMdest.y < DMdestination.y) {
				DMdest.y += 600.0f * delta_time;
			}
			if (DMdest.y > DMdestination.y) {
				DMdest.y -= 600.0f * delta_time;
			}
			if (lifetime * 60 >= lifetimer1 && lifetimer1 != -1) {
				DMdestination = { 0 };
			}
			if (flipped) {
				PS.addParticles({30, { {DMdest.x + 25, DMdest.y + 70, 8, 8}, {0}, nullptr, 2.0f, 0.0f, 80.0f, 80.0f, 2.0f, 2.0f, {}, true, true, ALLAROUND, {0, 0, 0, 255}, 2.5f }, 20
			});
			}
		else {
			PS.addParticles({30, { {DMdest.x + 50, DMdest.y + 70, 8, 8}, {0}, nullptr, 2.0f, 0.0f, 80.0f, 80.0f, 2.0f, 2.0f, {}, true, true, ALLAROUND, {0, 0, 0, 255}, 2.5f }, 20
		});
			}
			auto [landed, hitType] = SARFL_globals::gameHandler.CheckForPlayerHit(flipped, damage, DMdest);
			if (landed) {
				DMdestination = { 0 };
				DMdestination2 = { 0 };
				DMdest = { 0 };
				return;
			}
			if (SARFL_globals::gameHandler.DEBUG_COLLISION) {
				ARFL.addFRectToRenderList(DMdest, { 0, 0, 0, 255 }, MIDDLE);
			}
			return;
		}
		else if (DMdestination2.h != 0.0f) {
			if (DMdest.x > DMdestination2.x) {
				DMdest.x -= 600.0f * delta_time;
			}
			if (DMdest.x < DMdestination2.x) {
				DMdest.x += 600.0f * delta_time;
			}
			if (DMdest.y < DMdestination2.y) {
				DMdest.y += 600.0f * delta_time;
			}
			if (DMdest.y > DMdestination2.y) {
				DMdest.y -= 600.0f * delta_time;
			}
			if (lifetime * 60 >= lifetimer2 && lifetimer2 != -1) {
				DMdestination2 = { 0 };
			}
			if (flipped) {
				PS.addParticles({ 30, { {DMdest.x + 25, DMdest.y + 70, 8, 8}, {0}, nullptr, 2.0f, 0.0f, 80.0f, 80.0f, 2.0f, 2.0f, {}, true, true, ALLAROUND, {0, 0, 0, 255}, 2.5f }, 20 });
			}
			else {
				PS.addParticles({ 30, { {DMdest.x + 50, DMdest.y + 70, 8, 8}, {0}, nullptr, 2.0f, 0.0f, 80.0f, 80.0f, 2.0f, 2.0f, {}, true, true, ALLAROUND, {0, 0, 0, 255}, 2.5f }, 20 });
			}
			auto [landed, hitType] = SARFL_globals::gameHandler.CheckForPlayerHit(flipped, damage, DMdest);
			if (landed) {
				DMdest = { 0 };
				DMdestination2 = { 0 };
				return;
			}
			if (SARFL_globals::gameHandler.DEBUG_COLLISION) {
				ARFL.addFRectToRenderList(DMdest, { 0, 0, 0, 255 }, MIDDLE);
			}
		}
		else {
			player.attackFinished();
			DMdest = { 0 };
			return;
		}
	}
	else {
		player.attackFinished();
		DMdest = { 0 };
		return;
	}
}