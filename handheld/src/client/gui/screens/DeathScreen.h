#pragma once

#include "../Screen.h"
#include "../components/buttons/TextButton.h"

class DeathScreen : public Screen {
public:
	DeathScreen();

	void setupPositions() override;
	void tick() override;
	void render(int xm, int ym, float a) override;

private:
	TextButton respawn, quit;
	int ticks = 0;
};
