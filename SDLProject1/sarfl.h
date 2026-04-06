#pragma once
#include <SDL3_image/SDL_image.h>
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <vector>
#include <string>
#include <iostream>
#include <algorithm>
#include <unordered_map>
#include <optional>
#include <tuple>

constexpr int SCREENWIDTH = 640;
constexpr int SCREENHEIGHT = 480;

extern SDL_Window* window;
extern SDL_Surface* screenSurface;

extern MIX_Mixer* mixer;
extern SDL_Renderer* renderer;

#ifdef _DEBUG
#define new new(_NORMAL_BLOCK, __FILE__, __LINE__)
#endif

class sarfl_arfl {
	public:
		struct textureStruct {
			SDL_Texture* text = nullptr;
			SDL_FRect dest = {};
			SDL_FRect src = {};
			bool flipped = false;
		};

		struct frectStruct {
			SDL_FRect dest = {};
			SDL_Color color = {};
		};

		void relieveMemory() {
			for (auto& texture : textures) {
				SDL_DestroyTexture(texture.second);
			}
			atlas_pos.clear();
		}

		void closeGame() {
			// comment out any libraries you don't have
			relieveMemory();
			SDL_DestroyRenderer(renderer);
			SDL_DestroyWindow(window);
			MIX_DestroyMixer(mixer);
			SDL_Quit();
			TTF_Quit();
			MIX_Quit();
		}

		static sarfl_arfl& Instance() {
			static sarfl_arfl instance;
			return instance;
		}

		void addTextureToRenderList(const textureStruct& texture, int ZIndex) {
			texturesToLoad.push_back({ texture, ZIndex });
			return;
		}

		void addFRectToRenderList(const SDL_FRect& frect, SDL_Color color, int ZIndex) {
			frectsToLoad.push_back({ {frect, color} , ZIndex });
			return;
		}

		void renderAll();

		void allocateTextureMemory(std::string ref_name, const char* fp);

		void addPositionToAtlas(std::string ref_name, SDL_FRect src) {
			atlas_pos.insert({ ref_name, src });
			return;
		}

		SDL_Texture* findTextureMemory(std::string ref_name) {
			if (textures.find(ref_name) != textures.end()) {
				if (textures.at(ref_name)) {
					return textures.at(ref_name);
				}
			}
			return nullptr;
		}

		SDL_FRect findAtlasPosition(std::string ref_name) {
			if (atlas_pos.find(ref_name) == atlas_pos.end()) {
				std::cout << "WARNING: REFERANCE NAME '" << ref_name << "' IS INVALID\n";
				return {};
			}
			return atlas_pos[ref_name];
		}

		void replaceTextureMemory(std::string ref_name, const char* new_fp, SDL_Texture* new_text);
	private:
		std::vector<std::pair<textureStruct, int>> texturesToLoad;
		std::vector<std::pair<frectStruct, int>> frectsToLoad;
		std::unordered_map<std::string, SDL_Texture*> textures;
		std::unordered_map<std::string, SDL_FRect> atlas_pos;
		template<typename T>
		void sortVectorByZIndex(std::vector<std::pair<T, int>>& vec) {
			std::sort(vec.begin(), vec.end(), [](const std::pair<T, int>& a, const std::pair<T, int>& b) {
				return a.second < b.second;
				});
			return;
		}
};

class sarfl_SoundHandler {
public:
	static sarfl_SoundHandler& Instance() {
		static sarfl_SoundHandler instance;
		return instance;
	}
	void playSFX(int audioID, float gain);
	void setup();
	void updateTracks();
	void close();
};

inline sarfl_arfl& ARFL = sarfl_arfl::Instance();
inline sarfl_SoundHandler& SH = sarfl_SoundHandler::Instance();
inline 	SDL_Event e;

class sarfl_core {
public:

	static sarfl_core& Instance() {
		static sarfl_core instance;
		return instance;
	}

	void shutdown() {
		ARFL.closeGame();
		SH.close();
	}

	bool keyDown(SDL_Scancode key) {
		const bool* keystates = SDL_GetKeyboardState(NULL);
		if (keystates[key] == true) {
			return true;
		}
		return false;
	}

	std::tuple<bool, std::optional<float>, std::optional<float>> mouseDown(bool needCoords) {
		if (needCoords) {
			float x = 0.0f;
			float y = 0.0f;
			bool mouse_down = SDL_GetMouseState(&x, &y);
			return std::make_tuple(mouse_down, x, y);
		}
		bool mouse_down = SDL_GetMouseState(nullptr, nullptr);
		return std::make_tuple(mouse_down, std::nullopt, std::nullopt);
	}

	bool init();
};

inline sarfl_core& SCore = sarfl_core::Instance();