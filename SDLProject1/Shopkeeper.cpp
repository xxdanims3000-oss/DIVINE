#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <string>
#include <unordered_map>
#include "Shopkeeper.h"
#include "sarfl.h"
#include "GameHandler.h"
#include "Player.h"

void Shopkeeper::changeSequence(std::string sequence) {
	sequencePlace = 0;
	currentSequence = sequence;
}

void Shopkeeper::Sell() {
	state = SELLING;
	SARFL_globals::gameHandler.playergame.openInventoryinSellMode();
}

void Shopkeeper::doneSelling() {
	state = TALKING;
	changeSequence("Closing");
}

void Shopkeeper::handleClick(float MouseX, float MouseY) {
	if (sellButton != -1) {
		UIH.handleButtonClick(MouseX, MouseY, sellButton);
	}
	if (buyButton != -1) {
		UIH.handleButtonClick(MouseX, MouseY, buyButton);
	}
	if (continueButton != -1) {
		UIH.handleButtonClick(MouseX, MouseY, continueButton);
	}
}

void Shopkeeper::Continue() {
	sequencePlace++;
}

void Shopkeeper::handleAnimation() {
	currentAnimation = { ARFL.findTextureMemory("Shopkeeper"), 0, 0.0f };
	src = { 0 };
}

void Shopkeeper::render() {
	const SDL_FRect* new_src = (src.w == 0.0f && src.h == 0.0f)
		? NULL
		: &src;
	ARFL.addTextureToRenderList({ currentAnimation.texture, dest, src, false }, MIDDLE);
	return;
}

void Shopkeeper::renderDialogue() {
	if (dialogueSequences.find(currentSequence) != dialogueSequences.end()) {
		if (dialogueSequences[currentSequence].find(sequencePlace) != dialogueSequences[currentSequence].end()) {
			if (dialogue.find(dialogueSequences[currentSequence][sequencePlace]) != dialogue.end()) {
				dialogueStruct current_dialogue = dialogue[dialogueSequences[currentSequence][sequencePlace]];
				s_button* button1 = {};
				s_button* button2 = {};
				if (current_dialogue.choice1 != -1) {
					button1 = UIH.getButton(current_dialogue.choice1);
					button1->render = true;
				}
				if (current_dialogue.choice2 != -1) {
					button2 = UIH.getButton(current_dialogue.choice2);
					button2->render = true;
				}
				SDL_Surface* dialogueTextSurf = TTF_RenderText_Blended_Wrapped(font, current_dialogue.text, strlen(current_dialogue.text), { 255, 255, 255 }, SCREENWIDTH - 104);
				ARFL.replaceTextureMemory("Shopkeeper dialogue", "", SDL_CreateTextureFromSurface(renderer, dialogueTextSurf));
				SDL_DestroySurface(dialogueTextSurf);
				s_text* text = UIH.getText(dialogue_text_id);
				text->t_text = ARFL.findTextureMemory("Shopkeeper dialogue");
				ARFL.addContainerToRenderList(dialogue_container_id, MIDDLE, true, false);
			}
			else {
				std::cout << "WARNING: DIALOGUE '" << dialogueSequences[currentSequence][sequencePlace] << "' IS NOT VALID!\n";
			}
		}
		else {
			state = IDLE;
			SARFL_globals::gameHandler.playergame.unfreezePlayerInput();
		}

	}
	else {
		std::cout << "WARNING: DIALOGUE SEQUENCE '" << currentSequence << "' IS NOT VALID!\n";
	}
}

void Shopkeeper::OnClick(float MouseX, float MouseY) {
	if (state != TALKING && !mouse_button_down) {
		mouse_button_down = true;
		if (SARFL_tools::pointInRect(MouseX, MouseY, dest)) {
			std::cout << "Clicked!\n";
			state = TALKING;
			SARFL_globals::gameHandler.playergame.freezePlayerInput();
			if (first_time) {
				changeSequence("Opening");
				first_time = false;
			}
			else {
				changeSequence("Shop Query");
			}
		}
	}
}

void Shopkeeper::resetMouse() {
	mouse_button_down = false;
	return;
}

void Shopkeeper::handleKeeper() {
	s_button* sell = UIH.getButton(sellButton);
	s_button* buy = UIH.getButton(buyButton);
	s_button* continueB = UIH.getButton(continueButton);
	if (sell) {
		sell->render = false;
	}
	if (buy) {
		buy->render = false;
	}
	if (continueB) {
		continueB->render = false;
	}
	handleAnimation();
	render();
	if (state == TALKING) {
		renderDialogue();
	}
}

void Shopkeeper::setupShop() {
	SDL_FRect containerDest;
	containerDest.w = SCREENWIDTH - 100;
	containerDest.h = 200;
	containerDest.x = SCREENWIDTH / 4 - 100;
	containerDest.y = SCREENHEIGHT / 2;
	dialogue_container_id = UIH.addContainer({ 0 }, containerDest, { {{containerDest.x + 4.0f, containerDest.y + 6, containerDest.w - 2.0f, containerDest.h - 27.0f}, TEXT}, {{containerDest.x + 4.0f, containerDest.y + containerDest.h - 2.0f, 102.0f, 25.0f}, BUTTON}, { { containerDest.x + 106.0f, containerDest.y + containerDest.h - 2.0f, 102.0f, 25.0f }, BUTTON } }, "SecondaryHB", NONE, true);
	sellButton = UIH.addButton({ {0}, {0}, MIDDLE, dialogue_container_id, 0, SDL_CreateTextureFromSurface(renderer, TTF_RenderText_Blended(font, "Sell", strlen("Sell"), {255, 255, 255})), {}, [this]() { this->Sell(); } , false, {0, 0, 0}, false, true, BG_LONG, 0.0f, -10.0f }, dialogue_container_id, 1);
	continueButton = UIH.addButton({ {0}, {0}, MIDDLE, dialogue_container_id, 0, SDL_CreateTextureFromSurface(renderer, TTF_RenderText_Blended(font, "Continue", strlen("Continue"), {255, 255, 255})), {}, [this]() { this->Continue(); }, false, {0, 0, 0}, false, true, BG_LONG, 0.0f, -10.0f }, dialogue_container_id, 2);
	ARFL.allocateTextureMemory("Shopkeeper dialogue", "", nullptr);
	ARFL.allocateTextureMemory("Shopkeeper", "assets/NPCs/Gimp/Gimp-Design.png");
	dialogue_text_id = UIH.addText({ {0}, {0}, MIDDLE, 0, 0, ARFL.findTextureMemory("Shopkeeper dialogue"), false, {}, true }, dialogue_container_id, 0, false);
	dialogue = { {"Opening Dialogue 1", {"Oh, hello traveler. I've never seen somebody like you...", continueButton, -1}}, {"Opening Dialogue 2", {"Sorry if that came off as hostile, I'm Gimp, a local merchant. If you want to buy resources to get you through this rather treacherous land, or just sell what you pick up among your travels, I'm the person you need!", continueButton, -1}}, {"Shop Query", {"How may I assist you?", sellButton}}, {"Closing dialogue", {"Thanks for shopping! Please come again!", continueButton, -1}}};
	dialogueSequences = { {"Opening", {{0, "Opening Dialogue 1"}, {1, "Opening Dialogue 2"}, {2, "Shop Query"}}}, {"Shop Query", {{0, "Shop Query"}}}, {"Closing", {{0, "Closing dialogue"}}}};
}

void Shopkeeper::openShop(SDL_FRect destRect) {
	dest = destRect;
	OnLevel = true;
}

void Shopkeeper::closeShop() {
	dest = {};
	OnLevel = false;
}