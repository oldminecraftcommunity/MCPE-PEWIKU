#include "LoadingProgress.h"
#include "../../style/Colors.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"

using Loading::Purpose;
using Loading::Stage;

static const char* getStageKey(Stage stage, Purpose purpose) {
    const bool isServer = purpose == Purpose::Server;
    switch (stage) {
    case Stage::Connecting: return "loadingScreen.connecting";
    case Stage::LoggingIn: return "loadingScreen.loggingIn";
    case Stage::CheckingPassword: return "loadingScreen.checkingPassword";
    case Stage::Terrain:
        return purpose == Purpose::SavedWorld ? "loadingScreen.loadingTerrain" : "loadingScreen.building";
    // A guest saves nothing of its own: for the player it is the same preparing
    case Stage::Saving: return isServer ? "loadingScreen.preparing" : "loadingScreen.saving";
    case Stage::Preparing: return "loadingScreen.preparing";
    case Stage::ReceivingWorld: return "loadingScreen.receiving";
    default: return "loadingScreen.done";
    }
}

static std::string getNumbers(const Loading::State& state) {
    if (state.total <= 0) return "";
    if (state.stage == Stage::ReceivingWorld) return std::to_string(state.done) + " / " + std::to_string(state.total);
    return I18n::format("loadingScreen.percent", {std::to_string(state.done * 100 / state.total)});
}

LoadingProgress::LoadingProgress(Purpose purpose)
    : GuiElement(0, Height), purpose(purpose), bar(Loading::stepCount(purpose)) {
    shown.stage = Stage::Done; // nothing is shown yet
}

void LoadingProgress::show(const Loading::State& state, int seconds) {
    if (state != shown) {
        stage = I18n::get(getStageKey(state.stage, purpose));
        numbers = getNumbers(state);
        bar.setProgress(Loading::stepOf(state.stage, purpose), state.fraction());
        shown = state;
        isPlaced = false;
    }
    if (seconds != shownSeconds) {
        time = seconds >= Loading::ShowTimeAfter ? Loading::formatTime(seconds) : "";
        shownSeconds = seconds;
        isPlaced = false;
    }
}

void LoadingProgress::setupPositions() {
    bar.setArea(IntRectangle(x, y + Font::DefaultLineHeight + Gap, width, ProgressBar::Height));
    isPlaced = false;
}

void LoadingProgress::place(Font& font) {
    const int numbersWidth = font.width(numbers);
    numbersX = x + width - numbersWidth;
    shownStage = font.cutToWidth(stage, (float)(width - numbersWidth - 2 * Gap));
    timeX = x + width - font.width(time);
    isPlaced = true;
}

void LoadingProgress::render(Minecraft* minecraft, int xm, int ym) {
    Font* font = minecraft->font;
    if (!isPlaced) place(*font);
    drawString(font, shownStage, x, y, Colors::White);
    drawString(font, numbers, numbersX, y, Colors::Hint);
    bar.render(minecraft, xm, ym);
    drawString(font, time, timeX, bar.y + bar.height + Gap, Colors::Hint);
}
