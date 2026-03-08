#pragma once
#include <SDL3/SDL.h>
class TinCoin
{
public:
	SDL_FRect CoinDest;
	int VelocityY;
	float VelocityX;
	int CoinX;
	int CoinY;
	int CoinW;
	int CoinH;
	bool Grounded = false;
	bool Invulnerable = true;
	int ITimer = 0;
	int MaxITimer = 13;
	int IDelay = 16;
	int IDTimer = 0;
	void handleCoin(TinCoin* tinCoin);
};

