#pragma once

#include "../PageScreen.h"
#include "../../../../world/settings/NewWorld.h"

class CreateWorldScreen : public PageScreen
{
public:
    CreateWorldScreen();
    void init() override;

    void create(const std::string& name, const std::string& seed);

protected:
    void close() override;

private:
    NewWorld world;
};
