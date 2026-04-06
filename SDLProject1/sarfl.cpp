#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <map>
#include <vector>
#include <algorithm>
#include "sarfl.h"

SDL_Window* window = nullptr;
SDL_Surface* screenSurface = nullptr;
SDL_Renderer* renderer = nullptr;
MIX_Mixer* mixer = nullptr;

#pragma region ARFL
void sarfl_arfl::renderAll() {
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	SDL_RenderClear(renderer);
	sortVectorByZIndex(texturesToLoad);
	sortVectorByZIndex(frectsToLoad);
	for (std::pair<textureStruct, int>& texture : texturesToLoad) {
		SDL_FRect* src = (texture.first.src.w == 0 && texture.first.src.h == 0) ? nullptr : &texture.first.src;
		SDL_FRect* dest = (texture.first.dest.w == 0 && texture.first.dest.h == 0) ? nullptr : &texture.first.dest;
		if (texture.first.flipped) {
			SDL_RenderTextureRotated(renderer, texture.first.text, src, dest, 0, NULL, SDL_FLIP_HORIZONTAL);
		}
		else {
			SDL_RenderTexture(renderer, texture.first.text, src, dest);
		}
	}
	for (std::pair<frectStruct, int>& frect : frectsToLoad) {
		SDL_FRect* dest = &frect.first.dest;
		SDL_Color color = frect.first.color;
		SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
		SDL_RenderFillRect(renderer, dest);
	}
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	SDL_RenderPresent(renderer);
	texturesToLoad.clear();
	frectsToLoad.clear();
	return;
}

void sarfl_arfl::allocateTextureMemory(std::string ref_name, const char* fp) {
	SDL_Texture* tex = IMG_LoadTexture(renderer, fp);
	if (!tex) {
		std::cout << "Failed to load: " << fp << " Error: " << SDL_GetError() << std::endl;
	}
	textures.insert({ ref_name, tex });
	return;
}

void sarfl_arfl::replaceTextureMemory(std::string ref_name, const char* new_fp, SDL_Texture* new_text) {
	if (textures.find(ref_name) != textures.end()) {

		if (textures[ref_name] != nullptr) {
			SDL_DestroyTexture(textures[ref_name]);
		}

		if (new_text != nullptr) {
			textures[ref_name] = new_text;
		}
		else if (new_fp != nullptr) {
			textures[ref_name] = IMG_LoadTexture(renderer, new_fp);
		}
	}
	return;
}
#pragma endregion

#pragma region SOUND HANDLER
std::vector<MIX_Track*> tracks;
std::map<int, MIX_Audio*> audios;

void sarfl_SoundHandler::setup() {
	audios.insert({ 1, MIX_LoadAudio(mixer, "assets/audio/sounds/EnemyDamage.ogg", false) });
	audios.insert({ 2, MIX_LoadAudio(mixer, "assets/audio/sounds/JumpSound.ogg", false) });
	audios.insert({ 3, MIX_LoadAudio(mixer, "assets/audio/sounds/RockapillerHurt1.ogg", false) });
	audios.insert({ 4, MIX_LoadAudio(mixer, "assets/audio/sounds/RockapillerHurt2.ogg", false) });
	audios.insert({ 5, MIX_LoadAudio(mixer, "assets/audio/sounds/DeathStalkerHurt.ogg", false) });
	audios.insert({ 6, MIX_LoadAudio(mixer, "assets/audio/sounds/OreCrumble.ogg", false) });
	audios.insert({ 7, MIX_LoadAudio(mixer, "assets/audio/sounds/CoinPickUp.ogg", false) });
	audios.insert({ 8, MIX_LoadAudio(mixer, "assets/audio/sounds/DSSA1.ogg", false) });
}

void sarfl_SoundHandler::playSFX(int audioID, float gain) {
	MIX_Track* track = MIX_CreateTrack(mixer);
	MIX_SetTrackAudio(track, audios[audioID]);
	MIX_SetTrackGain(track, gain);
	MIX_PlayTrack(track, 0);
	tracks.push_back(track);
}

void sarfl_SoundHandler::updateTracks() {
	for (size_t i = 0; i < tracks.size(); ) {
		MIX_Track* t = tracks[i];
		if (!MIX_TrackPlaying(t)) {
			MIX_DestroyTrack(t);
			tracks.erase(tracks.begin() + i); // safe: we advance i only when we don't erase
		} else {
			++i;
		}
	}
}

void sarfl_SoundHandler::close() {
	for (const auto& pair : audios) {
		MIX_DestroyAudio(pair.second);
	}
	audios.clear();

	for (MIX_Track* track : tracks) {
		MIX_DestroyTrack(track);
	}
	tracks.clear();
}
#pragma endregion

#pragma region CORE

bool sarfl_core::init() {
	// Comment out any libraries you don't have
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD) < 0) {
		SDL_Log("ERROR! AN ISSUE WITH INITIALIZATION HAS OCCURED!");
		return false;
	}

	if (TTF_Init() < 0) {
		std::cout << "AN ERROR WITH TTF INITIALIZATION HAS OCCURED!\n";
		return false;
	}

	if (!SDL_CreateWindowAndRenderer("The Masked Warrior", SCREENWIDTH, SCREENHEIGHT, 0, &window, &renderer)) {
		SDL_Quit;
	}

	if (!MIX_Init()) {
		std::cout << "An error occured whilst initializing Mixer!";
		return false;
	}

	if (window == nullptr) {
		SDL_Log("ERROR! AN ISSUE WITH CREATING THE WINDOW HAS OCCURED!");
		return false;
	}
	screenSurface = SDL_GetWindowSurface(window);


	int drawW, drawH;
	SDL_GetRenderOutputSize(renderer, &drawW, &drawH);
	SDL_Log("Renderer output size: %d x %d", drawW, drawH);

	SH.setup();
	SDL_SetWindowFullscreen(window, true);
	SDL_SetRenderLogicalPresentation(renderer, drawW, drawH, SDL_LOGICAL_PRESENTATION_LETTERBOX);
	mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
	return true;
}
#pragma endregion