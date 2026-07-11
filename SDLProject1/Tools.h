#pragma once
#include <iostream>
#include <vector>
#ifndef TOOLS_H
#define TOOLS_H

inline float ScreenToWorldX(float screenX, float cameraXOffset) {
    return screenX + cameraXOffset * 64;
}

inline float ScreenToWorldY(float screenY, float cameraYOffset) {
    return screenY - cameraYOffset * 64;
}
#endif
