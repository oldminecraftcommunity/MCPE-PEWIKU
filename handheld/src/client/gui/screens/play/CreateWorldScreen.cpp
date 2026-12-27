#include "CreateWorldScreen.h"
#include "WorldForm.h"
#include "../ProgressScreen.h"
#include "../world/WorldRows.h"
#include "../../components/ChoiceStrip.h"
#include "../../components/TextField.h"
#include "../../components/rows/CaptionedRow.h"
#include "../../components/rows/LinkRow.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"
#include "../../../../util/StringUtils.h"
#include "../../../../world/level/LevelSettings.h"
#include "../../../../world/level/storage/LevelStorageSource.h"

constexpr int MaxSeedLength = 32;
constexpr int PartsInLine = 3;

class CreateWorldForm : public WorldForm
{
public:
    CreateWorldForm(CreateWorldScreen& screen, NewWorld& world)
        : WorldForm(screen, "createWorldScreen.header.local", world),
          world(world),
          nameField(addNameField(I18n::get("selectWorld.newWorld"))),
          gameTypes(addGameTypes()) {
        addDifficulty();
        addSizes();
        addGenerators();
        seedField = new TextField("", MaxSeedLength);
        addField("createWorldScreen.levelSeed", seedField, "createWorldScreen.seedHint");
        rules = &addRules();
        setAction(new HeaderButton("playscreen.create", ButtonColor::Green)).onClick = [this, &screen] {
            screen.create(nameField.text, seedField->text);
        };
        startsAtAction = true;
        update();
    }

    void tick() override {
        if (update()) screen.pageChanged();
    }

private:
    // The game cannot make the other ones yet
    void addSizes() {
        auto* sizes = new ChoiceStrip(font, PartsInLine);
        sizes->add({"256 \xc3\x97 256"});
        for (const char* size : {"512 \xc3\x97 512", "1k \xc3\x97 1k", "5k \xc3\x97 5k"})
            sizes->add({size, ItemInstance(), true});
        sizes->add({I18n::get("generator.infinite"), ItemInstance(), true, 2});
        sizes->choose(0);
        rows.addChild(new CaptionedRow(font, I18n::get("createWorldScreen.worldSize"), sizes, CaptionedRow::InForm));
    }

    void addGenerators() {
        auto* generators = new ChoiceStrip(font, PartsInLine);
        generators->add({I18n::get("generator.nostalgia")});
        generators->choose(0);
        const std::string caption = I18n::get("createWorldScreen.generator");
        rows.addChild(new CaptionedRow(font, caption, generators, CaptionedRow::InForm));
    }

    // True when the rows can have other heights now
    bool update() {
        const std::string changed = WorldText::describeRules(world);
        rules->value = changed.empty() ? I18n::get("gamerules.usual") : changed;
        if (!gameType.update(world.getGameType())) return false;
        gameTypes.setNote(
            I18n::get(
                world.getGameType() == GameType::Survival ? "createWorldScreen.gameMode.survival.desc"
                                                          : "createWorldScreen.gameMode.creative.desc"
            )
        );
        return true;
    }

    NewWorld& world;
    TextField& nameField;
    CaptionedRow& gameTypes;
    TextField* seedField = nullptr;
    LinkRow* rules = nullptr;
    FollowedValue<int> gameType;
};

CreateWorldScreen::CreateWorldScreen() : PageScreen("createWorldScreen.header.local", PageLayout::Form) {}

void CreateWorldScreen::init() {
    open(std::make_shared<CreateWorldForm>(*this, world));
}

void CreateWorldScreen::create(const std::string& typedName, const std::string& seed) {
    std::string name = Util::stringTrim(typedName);
    if (name.empty()) name = I18n::get("selectWorld.newWorld");
    world.seed = seed;
    LevelStorageSource& worlds = *minecraft->getLevelSource();
    const std::string id = worlds.createUniqueLevelId(name);
    minecraft->selectLevel(id, name, world.getLevelSettings());
    // The folder is there now, and the host reads the passwords from it
    world.savePasswords(worlds.getLevelFolder(id));
    minecraft->hostMultiplayer();
    minecraft->setScreen(new ProgressScreen(Loading::Purpose::NewWorld, name));
}

void CreateWorldScreen::close() {
    minecraft->screenChooser.setScreen(SCREEN_PLAY);
}
