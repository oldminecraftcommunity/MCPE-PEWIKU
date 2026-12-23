#pragma once

#include "WorldFormScreen.h"
#include "../../components/buttons/TextButton.h"
#include "../../../../world/level/storage/LevelData.h"
#include "../../../../world/level/storage/LevelStorageSource.h"

class LabeledRow;
class ToggleButton;

// Saves every change at once
class EditWorldScreen : public WorldFormScreen
{
public:
    explicit EditWorldScreen(const LevelSummary& world);
    void init() override;

private:
    void gameTypeChanged() override;
    void setAlwaysDay(bool isOn);
    void rename();
    void save();

    const LevelSummary world;
    LevelData levelData;
    bool isLoaded = false;

    TextBox* nameBox = nullptr;
    LabeledRow* alwaysDayRow = nullptr; // only for the creative mode
    ToggleButton* alwaysDay = nullptr;
};
