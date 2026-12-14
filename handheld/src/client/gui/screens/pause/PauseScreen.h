#ifndef NET_MINECRAFT_CLIENT_GUI__PauseScreen_H__
#define NET_MINECRAFT_CLIENT_GUI__PauseScreen_H__

//package net.minecraft.client.gui;

#include "../../Screen.h"
#include "../../components/buttons/ImageButton.h"
#include "../../components/ScrollList.h"
#include "../../components/buttons/TextButton.h"
#include "../../../../world/level/LevelListener.h"

class PauseScreen: public Screen, private LevelListener
{
	typedef Screen super;
public:
	PauseScreen();
	~PauseScreen() override;

	void init() override;
	void setupPositions() override;

	void tick() override;
	void render(int xm, int ym, float a) override;
protected:
	void buttonClicked(Button* button) override;
	void mouseScrolled(int x, int y, int scrollDelta) override;
private:
	void entityAdded(Entity* entity) override;
	void entityRemoved(Entity* entity) override;
	void rebuildPlayerList();

	TextButton back, options, quit;
	TextButton quitAndCopy; // for guests
	OptionButton thirdPerson;
	ScrollList playerList;
	bool playersChanged;
};

#endif /*NET_MINECRAFT_CLIENT_GUI__PauseScreen_H__*/
