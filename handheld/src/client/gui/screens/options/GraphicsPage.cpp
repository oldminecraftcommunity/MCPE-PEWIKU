#include "GraphicsPage.h"
#include "OptionRow.h"
#include "../../components/ChoiceStrip.h"
#include "../../components/rows/FoldingGroup.h"
#include "../../components/rows/SectionTitle.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"

using Option = Options::Option;

// In the order of GraphicsSet, then the player's own one
constexpr int OwnSet = 3;

static std::string describeCount(int count, int total) {
    return I18n::format("gui.ofTotal", {std::to_string(count), std::to_string(total)});
}

GraphicsPage::GraphicsPage(PageScreen& screen) : OptionsPage(screen, "options.category.graphics") {
    addReset(OptionsReset::Page::Graphics, "options.reset.graphics");
    addSets();
    addSection("options.group.main", 5);
    for (const Option* option : {&Option::RENDER_DISTANCE, &Option::GAMMA, &Option::FOV, &Option::VIEW_BOBBING})
        add(*option);

    effectsTitle = &addSection("options.group.effects", SectionTitle::AfterOptions);
    addEffects("options.effects.water", {&Option::ANIMATE_TEXTURES, &Option::WATER_RIPPLES});
    addEffects("options.effects.foliage", {&Option::GRAPHICS});
    addEffects("options.effects.ground", {&Option::GROUND_BLENDING});
    addEffects("options.effects.sky", {&Option::FANCY_SKIES});
    addEffects(
        "options.effects.light", {&Option::SUNSET_LIGHT, &Option::HELD_LIGHT, &Option::SOFT_MOB_SHADOWS,
                                  &Option::CLOUD_SHADOWS, &Option::SMOOTHING}
    );

    addSection("options.group.screen", SectionTitle::AfterPlates);
    for (const Option* option :
         {&Option::GUI_SIZE, &Option::HOTBAR_LINES, &Option::OUTLINE_SELECTION, &Option::THIRD_PERSON,
          &Option::HIDE_GUI})
        add(*option);
    tick();
}

void GraphicsPage::addSets() {
    addSpace(1);
    sets = &rows.addChild(new ChoiceStrip(font));
    for (const char* id :
         {"options.graphicsSet.fast", "options.graphicsSet.normal", "options.graphicsSet.fancy",
          "options.graphicsSet.custom"})
        sets->add({I18n::get(id)});
    sets->onChoose = [this](int index) {
        if (index < OwnSet) minecraft.options.setGraphicsSet((GraphicsSet)index);
    };
}

void GraphicsPage::addEffects(const std::string& nameId, const std::vector<const Option*>& options) {
    FoldingGroup& group = rows.addGroup(new FoldingGroup(I18n::get(nameId)));
    group.setSideLine(true);
    for (const Option* option : options)
        group.add(new OptionRow(&minecraft, option, OptionRow::Place::Group));
    effects.push_back({&group, options});
}

void GraphicsPage::tick() {
    OptionsPage::tick();
    const auto set = minecraft.options.getGraphicsSet();
    sets->choose(set ? (int)*set : OwnSet);

    int allOn = 0, all = 0;
    for (const Effects& part : effects) {
        int on = 0;
        for (const Option* option : part.options)
            on += minecraft.options.getBooleanValue(option);
        part.group->setValue(describeCount(on, (int)part.options.size()));
        allOn += on;
        all += (int)part.options.size();
    }
    effectsTitle->setValue(describeCount(allOn, all));
}
