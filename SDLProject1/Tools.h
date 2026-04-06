#pragma once
#include <iostream>
#include <vector>
#ifndef TOOLS_H
#define TOOLS_H

static float lerp(float a, float b, float t) {
	return a + t * (b - a);
}
#endif
