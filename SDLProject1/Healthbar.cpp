#pragma warning(disable : 4244)

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <iostream>
#include <stdio.h>
#include "HealthBar.h"
#include "Tools.h"
#include "sarfl.h"

SDL_Texture* MainHealthBar = nullptr;
SDL_Texture* SecondaryHealthBar = nullptr;

SDL_FRect srcRectMain = { 0, 0, 0, 0 };
SDL_FRect destRectMain = { 0, 0, 0, 0 };


void Healthbar::Setup(int Health, const int MaxHealth) {
	ARFL.allocateTextureMemory("primaryHB", "assets/UI/HealthBarMain.png");
	ARFL.allocateTextureMemory("secondaryHB", "assets/UI/HealthBarSecondary.png");
	MainHealthBar = ARFL.findTextureMemory("primaryHB");
	SecondaryHealthBar = ARFL.findTextureMemory("secondaryHB");
}

void Healthbar::Update(int Health, const int MaxHealth) {
	float health_percentage = (float)Health / MaxHealth;
	int current_fill_width = (int)(200.0f * ((float)Health / MaxHealth));
	srcRectMain.y = 0;
	srcRectMain.x = 50;
	srcRectMain.w = current_fill_width;
	srcRectMain.h = 50;

	destRectMain = {50, 50, (float)current_fill_width, 50};
}