#pragma once
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <unordered_map>
#include <map>
#include <string>

struct dialogueStruct {
	const char* text = "";
	int choice1 = -1;
	int choice2 = -1;
};

struct animationStruct {
	SDL_Texture* texture = nullptr;
	int frames = 0;
	float frame_delay = 0.0f;
};

enum KEEPERSTATES {
	IDLE,
	TALKING,
	SELLING
};

class Shopkeeper {
	private:
		SDL_FRect dest = {};
		SDL_FRect src = {};
		std::unordered_map<std::string, dialogueStruct> dialogue = {};
		std::map<std::string, std::map<int, std::string>> dialogueSequences = {};
		int CurrentFrame = 0;
		float frame_timer = 0.0f;
		int dialogue_container_id = -1;
		int dialogue_text_id = -1;
		KEEPERSTATES state = IDLE;
		std::string currentSequence = "";
		int sequencePlace = 0;
		bool first_time = true;
		int sellButton = -1;
		int buyButton = -1;
		int continueButton = -1;
		int closeButton = -1;
		animationStruct currentAnimation = {};
		bool mouse_button_down = false;

		void changeSequence(std::string sequence);
	public:
		static Shopkeeper& Instance() {
			static Shopkeeper instance;
			return instance;
		}
		void setupShop();
		void handleKeeper();
		void OnClick(float MouseX, float MouseY);
		void handleClick(float MouseX, float MouseY);
		void exitShop();
		void Continue();
		void Sell();
		void doneSelling();
		void render();
		void renderDialogue();
		void handleAnimation();
		void openShop(SDL_FRect destRect);
		void closeShop();
		void resetMouse();
		bool OnLevel = false;
};

inline Shopkeeper& shopkeeper = Shopkeeper::Instance();