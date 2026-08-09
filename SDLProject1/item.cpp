#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include "Item.h"
#include "GameHandler.h"
#include "sarfl.h"
#include "Player.h"



void Item::AddNewItem(s_item& base) {
	std::cout << "Item added!\n";
	base.ID = latestId + 1;
	latestId++;
	items.push_back(base);
	return;
}

void Item::handleHover(float MouseX, float MouseY) {
	for (s_item& item : items) {
		SDL_FRect screenDest = item.dest;
		screenDest.x -= CameraX * 64;
		screenDest.y += CameraY * 64;
		if (SARFL_tools::pointInRect(MouseX, MouseY, screenDest)) {
			item.hovered = true;
		}
		else {
			item.hovered = false;
		}
	}
}

void Item::HandleItem(float cameraX, float cameraY) {
	CameraX = cameraX;
	CameraY = cameraY;
	for (s_item& item : items) {
		sarfl_arfl::textureStruct new_text = {};
		new_text.dest = item.dest;
		new_text.dest.x -= cameraX * 64;
		new_text.dest.y += cameraY * 64;
		new_text.text = item.sprite;
		new_text.src = item.src;
		new_text.flipped = false;
		if (item.hovered) {
			SDL_FRect highlightRect = new_text.dest;
			highlightRect.h += 4;
			highlightRect.w += 4;
			highlightRect.x -= 2;
			highlightRect.y += 2;
			ARFL.addHighlightToRenderList(new_text.text, { highlightRect, new_text.src, false, {100, 255, 100, 255}, new_text.text });
		}
		ARFL.addTextureToRenderList(new_text, MIDDLE);
		if (SARFL_globals::gameHandler.DEBUG_COLLISION) {
			ARFL.addFRectToRenderList(new_text.dest, { 255, 100, 255, 255 }, TOP);
		}
	}
	return;
}

void Item::HandleClick(float MouseX, float MouseY) {
	if (!mouseAlreadyClicked) {
		mouseAlreadyClicked = true;
		for (int i = 0; i < items.size();) {
			SDL_FRect screenDest = items[i].dest;
			screenDest.x -= CameraX * 64;
			screenDest.y += CameraY * 64;
			if (SARFL_tools::pointInRect(MouseX, MouseY, screenDest)) {
				std::cout << "One " << ARFL.getTextureName(items[i].sprite) << " collected!\n";
				SARFL_globals::gameHandler.playergame.addItemToInventory(items[i]);
				std::cout << "Price of item: " << items[i].price << std::endl;
				deleteItem(items[i].ID);
			}
			else {
				i++;
			}
		}
	}
	return;
}

void Item::MouseLifted() {
	mouseAlreadyClicked = false;
	return;
}

void Item::deleteItem(int ID) {
	for (int i = 0; i < items.size();) {
		if (items[i].ID == ID) {
			items.erase(items.begin() + i);
		}
		else {
			i++;
		}
	}
}

void Item::clearItems() {
	items.clear();
	return;
}
