#pragma once

#include "../MessageScreen.h"
#include "../../../../network/ExternalServerFile.h"
#include "../../../../world/level/storage/LevelStorageSource.h"

class DeleteWorldScreen : public MessageScreen
{
public:
    explicit DeleteWorldScreen(const LevelSummary& world);
};

class DeleteServerScreen : public MessageScreen
{
public:
    explicit DeleteServerScreen(const ExternalServer& server);
};
