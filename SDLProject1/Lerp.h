#pragma once
#include <iostream>
#ifndef LERP_H
#define LERP_H

class Lerp {
public:
	static float lerp(float a, float b, float t) {
		return a + t * (b - a);
	}
};
#endif
