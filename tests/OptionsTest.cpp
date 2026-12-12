#include <doctest/doctest.h>

#include "client/Options.h"
#include "client/gui/components/SliderLayout.h"
#include "client/gui/screens/OptionsScreenLayout.h"
#include "client/renderer/LightGamma.h"

#include <set>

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
    options.difficulty = flag ? 3 : 2;
    options.language = flag ? "ru_RU" : "en_US";
    options.thirdPersonView = flag;
    options.viewDistance = flag ? 3 : 1;
    options.fancyGraphics = flag;
    options.fancySkies = flag;
    options.animateTextures = flag;
    options.bobView = flag;
    options.outlineSelection = flag;
    options.brightness = flag ? 0.5f : 0.f;
    options.fov = flag ? 95 : 70;
    options.guiScale = flag ? 2 : 0;
    options.hideGui = flag;
    options.pixelsPerMillimeter = flag ? 7.5f : 3.f;
    options.dpadScale = flag ? 1.f : 0.5f;
    options.invertYMouse = flag;
    options.sensitivity = flag ? 0.875f : 0.5f;
    options.isLeftHanded = flag;
    options.useTouchScreen = flag;
    options.isJoyTouchArea = flag;
    options.destroyVibration = flag;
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
    options.read({"gfx_fov", "500", "gfx_guiscale", "-4", "gfx_gamma", "nan", "audio_music", "loud",
                  "game_difficulty", "7", "mp_username", "", "gfx_renderdistance", "9", "unknown", "1", "odd"});
    CHECK(options.fov == 110);
    CHECK(options.guiScale == 0);
    CHECK(options.brightness == 0.f);
    CHECK(options.music == 0.5f);
    CHECK(options.difficulty == 3);
    CHECK(options.username == "Steve");
    CHECK(options.viewDistance == 3);
}

TEST_CASE("Options screen follows the 0.11 positions") {
    // 1280x720 at scale 4, the back button is 18 high
    const auto layout = OptionsScreenLayout::calculate(320, 180, 18, 4);
    CHECK(layout.headerHeight == 26);
    CHECK(layout.categoryY(0) == 45);
    CHECK(layout.categoryY(3) == 132);
    CHECK(layout.paneX == 48);
    CHECK(layout.paneY == 29);
    CHECK(layout.paneWidth == 272);
    CHECK(layout.paneHeight == 151);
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

TEST_CASE("Brightness lifts only dark light levels") {
    LightGamma::set(0);
    CHECK(LightGamma::apply(0.2f) == 0.2f);
    LightGamma::set(1);
    CHECK(LightGamma::apply(1.f) == 1.f);
    CHECK(LightGamma::apply(0.f) == 0.f);
    CHECK(LightGamma::apply(0.2f) == doctest::Approx(0.5904f));
    LightGamma::set(0);
}
