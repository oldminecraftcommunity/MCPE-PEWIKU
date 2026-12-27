#include "Options.h"
#include "OptionStrings.h"
#include "PlayerName.h"
#include "../util/Mth.h"
#include "../world/Difficulty.h"
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace {

class Writer
{
public:
    void operator()(const char* key, bool& value) { add(key, value); }
    void operator()(const char* key, std::string& value) { add(key, value); }
    void operator()(const char* key, int& value, int, int) { add(key, value); }
    void operator()(const char* key, float& value, float, float) { add(key, value); }
    void operator()(const char* key, std::optional<int>& value, int, int) {
        if (value) add(key, *value);
    }

    StringVector lines;

private:
    template <class T> void add(const char* key, const T& value) {
        std::stringstream ss;
        ss << key << ":" << value;
        lines.push_back(ss.str());
    }
};

// Values that do not parse keep the option as it is, numbers out of range go to the nearest limit
class Reader
{
public:
    Reader(const std::string& key, const std::string& text) : key(key), text(text) {}

    void operator()(const char* name, bool& value) {
        if (key != name) return;
        if (isTrue())
            value = true;
        else if (isFalse())
            value = false;
    }
    void operator()(const char* name, std::string& value) {
        if (key == name) value = text;
    }
    void operator()(const char* name, int& value, int min, int max) {
        double number;
        if (key == name && parse(number)) value = (int)Mth::clamp((float)number, (float)min, (float)max);
    }
    void operator()(const char* name, std::optional<int>& value, int min, int max) {
        int number = value.value_or(0);
        (*this)(name, number, min, max);
        if (key == name) value = number;
    }
    void operator()(const char* name, float& value, float min, float max) {
        double number;
        if (key == name && parse(number)) value = Mth::clamp((float)number, min, max);
    }

private:
    bool isTrue() const { return text == "true" || text == "1" || text == "YES"; }
    bool isFalse() const { return text == "false" || text == "0" || text == "NO"; }
    bool parse(double& number) const {
        if (isTrue() || isFalse()) {
            number = isTrue() ? 1 : 0;
            return true;
        }
        char* end;
        number = std::strtod(text.c_str(), &end);
        return end != text.c_str() && std::isfinite(number);
    }

    const std::string& key;
    const std::string& text;
};

} // namespace

// The only list of saved options: reading and writing both go through it
template <class Visitor> void Options::visitSaved(Visitor& visit) {
    visit(OptionStrings::Audio_Music, music, 0.f, 1.f);
    visit(OptionStrings::Audio_Sound, sound, 0.f, 1.f);

    visit(OptionStrings::Multiplayer_Username, username);
    visit(OptionStrings::Multiplayer_ServerVisible, serverVisible);
    visit(OptionStrings::Multiplayer_Upnp, upnp);
    visit(OptionStrings::Game_DifficultyLevel, difficulty, (int)Difficulty::PEACEFUL, (int)Difficulty::NIGHTMARE);
    visit(OptionStrings::Game_Language, language);
    visit(OptionStrings::Game_PlayScreenTabs, playScreenTabs);
    visit(OptionStrings::Game_ThirdPerson, thirdPersonView);

    visit(OptionStrings::Graphics_RenderDistance, viewDistance, 0, 3);
    visit(OptionStrings::Graphics_FancyGraphics, fancyGraphics);
    visit(OptionStrings::Graphics_FancySkies, fancySkies);
    visit(OptionStrings::Graphics_AnimateTextures, animateTextures);
    visit(OptionStrings::Graphics_ViewBobbing, bobView);
    visit(OptionStrings::Graphics_OutlineSelection, outlineSelection);
    visit(OptionStrings::Graphics_HotbarLines, hotbarLines);
    visit(OptionStrings::Graphics_Gamma, brightness, 0.f, 1.f);
    visit(OptionStrings::Graphics_Fov, fov, (int)FOV_MIN_VALUE, (int)FOV_MAX_VALUE);
    visit(OptionStrings::Graphics_GuiSize, guiSize, -1, 1);
    visit(OptionStrings::Graphics_HideGUI, hideGui);
    visit(
        OptionStrings::Graphics_PixelsPerMilimeter, pixelsPerMillimeter, (float)PIXELS_PER_MILLIMETER_MIN_VALUE,
        (float)PIXELS_PER_MILLIMETER_MAX_VALUE
    );
    visit(OptionStrings::Graphics_DpadScale, dpadScale, 0.f, 1.f);

    visit(OptionStrings::Controls_InvertMouse, invertYMouse);
    visit(OptionStrings::Controls_Sensitivity, sensitivity, 0.f, 1.f);
    visit(OptionStrings::Controls_IsLefthanded, isLeftHanded);
    visit(OptionStrings::Controls_UseTouchScreen, useTouchScreen);
    visit(OptionStrings::Controls_UseTouchJoypad, isJoyTouchArea);
    visit(OptionStrings::Controls_FeedbackVibration, destroyVibration);
    visit(OptionStrings::Controls_WalkControl, walkControl, 0, 1);
    visit(OptionStrings::Controls_TouchButtonSize, touchButtonSize, -1, 1);
    visit(OptionStrings::Controls_SwapJumpSneak, isJumpSwapped);

    visit(OptionStrings::Last_Game_Version_Major, major, 0, 1000);
    visit(OptionStrings::Last_Game_Version_Minor, minor, 0, 1000);
    visit(OptionStrings::Last_Game_Version_Patch, patch, 0, 1000);
    visit(OptionStrings::Last_Game_Version_Beta, beta, 0, 1000);
}

void Options::read(const StringVector& keysAndValues) {
    // Older versions had a lower limit, and the density of many phones did not fit
    constexpr float OldMaxPixelsPerMillimeter = 12;
    const float realPixelsPerMillimeter = pixelsPerMillimeter;

    for (size_t i = 0; i + 1 < keysAndValues.size(); i += 2) {
        Reader reader(keysAndValues[i], keysAndValues[i + 1]);
        visitSaved(reader);
    }

    if (pixelsPerMillimeter == OldMaxPixelsPerMillimeter && realPixelsPerMillimeter > OldMaxPixelsPerMillimeter)
        pixelsPerMillimeter = realPixelsPerMillimeter;
    if (username.empty()) username = PlayerName::random();
}

int Options::getTouchButtonSize() const {
    if (touchButtonSize) return *touchButtonSize;
    if (dpadScale < 1 / 3.f) return -1;
    return dpadScale > 2 / 3.f ? 1 : 0;
}

StringVector Options::write() {
    Writer writer;
    visitSaved(writer);
    return writer.lines;
}
