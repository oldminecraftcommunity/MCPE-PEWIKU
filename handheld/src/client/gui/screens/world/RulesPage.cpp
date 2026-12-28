#include "RulesPage.h"
#include "PasswordWindow.h"
#include "../PageScreen.h"
#include "../../components/rows/LinkRow.h"
#include "../../components/rows/SectionTitle.h"
#include "../../components/rows/ToggleRow.h"
#include "../../components/rows/ValueRow.h"
#include "../../../../locale/I18n.h"

static const char* getTitleId(WorldRuleGroup group) {
    switch (group) {
    case WorldRuleGroup::Players: return "players.header";
    case WorldRuleGroup::Chat: return "gamerules.group.chat";
    case WorldRuleGroup::Mobs: return "gamerules.group.mobs";
    case WorldRuleGroup::World: return "selectWorld.world";
    case WorldRuleGroup::Entry: return "gamerules.group.entry";
    }
    return "";
}

RulesPage::RulesPage(PageScreen& screen, WorldSettings& world)
    : Page(screen, "gamerules.header"), world(world), state(getState()) {
    build();
}

RulesPage::State RulesPage::getState() const {
    State now = {world.canEdit(), world.canEditEntry(), 0, {}};
    if (!now.canEditEntry) now.notices = world.getRules().getNotices();
    for (const WorldRuleInfo& info : WorldRules::getAll())
        if (!world.canEditRule(info.rule) && world.getRule(info.rule)) now.values |= 1u << (int)info.rule;
    return now;
}

void RulesPage::build() {
    rows.clearAll();
    rules.clear();
    serverPassword = operatorPassword = nullptr;

    std::optional<WorldRuleGroup> group;
    for (const WorldRuleInfo& info : WorldRules::getAll()) {
        if (!world.knows(info.rule)) continue;
        if (group != info.group) {
            const int above = group ? SectionTitle::AfterOptions : 0;
            SectionTitle& title = rows.addChild(new SectionTitle(I18n::get(getTitleId(info.group)), above));
            if (info.group == WorldRuleGroup::Entry && state.canEdit && !state.canEditEntry)
                title.setValue(I18n::get("gamerules.hostOnly"));
            group = info.group;
        }
        addRule(info.rule);
    }

    note = state.canEdit ? "" : I18n::get("gui.readOnly");
    isReadOnly = !state.canEdit;
    if (!state.canEdit) {
        action.reset();
        return;
    }
    setAction(new HeaderButton(Icons::Reset, "options.reset")).onClick = [this] {
        askQuestion(
            screen, I18n::get("gamerules.reset"), I18n::get("gamerules.reset.entry"),
            I18n::get("options.reset.restore"), ButtonColor::Green, [this] { world.resetRules(); }
        );
    };
    action->active = world.countChangedRules() > 0;
}

void RulesPage::addRule(WorldRule rule) {
    const std::string name = I18n::get(std::string("gamerule.") + WorldRules::getInfo(rule).key);
    if (world.canEditRule(rule))
        addToggle(rule, name);
    else
        addValue(name, I18n::get(world.getRule(rule) ? "gamerules.yes" : "gamerules.no"));
    if (rule == WorldRule::DeathMessages) addNotices();
    if (!state.canEditEntry) return;
    if (rule == WorldRule::ServerPassword) addPassword(HostPassword::Server);
    if (rule == WorldRule::PlayerPasswords) addPassword(HostPassword::Operator);
}

void RulesPage::addToggle(WorldRule rule, const std::string& name) {
    ToggleRow& row = rows.addChild(new ToggleRow(name, world.getRule(rule)));
    row.leftInset = row.rightInset = PageLayout::OptionInset;
    row.onClick = [this, rule, &row] {
        if (rule == WorldRule::ServerPassword && row.isOn && !world.hasPassword(HostPassword::Server)) {
            row.isOn = false;
            askHostPassword(screen, world, HostPassword::Server, [this, rule] { world.setRule(rule, true); });
            return;
        }
        world.setRule(rule, row.isOn);
    };
    rules.push_back({rule, &row, {}});
}

void RulesPage::addNotices() {
    for (const NoticeTopicInfo& info : ChatNotices::getAll()) {
        if (state.canEditEntry) {
            rows.addChild(new NoticeRow(world, info)).inset = PageLayout::OptionInset;
        } else {
            const std::string level = WorldText::getNoticeLevel(world.getNotices(info.topic));
            addValue(I18n::get(std::string("gamerule.") + info.key), level);
        }
    }
}

void RulesPage::addValue(const std::string& name, const std::string& value) {
    ValueRow& row = rows.addChild(new ValueRow(name, value));
    row.leftInset = row.rightInset = PageLayout::OptionInset;
}

void RulesPage::addPassword(HostPassword password) {
    const bool isServer = password == HostPassword::Server;
    const std::string name = I18n::get(isServer ? "password.server" : "password.operators");
    LinkRow& link = rows.addChild(new LinkRow(Icons::Key, name));
    link.inset = PageLayout::OptionInset;
    link.onClick = [this, password] { askHostPassword(screen, world, password); };
    (isServer ? serverPassword : operatorPassword) = &link;
    updateLinks();
}

void RulesPage::updateLinks() {
    const auto describe = [this](HostPassword password) {
        return I18n::get(world.hasPassword(password) ? "password.isSet" : "password.notSet");
    };
    if (serverPassword) serverPassword->value = describe(HostPassword::Server);
    if (operatorPassword) operatorPassword->value = describe(HostPassword::Operator);
}

void RulesPage::tick() {
    const State now = getState();
    if (now != state) {
        state = now;
        build();
        screen.pageChanged();
    }
    for (Rule& rule : rules)
        if (rule.value.update(world.getRule(rule.rule))) rule.row->isOn = world.getRule(rule.rule);
    updateLinks();
    if (action) action->active = world.countChangedRules() > 0;
}
