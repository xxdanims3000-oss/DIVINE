#pragma once
#ifndef SOUNDHANDLERHEADER_H
#define SOUNDHANDLERHEADER_H

#include <SDL3/SDL.h>


class SoundHandler {
public:
	static SoundHandler& Instance() {
		static SoundHandler instance;
		return instance;
	}
	void playSFX(int audioID, float gain);
	void setup();
	void updateTracks();
	void close();
};
#endif