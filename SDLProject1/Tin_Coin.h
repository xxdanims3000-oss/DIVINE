#pragma once
#include <SDL3/SDL.h>
class TinCoin
{
public:
	SDL_FRect CoinDest;
	int VelocityY = 0;
	float VelocityX = 0.0f;
	int CoinX = 0;
	int CoinY = 0;
	int CoinW = 0;
	int CoinH = 0;
	bool Grounded = false;
	bool Invulnerable = true;
	int ITimer = 0;
	int MaxITimer = 13;
	int IDelay = 16;
	int IDTimer = 0;
	void handleCoin(TinCoin* tinCoin);
};

