#pragma once
#define _CRTDBG_MAP_ALLOC
#include <crtdbg.h>
#include <SDL3_mixer/SDL_mixer.h>

class fwh;

#ifdef _DEBUG
	#define new new(_NORMAL_BLOCK, __FILE__, __LINE__)
#endif
#ifndef GLOBALS_H
#define GLOBALS_H
#include <SDL3/SDL.h>

constexpr int SCREENWIDTH = 640;
constexpr int SCREENHEIGHT = 480;

extern SDL_Window* window;
extern SDL_Surface* screenSurface;

inline float ScreenToWorldX(float screenX, float cameraXOffset) {
    return screenX + cameraXOffset * 64;
}

inline float ScreenToWorldY(float screenY, float cameraYOffset) {
    return screenY - cameraYOffset * 64;
}

extern MIX_Mixer* mixer;
extern SDL_Renderer* renderer;

#endif