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
#include <variant>

// create all the necessary global variables
constexpr int SCREENWIDTH = 640;
constexpr int SCREENHEIGHT = 480;

extern SDL_Window* window;
extern SDL_Surface* screenSurface;

extern MIX_Mixer* mixer;
extern SDL_Renderer* renderer;

#ifdef _DEBUG
#define new new(_NORMAL_BLOCK, __FILE__, __LINE__)
#endif

// this will be needed later. This will be used to sort the rendering elements.
enum z_layers {
	TOP,
	MIDDLE,
	BOTTOM
};

enum ui_types {
	CONTAINER,
	BUTTON,
	TEXT,
	IMAGE
};

enum ui_animations {
	NONE,
	EASE
};

enum ui_state {
	OPENING,
	CLOSING,
	OPENED,
	CLOSED
};

// create different structs that define what that UI element needs
struct s_container {
	SDL_FRect src = {};
	SDL_FRect dest = {};
	SDL_Texture* texture = nullptr;
	ui_animations anim = NONE;
	float size_multiplier = 0.0f;
	ui_state state = CLOSED;
	z_layers layer = BOTTOM;
	int id = 0;
	// an unordered map for places the UI elements inside the container should go. Unordered so it's performance efficient to grab the position
	std::unordered_map<int, std::pair<SDL_FRect, ui_types>> available_positions = {};
};
// prefix with s so there's no confusion
struct s_image {
	SDL_FRect src = {};
	SDL_FRect dest = {};
	z_layers layer = MIDDLE;
	int containerID = 0;
	SDL_Texture* image = nullptr;
};
struct s_button {
	SDL_FRect src = {};
	SDL_FRect dest = {};
	z_layers layer = MIDDLE;
	int containerID = 0;
	// either the text (as in text like you'd type into a google doc) can be shown on the button or an image
	SDL_Texture* t_text = nullptr;
	s_image text_image = {};
};
struct s_text {
	SDL_FRect src = {};
	SDL_FRect dest = {};
	z_layers layer = MIDDLE;
	int containerID = 0;
	// because of TTF, text can be transformed into a texture, so this is really helpful!
	SDL_Texture* t_text = nullptr;
};

// a UI "engine" that can be used for UI elements
class sarfl_uihandler {
public:
	// vectors for referencing
	std::vector<s_container> containers = {};
	std::vector<s_button> buttons = {};
	std::vector<s_text> texts = {};
	std::vector<s_image> images = {};

	// functions for adding items to the UI handler
	int addContainer(SDL_FRect src, SDL_FRect dest, std::vector<std::pair<SDL_FRect, ui_types>> positions, const std::string texture_id, ui_animations anim);
	void addButton(s_button temp_struct, int container_id, int wanted_pos_id);

	void addText(s_text temp_text, int container_id, int wanted_pos_id);

	static sarfl_uihandler& Instance() {
		static sarfl_uihandler instance;
		return instance;
	}
};

inline sarfl_uihandler& UIH = sarfl_uihandler::Instance();

// the actual rendering engine. Stands for Allocation and Rendering Framework Library
class sarfl_arfl {
	public:
		// different from the UI texture struct, but this is for rendering
		struct textureStruct {
			SDL_Texture* text = nullptr;
			SDL_FRect dest = {};
			SDL_FRect src = {};
			bool flipped = false;
		};

		// for rendering FRects
		struct frectStruct {
			SDL_FRect dest = {};
			SDL_Color color = {};
		};

		// !IMPORTANT! this is to make sure there are no memory leaks. This is the A in arfl.
		void relieveMemory() {
			for (auto& texture : textures) {
				SDL_DestroyTexture(texture.second);
			}
			atlas_pos.clear();
		}

		// so we can have a singleton
		static sarfl_arfl& Instance() {
			static sarfl_arfl instance;
			return instance;
		}

		// this function is to add a texture to the rendering queue
		void addTextureToRenderList(const textureStruct& texture, z_layers ZIndex) {
			texturesToLoad.push_back({ texture, ZIndex });
			return;
		}

		// this function is to add a FRect to the rendering queue
		void addFRectToRenderList(const SDL_FRect& frect, SDL_Color color, z_layers ZIndex) {
			frectsToLoad.push_back({ {frect, color} , ZIndex });
			return;
		}

		void addContainerToRenderList(const int container_id, z_layers ZI, bool start_opening, bool start_closing) {
			for (auto& container : UIH.containers) {
				if (container.id == container_id) {
					if (container.state == CLOSED && start_opening) {
						container.state = OPENING;
					}
					else if (container.state == OPENED && start_closing) {
						container.state = CLOSING;
					}
					else if (container.state == CLOSED && !start_opening) {
						return;
					}
					containersToLoad.push_back({ &container, ZI });
				}
			}
		}

		// render everything queued. This is the R of ARFL.
		void renderAll();

		// add a texture to the map for later reference.
		void allocateTextureMemory(std::string ref_name, const char* fp = "", SDL_Texture* texture = nullptr);

		// add an atlas position to the map for later reference
		void addPositionToAtlas(std::string ref_name, SDL_FRect src) {
			atlas_pos.insert({ ref_name, src });
			return;
		}

		// find the texture we added to the map earlier
		SDL_Texture* findTextureMemory(std::string ref_name) {
			if (textures.find(ref_name) != textures.end()) {
				if (textures.at(ref_name)) {
					return textures.at(ref_name);
				}
			}
			return nullptr;
		}

		// find the wanted position from the wanted atlas
		SDL_FRect findAtlasPosition(std::string ref_name) {
			if (atlas_pos.find(ref_name) == atlas_pos.end()) {
				std::cout << "WARNING: REFERANCE NAME '" << ref_name << "' IS INVALID\n";
				return {};
			}
			return atlas_pos[ref_name];
		}

		// just in case we need something to be replaced midgame
		void replaceTextureMemory(std::string ref_name, const char* new_fp, SDL_Texture* new_text);
	private:
		// these two vectors are for the rendering queue
		std::vector<std::pair<textureStruct, z_layers>> texturesToLoad;
		std::vector<std::pair<frectStruct, z_layers>> frectsToLoad;
		std::vector<std::pair<s_container*, z_layers>> containersToLoad;
		// these two maps are so that all allocated memory and things are in one place. Very efficient!
		std::unordered_map<std::string, SDL_Texture*> textures;
		std::unordered_map<std::string, SDL_FRect> atlas_pos;
		// this is so I don't have to create a separate function for each and every element to render.
		template<typename T>
		// just so that our textures, FRects, and UI elements are rendered correctly
		void sortVectorByZIndex(std::vector<std::pair<T, z_layers>>& vec) {
			std::sort(vec.begin(), vec.end(), [](const std::pair<T, z_layers>& a, const std::pair<T, z_layers>& b) {
				return a.second > b.second;
				});
			return;
		}
};

class sarfl_SoundHandler {
public:
	// just so we have a singleton
	static sarfl_SoundHandler& Instance() {
		static sarfl_SoundHandler instance;
		return instance;
	}
	// grabs the necessary sound effect and plays it
	void playSFX(int audioID, float gain);
	// setup all SFX
	void setup();
	// close all tracks that are done so there is no memory leaks
	void updateTracks();
	// close down all necessary
	void close();
};

// make the singletons
inline sarfl_arfl& ARFL = sarfl_arfl::Instance();
inline sarfl_SoundHandler& SH = sarfl_SoundHandler::Instance();
// for input
inline 	SDL_Event e;

class sarfl_core {
public:

	// for a singleton
	static sarfl_core& Instance() {
		static sarfl_core instance;
		return instance;
	}

	// close both libraries and all other libraries
	void shutdown() {
		ARFL.relieveMemory();
		SH.close();
		SDL_DestroyRenderer(renderer);
		SDL_DestroyWindow(window);
		MIX_DestroyMixer(mixer);
		SDL_Quit();
		TTF_Quit();
		MIX_Quit();
	}

	// check if a certain key is down so that your life is easier for input :)
	bool keyDown(SDL_Scancode key) {
		const bool* keystates = SDL_GetKeyboardState(NULL);
		if (keystates[key] == true) {
			return true;
		}
		return false;
	}

	// get if the mouse down, and, if needed, grab its position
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

	// initialize libraries
	bool init();
};

// create the singleton
inline sarfl_core& SCore = sarfl_core::Instance();