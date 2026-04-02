#pragma once
#include <SDL3_image/SDL_image.h>
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <vector>
#include <string>
#include <iostream>
#include "GlobalVariables.h"

SDL_Window* window = nullptr;
SDL_Surface* screenSurface = nullptr;
SDL_Renderer* renderer = nullptr;
SDL_Renderer* Renderer = nullptr;
MIX_Mixer* mixer = nullptr;

class fwh {
private:
	struct textureStruct {
		SDL_Texture* text = nullptr;
		SDL_FRect* dest = nullptr;
		SDL_FRect* src = nullptr;
		bool flipped = false;
	};

	std::vector<std::pair<textureStruct, int>> texturesToLoad;
	std::vector<std::pair<SDL_Texture*, std::string>> textures;
public:
	int init_game() {
		if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD) < 0) {
			SDL_Log("ERROR! AN ISSUE WITH INITIALIZATION HAS OCCURED!");
			return 1;
		}

		_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);

		if (TTF_Init() < 0) {
			std::cout << "AN ERROR WITH TTF INITIALIZATION HAS OCCURED!\n";
			return 1;
		}

		if (!SDL_CreateWindowAndRenderer("The Masked Warrior", SCREENWIDTH, SCREENHEIGHT, 0, &window, &Renderer)) {
			SDL_Quit;
		}

		if (!MIX_Init()) {
			std::cout << "An error occured whilst initializing Mixer!";
			return 1;
		}

		if (window == nullptr) {
			SDL_Log("ERROR! AN ISSUE WITH CREATING THE WINDOW HAS OCCURED!");
			return 1;
		}
		screenSurface = SDL_GetWindowSurface(window);


		int drawW, drawH;
		SDL_GetRenderOutputSize(Renderer, &drawW, &drawH);
		SDL_Log("Renderer output size: %d x %d", drawW, drawH);


		SDL_SetWindowFullscreen(window, true);
		SDL_SetRenderLogicalPresentation(Renderer, drawW, drawH, SDL_LOGICAL_PRESENTATION_LETTERBOX);
		renderer = Renderer;
		mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
		return 0;
	}

	void closeGame() {
		SDL_DestroyRenderer(Renderer);
		SDL_DestroyWindow(window);
		MIX_DestroyMixer(mixer);
		SDL_Quit();
		TTF_Quit();
		MIX_Quit();
	}

	void relieveTextures() {
		for (std::pair<SDL_Texture*, std::string> texture : textures) {
			SDL_DestroyTexture(texture.first);
		}
	}

	static fwh& Instance() {
		static fwh instance;
		return instance;
	}

	void addTextureToRenderList(textureStruct texture, int ZIndex) {
		texturesToLoad.push_back({ texture, ZIndex });
		return;
	}

	void renderAll() {
		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
		SDL_RenderClear(renderer);
		int i = 0;
		for (std::pair<textureStruct, int>& texture : texturesToLoad) {
			if (texture.second == i) {
				if (texture.first.flipped) {
					SDL_RenderTextureRotated(renderer, texture.first.text, texture.first.src, texture.first.dest, 0, NULL, SDL_FLIP_HORIZONTAL);
				}
				else {
					SDL_RenderTexture(renderer, texture.first.text, texture.first.src, texture.first.dest);
				}
			}
			i++;
		}
		SDL_RenderPresent(renderer);
		textures.clear();
	}

	void allocateTextureMemory(std::string ref_name, const char* fp) {
		SDL_Texture* texture = IMG_LoadTexture(renderer, fp);
		textures.push_back({ texture, ref_name });
		return;
	}

	SDL_Texture* findTextureMemory(std::string ref_name) {
		for (std::pair<SDL_Texture*, std::string> texture : textures) {
			if (texture.first == nullptr) continue;
			if (texture.second == ref_name) {
				return texture.first;
			}
			else {
				continue;
			}
		}
		std::cout << "WARNING: No allocated memory for texture name: " << ref_name << std::endl;
		return nullptr;
	}

	void replaceTextureMemory(std::string ref_name, const char* new_fp, SDL_Texture* new_text) {
		for (std::pair<SDL_Texture*, std::string> texture : textures) {
			if (texture.second == ref_name) {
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
		std::cout << "WARNING: No allocated memory for texture name: " << ref_name << std::endl;
		return;
	}
};

inline fwh FWH = fwh::Instance();