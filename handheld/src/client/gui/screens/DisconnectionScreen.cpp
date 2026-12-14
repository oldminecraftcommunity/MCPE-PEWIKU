#include "DisconnectionScreen.h"
#include "../../Minecraft.h"
#include "../../../locale/I18n.h"

DisconnectionScreen::DisconnectionScreen(const std::string& reason)
:	MessageScreen(reason, "")
{
	addAnswer(I18n::get("gui.ok"), ButtonColor::Grey, [](Minecraft& minecraft) { minecraft.leaveGame(); });
}
