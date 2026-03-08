#include "Tin_Coin.h"
#include "GameHandler.h"
#include "Lerp.h"
#include <iostream>
#include <SDL3/SDL.h>
#include <math.h>

GameHandler gameGame;
Lerp lerpInst;

int gravity = 1;
float frictionC = 1.0f;

void TinCoin::handleCoin(TinCoin* tinCoin) {
	tinCoin->VelocityY += gravity;
	if (!tinCoin->Grounded) {
		SDL_FRect predictedDest = tinCoin->CoinDest;

		std::pair<bool, int> CheckForY = gameGame.CheckForMiscPlatformYOverlap(predictedDest);
		if (CheckForY.first && tinCoin->CoinY + tinCoin->CoinH >= CheckForY.second) {
			VelocityY = 0;
			if (CheckForY.second > 0) {
				tinCoin->CoinY = CheckForY.second - tinCoin->CoinH;
				tinCoin->VelocityY = 0;
				tinCoin->Grounded = true;
			}
		}
		else {
			tinCoin->CoinY += VelocityY;
		}
	}
	else {
		VelocityY = 0;
		tinCoin->Grounded = true;
	}
	if (IDTimer >= IDelay && Invulnerable) {
		ITimer++;
		if (ITimer >= MaxITimer) {
			Invulnerable = false;
		}
	}
	else {
		IDTimer++;
	}

	auto [XOverlapped, XBarrier] = gameGame.CheckForMiscPlatformOverlapX(tinCoin->CoinDest, false, false);
	if (XOverlapped) {
		VelocityX = 0;
	}
	VelocityX = lerpInst.lerp(VelocityX, 0, 0.4f);
	tinCoin->CoinDest.x = tinCoin->CoinX;
	tinCoin->CoinDest.y = tinCoin->CoinY;
	tinCoin->CoinDest.h = tinCoin->CoinW;
	tinCoin->CoinDest.w = tinCoin->CoinH;
	tinCoin->CoinX -= VelocityX;
}