#pragma once
#include <SDL3_image/SDL_image.h>
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <vector>
#include <string>
#include <iostream>
#include <algorithm>
#include "GlobalVariables.h"

class arfl {
public:

	struct textureStruct {
		SDL_Texture* text = nullptr;
		SDL_FRect dest = {};
		SDL_FRect src = {};
		bool flipped = false;
	};

	void closeGame() {
		SDL_DestroyRenderer(renderer);
		SDL_DestroyWindow(window);
		MIX_DestroyMixer(mixer);
		SDL_Quit();
		TTF_Quit();
		MIX_Quit();
	}

	void relieveTextures() {
		for (std::pair<SDL_Texture*, std::string> &texture : textures) {
			SDL_DestroyTexture(texture.first);
		}
	}

	static arfl& Instance() {
		static arfl instance;
		return instance;
	}

	void addTextureToRenderList(textureStruct texture, int ZIndex) {
		texturesToLoad.push_back({ texture, ZIndex });
		return;
	}

	void renderAll() {
		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
		SDL_RenderClear(renderer);
		sortVectorByZIndex(texturesToLoad);
		for (std::pair<textureStruct, int> &texture : texturesToLoad) {
			SDL_FRect* src = (texture.first.src.w == 0 && texture.first.src.h == 0) ? nullptr : &texture.first.src;
			SDL_FRect* dest = (texture.first.dest.w == 0 && texture.first.dest.h == 0) ? nullptr : &texture.first.dest;
			if (texture.first.flipped) {
				SDL_RenderTextureRotated(renderer, texture.first.text, src, dest, 0, NULL, SDL_FLIP_HORIZONTAL);
			}
			else {
				SDL_RenderTexture(renderer, texture.first.text, src, dest);
			}
		}
		SDL_RenderPresent(renderer);
		texturesToLoad.clear();
	}

	void allocateTextureMemory(std::string ref_name, const char* fp) {
		SDL_Texture* tex = IMG_LoadTexture(renderer, fp);
		if (!tex) {
			std::cout << "Failed to load: " << fp << " Error: " << SDL_GetError() << std::endl;
		}
		textures.push_back({ tex, ref_name });
		return;
	}

	SDL_Texture* findTextureMemory(std::string ref_name) {
		for (std::pair<SDL_Texture*, std::string> &texture : textures) {
			if (texture.second == ref_name) {
				return texture.first;
			}
			else {
				continue;
			}
		}
		return nullptr;
	}

	void replaceTextureMemory(std::string ref_name, const char* new_fp, SDL_Texture* new_text) {
		for (std::pair<SDL_Texture*, std::string> &texture : textures) {
			if (texture.second == ref_name) {
				SDL_DestroyTexture(texture.first);
				texture.first = nullptr;
				if (new_fp) {
					texture.first = IMG_LoadTexture(renderer, new_fp);
				}
				else if (new_text) {
					texture.first = new_text;
				}
				return;
			}
			else {
				continue;
			}
		}
		return;
	}
private:
	std::vector<std::pair<textureStruct, int>> texturesToLoad;
	std::vector<std::pair<SDL_Texture*, std::string>> textures;
	std::vector<std::pair<textureStruct, int>> sortVectorByZIndex(std::vector<std::pair<textureStruct, int>> vec) {
		std::sort(vec.begin(), vec.end(), [](const std::pair<textureStruct, int>& a, const std::pair<textureStruct, int>& b) {
			return a.second < b.second;
		});
		return vec;
	}
};

inline arfl &ARFL = arfl::Instance();