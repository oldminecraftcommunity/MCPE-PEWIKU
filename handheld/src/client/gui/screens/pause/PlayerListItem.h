#ifndef NET_MINECRAFT_CLIENT_GUI_COMPONENTS__PlayerListItem_H__
#define NET_MINECRAFT_CLIENT_GUI_COMPONENTS__PlayerListItem_H__

#include "../../components/GuiElement.h"

class Player;

// A player's name in the list of the pause screen
class PlayerListItem : public GuiElement {
public:
	PlayerListItem(Minecraft*, const Player&);

	void render(Minecraft*, int xm, int ym) override;

private:
	std::string name;
	bool isLocal;
};

#endif /*NET_MINECRAFT_CLIENT_GUI_COMPONENTS__PlayerListItem_H__*/
