#pragma once
#include <SDL3_image/SDL_image.h>
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <vector>
#include <string>
#include <cstring>
#include <iostream>
#include <algorithm>
#include <unordered_map>
#include <optional>
#include <tuple>
#include <variant>
#include <functional>
#include <random>
#include <map>
#include "Item.h"
#include "Shopkeeper.h"
// forward-declare GameHandler to avoid circular include with GameHandler.h / Item.h
class GameHandler;

// create all the necessary global variables
constexpr int SCREENWIDTH = 640;
constexpr int SCREENHEIGHT = 480;

extern SDL_Window* window;
extern SDL_Surface* screenSurface;

extern MIX_Mixer* mixer;
extern SDL_Renderer* renderer;

inline TTF_Font* font;

inline float delta_time;

inline static std::random_device rd;
inline static std::mt19937 gen(rd());

#ifdef _DEBUG
#define new new(_NORMAL_BLOCK, __FILE__, __LINE__)
#endif

// this will be needed later. This will be used to sort the rendering elements.
enum z_layers {
	TOP,
	MIDDLETOP,
	MIDDLE,
	BOTTOM
};

enum directions_enum {
	UP,
	DOWN,
	LEFT,
	RIGHT,
	TOPLEFT,
	TOPRIGHT,
	BOTTOMLEFT,
	BOTTOMRIGHT,
	ALLAROUND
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

enum text_bg {
	BG_LONG,
	BG_SQUARE,
	BG_TALL,
	BG_NONE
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
	bool renderContainer = {};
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
	int personalID = 0;
	// either text can be shown on the button or an image
	SDL_Texture* t_text = nullptr;
	s_image text_image = {};
	std::function<void()> onClick;
	bool showBackground = false;
	SDL_Color backgroundColor = {};
	bool render = true;
	bool text = false;
	text_bg background = BG_NONE;
	float bg_x_offset = 0.0f;
	float bg_y_offset = 0.0f;

	bool press_state = false;
};
struct s_text {
	SDL_FRect src = {};
	SDL_FRect dest = {};
	z_layers layer = MIDDLE;
	int containerID = 0;
	int personalID = 0;
	// because of TTF, text can be transformed into a texture, so this is really helpful!
	SDL_Texture* t_text = nullptr;
	bool showBackground = false;
	SDL_Color backgroundColor = {};
	bool render = true;
};

namespace SARFL_tools {
	inline bool pointInRect(float x, float y, const SDL_FRect& rect) {
		return (x >= rect.x &&
			x <= rect.x + rect.w &&
			y >= rect.y &&
			y <= rect.y + rect.h);
	}
	inline static float lerp(float a, float b, float t) {
		return a + t * (b - a);
	}
	inline float generateRand(float min, float max) {
		std::uniform_real_distribution<float> randomNum(min, max);
		return randomNum(gen);
	}
}

namespace SARFL_globals {
	// delete my code, replace it with your own variables!
	// declare gameHandler as extern here to avoid circular include problems
	extern GameHandler gameHandler;
	inline float volumeMultiplier = 1.0f;
	inline bool paused = false;
}

// a UI "engine" that can be used for UI elements
class sarfl_uihandler {
public:
	// vectors for referencing
	std::vector<s_container> containers = {};
	std::vector<s_button> buttons = {};
	std::vector<s_text> texts = {};
	std::vector<s_image> images = {};

	// functions for adding items to the UI handler
	int addContainer(SDL_FRect src, SDL_FRect dest, std::vector<std::pair<SDL_FRect, ui_types>> positions, const std::string texture_id, ui_animations anim, bool renderContainer);
	
	int addButton(s_button temp_struct, int container_id, int wanted_pos_id);

	int addText(s_text temp_text, int container_id, int wanted_pos_id, bool free_float);

	void handleButtonClick(float mouseX, float mouseY, int buttonId) {
		s_button* target_button = nullptr;
		for (s_button& button : buttons) {
			if (button.personalID == buttonId && button.press_state != true) {
				button.press_state = true;
				target_button = &button;
				break;
			}
		}
		if (target_button && target_button->render) {
			if (SARFL_tools::pointInRect(mouseX, mouseY, target_button->dest)) {
				if (target_button->onClick) {
					target_button->onClick();
				}
				else {
					std::cout << "ERROR: BUTTON (ID " << target_button->personalID << ") DOES NOT HAVE AN ONCLICK FUNCTION ASSIGNED TO IT!\n";
				}
			}
		}
		return;
	}

	void resetButtonStates() {
		for (s_button& button : buttons) {
			button.press_state = false;
		}
	}

	s_button* getButton(int ID) {
		for (s_button& button : buttons) {
			if (button.personalID == ID) {
				return &button;
			}
			else {
				continue;
			}
		}
		return {};
	}

	s_text* getText(int ID) {
		for (s_text& text : texts) {
			if (text.personalID == ID) {
				return &text;
			}
			else {
				continue;
			}
		}
		return {};
	}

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

		struct highlightStruct {
			SDL_FRect dest = {};
			SDL_FRect src = {};
			bool flipped = false;
			SDL_Color color = {};
			SDL_Texture* text = nullptr;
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

		std::string getTextureName(SDL_Texture* texture) {
			// this sounds useless but there are cases where you may need it
			std::string text_name = "NULL";
			for (auto& allocated_texture : textures) {
				if (allocated_texture.second == texture) {
					text_name = allocated_texture.first;
					break;
				}
				else {
					continue;
				}
			}
			return text_name;
		}

		// this function is to add a FRect to the rendering queue
		void addFRectToRenderList(const SDL_FRect& frect, SDL_Color color, z_layers ZIndex) {
			frectsToLoad.push_back({ {frect, color} , ZIndex });
			return;
		}

		void addHighlightToRenderList(SDL_Texture* texture, highlightStruct highlight) {
			highlightsToLoad.insert({ texture, highlight });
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

		void addTextToRenderList(s_text& text) {
			textsToLoad.push_back({ text, MIDDLE });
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
				else {
					std::cout << "WARNING: TEXTURE IS INVALID\n";
				}
			}
			else {
				std::cout << "WARNING: REFERENCE NAME '" << ref_name << "' IS INVALID\n";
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
		std::vector<std::pair<s_text, z_layers>> textsToLoad;
		std::map<SDL_Texture*, highlightStruct> highlightsToLoad;
		// these two maps are so that all allocated memory and things are in one place. Very efficient!
		std::unordered_map<std::string, SDL_Texture*> textures;
		std::unordered_map<std::string, SDL_FRect> atlas_pos;
		// this is so I don't have to create a separate function for each and every element to render.
		// just so that our textures, FRects, and UI elements are rendered correctly
		template<typename T>
		void sortVectorByZIndex(std::vector<std::pair<T, z_layers>>& vec) {
			std::sort(vec.begin(), vec.end(), [](const std::pair<T, z_layers>& a, const std::pair<T, z_layers>& b) {
				return a.second > b.second;
				});
			return;
		}
};

class sarfl_SoundHandler {
public:
	bool music_playing = false;
	// just so we have a singleton
	static sarfl_SoundHandler& Instance() {
		static sarfl_SoundHandler instance;
		return instance;
	}
	// grabs the necessary sound effect and plays it
	void handleMusic();
	void playSFX(int audioID, float gain);
	// setup all SFX
	void setup();
	// close all tracks that are done so there is no memory leaks
	void updateTracks();
	// close down all necessary
	void close();
};

class sarfl_particlesys {
	private:
		struct particle_struct {
			SDL_FRect dest = {};
			SDL_FRect src = {};
			SDL_Texture* texture = nullptr;
			float lifetime = 0.0f;
			float lifetimer = 0.0f;
			float pos_spread_x = 0.0f;
			float pos_spread_y = 0.0f;
			float shape_spread_w = 0.0f;
			float shape_spread_h = 0.0f;
			SDL_FRect destination = {};
			bool changeShape = false;
			bool changePosition = false;
			directions_enum pos_direction = ALLAROUND;
			SDL_Color color = {};
			float speed = 0.0f;
		};
	public:
		struct s_particle_base {
			int density = 0;
			particle_struct base = {};
			int minimum = 0;
		};
		std::vector<particle_struct> particles = {};
		void addParticles(s_particle_base ParticleBase);
		void UpdateParticlePositions();
		void clearParticles() {
			particles.clear();
		}
		static sarfl_particlesys& Instance() {
			static sarfl_particlesys instance;
			return instance;
		}
};

// make the singletons
inline sarfl_arfl& ARFL = sarfl_arfl::Instance();
inline sarfl_SoundHandler& SH = sarfl_SoundHandler::Instance();
inline sarfl_particlesys& PS = sarfl_particlesys::Instance();

// for input
inline 	SDL_Event e;

inline bool quit;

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

	bool pointInRect(float x, float y, const SDL_FRect& rect) {
		return (x >= rect.x &&
			x <= rect.x + rect.w &&
			y >= rect.y &&
			y <= rect.y + rect.h);
	}

	// get if the mouse down, and, if needed, grab its position
	std::tuple<bool, bool, std::optional<float>, std::optional<float>> mouseDown(bool needCoords) {
		bool leftClick = false;
		bool  rightClick = false;
		if (needCoords) {
			float x = 0.0f;
			float y = 0.0f;
			SDL_MouseButtonFlags mouse_down = SDL_GetMouseState(&x, &y);
			if (mouse_down & SDL_BUTTON_MASK(SDL_BUTTON_LEFT)) {
				leftClick = true;
			}
			if (mouse_down & SDL_BUTTON_MASK(SDL_BUTTON_RIGHT)) {
				rightClick = true;
			}
			float screenX = 0.0f;
			float  screenY = 0.0f;
			SDL_RenderCoordinatesFromWindow(renderer, x, y, &screenX, &screenY);
			return std::make_tuple(leftClick, rightClick, screenX, screenY);
		}
		SDL_MouseButtonFlags mouse_down = SDL_GetMouseState(nullptr, nullptr);
		if (mouse_down & SDL_BUTTON_MASK(SDL_BUTTON_LEFT)) {
			leftClick = true;
		}
		if (mouse_down & SDL_BUTTON_MASK(SDL_BUTTON_RIGHT)) {
			rightClick = true;
		}
		return std::make_tuple(leftClick, rightClick, std::nullopt, std::nullopt);
	}

	void gameUpdate();

	void gameSetup();

	void gameClose();

	// initialize libraries
	bool init();
};

// create the singleton
inline sarfl_core& SCore = sarfl_core::Instance();