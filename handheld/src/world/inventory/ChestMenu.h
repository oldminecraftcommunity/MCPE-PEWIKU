#pragma once
#include "ContainerMenu.h"

class ChestTileEntity;

// Closes when either half of a large chest is gone
class ChestMenu : public ContainerMenu
{
    using super = ContainerMenu;

public:
    explicit ChestMenu(ChestTileEntity* chest);

    bool tileEntityDestroyedIsInvalid(int tileEntityId) override;

private:
    int pairId; // -1 for a small chest
};
