#include "StartMenuScreen.h"
#include "options/LanguageScreen.h"
#include "options/OptionsScreen.h"
#include "play/CreateWorldScreen.h"
#include "play/SavedWorlds.h"
#include "../Font.h"
#include "../style/Colors.h"
#include "../style/Sheet.h"
#include "../../Minecraft.h"
#include "../../renderer/Textures.h"
#include "../../renderer/gles.h"
#include "../../../locale/I18n.h"
#include "../../../platform/time.h"
#include "../../../util/Common.h"
#include "../../../util/Random.h"
#include <cmath>
#include <iterator>

namespace {
const char* const splashes[] = {
    "1 star! Deal with it notch!",
    "100% more yellow text!",
    "Glowing creepy eyes!",
    "Toilet friendly!",
    "Annoying touch buttons!",
    "Astronomically accurate!",
    "Cubism!",
    "Pocket!",
    "Mostly harmless!",
    "!!!1!",
    "Dramatic lighting!",
    "Open-world alpha sandbox!",
    "Multithreaded!",
    "Testificates!",
    "Hmmmrmm.",
    "Episode 3!",
    "[snapshot intensifies]!",
    "As seen on TV!",
    "Awesome!",
    "100% pure!",
    "May contain nuts!",
    "Better than Prey!",
    "Less polygons!",
    "Sexy!",
    "Limited edition!",
    "Flashing letters!",
    "Made by Mojang!",
    "It's here!",
    "Best in class!",
    "It's alpha!",
    "100% dragon free!",
    "Excitement!",
    "More than 500 sold!",
    "One of a kind!",
    "Heaps of hits on YouTube!",
    "Indev!",
    "Spiders everywhere!",
    "Check it out!",
    "Holy cow, man!",
    "It's a game!",
    "Made in Sweden!",
    "Uses C++!",
    "Reticulating splines!",
    "Yaaay!",
    "Multiplayer!",
    "Touch compatible!",
    "Undocumented!",
    "Ingots!",
    "Exploding creepers!",
    "That's no moon!",
    "l33t!",
    "Create!",
    "Survive!",
    "Dungeon!",
    "Exclusive!",
    "The bee's knees!",
    "Down with O.P.P.!",
    "Closed source!",
    "Classy!",
    "Wow!",
    "Not on steam!",
    "Oh man!",
    "Awesome community!",
    "Pixels!",
    "Teetsuuuuoooo!",
    "Kaaneeeedaaaa!",
    "Enhanced!",
    "90% bug free!",
    "Pretty!",
    "12 herbs and spices!",
    "Fat free!",
    "Absolutely no memes!",
    "Free dental!",
    "Ask your doctor!",
    "Minors welcome!",
    "Cloud computing!",
    "Legal in Finland!",
    "Hard to label!",
    "Technically good!",
    "Bringing home the bacon!",
    "Quite Indie!",
    "GOTY!",
    "Euclidian!",
    "Now in 3D!",
    "Inspirational!",
    "Herregud!",
    "Complex cellular automata!",
    "Yes, sir!",
    "Played by cowboys!",
    "OpenGL ES 2.0+!",
    "Thousands of colors!",
    "Try it!",
    "Age of Wonders is better!",
    "Try the mushroom stew!",
    "Sensational!",
    "Hot tamale, hot hot tamale!",
    "Play him off, keyboard cat!",
    "Guaranteed!",
    "Macroscopic!",
    "Bring it on!",
    "Random splash!",
    "Call your mother!",
    "Monster infighting!",
    "Loved by millions!",
    "Ultimate edition!",
    "Freaky!",
    "You've got a brand new key!",
    "Water proof!",
    "Uninflammable!",
    "Whoa, dude!",
    "All inclusive!",
    "Tell your friends!",
    "NP is not in P!",
    "Notch <3 ez!",
    "Livestreamed!",
    "Haunted!",
    "Polynomial!",
    "Terrestrial!",
    "All is full of love!",
    "Full of stars!",
    "Scientific!",
    "Collaborate and listen!",
    "Never dig down!",
    "Take frequent breaks!",
    "Not linear!",
    "Han shot first!",
    "Nice to meet you!",
    "Buckets of lava!",
    "Ride the pig!",
    "Larger than Earth!",
    "sqrt(-1) love you!",
    "Phobos anomaly!",
    "Punching wood!",
    "Falling off cliffs!",
    "0% sugar!",
    "150% hyperbole!",
    "Synecdoche!",
    "Let's danec!",
    "Seecret Friday update!",
    "Ported implementation!",
    "Lewd with two dudes with food!",
    "Kiss the sky!",
    "20 GOTO 10!",
    "Verlet intregration!",
    "Peter Griffin!",
    "Do not distribute!",
    "Cogito ergo sum!",
    "4815162342 lines of code!",
    "A skeleton popped out!",
    "The sum of its parts!",
    "BTAF used to be good!",
    "I miss ADOM!",
    "umop-apisdn!",
    "OICU812!",
    "Bring me Ray Cokes!",
    "Finger-licking!",
    "Thematic!",
    "Pneumatic!",
    "Sublime!",
    "Octagonal!",
    "Une baguette!",
    "Gargamel plays it!",
    "Rita is the new top dog!",
    "SWM forever!",
    "Representing Edsbyn!",
    "Matt Damon!",
    "Supercalifragilisticexpialidocious!",
    "Consummate V's!",
    "Cow Tools!",
    "Double buffered!",
    "V-synched!",
    "Fan fiction!",
    "Flaxkikare!",
    "Jason! Jason! Jason!",
    "Hotter than the sun!",
    "Internet enabled!",
    "Autonomous!",
    "Engage!",
    "Fantasy!",
    "DRR! DRR! DRR!",
    "Kick it root down!",
    "Regional resources!",
    "Woo, facepunch!",
    "Woo, somethingawful!",
    "Woo, /v/!",
    "Woo, tigsource!",
    "Woo, minecraftforum!",
    "Woo, worldofminecraft!",
    "Woo, reddit!",
    "Woo, 2pp!",
    "Google anlyticsed!",
    "Give us Gordon!",
    "Tip your waiter!",
    "Very fun!",
    "12345 is a bad password!",
    "Vote for net neutrality!",
    "Lives in a pineapple under the sea!",
    "Omnipotent!",
    "Gasp!",
    "...!",
    "Bees, bees, bees, bees!",
    "Haha, LEL!",
    "Hampsterdance!",
    "Switches and ores!",
    "Menger sponge!",
    "idspispopd!",
    "Eple (original edit)!",
    "So fresh, so clean!",
    "Don't look directly at the bugs!",
    "Oh, ok, Pigmen!",
    "Scary!",
    "Play Minecraft: PE, Watch Topgear, Get Pig!",
    "Twittered about!",
    "Jump up, jump up, and get down!",
    "Joel is neat!",
    "A riddle, wrapped in a mystery!",
    "Huge tracts of land!",
    "Welcome to your Doom!",
    "Stay a while, stay forever!",
    "Stay a while and listen!",
    "Treatment for your rash!",
    "\"Autological\" is!",
    "Information wants to be free!",
    "\"Almost never\" is an interesting concept!",
    "Lots of truthiness!",
    "The creeper is a spy!",
    "Turing complete!",
    "It's groundbreaking!",
    "Let our battle's begin!",
    "The sky is the limit!",
    "Jeb has amazing hair!",
    "Casual gaming!",
    "Undefeated!",
    "Kinda like Lemmings!",
    "Follow the train, CJ!",
    "Leveraging synergy!",
    "DungeonQuest is unfair!",
    "110813!",
    "90210!",
    "Tyrion would love it!",
    "Also try VVVVVV!",
    "Also try Super Meat Boy!",
    "Also try Terraria!",
    "Also try Mount And Blade!",
    "Also try Project Zomboid!",
    "Also try World of Goo!",
    "Also try Limbo!",
    "Also try Pixeljunk Shooter!",
    "Also try Braid!",
    "That's super!",
    "Bread is pain!",
    "Read more books!",
    "Khaaaaaaaaan!",
    "Less addictive than TV Tropes!",
    "More addictive than lemonade!",
    "Bigger than a bread box!",
    "Millions of peaches!",
    "Fnord!",
    "This is my true form!",
    "Totally forgot about Dre!",
    "Don't bother with the clones!",
    "Pumpkinhead!",
    "Endless!",
    "Feature packed!",
    "Boots with the fur!",
    "Stop, hammertime!",
    "Conventional!",
    "Homeomorphic to a 3-sphere!",
    "Doesn't avoid double negatives!",
    "Place ALL the blocks!",
    "Does barrel rolls!",
    "Meeting expectations!",
    "PC gaming since 1873!",
    "Ghoughpteighbteau tchoghs!",
    "Got your nose!",
    "Haley loves Elan!",
    "Afraid of the big, black bat!",
    "Doesn't use the U-word!",
    "Child's play!",
    "See you next Friday or so!",
    "150 bpm for 400000 minutes!",
    "Technologic!",
    "Funk soul brother!",
    "Pumpa kungen!",
    "Helo Cymru!",
    "My life for Aiur!",
    "Lennart lennart = new Lennart();",
    "I see your vocabulary has improved!",
    "Who put it there?",
    "You can't explain that!",
    "if not ok then return end",
    "SOPA means LOSER in Swedish!",
    "Big Pointy Teeth!",
    "Bekarton guards the gate!",
    "Mmmph, mmph!",
    "Don't feed avocados to parrots!",
    "Swords for everyone!",
    "Plz reply to my tweet!",
    ".party()!",
    "Take her pillow!",
    "Put that cookie down!",
    "Pretty scary!",
    "I have a suggestion.",
    "Now with extra hugs!",
    "Almost C++14!",
    "Woah.",
    "HURNERJSGER?",
    "What's up, Doc?",
    "flowers more important than grass",
    "DEK was here",
    "Now with skins!",
    "\302\247lBlame shogchips!",
    // clang-format off
    "\302\247" "1C\302\247" "2o\302\247" "3l\302\247" "4o\302\247" "5r\302\247" "6m\302\247"
        "7a\302\247" "8t\302\247" "9i\302\247ac\302\247b!",
    // clang-format on
};
} // namespace

StartMenuScreen::StartMenuScreen() : language(Icons::Language) {
    play.onClick = [this] { minecraft->screenChooser.setScreen(SCREEN_PLAY); };
    settings.onClick = [this] { minecraft->setScreen(new OptionsScreen()); };
    language.onClick = [this] { minecraft->setScreen(new LanguageScreen()); };
    buttons = {&continueLast, &play, &settings, &language};
    tabOrder = {&continueLast, &play, &settings, &language};
}

void StartMenuScreen::init() {
    const LevelSummaryList worlds = SavedWorlds::find(*minecraft);
    if (worlds.empty()) {
        continueLast.msg = I18n::get("menu.createWorld");
        continueLast.onClick = [this] { minecraft->setScreen(new CreateWorldScreen()); };
    } else {
        const LevelSummary& world = worlds.front();
        continueLast.msg = I18n::get("menu.continue");
        continueLast.setWorld(
            *minecraft->textures, world.name, SavedWorlds::getSnapshotPath(*minecraft, world),
            SavedWorlds::getIcon(world)
        );
        continueLast.onClick = [this, world] { SavedWorlds::play(*minecraft, world); };
    }
    play.msg = I18n::get("menu.play");
    settings.msg = I18n::get("options.title");
    copyrightString = I18n::get("menu.copyright");
    gameVersion = Common::getGameVersionString();
#if defined(DEBUG)
    gameVersion += " [DEBUG]";
#endif
}

void StartMenuScreen::setupPositions() {
    layout = StartMenuLayout::calculate(width, height);
    continueLast.setArea(layout.large);
    play.setArea(layout.play);
    settings.setArea(layout.settings);
    language.setArea(layout.language);
}

void StartMenuScreen::render(int xm, int ym, float a) {
    renderMenuBackground();
    fill(0, 0, width, height, Colors::MainMenuShade);
    renderLogo();
    drawString(font, gameVersion, StartMenuLayout::Margin, layout.versionY, Colors::Version);
    drawString(font, copyrightString, StartMenuLayout::Margin, layout.copyrightY, Colors::Version);
    Screen::render(xm, ym, a);
    renderSplash();
}

void StartMenuScreen::renderLogo() {
    constexpr Sheet Logo = NewSheets::Logo;
    const IntRectangle& area = layout.logo;
    glEnable2(GL_BLEND);
    glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f2(1, 1, 1, 1);
    minecraft->textures->loadAndBindTexture(Logo.name);
    // 256 is the whole picture for blit
    blit(area.x, area.y, 0, 0, area.w, area.h, area.w * 256 / Logo.width, area.h * 256 / Logo.height);
}

void StartMenuScreen::renderSplash() {
    static const char* const splash = splashes[Random((unsigned int)getTimeMs()).nextInt((int)std::size(splashes))];
    splashTimer += minecraft->deltaTime;
    const float pulse = (float)std::sin(splashTimer * 7.222);
    font->drawTransformed(
        splash, (float)layout.splashX, (float)layout.splashY, Colors::Splash, StartMenuLayout::SplashAngle,
        StartMenuLayout::SplashScale + pulse * pulse * pulse * pulse * 0.06f, true, (float)layout.splashWidth
    );
}

bool StartMenuScreen::handleBackEvent(bool) {
    minecraft->quit();
    return true;
}
