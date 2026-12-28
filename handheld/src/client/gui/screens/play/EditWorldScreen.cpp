#include "EditWorldScreen.h"
#include "WorldForm.h"
#include "../world/PlayersPage.h"
#include "../world/WorldRows.h"
#include "../../components/QuestionWindow.h"
#include "../../components/TextField.h"
#include "../../components/buttons/TextButton.h"
#include "../../components/rows/LinkRow.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"
#include "../../../../util/StringUtils.h"

constexpr int DeleteHeight = 22;

class EditWorldForm : public WorldForm
{
public:
    EditWorldForm(PageScreen& screen, SavedWorld& world, const std::function<void()>& askToDelete)
        : WorldForm(screen, "createWorldScreen.header.editLocal", world), world(world) {
        TextField& name = addNameField(world.getName());
        name.onInputEnd = [this, &name] {
            const std::string typed = Util::stringTrim(name.text);
            if (!typed.empty() && typed != this->world.getName()) this->world.setName(typed);
            name.text = this->world.getName();
        };
        addGameTypes();
        addDifficulty();
        players = &rows.addChild(new LinkRow(Icons::Players, I18n::get("players.header")));
        players->onClick = [this] {
            this->screen.open(std::make_shared<PlayersPage>(this->screen, this->world, this->world));
        };
        rules = &addRules();
        addSpace(4);
        auto* seed = new TextField(std::to_string(world.getSeed()), 32);
        seed->setReadOnly(true);
        addField("createWorldScreen.levelSeed", seed);
        TextButton& remove = rows.addChild(new TextButton(I18n::get("deathScreen.deleteWorld"), ButtonColor::Red));
        remove.height = DeleteHeight;
        remove.onClick = askToDelete;
        EditWorldForm::tick();
    }

    void tick() override {
        players->value = I18n::format("players.total", {WorldText::countPlayers(world)});
        rules->value = WorldText::describeRules(world);
    }

private:
    SavedWorld& world;
    LinkRow* players = nullptr;
    LinkRow* rules = nullptr;
};

EditWorldScreen::EditWorldScreen(const LevelSummary& world)
    : PageScreen("createWorldScreen.header.editLocal", PageLayout::Form), summary(world) {}

void EditWorldScreen::init() {
    world.reset(new SavedWorld(*minecraft->getLevelSource(), summary.id, minecraft->options.difficulty));
    open(std::make_shared<EditWorldForm>(*this, *world, [this] { askToDelete(); }));
}

void EditWorldScreen::tick() {
    world->tick();
    PageScreen::tick();
}

void EditWorldScreen::askToDelete() {
    askQuestion(
        *this, I18n::get("selectWorld.deleteQuestion"), I18n::format("selectWorld.deleteWarning", {world->getName()}),
        I18n::get("createWorldScreen.delete"), ButtonColor::Red, [this] {
            minecraft->getLevelSource()->deleteLevel(summary.id);
            close();
        }
    );
}

void EditWorldScreen::close() {
    minecraft->screenChooser.setScreen(SCREEN_PLAY);
}
