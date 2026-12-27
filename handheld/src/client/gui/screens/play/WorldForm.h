#pragma once

#include "../Page.h"
#include "../../../../world/settings/WorldSettings.h"
#include <string>

class CaptionedRow;
class LinkRow;

// What the forms of a new world and of a closed one have in common
class WorldForm : public Page
{
public:
    static constexpr int MaxNameLength = 16;

    WorldForm(PageScreen& screen, const std::string& titleId, WorldSettings& world);

    TextField& addNameField(const std::string& name);
    CaptionedRow& addGameTypes();
    void addDifficulty();
    LinkRow& addRules();

private:
    WorldSettings& world;
};
