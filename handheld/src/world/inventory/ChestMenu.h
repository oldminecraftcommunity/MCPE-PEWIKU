#pragma once
#include "ContainerMenu.h"

class ChestTileEntity;

// Closes when either half of a large chest is gone
class ChestMenu : public ContainerMenu {
	typedef ContainerMenu super;
public:
	explicit ChestMenu(ChestTileEntity* chest);

	bool tileEntityDestroyedIsInvalid(int tileEntityId) override;
private:
	int pairId; // -1 for a small chest
};
