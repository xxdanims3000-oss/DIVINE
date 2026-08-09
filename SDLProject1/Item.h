#pragma once
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <vector>
#include <string>
#include <iostream>

struct s_item {
	SDL_Texture* sprite = nullptr;
	SDL_FRect dest = {};
	SDL_FRect src = {};
	int ID = 0;
	int price = 0;
	bool hovered = false;
};

inline std::vector<s_item> items = {};

class Item {
	private:
		int latestId = 0;
		bool mouseAlreadyClicked = false;
		float CameraX = 0.0f;
		float CameraY = 0.0f;
	public:
	void AddNewItem(s_item& base);
	void handleHover(float MouseX, float MouseY);
	void HandleItem(float cameraX, float cameraY);
	void HandleClick(float MouseX, float MouseY);
	void MouseLifted();
	void deleteItem(int ID);
	void clearItems();

		static Item& Instance() {
			static Item instance;
			return instance;
		}
};

inline Item& itemHandler = Item::Instance();