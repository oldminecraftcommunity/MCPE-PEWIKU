#include "ChestMenu.h"
#include "../level/tile/entity/ChestTileEntity.h"

ChestMenu::ChestMenu(ChestTileEntity* chest)
    : super(chest, chest->runningId), pairId(chest->getPair() ? chest->getPair()->runningId : -1) {}

bool ChestMenu::tileEntityDestroyedIsInvalid(int tileEntityId) {
    return tileEntityId == pairId || super::tileEntityDestroyedIsInvalid(tileEntityId);
}
