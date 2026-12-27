#include "WorldPage.h"
#include "PlayersPage.h"
#include "RulesPage.h"
#include "../PageScreen.h"
#include "../chat/ChatScreen.h"
#include "../../components/rows/CaptionedRow.h"
#include "../../components/rows/LinkRow.h"
#include "../../components/rows/SectionTitle.h"
#include "../../components/rows/ValueRow.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"

constexpr int MessageIconWidth = 11;

WorldPage::WorldPage(PageScreen& screen, WorldSettings& world, WorldPlayers& players)
    : Page(screen, "worldScreen.header"), world(world), players(players) {
    state = getState();
    build();
}

WorldPage::State WorldPage::getState() const {
    State now;
    now.name = world.getName();
    now.role = world.canEditEntry() ? PlayerRole::Host : world.canEdit() ? PlayerRole::Operator : PlayerRole::Guest;
    if (now.role != PlayerRole::Guest) return now;
    now.gameType = world.getGameType();
    now.difficulty = world.getDifficulty();
    now.ownGameType = GameType::Undefined;
    for (const WorldPlayer& player : players.getPlayers())
        if (player.isSelf) now.ownGameType = player.ownGameType;
    return now;
}

void WorldPage::addValue(const std::string& nameId, const std::string& value) {
    ValueRow& row = rows.addChild(new ValueRow(I18n::get(nameId), value));
    row.leftInset = row.rightInset = PageLayout::OptionInset;
}

void WorldPage::build() {
    static const char* const roles[] = {"worldScreen.role.guest", "worldScreen.role.operator", "worldScreen.role.host"};
    rows.clearAll();
    rows.addChild(new SectionTitle(state.name)).setValue(I18n::get(roles[(int)state.role]));

    const bool isGuest = state.role == PlayerRole::Guest;
    if (isGuest) {
        addValue("createWorldScreen.gameMode", WorldText::getGameType(state.gameType));
        addValue("worldScreen.ownGameMode", WorldText::getOwnGameType(state.ownGameType));
        // MCPE 0.8.1 does not tell it
        if (state.difficulty) addValue("options.difficulty", WorldText::getDifficulty(*state.difficulty));
    } else {
        auto* gameTypes = new GameTypeStrip(font, world, false);
        const std::string caption = I18n::get("createWorldScreen.gameMode");
        rows.addChild(new CaptionedRow(font, caption, gameTypes, CaptionedRow::InSettings));
        rows.addChild(new DifficultyRow(world)).inset = PageLayout::OptionInset;
    }
    note = isGuest ? I18n::get("gui.readOnly") : "";
    isReadOnly = isGuest;
    if (isGuest)
        action.reset();
    else
        setAction(new HeaderButton(NewIcons::Message, "worldScreen.message", MessageIconWidth)).onClick = [this] {
            minecraft.setScreen(new ChatScreen(true));
        };

    addSpace(3);
    playersLink = &rows.addChild(new LinkRow(NewIcons::Players, I18n::get("players.header")));
    playersLink->onClick = [this] { screen.open(std::make_shared<PlayersPage>(screen, world, players)); };
    rulesLink = &rows.addChild(new LinkRow(NewIcons::Rules, I18n::get("gamerules.header")));
    rulesLink->onClick = [this] { screen.open(std::make_shared<RulesPage>(screen, world)); };
    playersLink->inset = rulesLink->inset = PageLayout::OptionInset;
    playersLink->value = WorldText::countPlayers(players);
    rulesLink->value = WorldText::describeRules(world);
}

void WorldPage::tick() {
    const State now = getState();
    if (now != state) {
        state = now;
        build();
        screen.pageChanged();
    }
    playersLink->value = WorldText::countPlayers(players);
    rulesLink->value = WorldText::describeRules(world);
}
