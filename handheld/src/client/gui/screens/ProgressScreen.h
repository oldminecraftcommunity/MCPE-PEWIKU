#pragma once

#include "../Screen.h"

// While a world is loaded or a server is looked for
class ProgressScreen : public Screen {
public:
	void render(int xm, int ym, float a) override;
	void tick() override;
	bool isInGameScreen() override { return false; }

private:
	int ticks = 0;
};
