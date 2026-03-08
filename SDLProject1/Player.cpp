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
#include "Player.h"
#include "GlobalVariables.h"
#include "HandleCarrot.h"
#include "HealthBar.h"
#include "GameHandler.h"
#include "SoundHandlerHeader.h"
#include <SDL3_ttf/SDL_ttf.h>
#include "PPaths.h"
#pragma endregion

#pragma region VARIABLES & CONTAINERS
// Other Classes
Enemy carrot;
Healthbar healthBar;
GameHandler game;
Player mainPlayer;
PPaths pPaths;
// Movement
float speed = 0.1f;
int maxSpeed = 1;
bool moving = false;
int VelocityY = 0;
int maxVelY = -15;
const int Friction = 1;
int Gravity = 1;
const int JumpPower = 3;
bool Jumping = false;
bool Falling = false;
int coyoteTimer = 0;
int coyoteMax = 3;
bool jumpInitiated = false;
const int screenTopThreshold = 100;
float MouseX, MouseY;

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
int VelocityX = 0;
int KnockbackTimer = 0;
int KnockbackDuration = 10;
int KnockbackX = 0;
int KnockbackY = 0;
int PKnockbackTimer = 0;
int PKnockbackDuration = 10;
// Attack
bool AlreadyHit = false;
int CarrotAttackCooldown = 3;
std::string attackType;
float damage = 1.0f;
// Misc
int Money = 0;
#pragma endregion

#pragma region MISC FUNCTIONS
void Player::ActivateKnockback(int x, int y) {
	if (KnockbackActive != true) {
		KnockbackActive = true;
		KnockbackX = x;
		KnockbackY = y;
	}
}

void Player::adjustMoney() {
	Money++;
}

void attack(SDL_FRect rect, SDL_Renderer* renderer) {
	if (!AlreadyHit) {
		std::pair<bool, const char*> checkPlayerHit = game.CheckForPlayerHit(flipped, damage, rect, renderer);
		if (checkPlayerHit.first == true) {
			AlreadyHit = true;
			if (checkPlayerHit.second == "enemy") {
				SDL_Log("TAKE THAT YOU STUPID CARROT!");
			}
			else if (checkPlayerHit.second == "tinOre") {
				SDL_Log("Ore hit!");
			}
		}
	}
}

void Player::takeDamage(int damage) {
	healthToNegate = damage;
}
#pragma endregion

#pragma region HANDLE INPUT
void Player::handleInput(Player &player, SDL_Renderer* renderer, int money, int health, int path, int progress) {
#pragma region PLAYER VARIBLES AND DEFINITIONS
	Player::quit = false;
	Player::Attacking = false;
	PlayerHealth = health;

	pPaths.setPath(path, progress, *this);
	path = pPaths.getPath();
	progress = pPaths.getProgress();
	MaxHealth = 100 * healthMultiplier;
	if (PlayerHealth > MaxHealth) {
		PlayerHealth = MaxHealth;
	}
	damage *= attackMultiplier;
	std::cout << "New hp multiplier: " << healthMultiplier << " New attack multiplier: " << attackMultiplier << " New health: " << MaxHealth << " New attack force: " << damage << std::endl;

	mainPlayer = player;

	Money = money;

	SDL_Texture* currentLoadedSurface = nullptr;
	SDL_Texture* NormalJump = nullptr;
	SDL_Texture* FlippedJump = nullptr;
	SDL_Texture* NormalFall = nullptr;
	SDL_Texture* FlippedFall = nullptr;
	SDL_Texture* loadedTextureRight = nullptr;
	SDL_Texture* loadedTextureLeft = nullptr;
	SDL_Texture* attackingTexture = nullptr;
	SDL_Texture* flippedAttackingTexture = nullptr;
	SDL_Texture* upAttackingTexture = nullptr;
	SDL_Texture* flippedUpAttackingTexture = nullptr;
	SDL_Texture* groundUpAttackTexture = nullptr;
	SDL_Texture* flippedGroundUpAttackTexture = nullptr;
	SDL_Texture* CoinIcon = IMG_LoadTexture(renderer, "assets/TinCoin.png");
	loadedTextureRight = IMG_LoadTexture(renderer, "assets/Normal_Movement_SS_MaskedWarrior.png");
	loadedTextureLeft = IMG_LoadTexture(renderer, "assets/Flipped_Movement_SS_MaskedWarrior.png");
	attackingTexture = IMG_LoadTexture(renderer, "assets/Normal_Attack_SS_MaskedWarrior.png");
	flippedAttackingTexture = IMG_LoadTexture(renderer, "assets/Flipped_Attack_SS_MaskedWarrior.png");
	currentLoadedSurface = loadedTextureRight;
	NormalJump = IMG_LoadTexture(renderer, "assets/Normal_Jump_SS_MaskedWarrior.png");
	FlippedJump = IMG_LoadTexture(renderer, "assets/Flipped_Jump_SS_MaskedWarrior.png");
	NormalFall = IMG_LoadTexture(renderer, "assets/Normal_Fall_SS_MaskedWarrior.png");
	FlippedFall = IMG_LoadTexture(renderer, "assets/Flipped_Fall_SS_MaskedWarrior.png");
	upAttackingTexture = IMG_LoadTexture(renderer, "assets/Normal_AirUpAttack_SS_MaskedWarrior.png");
	flippedUpAttackingTexture = IMG_LoadTexture(renderer, "assets/Flipped_AirUpAttack_SS_MaskedWarrior.png");
	groundUpAttackTexture = IMG_LoadTexture(renderer, "assets/Normal_GroundUpAttack_SS_MaskedWarrior.png");
	flippedGroundUpAttackTexture = IMG_LoadTexture(renderer, "assets/Flipped_GroundUpAttack_SS_MaskedWarrior.png");

	SDL_Rect fillRect;
	fillRect.x = 0;
	fillRect.y = 0;
	fillRect.w = SCREENWIDTH;
	fillRect.h = SCREENHEIGHT;
	SDL_Event e;
	// Surface -> Texture
	TTF_Font* font = TTF_OpenFont("Assets/Fonts/Monas-BLBW8.ttf", 24);
	if (!font) {
		std::cout << "ERROR LOADING FONT!";
		return;
	}
	SDL_Color color = { 255, 255, 255 };
	SDL_Surface* moneySurf = nullptr;
	SDL_Texture* moneyText = nullptr;
	SDL_Texture* SecondHealthBar = IMG_LoadTexture(renderer, "assets/HealthBarSecondary.png");

	SDL_Gamepad* gamepad = nullptr;
	bool gamepadInitialized = false;
#pragma endregion
#pragma region GAME LOOP
	while (!quit && PlayerHealth > 0) {
		Player::PlayerHealth -= healthToNegate;
		healthToNegate = 0;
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
			}
		}

		const bool* keystates = SDL_GetKeyboardState(NULL);

		if (!game.levelLoading) {

			float x = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX) / 32767.0f;


			const float deadzone = 0.9f;

			if (keystates[SDL_SCANCODE_W] && CanJump) {
				if (VelocityY > maxVelY || coyoteTimer < coyoteMax) {
					if (!Jumping && VelocityY == 0 || coyoteTimer < coyoteMax && !jumpInitiated) {
						jumpInitiated = true;
						Jumping = true;
						SoundHandler::Instance().playSFX(2, 0.35f);
						VelocityY = -JumpPower;
						MaxFrames = 1;
						FRAME_HEIGHT = 200;
						FRAME_WIDTH = 100;
						FRAME_DELAY = 4.0f;
						currentLoadedSurface = flipped ? FlippedJump : NormalJump;
					}
					else if (Jumping && VelocityY < 0 && jumpInitiated) {
						Jumping = true;
						VelocityY -= JumpPower;
						MaxFrames = 1;
						FRAME_HEIGHT = 200;
						FRAME_WIDTH = 100;
						FRAME_DELAY = 4.0f;
						currentLoadedSurface = flipped ? FlippedJump : NormalJump;
					}

				}
				else {
					CanJump = false;
				}
			}

			if (gamepad && SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_SOUTH)) {
				if (VelocityY > maxVelY) {
					if (!Jumping && VelocityY == 0) {
						Jumping = true;
						SoundHandler::Instance().playSFX(2, 0.35f);
						VelocityY -= JumpPower;
						MaxFrames = 1;
						FRAME_HEIGHT = 200;
						FRAME_WIDTH = 100;
						FRAME_DELAY = 4.0f;
						currentLoadedSurface = flipped ? FlippedJump : NormalJump;
					}
					else if (Jumping && VelocityY < 0) {
						Jumping = true;
						VelocityY -= JumpPower;
						MaxFrames = 1;
						FRAME_HEIGHT = 200;
						FRAME_WIDTH = 100;
						FRAME_DELAY = 4.0f;
						currentLoadedSurface = flipped ? FlippedJump : NormalJump;
					}
				}
				else {
					CanJump = false;
				}
			}

			bool is_mouse_down = SDL_GetMouseState(&MouseX, &MouseY);

			if (is_mouse_down && !Attacking) {
				CanMove = false;
				CanJump = false;
				CurrentFrame = 0;
				FrameTimer = 0;
				Attacking = true;
				moving = false;
				if (MouseY < SCREENHEIGHT / 2) {
					if (Jumping || Falling) {
						attackType = "Air up";
						if (flipped) {
							currentLoadedSurface = flippedUpAttackingTexture;
						}
						else {
							currentLoadedSurface = upAttackingTexture;
						}
						MaxFrames = 6;
						FRAME_HEIGHT = 200;
						FRAME_WIDTH = 100;
						FRAME_DELAY = 3.0f;
					}
					else {
						attackType = "Ground up";
						if (flipped) {
							currentLoadedSurface = flippedGroundUpAttackTexture;
						}
						else {
							currentLoadedSurface = groundUpAttackTexture;
						}
						MaxFrames = 10;
						FRAME_HEIGHT = 200;
						FRAME_WIDTH = 200;
						FRAME_DELAY = 2.5;
					}
				}
				else {
					attackType = "Normal";
					if (flipped == true) {
						currentLoadedSurface = flippedAttackingTexture;
					}
					else {
						currentLoadedSurface = attackingTexture;
					}
					MaxFrames = 4;
					FRAME_HEIGHT = 200;
					FRAME_WIDTH = 100;
				}
			}

			if (keystates[SDL_SCANCODE_A] && CanMove && !Attacking) {
				VelocityX -= -speed;
				flipped = true;
				moving = true;
				if (!Jumping && !Falling) {
					currentLoadedSurface = loadedTextureLeft;
					MaxFrames = 8;
					FRAME_HEIGHT = 200;
					FRAME_WIDTH = 100;
					FRAME_DELAY = 3;
				}
			}

			if (keystates[SDL_SCANCODE_D] && CanMove && !Attacking) {
				VelocityX += speed;
				flipped = false;
				moving = true;
				if (!Jumping && !Falling) {
					currentLoadedSurface = loadedTextureRight;
					MaxFrames = 8;
					FRAME_HEIGHT = 200;
					FRAME_WIDTH = 100;
					FRAME_DELAY = 3;
				}
			}

			if (gamepad && x > deadzone) {
				if (CanMove && !Attacking) {
					VelocityX += speed;
					flipped = false;
					moving = true;
					if (!Jumping && !Falling) {
						currentLoadedSurface = loadedTextureRight;
						MaxFrames = 3;
					}
				}
			}
			else if (gamepad && x < -deadzone) {
				if (CanMove && !Attacking) {
					VelocityX -= -speed;
					flipped = true;
					moving = true;
					if (!Jumping && !Falling) {
						currentLoadedSurface = loadedTextureLeft;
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
				if (MouseY < SCREENHEIGHT / 2) {
					if (Jumping || Falling) {
						attackType = "Air up";
						if (flipped) {
							currentLoadedSurface = flippedUpAttackingTexture;
						}
						else {
							currentLoadedSurface = upAttackingTexture;
						}
						MaxFrames = 6;
						FRAME_HEIGHT = 200;
						FRAME_WIDTH = 100;
						FRAME_DELAY = 4.0f;
					}
					else {
						attackType = "Ground up";
						if (flipped) {
							currentLoadedSurface = flippedGroundUpAttackTexture;
						}
						else {
							currentLoadedSurface = groundUpAttackTexture;
						}
						MaxFrames = 10;
						FRAME_HEIGHT = 200;
						FRAME_WIDTH = 200;
						FRAME_DELAY = 2.5;
					}
				}
				else {
					attackType = "Normal";
					if (flipped == true) {
						currentLoadedSurface = flippedAttackingTexture;
					}
					else {
						currentLoadedSurface = attackingTexture;
					}
					MaxFrames = 4;
					FRAME_HEIGHT = 200;
					FRAME_WIDTH = 100;
				}
			}

			if (keystates[SDL_SCANCODE_F3]) {
				game.DEBUG_COLLISION = !game.DEBUG_COLLISION;
			}

		}
		if (keystates[SDL_SCANCODE_ESCAPE]) {
			quit = true;
		}
#pragma endregion

#pragma region ANIMATIONS AND ACTIONS
		if (FrameTimer >= FRAME_DELAY) {
			FrameTimer = 0;
			CurrentFrame++;

			if (CurrentFrame >= MaxFrames) {
				CurrentFrame = 0;
				Attacking = false;
				AlreadyHit = false;
				CanMove = true;
				CanJump = true;
				if (flipped == true) {
					currentLoadedSurface = loadedTextureLeft;
				}
				else {
					currentLoadedSurface = loadedTextureRight;
				}
				FRAME_HEIGHT = 200;
				FRAME_WIDTH = 100;
				FRAME_DELAY = 4.0;
			}
		}
		SDL_FRect destRect;
		destRect.x = mainPlayer.ImageX;
		destRect.y = mainPlayer.ImageY;
		destRect.w = FRAME_WIDTH;
		destRect.h = FRAME_HEIGHT;

		if (VelocityY > 0) {
			Falling = true;
		}

		if (Jumping || Falling && !Attacking) {
			if (VelocityY < 0) {
				if (flipped) {
					currentLoadedSurface = FlippedJump;
				}
				else {
					currentLoadedSurface = NormalJump;
				}
				Jumping = true;
				coyoteTimer = coyoteMax;
				Falling = false;
			}
			else if (VelocityY > 5) {
				if (flipped) {
					currentLoadedSurface = FlippedFall;
				}
				else {
					currentLoadedSurface = NormalFall;
				}
				Falling = true;
				Jumping = false;
				if (coyoteTimer < coyoteMax) {
					coyoteTimer++;
				}
				else {
					CanJump = false;
				}
			}
		}
		if (moving == true && CanMove == true) {
			FrameTimer += 0.5f;
			if (FrameTimer >= FRAME_DELAY) {
				FrameTimer = 0;
				CurrentFrame++;

				if (CurrentFrame >= MaxFrames) {
					CurrentFrame = 0;
				}
			}
		}
		else if (Attacking == true) {
			FrameTimer += 0.5f;
			SDL_FRect AttackingRect;
			CanMove = false;
			VelocityX = 0;
			if (attackType == "Normal") {
				AttackingRect.x = flipped ? destRect.x - 100 : destRect.x + 50;
				AttackingRect.y = destRect.y;
				AttackingRect.h = FRAME_HEIGHT;
				AttackingRect.w = FRAME_WIDTH;
				if (flipped == true) {
					currentLoadedSurface = flippedAttackingTexture;
				}
				else {
					currentLoadedSurface = attackingTexture;
				}
				MaxFrames = 6;
				FRAME_DELAY = 2.0f;
				FRAME_HEIGHT = 200;
				FRAME_WIDTH = 100;
				if (CurrentFrame > 3) {
					attack(AttackingRect, renderer);
				}
				
			}
			else if (attackType == "Air up" || attackType == "Ground up") {
				AttackingRect.x = destRect.x - 30;
				AttackingRect.y = destRect.y - 100;
				AttackingRect.h = 100;
				AttackingRect.w = 150;
				if (attackType == "Air up") {
					if (flipped) {
						currentLoadedSurface = flippedUpAttackingTexture;
					}
					else {
						currentLoadedSurface = upAttackingTexture;
					}
					MaxFrames = 6;
					FRAME_DELAY = 4.0f;
					FRAME_HEIGHT = 200;
					FRAME_WIDTH = 100;
				}
				else if (attackType == "Ground up") {
					if (flipped) {
						currentLoadedSurface = flippedGroundUpAttackTexture;
					}
					else {
						currentLoadedSurface = groundUpAttackTexture;
					}
					MaxFrames = 10;
					FRAME_HEIGHT = 200;
					FRAME_WIDTH = 200;
					FRAME_DELAY = 2.5f;
				}
			}
			game.DebugRects.push_back(AttackingRect);
		}
		else {
			CurrentFrame = 0;
			FrameTimer = 0;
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
		SDL_FRect srcRect;
		srcRect.x = CurrentFrame * FRAME_WIDTH;
		srcRect.y = 0;
		srcRect.w = FRAME_WIDTH;
		srcRect.h = FRAME_HEIGHT;
#pragma endregion

#pragma region LEVEL INTERACTION
		SDL_FRect DetectionBox;
		DetectionBox.x = destRect.x;
		DetectionBox.y = destRect.y;
		DetectionBox.w = 100;
		DetectionBox.h = 200;
		auto [touchingRight, rightEdgeY] = game.TouchingRightEdge(DetectionBox, renderer);
		auto [touchingLeft, LeftEdgeY] = game.TouchingLeftEdge(DetectionBox, renderer);
		auto [touchingBottom, bottomY] = game.TouchingBottomEdge(DetectionBox);
		auto [touchingTop, topY] = game.TouchingTopEdge(DetectionBox);
		if (touchingRight) {
			VelocityX = 0;
			mainPlayer.ImageX = 64;
			VelocityY = 0;
			mainPlayer.ImageY = rightEdgeY - destRect.h;
			game.playergame.ImageX = mainPlayer.ImageX;
			game.ChangeLevel(renderer, 1, 0);
		}
		else if (touchingLeft) {
			game.ChangeLevel(renderer, -1, 0);
			VelocityX = 0;
			mainPlayer.ImageX = game.levelend - 128;
			VelocityY = 0;
			mainPlayer.ImageY = LeftEdgeY - destRect.h;
			game.playergame.ImageX = mainPlayer.ImageX;
			game.playergame.ImageY = mainPlayer.ImageY;
			if (game.ScrollingLevelX) {
				game.setOffset(mainPlayer.ImageX / 64 - (SCREENWIDTH / 64 / 2), mainPlayer.ImageY / 64 - (SCREENHEIGHT / 64 / 2), "left");
				mainPlayer.ImageX = (game.levelend - 128) - game.offsetX;
			}
		}
		else if (touchingBottom) {
			VelocityY = 0;
			VelocityX = 0;
			game.ChangeLevel(renderer, 0, 1);
			auto [DEX, DEY] = game.getDECoords();
			mainPlayer.ImageX = DEX;
			mainPlayer.ImageY = DEY - FRAME_HEIGHT;   // put feet on the tile
			if (ImageY < 0) ImageY = 0;    // prevent off-screen spawn
			game.playergame.ImageX = mainPlayer.ImageX;
			game.playergame.ImageY = mainPlayer.ImageY;
			game.setOffset(mainPlayer.ImageX / 64 - (SCREENWIDTH / 64 / 2), mainPlayer.ImageY / 64 - (SCREENHEIGHT / 64 / 2), "top");
		}
		else if (touchingTop) {
			VelocityY = 0;
			VelocityX = 0;
			game.ChangeLevel(renderer, 0, -1);
			auto [UEX, UEY] = game.getUECoords();
			mainPlayer.ImageX = UEX;
			mainPlayer.ImageY = UEY - FRAME_HEIGHT;
			if (mainPlayer.ImageY < 0) mainPlayer.ImageY = 0; // prevent instant retrigger
			game.playergame.ImageX = mainPlayer.ImageX;
			game.playergame.ImageY = mainPlayer.ImageY;
			game.setOffset(mainPlayer.ImageX / 64 - (SCREENWIDTH / 64 / 2), mainPlayer.ImageY / 64 - (SCREENHEIGHT / 64 / 2), "bottom");
		}

		SDL_FRect tempRect = DetectionBox;
		if (flipped) {
			tempRect.x -= destRect.w / 2 - 48;
		}
		else {
			tempRect.x += destRect.w / 2 - 48;
		}
		bool XOverlapped;
		int XBarrier;

		if (flipped) {
			XOverlapped = game.CheckForPlayerPlatformOverlapX(tempRect, true).first;
			XBarrier = game.CheckForPlayerPlatformOverlapX(tempRect, true).second;
		}
		else {
			XOverlapped = game.CheckForPlayerPlatformOverlapX(tempRect, false).first;
			XBarrier = game.CheckForPlayerPlatformOverlapX(tempRect, false).second;
		}

		if (!XOverlapped || PassiveKnockbackActive) {
			if (!PassiveKnockbackActive && !KnockbackActive) {
				CanMove = true;
			}
			if (moving || KnockbackActive || PassiveKnockbackActive) {
				VelocityX += Friction;

				if (flipped == true) {
					mainPlayer.ImageX += -VelocityX;
				}
				else {
					mainPlayer.ImageX += VelocityX;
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
		}
		else {
			VelocityX = 0;
			if (!Jumping) {
				if (XBarrier < mainPlayer.ImageX) {
					mainPlayer.ImageX += 1;
					Player::ImageX += 1;
				}
				else if (XBarrier > mainPlayer.ImageX) {
					mainPlayer.ImageX -= 1;
					Player::ImageX -= 1;
				}
			}
			else {
				if (XBarrier < mainPlayer.ImageX) {
					mainPlayer.ImageX += 2;
					Player::ImageX += 2;
					Jumping = true;
				}
				else if (XBarrier > mainPlayer.ImageX) {
					mainPlayer.ImageX -= 2;
					Player::ImageX -= 2;
					Jumping = true;
				}
			}
		}

		if (mainPlayer.ImageX >= SCREENWIDTH - 200) {
			bool Scrolling = game.ChangeCameraOffsetFront(renderer, 0.06f);
			if (Scrolling) {
				mainPlayer.ImageX = SCREENWIDTH - 202;
			}
		}
		if (mainPlayer.ImageX <= 200) {
			bool Scrolling = game.ChangeCameraOffsetBack(renderer, 0.06f);
			if (Scrolling) {
				mainPlayer.ImageX = 201;
			}
		}
		VelocityY += Gravity;
		mainPlayer.ImageY += VelocityY;
		bool hasPlatformOverlap = game.CheckForPlayerPlatformOverlap(DetectionBox, VelocityY).first;
		int GroundY = game.CheckForPlayerPlatformOverlap(DetectionBox, VelocityY).second;
		if (hasPlatformOverlap && mainPlayer.ImageY > GroundY - DetectionBox.h && mainPlayer.ImageY < GroundY && VelocityY > 0 && !Jumping) {
			if (GroundY > 0) {
				mainPlayer.ImageY = GroundY - destRect.h + 1;
			}
			else {
				SDL_Log("Warning: Invalid GroundY");
			}
			VelocityY = 0;
			Jumping = false;
			Falling = false;
			game.toggleYTrans();
			if (!Attacking) {
				if (!flipped) {
					currentLoadedSurface = loadedTextureRight;
				}
				else {
					currentLoadedSurface = loadedTextureLeft;
				}
				CanJump = true;
				jumpInitiated = false;
				coyoteTimer = 0;
			}
		}
		else if (mainPlayer.ImageY > GroundY) {
			VelocityY = 10;
		}

		auto [scrollingY, scrollingUp] = game.ChangeCameraOffsetUp(mainPlayer.ImageY, VelocityY);

		if (scrollingY) {
			if (scrollingUp) {
				mainPlayer.ImageY += 6.4f;
			}
			else {
				mainPlayer.ImageY -= 6.4f;
			}
		}
		game.CheckForCoinOverlap(&DetectionBox, renderer);
#pragma endregion

#pragma region RENDERING
		SDL_FRect SecondarySrc;
		SecondarySrc.y = 47;
		SecondarySrc.x = 47;
		SecondarySrc.w = 206;
		SecondarySrc.h = 56;

		std::string moneyStr = std::to_string(Money);
		const char* moneyCStr = moneyStr.c_str();
		moneySurf = TTF_RenderText_Blended(font, moneyCStr, strlen(moneyCStr), color);

		if (moneyText) {
			SDL_DestroyTexture(moneyText);
			moneyText = nullptr;
		}

		moneyText = SDL_CreateTextureFromSurface(renderer, moneySurf);
		SDL_DestroySurface(moneySurf);
		moneySurf = nullptr;

		SDL_FRect TextRect;
		TextRect.y = 110;
		TextRect.x = 80;
		float textW, textH;
		if (!SDL_GetTextureSize(moneyText, &textW, &textH)) {
			std::cout << "Failed to get texture size: " << SDL_GetError() << "\n";
		}
		TextRect.w = textW;
		TextRect.h = textH;

		SDL_FRect CIRect;
		CIRect.y = 110;
		CIRect.x = 50;
		CIRect.w = 25;
		CIRect.h = 25;
		healthBar.Update(Player::PlayerHealth, Player::MaxHealth, renderer);
		game.playergame.ImageX = mainPlayer.ImageX;
		game.GameUpdate(renderer);
		game.MainDraw(renderer, currentLoadedSurface, srcRect, destRect, SecondarySrc, moneyText, TextRect, TextRect, CoinIcon, &CIRect);
		game.CheckForEnemyHit(DetectionBox, flipped, mainPlayer);
		SDL_Delay(16);
#pragma endregion
	}
#pragma endregion
#pragma region CLEANUP
	game.RelieveTextures(renderer, Money, PlayerHealth, path, progress);
	currentLoadedSurface = nullptr;
	SDL_DestroyTexture(loadedTextureLeft);
	loadedTextureLeft = nullptr;
	SDL_DestroyTexture(loadedTextureRight);
	loadedTextureRight = nullptr;
	SDL_DestroyTexture(attackingTexture);
	attackingTexture = nullptr;
	SDL_DestroyTexture(flippedAttackingTexture);
	flippedAttackingTexture = nullptr;
	SDL_DestroyTexture(FlippedJump);
	FlippedJump = nullptr;
	SDL_DestroyTexture(NormalJump);
	NormalJump = nullptr;
	SDL_DestroyTexture(NormalFall);
	NormalFall = nullptr;
	SDL_DestroyTexture(FlippedFall);
	FlippedFall = nullptr;
	SDL_DestroySurface(moneySurf);
	CoinIcon = nullptr;
	if (gamepad) { SDL_CloseGamepad(gamepad); gamepad = nullptr; }
	TTF_CloseFont(font);
#pragma endregion
}
#pragma endregion