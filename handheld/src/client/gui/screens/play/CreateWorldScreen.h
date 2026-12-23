#pragma once

#include "WorldFormScreen.h"

class CreateWorldScreen : public WorldFormScreen
{
public:
    CreateWorldScreen();
    void init() override;

private:
    void gameTypeChanged() override;
    void addWorldTypes();
    void create();

    TextBox* nameBox = nullptr;
    TextBox* seedBox = nullptr;
    HeaderButton action;
};
