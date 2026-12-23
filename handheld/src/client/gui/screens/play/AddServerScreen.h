#pragma once

#include "../FormScreen.h"

class AddServerScreen : public FormScreen
{
public:
    AddServerScreen();
    void init() override;
    void tick() override;

protected:
    void close() override;

private:
    void add();

    TextBox* nameBox = nullptr;
    TextBox* addressBox = nullptr;
    TextBox* portBox = nullptr;
    HeaderButton action; // works when the fields are right
};
