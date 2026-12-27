#pragma once

#include "OptionsPage.h"
#include <vector>

class ChoiceStrip;
class FoldingGroup;

class GraphicsPage : public OptionsPage
{
public:
    explicit GraphicsPage(PageScreen& screen);
    void tick() override;

private:
    struct Effects {
        FoldingGroup* group;
        std::vector<const Options::Option*> options;
    };

    void addSets();
    void addEffects(const std::string& nameId, const std::vector<const Options::Option*>& options);

    ChoiceStrip* sets = nullptr;
    SectionTitle* effectsTitle = nullptr;
    std::vector<Effects> effects;
};
