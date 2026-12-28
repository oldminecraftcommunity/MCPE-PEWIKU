#pragma once

#include "../PageScreen.h"
#include "../../../../world/level/storage/LevelStorageSource.h"
#include "../../../../world/settings/SavedWorld.h"
#include <memory>

// Saves every change at once
class EditWorldScreen : public PageScreen
{
public:
    explicit EditWorldScreen(const LevelSummary& world);
    void init() override;
    void tick() override;

protected:
    void close() override;

private:
    void askToDelete();

    const LevelSummary summary;
    std::unique_ptr<SavedWorld> world;
};
