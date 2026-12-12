#pragma once

// Logical GUI pixels. render() in 0.11.1 calls setupPlayButtons(false)
// after setupPositions(), overriding its temporary vertical centering.
namespace StartMenuLayout {
struct Rect { int x, y, w, h; };
struct Layout { Rect title, play, settings, language; };

inline Layout calculate(int width, int height, int textureWidth, int textureHeight) {
	const int w = width < textureWidth ? width : textureWidth;
	const int h = textureWidth > 0 ? int(float(w) / textureWidth * textureHeight) : 0;
	return {
		{int(width / 2 - w * 0.5f), 12, w, h},
		{width / 2 - 50, height / 2 + 10, 100, 30},
		{width - 30, height - 30, 28, 28},
		{width - 61, height - 30, 28, 28}
	};
}
}
