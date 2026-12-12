#include "ScreenChooser.h"
#include "PauseScreen.h"
#include "PlayScreen.h"
#include "StartMenuScreen.h"
#include "touch/TouchIngameBlockSelectionScreen.h"

#include "../../Minecraft.h"

Screen* ScreenChooser::createScreen( ScreenId id )
{
	switch (id) {
	case SCREEN_STARTMENU:      return new StartMenuScreen();
	case SCREEN_PLAY:           return new PlayScreen();
	case SCREEN_PAUSE:          return new PauseScreen();
	case SCREEN_BLOCKSELECTION: return new Touch::IngameBlockSelectionScreen();
	default:                    return NULL;
	}
}

Screen* ScreenChooser::setScreen(ScreenId id)
{
	Screen* screen = createScreen(id);
	_mc->setScreen(screen);
	return screen;
}
