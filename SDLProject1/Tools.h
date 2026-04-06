#pragma once
#include <iostream>
#include <vector>
#ifndef TOOLS_H
#define TOOLS_H

static float lerp(float a, float b, float t) {
	return a + t * (b - a);
}

inline float ScreenToWorldX(float screenX, float cameraXOffset) {
    return screenX + cameraXOffset * 64;
}

inline float ScreenToWorldY(float screenY, float cameraYOffset) {
    return screenY - cameraYOffset * 64;
}
#endif
