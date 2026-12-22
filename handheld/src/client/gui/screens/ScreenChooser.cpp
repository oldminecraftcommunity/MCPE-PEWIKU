#include "ScreenChooser.h"
#include "chat/ChatScreen.h"
#include "pause/PauseScreen.h"
#include "play/PlayScreen.h"
#include "StartMenuScreen.h"
#include "inventory/InventoryScreen.h"

#include "../../Minecraft.h"

Screen* ScreenChooser::createScreen( ScreenId id )
{
	switch (id) {
	case SCREEN_STARTMENU:      return new StartMenuScreen();
	case SCREEN_PLAY:           return new PlayScreen();
	case SCREEN_PAUSE:          return new PauseScreen();
	case SCREEN_INVENTORY:      return new InventoryScreen();
	case SCREEN_CHAT:           return new ChatScreen();
	default:                    return nullptr;
	}
}

Screen* ScreenChooser::setScreen(ScreenId id)
{
	Screen* screen = createScreen(id);
	_mc->setScreen(screen);
	return screen;
}
