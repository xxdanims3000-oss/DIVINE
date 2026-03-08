#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <map>
#include <vector>
#include <algorithm> // if using remove_if version
#include "GlobalVariables.h"
#include "SoundHandlerHeader.h"

std::vector<MIX_Track*> tracks;
std::map<int, MIX_Audio*> audios;

void SoundHandler::setup() {
	audios.insert({ 1, MIX_LoadAudio(mixer, "assets/audio/sounds/EnemyDamage.ogg", false) });
	audios.insert({ 2, MIX_LoadAudio(mixer, "assets/audio/sounds/JumpSound.ogg", false) });
	audios.insert({ 3, MIX_LoadAudio(mixer, "assets/audio/sounds/RockapillerHurt1.ogg", false) });
	audios.insert({ 4, MIX_LoadAudio(mixer, "assets/audio/sounds/RockapillerHurt2.ogg", false) });
	audios.insert({ 5, MIX_LoadAudio(mixer, "assets/audio/sounds/DeathStalkerHurt.ogg", false) });
	audios.insert({ 6, MIX_LoadAudio(mixer, "assets/audio/sounds/OreCrumble.ogg", false) });
	audios.insert({ 7, MIX_LoadAudio(mixer, "assets/audio/sounds/CoinPickUp.ogg", false) });
	audios.insert({ 8, MIX_LoadAudio(mixer, "assets/audio/sounds/DSSA1.ogg", false) });
}

void SoundHandler::playSFX(int audioID, float gain) {
	MIX_Track* track = MIX_CreateTrack(mixer);
	MIX_SetTrackAudio(track, audios[audioID]);
	MIX_SetTrackGain(track, gain);
	MIX_PlayTrack(track, 0);
	tracks.push_back(track);
}

void SoundHandler::updateTracks() {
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

void SoundHandler::close() {
	for (const auto& pair : audios) {
		MIX_DestroyAudio(pair.second);
	}
	audios.clear();

	for (MIX_Track* track : tracks) {
		MIX_DestroyTrack(track);
	}
	tracks.clear();
}