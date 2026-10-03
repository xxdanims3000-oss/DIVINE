#pragma warning(disable : 4244)
#pragma warning(disable : 4305)

#pragma region INCLUDE HEADERS
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_mouse.h>
#include <map>
#include <stdio.h>
#include <iostream>
#include <cstddef>
#include <string>
#include <cstring>
#include <SDL3_ttf/SDL_ttf.h>
#include "PPaths.h"
#include "Player.h"
#include "HandleCarrot.h"
#include "HealthBar.h"
#include "GameHandler.h"
#include "sarfl.h"
#include "darkMatter.h"
#include "Item.h"
#include "Shopkeeper.h"
#pragma endregion

#pragma region VARIABLES & CONTAINERS
// Other Classes
Enemy carrot;
Healthbar healthBar;
Player mainPlayer;
PPaths pPaths;
darkMatter darkmatter;
// Movement
float speed = 6.0f;
int maxSpeed = 120;
bool moving = false;
float VelocityY = 0.0f;
const int maxVelY = -30.0f;
const float Friction = 120.0f;
float Gravity = 1200.0f;
const float JumpPower = 700.0f;
bool Jumping = false;
bool Falling = false;
bool fall_transition_completed = false;
int coyoteTimer = 0;
int coyoteMax = 3;
bool coyote_state = false;
bool jumpInitiated = false;
bool jump_state = false;
bool idle = false;
bool step_particles_emitted = false;
bool can_update_y = true;
const int screenTopThreshold = 100;

// Mouse GUI
int mouse_container_id = -1;
int mouse_sell_text_id = -1;

// inventory
std::vector<std::tuple<int, s_item, int, int>> inv_buttons = {};
std::vector<std::tuple<int, int>> inv_quants = {};
int maxItems = 64;
bool sellMode = false;
bool inv_button_state = false;
bool inventoryTogglable = true;
int inventory_container_id = -1;

// Health
int Alive = true;
int healthToNegate = 0;

// Animation
int FRAME_WIDTH = 100;
int FRAME_HEIGHT = 200;
int CurrentFrame = 0;
float FrameTimer = 0.0f;
float FRAME_DELAY = 4.0f; // Frames
bool flipped = false;
int MaxFrames = 4;

// knockback
bool KnockbackActive = false;
bool PassiveKnockbackActive = false;
float VelocityX = 0.0f;
int KnockbackTimer = 0;
int KnockbackDuration = 10;
int KnockbackX = 0;
int KnockbackY = 0;
int PKnockbackTimer = 0;
int PKnockbackDuration = 10;
// Attack
float attackCooldown = 0.0f;
float maxCooldown = 4.0 / 40.0f;
bool alreadyAirAttacked = false;
float damage = 1.0f;
// Misc
int Money = 0;
Uint64 new_dt;
Uint64 old_dt;
SDL_Surface* moneySurf = nullptr;
SDL_Gamepad* gamepad = nullptr;
bool gamepadInitialized = false;
bool debug_mode_state = false;
SDL_Texture* currentLoadedSurface = nullptr;
SDL_Color color = { 255, 255, 255 };
SDL_Color tt_color = { 0, 255, 0 };
SDL_FRect destRect = {};
#pragma endregion

#pragma region MISC FUNCTIONS
void Player::ActivateKnockback(int x, int y) {
	if (KnockbackActive != true) {
		KnockbackActive = true;
		KnockbackX = x;
		KnockbackY = y;
	}
}

void Player::freezePlayerInput() {
	CanMove = false;
	CanJump = false;
	inventoryTogglable = false;
}

void Player::unfreezePlayerInput() {
	CanMove = false;
	CanJump = false;
	inventoryTogglable = true;
}

void Player::adjustMoney() {
	Money++;
}

void Player::takeDamage(int damage) {
	healthToNegate = damage;
}

void Player::openInventoryinSellMode() {
	sellMode = true;
	inventoryToggled = true;
	std::cout << "Selling!\n";
}

void inventoryButtonClicked() {
	if (sellMode) {
		int i = 0;
		for (auto& inv_button : inv_buttons) {
			s_button* button = UIH.getButton(std::get<0>(inv_button));
			if (button->press_state && button->dest.h != 0.0f) {
				if (std::get<2>(inv_button) > 0) {
					Money += std::get<1>(inv_button).price;
					std::get<2>(inv_button)--;
					s_text* text = UIH.getText(std::get<3>(inv_button));
					std::get<1>(inv_quants[i])--;
					SDL_Surface* quantSurf = TTF_RenderText_Blended(font, std::to_string(std::get<1>(inv_quants[i])).c_str(), strlen(std::to_string(std::get<1>(inv_quants[i])).c_str()), {255, 255, 255});
					ARFL.replaceTextureMemory("Inventory quantity string " + text->personalID, "", SDL_CreateTextureFromSurface(renderer, quantSurf));
					SDL_DestroySurface(quantSurf);
					text->t_text = ARFL.findTextureMemory("Inventory quantity string " + text->personalID);
					if (std::get<1>(inv_quants[i]) == 0) {
						text->render = false;
						button->t_text = ARFL.findTextureMemory("None inventory string");
						button->text = true;
						std::get<1>(inv_button) = {};
					}
				}
				else {
					std::cout << "There's nothing in this slot\n";
				}
				break;
			}
			i++;
		}
	}
	return;
}

void inventoryButtonHovering(float MouseX, float MouseY) {
	for (auto& button : inv_buttons) {
		s_button* inv_button = UIH.getButton(std::get<0>(button));
		if (SARFL_tools::pointInRect(MouseX, MouseY, inv_button->dest)) {
			s_text* text = UIH.getText(mouse_sell_text_id);
			int price = std::get<1>(button).price;
			ARFL.replaceTextureMemory("Mouse Sell Text", "", SDL_CreateTextureFromSurface(renderer, TTF_RenderText_Blended(font, (std::to_string(price) + " tin coins").c_str(), strlen((std::to_string(price) + " tin coins").c_str()), tt_color)));
			text->t_text = ARFL.findTextureMemory("Mouse Sell Text");
			ARFL.addTextToRenderList(*text);
		} 
	}
}

void Player::attackFinished() {
	Attacking = false;
	can_update_y = true;
}

void Player::addItemToInventory(s_item item) {
	int i = 0;
	for (auto& inv_button : inv_buttons) {
		if (std::get<1>(inv_button).sprite == item.sprite && std::get<2>(inv_button) < maxItems) {
			std::get<2>(inv_button)++;
			s_text* text = UIH.getText(std::get<3>(inv_button));
			std::get<1>(inv_quants[i]) += 1;
			std::string itemQuantS = std::to_string(std::get<1>(inv_quants[i]));
			const char* itemQuantC = itemQuantS.c_str();
			SDL_Surface* quantSurf = TTF_RenderText_Blended(font, itemQuantC, strlen(itemQuantC), { 255, 255, 255 });
			ARFL.replaceTextureMemory("Inventory quantity string " + text->personalID, "", SDL_CreateTextureFromSurface(renderer, quantSurf));
			SDL_DestroySurface(quantSurf);
			text->t_text = ARFL.findTextureMemory("Inventory quantity string " + text->personalID);
			break;
		} else if (std::get<1>(inv_button).sprite == nullptr) {
			std::get<1>(inv_button) = item;
			std::get<2>(inv_button)++;
			s_button* button = UIH.getButton(std::get<0>(inv_button));
			s_text* text = UIH.getText(std::get<3>(inv_button));
			std::get<1>(inv_quants[i]) += 1;
			std::string itemQuantS = std::to_string(std::get<1>(inv_quants[i]));
			const char* itemQuantC = itemQuantS.c_str();
			SDL_Surface* quantSurf = TTF_RenderText_Blended(font, itemQuantC, strlen(itemQuantC), { 255, 255, 255 });
			ARFL.allocateTextureMemory("Inventory slot string " + button->personalID, "", item.sprite);
			ARFL.allocateTextureMemory("Inventory quantity string " + text->personalID, "", SDL_CreateTextureFromSurface(renderer, quantSurf));
			SDL_DestroySurface(quantSurf);
			button->t_text = ARFL.findTextureMemory("Inventory slot string " + button->personalID);
			button->text = false;
			text->t_text = ARFL.findTextureMemory("Inventory quantity string " + text->personalID);
			text->render = true;
			break;
		}
		i++;
	}
}
#pragma endregion

#pragma region PLAYER FUNCTIONS

void Player::setupPlayer(Player& player, int money, int health, int path, int progress) {
	Player::Attacking = false;
	PlayerHealth = health;

	pPaths.setPath(path, progress, *this);
	path = pPaths.getPath();
	progress = pPaths.getProgress();
	playerPath = path;
	pathProgress = progress;
	MaxHealth = 100 * healthMultiplier;
	if (PlayerHealth > MaxHealth) {
		PlayerHealth = MaxHealth;
	}
	damage *= attackMultiplier;
	std::cout << "New hp multiplier: " << healthMultiplier << " New attack multiplier: " << attackMultiplier << " New health: " << MaxHealth << " New attack force: " << damage << std::endl;

	mainPlayer = player;

	Money = money;

	SDL_FRect inventoryFRect = {};
	inventoryFRect.x = SCREENWIDTH / 12;
	inventoryFRect.y = SCREENWIDTH / 12;
	inventoryFRect.w = SCREENWIDTH - 100;
	inventoryFRect.h = SCREENHEIGHT - 100;
	inventory_container_id = UIH.addContainer({ 0 }, inventoryFRect, { {{100, 100, 50, 50}, BUTTON}, {{175, 100, 50, 50}, BUTTON }, {{125, 140, 25, 25 }, TEXT}, {{200, 140, 25, 25 }, TEXT} }, "SecondaryHB", EASE, true);

	currentLoadedSurface = ARFL.findTextureMemory("IdleN");

	SDL_Rect fillRect = {};
	fillRect.x = 0;
	fillRect.y = 0;
	fillRect.w = SCREENWIDTH;
	fillRect.h = SCREENHEIGHT;
	// Surface -> Texture
	ARFL.allocateTextureMemory("None inventory string", "", SDL_CreateTextureFromSurface(renderer, TTF_RenderText_Blended(font, "No item", strlen("No item"), color)));
	ARFL.allocateTextureMemory("Zero inventory quantity", "", SDL_CreateTextureFromSurface(renderer, TTF_RenderText_Blended(font, "0", strlen("0"), color)));
	ARFL.allocateTextureMemory("Mouse Sell Text", "", SDL_CreateTextureFromSurface(renderer, TTF_RenderText_Blended(font, "0 tin coins", strlen("0 tin coins"), color)));
	inv_buttons.push_back({ UIH.addButton({ {0}, {0}, MIDDLE, 0, 0, ARFL.findTextureMemory("None inventory string"), {}, inventoryButtonClicked, true, {155, 155, 155, 255}, true, true }, inventory_container_id, 0), {}, 0, 0 });
	inv_buttons.push_back({ UIH.addButton({ {0}, {0}, MIDDLE, 0, 0, ARFL.findTextureMemory("None inventory string"), {}, inventoryButtonClicked, true, {155, 155, 155, 255}, true, true }, inventory_container_id, 1), {}, 0, 0 });
	inv_quants.push_back({ UIH.addText({{0}, {0}, MIDDLE, 0, 0, ARFL.findTextureMemory("Zero inventory quantity"), false, {155, 155, 155, 255}, false}, inventory_container_id, 2, false), 0 });
	inv_quants.push_back({ UIH.addText({{0}, {0}, MIDDLE, 0, 0, ARFL.findTextureMemory("Zero inventory quantity"), false, {155, 155, 155, 255}, false}, inventory_container_id, 3, false), 0 });
	mouse_sell_text_id = UIH.addText({ {0}, {0, 0, 9999, 9999}, MIDDLE, 0, 0, ARFL.findTextureMemory("Mouse Sell Text"), false, {155, 155, 155, 255}, false }, -1, 0, true);
	std::get<3>(inv_buttons[0]) = std::get<0>(inv_quants[0]);
	std::get<3>(inv_buttons[1]) = std::get<0>(inv_quants[1]);

	delta_time = 0.0f;

	new_dt = SDL_GetPerformanceCounter();
	old_dt = SDL_GetPerformanceCounter();

	SARFL_globals::gameHandler.getInventorySaveData(*this);
}

void Player::updatePlayer() {
		auto [leftClick, rightClick, MouseX, MouseY] = SCore.mouseDown(true);
		Player::PlayerHealth -= healthToNegate;
		healthToNegate = 0;
		new_dt = SDL_GetPerformanceCounter();
		delta_time = (float)(new_dt - old_dt) / SDL_GetPerformanceFrequency();
		old_dt = new_dt;
		#pragma region INPUT
				while (SDL_PollEvent(&e)) {
					if (e.type == SDL_EVENT_QUIT) {
						quit = true;
					}
					if (!gamepadInitialized) {
						int count = 0;
						SDL_JoystickID* ids = SDL_GetGamepads(&count);
						if (count > 0 && SDL_IsGamepad(ids[0])) {
							gamepad = SDL_OpenGamepad(ids[0]);
							if (gamepad) {
								SDL_Log("Gamepad opened: %s", SDL_GetGamepadName(gamepad));
								gamepadInitialized = true;
							}
							else {
								SDL_Log("Failed to open gamepad: %s", SDL_GetError());
							}
						}
						if (ids) SDL_free(ids);
					}
					if (e.type == SDL_EVENT_KEY_UP) {
						if (e.key.scancode == SDL_SCANCODE_D || e.key.scancode == SDL_SCANCODE_A) {
							VelocityX = 0;
							moving = false;
						}
						if (e.key.scancode == SDL_SCANCODE_I) {
							inv_button_state = false;
						}
						if (e.key.scancode == SDL_SCANCODE_F3) {
							debug_mode_state = false;
						}
						if (e.key.scancode == SDL_SCANCODE_W) {
							coyote_state = false;
							coyoteTimer = coyoteMax;
							if (VelocityY < 0) VelocityY = 0;
						}
					}
					if (e.type == SDL_EVENT_MOUSE_BUTTON_UP) {
						UIH.resetButtonStates();
						itemHandler.MouseLifted();
						shopkeeper.resetMouse();
					}
				}

				if (!SARFL_globals::gameHandler.levelLoading) {

					float x = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX) / 32767.0f;


					const float deadzone = 0.9f;

					if (SCore.keyDown(SDL_SCANCODE_W) && CanJump) {
						if (VelocityY > maxVelY || coyoteTimer < coyoteMax) {
							if (!Jumping && VelocityY == 0 || coyoteTimer < coyoteMax && !jumpInitiated && !jump_state) {
								jump_state = true;
								jumpInitiated = true;
								Jumping = true;
								SH.playSFX(2, 0.35f);
								VelocityY = -JumpPower;
								MaxFrames = 1;
								FRAME_HEIGHT = 200;
								FRAME_WIDTH = 100;
								FRAME_DELAY = 4.0f;
								currentLoadedSurface = flipped ? ARFL.findTextureMemory("JumpF") : ARFL.findTextureMemory("JumpN");
							}
							else if (Jumping && VelocityY < 0 && jumpInitiated && jump_state || coyote_state) {
								Jumping = true;
								VelocityY -= JumpPower;
								MaxFrames = 1;
								FRAME_HEIGHT = 200;
								FRAME_WIDTH = 100;
								FRAME_DELAY = 4.0f;
								currentLoadedSurface = flipped ? ARFL.findTextureMemory("JumpF") : ARFL.findTextureMemory("JumpN");
							}

						}
						else {
							jump_state = false;
							CanJump = false;
						}
					}

					if (gamepad && SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_SOUTH)) {
						if (VelocityY > maxVelY) {
							if (!Jumping && VelocityY == 0) {
								Jumping = true;
								SH.playSFX(2, 0.35f);
								VelocityY -= JumpPower;
								MaxFrames = 1;
								CurrentFrame = 0;
								FRAME_HEIGHT = 200;
								FRAME_WIDTH = 100;
								FRAME_DELAY = 4.0f;
								currentLoadedSurface = flipped ? ARFL.findTextureMemory("JumpF") : ARFL.findTextureMemory("JumpN");
							}
							else if (Jumping && VelocityY < 0) {
								Jumping = true;
								VelocityY -= JumpPower;
								MaxFrames = 1;
								FRAME_HEIGHT = 200;
								FRAME_WIDTH = 100;
								FRAME_DELAY = 4.0f;
								currentLoadedSurface = flipped ? ARFL.findTextureMemory("JumpF") : ARFL.findTextureMemory("JumpN");
								if (CurrentFrame >= 1) {
									CurrentFrame = 0;
								}
							}
						}
						else {
							CanJump = false;
						}
					}

					if (leftClick && inventoryToggled) {
						for (auto& inv_button : inv_buttons)
							UIH.handleButtonClick(MouseX.value(), MouseY.value(), std::get<0>(inv_button));
					}

					if (rightClick && !Attacking && !inventoryToggled && !alreadyAirAttacked && attackCooldown <= 0) {
						CanMove = false;
						CanJump = false;
						CurrentFrame = 0;
						FrameTimer = 0;
						Attacking = true;
						moving = false;
						currentLoadedSurface = flipped ? ARFL.findTextureMemory("AttackF") : ARFL.findTextureMemory("AttackN");
						MaxFrames = 6;
						FRAME_HEIGHT = 200;
						FRAME_WIDTH = 100;
						if (!Jumping && !Falling) {
							darkmatter.initiateAttack(destRect, flipped, damage, GROUND, 35.0f, -1.0f);
							attackCooldown = maxCooldown;
						}
						else {
							if (MouseY > SCREENHEIGHT / 2) {
								darkmatter.initiateAttack(destRect, flipped, damage, AIRDOWN, 20.0f, 40.0f);
							}
							else {
								darkmatter.initiateAttack(destRect, flipped, damage, AIRUP, 20.0f, 40.0f);
							}
							can_update_y = false;
							alreadyAirAttacked = true;
						}
					}

					if (SCore.keyDown(SDL_SCANCODE_I) && inventoryTogglable) {
						if (!inv_button_state) {
							inventoryToggled = !inventoryToggled;
							inv_button_state = true;
						}
					}
					else if (SCore.keyDown(SDL_SCANCODE_I) && !inventoryTogglable && sellMode) {
						if (!inv_button_state) {
							inventoryToggled = false;
							inv_button_state = true;
							shopkeeper.doneSelling();
							sellMode = false;
						}
					}
					if (SCore.keyDown(SDL_SCANCODE_A) && CanMove && !Attacking) {
						if (!Jumping && !Falling) {
							currentLoadedSurface = ARFL.findTextureMemory("WalkF");
							MaxFrames = 4;
							FRAME_HEIGHT = 200;
							FRAME_WIDTH = 100;
							FRAME_DELAY = 4;
							if (!moving) {
								CurrentFrame = 0;
								FrameTimer = 0;
							}
						}
						VelocityX -= -speed * delta_time;
						flipped = true;
						moving = true;
					}

					if (SCore.keyDown(SDL_SCANCODE_D) && CanMove && !Attacking) {
						VelocityX += speed * delta_time;
						flipped = false;
						moving = true;
						if (!Jumping && !Falling) {
							currentLoadedSurface = ARFL.findTextureMemory("WalkN");
							MaxFrames = 4;
							FRAME_HEIGHT = 200;
							FRAME_WIDTH = 100;
							FRAME_DELAY = 4;
						}
					}

					if (gamepad && x > deadzone) {
						if (CanMove && !Attacking) {
							VelocityX += speed * delta_time;
							flipped = false;
							moving = true;
							if (!Jumping && !Falling) {
								currentLoadedSurface = ARFL.findTextureMemory("WalkN");
								MaxFrames = 3;
							}
						}
					}
					else if (gamepad && x < -deadzone) {
						if (CanMove && !Attacking) {
							VelocityX -= -speed * delta_time;
							flipped = true;
							moving = true;
							if (!Jumping && !Falling) {
								currentLoadedSurface = ARFL.findTextureMemory("WalkF");
								MaxFrames = 3;
							}
						}
					}
					else if (gamepad) {
						VelocityX = 0;
						moving = false;
					}
					if (gamepad && SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_WEST)) {
						CanMove = false;
						CanJump = false;
						CurrentFrame = 0;
						FrameTimer = 0;
						Attacking = true;
						moving = false;
						currentLoadedSurface = flipped ? ARFL.findTextureMemory("AttackF") : ARFL.findTextureMemory("AttackN");
						MaxFrames = 7;
						FRAME_HEIGHT = 200;
						FRAME_WIDTH = 100;
						FRAME_DELAY = 2.0f;
					}

					if (SCore.keyDown(SDL_SCANCODE_F3)) {
						if (!debug_mode_state) {
							SARFL_globals::gameHandler.DEBUG_COLLISION = !SARFL_globals::gameHandler.DEBUG_COLLISION;
							debug_mode_state = true;
						}
					}

					if (SARFL_globals::gameHandler.DEBUG_COLLISION) {
						ARFL.addFRectToRenderList({ MouseX.value(), MouseY.value(), 10, 10}, {255, 255, 255, 255}, TOP);
					}

				}
				if (SCore.keyDown(SDL_SCANCODE_ESCAPE)) {
					quit = true;
				}
		#pragma endregion

		#pragma region ANIMATIONS AND ACTIONS
				if (CurrentFrame >= MaxFrames) {
					CurrentFrame = 0;
					FrameTimer = 0;
				}
				if (FrameTimer * 60 >= FRAME_DELAY) {
					FrameTimer = 0;
					CurrentFrame++;

					if (CurrentFrame >= MaxFrames) {
						if (!Attacking) {
							CurrentFrame = 0;
							CanMove = true;
							CanJump = true;
							FRAME_HEIGHT = 200;
							FRAME_WIDTH = 100;
							FRAME_DELAY = 4.0;
							if (Falling) {
								fall_transition_completed = true;
							}
						}
						else {
							CurrentFrame = 0;
						}
					}
				}
				destRect.x = mainPlayer.ImageX;
				destRect.y = mainPlayer.ImageY;
				destRect.w = FRAME_WIDTH;
				destRect.h = FRAME_HEIGHT;

				if (VelocityY > 0) {
					Falling = true;
				}

				if (Jumping || Falling && !Attacking) {
					if (VelocityY < 0) {
						currentLoadedSurface = flipped ? ARFL.findTextureMemory("JumpF") : ARFL.findTextureMemory("JumpN");
						Jumping = true;
						coyoteTimer = coyoteMax;
						Falling = false;
						if (flipped) {
							PS.addParticles({ 30, { {destRect.x + destRect.w / 2 + 15, destRect.y + destRect.h - 5, 8, 8}, {0}, nullptr, 1.4f, 0.0f, 80.0f, 20.0f, 2.0f, 2.0f, {}, true, true, ALLAROUND, {0, 0, 0, 255}, 2.5f }, 10 });
						}
						else {
							PS.addParticles({ 30, { {destRect.x + destRect.w / 2 - 15, destRect.y + destRect.h - 5, 8, 8}, {0}, nullptr, 1.4f, 0.0f, 80.0f, 20.0f, 2.0f, 2.0f, {}, true, true, ALLAROUND, {0, 0, 0, 255}, 2.5f }, 10 });
						}
						MaxFrames = 1;
						CurrentFrame = 0;
					}
					else if (VelocityY > 5) {
						currentLoadedSurface = flipped ? ARFL.findTextureMemory("FallF") : ARFL.findTextureMemory("FallN");
						FRAME_DELAY = 5;
						MaxFrames = 2;
						if (fall_transition_completed) {
							CurrentFrame = 1;
						}
						else {
							FrameTimer += 0.5f * delta_time;
						}
						Falling = true;
						Jumping = false;
						if (CurrentFrame >= 2) {
							CurrentFrame = 0;
						}
						if (jump_state && !coyote_state) {
							coyoteTimer = coyoteMax;
						}
						if (coyoteTimer < coyoteMax) {
							coyote_state = true;
							coyoteTimer++;
						}
						else {
							CanJump = false;
							jump_state = false;
						}
					}
				}
				if (moving == true && CanMove == true) {
					FrameTimer += 0.5f * delta_time;
					if (FrameTimer >= FRAME_DELAY) {
						FrameTimer = 0;
						CurrentFrame++;
						if (CurrentFrame >= MaxFrames) {
							CurrentFrame = 0;
						}
					}
					if (CurrentFrame == 1 || CurrentFrame == 3) {
						if (!step_particles_emitted) {
							if (flipped) {
								PS.addParticles({ 10, { {destRect.x + 5, destRect.y + destRect.h - 10, 5, 5}, {0}, nullptr, 1.4f, 0.0f, 40.0f, 20.0f, 2.0f, 2.0f, {}, true, true, TOPRIGHT, {0, 0, 0, 255}, 2.5f }, 2 });
							}
							else {
								PS.addParticles({ 10, { {destRect.x + destRect.w - 25, destRect.y + destRect.h - 10, 5, 5}, {0}, nullptr, 1.4f, 0.0f, 40.0f, 20.0f, 2.0f, 2.0f, {}, true, true, TOPLEFT, {0, 0, 0, 255}, 2.5f }, 2 });
							}
							step_particles_emitted = true;
						}
					}
					else {
						step_particles_emitted = false;
					}
				}
				else if (Attacking == true) {
					FrameTimer += 0.5f * delta_time;
					CanMove = false;
					VelocityX = 0;
					VelocityY = 0;
					currentLoadedSurface = flipped ? ARFL.findTextureMemory("AttackF") : ARFL.findTextureMemory("AttackN");
					MaxFrames = 6;
					FRAME_DELAY = 1.0f;
					FRAME_HEIGHT = 200;
					FRAME_WIDTH = 100;
				}

				if (KnockbackActive == true) {
					if (KnockbackTimer >= KnockbackDuration) {
						KnockbackActive = false;
						KnockbackTimer = 0;
						CanMove = true;
					}
					else {
						Jumping = true;
						CanMove = false;
						KnockbackTimer++;
						VelocityX = -KnockbackX;
						VelocityY = -KnockbackY;
					}
				}

				if (!moving && !Jumping && !Falling && !Attacking) {
					MaxFrames = 6;
					FRAME_HEIGHT = 200;
					FRAME_WIDTH = 100;
					FRAME_DELAY = 10;
					if (flipped) {
						currentLoadedSurface = ARFL.findTextureMemory("IdleF");
					}
					else {
						currentLoadedSurface = ARFL.findTextureMemory("IdleN");
					}
					FrameTimer += 0.5f * delta_time;
					if (!Jumping && !Falling) {
						FrameTimer += 0.5f * delta_time;
						if (FrameTimer >= FRAME_DELAY) {
							FrameTimer = 0;
							CurrentFrame++;
							if (CurrentFrame >= MaxFrames) {
								CurrentFrame = 0;
							}
						}
					}
				}
				SDL_FRect srcRect = {};
				srcRect.x = CurrentFrame * FRAME_WIDTH;
				srcRect.y = 0;
				srcRect.w = FRAME_WIDTH;
				srcRect.h = FRAME_HEIGHT;
		#pragma endregion

		#pragma region LEVEL INTERACTION
				SDL_FRect DetectionBox = {};
				DetectionBox.x = destRect.x;
				DetectionBox.y = destRect.y;
				DetectionBox.w = 100;
				DetectionBox.h = 200;
				auto [touchingRight, rightEdgeY] = SARFL_globals::gameHandler.TouchingRightEdge(DetectionBox);
				auto [touchingLeft, LeftEdgeY] = SARFL_globals::gameHandler.TouchingLeftEdge(DetectionBox);
				auto [touchingBottom, bottomY] = SARFL_globals::gameHandler.TouchingBottomEdge(DetectionBox);
				auto [touchingTop, topY] = SARFL_globals::gameHandler.TouchingTopEdge(DetectionBox);
				if (touchingRight) {
					VelocityX = 0;
					mainPlayer.ImageX = 64;
					VelocityY = 0;
					mainPlayer.ImageY = rightEdgeY - destRect.h;
					SARFL_globals::gameHandler.playergame.ImageX = mainPlayer.ImageX;
					SARFL_globals::gameHandler.ChangeLevel(1, 0);
				}
				else if (touchingLeft) {
					SARFL_globals::gameHandler.ChangeLevel(-1, 0);
					VelocityX = 0;
					mainPlayer.ImageX = SARFL_globals::gameHandler.levelend - 128;
					VelocityY = 0;
					mainPlayer.ImageY = LeftEdgeY - destRect.h;
					SARFL_globals::gameHandler.playergame.ImageX = mainPlayer.ImageX;
					SARFL_globals::gameHandler.playergame.ImageY = mainPlayer.ImageY;
					if (SARFL_globals::gameHandler.ScrollingLevelX) {
						SARFL_globals::gameHandler.setOffset(mainPlayer.ImageX / 64 - (SCREENWIDTH / 64 / 2), mainPlayer.ImageY / 64 - (SCREENHEIGHT / 64 / 2), "left");
						mainPlayer.ImageX = (SARFL_globals::gameHandler.levelend - 128) - SARFL_globals::gameHandler.offsetX;
					}
				}
				else if (touchingBottom) {
					VelocityY = 0;
					VelocityX = 0;
					SARFL_globals::gameHandler.ChangeLevel(0, 1);
					auto [DEX, DEY] = SARFL_globals::gameHandler.getDECoords();
					mainPlayer.ImageX = DEX;
					mainPlayer.ImageY = DEY - FRAME_HEIGHT;   // put feet on the tile
					if (ImageY < 0) ImageY = 0;    // prevent off-screen spawn
					SARFL_globals::gameHandler.playergame.ImageX = mainPlayer.ImageX;
					SARFL_globals::gameHandler.playergame.ImageY = mainPlayer.ImageY;
					SARFL_globals::gameHandler.setOffset(mainPlayer.ImageX / 64 - (SCREENWIDTH / 64 / 2), mainPlayer.ImageY / 64 - (SCREENHEIGHT / 64 / 2), "top");
				}
				else if (touchingTop) {
					VelocityY = 0;
					VelocityX = 0;
					SARFL_globals::gameHandler.ChangeLevel(0, -1);
					auto [UEX, UEY] = SARFL_globals::gameHandler.getUECoords();
					mainPlayer.ImageX = UEX;
					mainPlayer.ImageY = UEY - FRAME_HEIGHT;
					if (mainPlayer.ImageY < 0) mainPlayer.ImageY = 0; // prevent instant retrigger
					SARFL_globals::gameHandler.playergame.ImageX = mainPlayer.ImageX;
					SARFL_globals::gameHandler.playergame.ImageY = mainPlayer.ImageY;
					SARFL_globals::gameHandler.setOffset(mainPlayer.ImageX / 64 - (SCREENWIDTH / 64 / 2), mainPlayer.ImageY / 64 - (SCREENHEIGHT / 64 / 2), "bottom");
				}

				SDL_FRect tempRect = DetectionBox;
				if (flipped) {
					tempRect.x -= destRect.w / 2 - 40;
				}
				else {
					tempRect.x += destRect.w / 2 - 40;
				}
				bool XOverlapped = false;
				int XBarrier = 0;

				if (flipped) {
					XOverlapped = SARFL_globals::gameHandler.CheckForPlayerPlatformOverlapX(tempRect, true).first;
					XBarrier = SARFL_globals::gameHandler.CheckForPlayerPlatformOverlapX(tempRect, true).second;
				}
				else {
					XOverlapped = SARFL_globals::gameHandler.CheckForPlayerPlatformOverlapX(tempRect, false).first;
					XBarrier = SARFL_globals::gameHandler.CheckForPlayerPlatformOverlapX(tempRect, false).second;
				}

				if (!XOverlapped || PassiveKnockbackActive) {
					if (!PassiveKnockbackActive && !KnockbackActive) {
						CanMove = true;
					}
					if (moving || KnockbackActive || PassiveKnockbackActive) {
						VelocityX += Friction * delta_time;

						if (flipped == true) {
							mainPlayer.ImageX += -VelocityX * delta_time;
						}
						else {
							mainPlayer.ImageX += VelocityX * delta_time;
						}
						if (VelocityX > maxSpeed) {
							VelocityX = maxSpeed;
						}
						if (VelocityX < -maxSpeed) {
							VelocityX = -maxSpeed;
						}

						if (PassiveKnockbackActive) {
							PKnockbackTimer++;
							if (PKnockbackTimer >= PKnockbackDuration) {
								PassiveKnockbackActive = false;
								PKnockbackTimer = 0;
							}
						}
					}
					else {
						VelocityX = 0;
						if (!PassiveKnockbackActive) {
							PassiveKnockbackActive = false;
						}
					}
					// Keep the moving flag consistent with actual horizontal velocity
					if (!KnockbackActive && !PassiveKnockbackActive) {
						if (VelocityX == 0) {
							moving = false;
						}
						else {
							moving = true;
						}
					}
				}
				else {
					VelocityX = 0;
				}

				if (mainPlayer.ImageX >= SCREENWIDTH - 200 && SARFL_globals::gameHandler.levelLoading) {
					bool Scrolling = SARFL_globals::gameHandler.ChangeCameraOffsetFront(0.07f);
					if (Scrolling) {
						mainPlayer.ImageX = SCREENWIDTH - 202;
					}
				}
				if (mainPlayer.ImageX <= 200 && SARFL_globals::gameHandler.levelLoading) {
					bool Scrolling = SARFL_globals::gameHandler.ChangeCameraOffsetBack(0.07f);
					if (Scrolling) {
						mainPlayer.ImageX = 201;
					}
				}
				else {
					SARFL_globals::gameHandler.doneTransitioningX = true;
				}

				if (mainPlayer.ImageX >= SCREENWIDTH / 2 && SARFL_globals::gameHandler.doneTransitioningX) {
					bool Scrolling = SARFL_globals::gameHandler.ChangeCameraOffsetFront(VelocityX / 50);
					if (Scrolling) {
						mainPlayer.ImageX = SCREENWIDTH / 2;
					}
				}
				if (mainPlayer.ImageX <= SCREENWIDTH / 2 - 5 && SARFL_globals::gameHandler.doneTransitioningX) {
					bool Scrolling = SARFL_globals::gameHandler.ChangeCameraOffsetBack(VelocityX / 50);
					if (Scrolling) {
						mainPlayer.ImageX = SCREENWIDTH / 2 - 5;
					}
				}
				if (can_update_y) {
					VelocityY += Gravity * delta_time;
					mainPlayer.ImageY += VelocityY * delta_time;
					bool hasPlatformOverlap = SARFL_globals::gameHandler.CheckForPlayerPlatformOverlap(DetectionBox, VelocityY).first;
					int GroundY = SARFL_globals::gameHandler.CheckForPlayerPlatformOverlap(DetectionBox, VelocityY).second;
					if (hasPlatformOverlap && mainPlayer.ImageY > GroundY - DetectionBox.h && mainPlayer.ImageY < GroundY && VelocityY > 0 && !Jumping) {
						if (GroundY > 0) {
							mainPlayer.ImageY = GroundY - destRect.h + 1;
						}
						else {
							SDL_Log("Warning: Invalid GroundY");
						}
						VelocityY = 0;
						if (Falling == true && !SARFL_globals::gameHandler.levelLoading) {
							PS.addParticles({ 20, { {destRect.x + destRect.w / 2, destRect.y + destRect.h, 5, 5}, {0}, nullptr, 1.4f, 0.0f, 40.0f, 20.0f, 2.0f, 2.0f, {}, true, true, UP, {0, 0, 0, 255}, 2.5f }, 10 });
						}
						Jumping = false;
						Falling = false;
						SARFL_globals::gameHandler.toggleYTrans();
						if (!Attacking) {
							if (!moving) {
								if (flipped) {
									currentLoadedSurface = ARFL.findTextureMemory("IdleF");
								}
								else {
									currentLoadedSurface = ARFL.findTextureMemory("IdleN");
								}
								MaxFrames = 6;
								FRAME_HEIGHT = 200;
								FRAME_WIDTH = 100;
								FRAME_DELAY = 10;
							}
							else {
								if (!flipped) {
									currentLoadedSurface = ARFL.findTextureMemory("WalkN");
								}
								else {
									currentLoadedSurface = ARFL.findTextureMemory("WalkF");
								}
								MaxFrames = 4;
								FRAME_HEIGHT = 200;
								FRAME_WIDTH = 100;
								FRAME_DELAY = 4;
							}
							CanJump = true;
							jumpInitiated = false;
							coyoteTimer = 0;
							fall_transition_completed = false;
							alreadyAirAttacked = false;
						}
					}
					else if (mainPlayer.ImageY > GroundY) {
						VelocityY = 10;
					}
				}

				auto [scrollingY, scrollingUp] = SARFL_globals::gameHandler.ChangeCameraOffsetUp(mainPlayer.ImageY, VelocityY);

				if (scrollingY) {
					if (scrollingUp) {
						mainPlayer.ImageY += 384.0f * delta_time;
					}
					else {
						mainPlayer.ImageY -= 384.0f * delta_time;
					}
				}
				SARFL_globals::gameHandler.CheckForCoinOverlap(&DetectionBox);
		#pragma endregion

		#pragma region RENDERING
				SDL_FRect SecondarySrc = {};
				SecondarySrc.y = 47;
				SecondarySrc.x = 47;
				SecondarySrc.w = 206;
				SecondarySrc.h = 56;

				std::string moneyStr = std::to_string(Money);
				const char* moneyCStr = moneyStr.c_str();
				moneySurf = TTF_RenderText_Blended(font, moneyCStr, strlen(moneyCStr), color);
				ARFL.replaceTextureMemory("moneyTexture", nullptr, SDL_CreateTextureFromSurface(renderer, moneySurf));
				SDL_DestroySurface(moneySurf);
				moneySurf = nullptr;

				SDL_FRect TextRect = {};
				TextRect.y = 110;
				TextRect.x = 80;
				float textW, textH;
				if (!SDL_GetTextureSize(ARFL.findTextureMemory("moneyTexture"), &textW, &textH)) {
					//std::cout << "Failed to get texture size: " << SDL_GetError() << "\n";
				}
				TextRect.w = textW;
				TextRect.h = textH;

				SDL_FRect CIRect = {};
				CIRect.y = 110;
				CIRect.x = 50;
				CIRect.w = 25;
				CIRect.h = 25;
				healthBar.Update(Player::PlayerHealth, Player::MaxHealth);
				SARFL_globals::gameHandler.playergame.ImageX = mainPlayer.ImageX;
				if (inventoryToggled) {
					ARFL.addContainerToRenderList(inventory_container_id, MIDDLE, true, false);
					CanMove = false;
				}
				else {
					ARFL.addContainerToRenderList(inventory_container_id, MIDDLE, false, true);
					CanMove = true;
				}
				if (sellMode) {
					inventoryButtonHovering(MouseX.value(), MouseY.value());
				}
				if (attackCooldown > 0 && !Attacking) {
					attackCooldown -= delta_time;
				}
				SARFL_globals::gameHandler.GameUpdate(darkmatter, *this);
				SARFL_globals::gameHandler.MainDraw(currentLoadedSurface, srcRect, destRect, SecondarySrc, ARFL.findTextureMemory("moneyTexture"), TextRect, TextRect, ARFL.findTextureMemory("TinCoin"), CIRect);
				SARFL_globals::gameHandler.CheckForEnemyHit(DetectionBox, flipped, mainPlayer);
				if (PlayerHealth <= 0) {
					quit = true;
				}
		#pragma endregion
}

void Player::cleansePlayer() {
	if (gamepad) { SDL_CloseGamepad(gamepad); gamepad = nullptr; }
	saveStruct save_data;
	save_data.health = PlayerHealth;
	save_data.money = Money;
	save_data.path = playerPath;
	save_data.progress = pathProgress;
	for (auto& inv_button : inv_buttons) {
		if (std::get<2>(inv_button) > 0) {
			save_data.items.push_back({ ARFL.getTextureName(std::get<1>(inv_button).sprite), std::get<2>(inv_button) });
		}
	}
	SARFL_globals::gameHandler.closeGame(save_data);
	TTF_CloseFont(font);
}
#pragma endregion