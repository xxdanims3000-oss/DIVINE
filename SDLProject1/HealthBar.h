#pragma once
#ifndef HealthBar_H
#define HealthBar_H

extern SDL_Texture* SecondaryHealthBar;
extern SDL_Texture* MainHealthBar;
extern SDL_FRect srcRectMain;
extern SDL_FRect destRectMain;
extern class Healthbar {
public:
	void Update(int health, const int MaxHealth);

	void Setup(int health, const int MaxHealth);

	void Clean() {
		SDL_DestroyTexture(SecondaryHealthBar);
		SDL_DestroyTexture(MainHealthBar);
	}
};
#endif