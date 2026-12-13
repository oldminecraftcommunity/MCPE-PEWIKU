#ifndef NET_MINECRAFT_CLIENT_GUI_SCREENS__ScreenChooser_H__
#define NET_MINECRAFT_CLIENT_GUI_SCREENS__ScreenChooser_H__

enum ScreenId {
	SCREEN_NONE,
	SCREEN_STARTMENU,
	SCREEN_PLAY,
	SCREEN_PAUSE,
	SCREEN_INVENTORY,
	SCREEN_CHAT
};

class Screen;
class Minecraft;

class ScreenChooser
{
public:
	ScreenChooser(Minecraft* mc)
	:	_mc(mc)
	{}

	Screen* createScreen(ScreenId id);
	Screen* setScreen(ScreenId id);
private:
	Minecraft* _mc;
};

#endif /*NET_MINECRAFT_CLIENT_GUI_SCREENS__ScreenChooser_H__*/
