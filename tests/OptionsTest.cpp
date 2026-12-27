#include <doctest/doctest.h>

#include "client/Options.h"
#include "client/gui/components/SliderLayout.h"

#include <set>
#include <utility>

namespace {

StringVector keysAndValues(const StringVector& lines) {
    StringVector result;
    for (const std::string& line : lines) {
        const auto colon = line.find(':');
        REQUIRE(colon != std::string::npos);
        result.push_back(line.substr(0, colon));
        result.push_back(line.substr(colon + 1));
    }
    return result;
}

// Every saved option differs between the two calls
void fill(Options& options, bool flag) {
    options.music = flag ? 0.25f : 0.5f;
    options.sound = flag ? 0.75f : 0.125f;
    options.username = flag ? "Alex: 1" : "Steve";
    options.serverVisible = flag;
    options.upnp = flag;
    options.difficulty = flag ? 3 : 2;
    options.language = flag ? "ru_CIS" : "en_US";
    options.playScreenTabs = flag;
    options.thirdPersonView = flag;
    options.viewDistance = flag ? 3 : 1;
    options.fancyGraphics = flag;
    options.fancySkies = flag;
    options.animateTextures = flag;
    options.bobView = flag;
    options.outlineSelection = flag;
    options.hotbarLines = flag;
    options.brightness = flag ? 0.5f : 0.f;
    options.fov = flag ? 95 : 70;
    options.guiSize = flag ? -1 : 0;
    options.hideGui = flag;
    options.pixelsPerMillimeter = flag ? 7.5f : 3.f;
    options.dpadScale = flag ? 1.f : 0.5f;
    options.invertYMouse = flag;
    options.sensitivity = flag ? 0.875f : 0.5f;
    options.isLeftHanded = flag;
    options.useTouchScreen = flag;
    options.isJoyTouchArea = flag;
    options.destroyVibration = flag;
    options.walkControl = flag ? 1 : 0;
    options.touchButtonSize = flag ? -1 : 1;
    options.isJumpSwapped = flag;
    options.major = flag ? 1 : 0;
    options.minor = flag ? 9 : 8;
    options.patch = flag ? 2 : 1;
    options.beta = flag ? 3 : 0;
}

} // namespace

TEST_CASE("Saved options come back after a restart") {
    Options changed, restarted;
    fill(changed, true);
    fill(restarted, false);

    const StringVector saved = changed.write();
    const StringVector defaults = restarted.write();
    REQUIRE(saved.size() == defaults.size());
    std::set<std::string> keys;
    for (std::size_t i = 0; i < saved.size(); ++i) {
        // A line that does not change means that fill() missed an option
        CHECK(saved[i] != defaults[i]);
        keys.insert(saved[i].substr(0, saved[i].find(':')));
    }
    CHECK(keys.size() == saved.size());

    restarted.read(keysAndValues(saved));
    CHECK(restarted.write() == saved);
    CHECK(restarted.fov == 95);
    CHECK(restarted.music == 0.25f);
    CHECK(restarted.bobView);
    CHECK(restarted.username == "Alex: 1");
}

TEST_CASE("Broken options keep or limit the value") {
    Options options;
    fill(options, false);
    options.read(
        {"gfx_fov", "500", "gfx_guisize", "-4", "gfx_gamma", "nan", "audio_music", "loud", "game_difficulty", "7",
         "mp_username", "", "gfx_renderdistance", "9", "unknown", "1", "odd"}
    );
    CHECK(options.fov == 110);
    CHECK(options.guiSize == -1);
    CHECK(options.brightness == 0.f);
    CHECK(options.music == 0.5f);
    CHECK(options.difficulty == 4);
    CHECK_FALSE(options.username.empty());
    CHECK(options.viewDistance == 3);
}

TEST_CASE("The buttons keep the size of the old slider until the player chooses another") {
    const auto isWritten = [](Options& options) {
        for (const std::string& line : options.write())
            if (line.starts_with("ctrl_buttonsize:")) return true;
        return false;
    };
    for (const auto& [slider, size] : {std::pair{"0", -1}, {"0.3", -1}, {"0.5", 0}, {"0.6", 0}, {"1", 1}}) {
        CAPTURE(slider);
        Options options;
        options.read({"gfx_dpadscale", slider});
        CHECK(options.getTouchButtonSize() == size);
        CHECK_FALSE(isWritten(options));
    }

    Options chosen;
    chosen.read({"gfx_dpadscale", "1", "ctrl_buttonsize", "0"});
    CHECK(chosen.getTouchButtonSize() == 0);
    CHECK(isWritten(chosen));
}

TEST_CASE("The density of the screen that did not fit the old limit comes back") {
    const auto read = [](float real, const char* saved) {
        Options options;
        options.pixelsPerMillimeter = real;
        options.read({"gfx_pixelspermm", saved});
        return options.pixelsPerMillimeter;
    };
    CHECK(read(17.4f, "12") == 17.4f);
    CHECK(read(17.4f, "11.5") == 11.5f);
    CHECK(read(17.4f, "20") == 20.f);
    CHECK(read(10.f, "12") == 12.f);
}

TEST_CASE("A graphics set is known by its values") {
    for (const GraphicsSet set : {GraphicsSet::Fast, GraphicsSet::Usual, GraphicsSet::Fancy})
        CHECK(GraphicsSets::find(GraphicsSets::get(set)) == set);

    GraphicsValues own = GraphicsSets::get(GraphicsSet::Usual);
    own.fancySkies = false;
    CHECK_FALSE(GraphicsSets::find(own));
}

TEST_CASE("Slider maps the pointer to values and steps") {
    CHECK(SliderLayout::percentage(50, 100, 20) == 0.f);
    CHECK(SliderLayout::percentage(50, 100, 100) == 0.5f);
    CHECK(SliderLayout::percentage(50, 100, 400) == 1.f);
    CHECK(SliderLayout::thumb(100, 1.f) == 90);
    CHECK(SliderLayout::nearestStep(0.49f, 2) == 0);
    CHECK(SliderLayout::nearestStep(0.5f, 2) == 1);
    CHECK(SliderLayout::nearestStep(0.4f, 4) == 1);
}
