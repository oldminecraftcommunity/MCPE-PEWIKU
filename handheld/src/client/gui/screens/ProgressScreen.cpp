#include "ProgressScreen.h"
#include "DisconnectionScreen.h"
#include "../Gui.h"
#include "../Font.h"
#include "../style/GuiColors.h"
#include "../../Minecraft.h"
#include "../../../SharedConstants.h"
#include "../../../locale/I18n.h"

// By Minecraft::getProgressStatusId
static const char* const STATUS_KEYS[] = {
	"progressScreen.message.locating",
	"progressScreen.message.building",
	"progressScreen.message.preparing",
	"progressScreen.message.saving",
};

void ProgressScreen::render(int xm, int ym, float a) {
	if (minecraft->isLevelGenerated()) {
		minecraft->setScreen(NULL);
		return;
	}
	const int middle = width / 2;
	renderMenuBackground();
	fill(0, 0, width, height, GuiColors::Dim);

	const int percentage = minecraft->progressStagePercentage;
	if (percentage >= 0) {
		const int barWidth = 100, barHeight = 2;
		const int left = middle - barWidth / 2, top = height / 2 + 16;
		fill(left, top, left + barWidth, top + barHeight, 0xff808080);
		fill(left, top, left + percentage * barWidth / 100, top + barHeight, 0xff80ff80);
	}

	glEnable2(GL_BLEND);
	drawCenteredString(font, I18n::get("progressScreen.generating"), middle, height / 2 - 20, GuiColors::White);

	const std::string status = I18n::get(STATUS_KEYS[minecraft->getProgressStatusId()]);
	const int statusY = height / 2 + 4;
	drawCenteredString(font, status, middle, statusY, GuiColors::White);
	const bool isLocating = minecraft->getProgressStatusId() == 0;
	if (isLocating) {
		static const char* const spinner[] = { "-", "\\", "|", "/" };
		drawCenteredString(font, spinner[(int)(5.5f * getTimeS()) % 4], middle + font->width(status) / 2 + 6, statusY, GuiColors::White);
	}
	glDisable2(GL_BLEND);
	sleepMs(50);
}

void ProgressScreen::tick() {
	// After 10 seconds of not connecting -> write an error message and go back
	if (++ticks == 10 * SharedConstants::TicksPerSecond && minecraft->getProgressStatusId() == 0) {
		minecraft->setScreen( new DisconnectionScreen(I18n::get("progressScreen.cantConnect")) );
	}
}
