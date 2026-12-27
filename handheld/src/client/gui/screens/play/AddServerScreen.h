#pragma once

#include "../PageScreen.h"

class TextField;

class AddServerScreen : public PageScreen
{
public:
    AddServerScreen();
    void init() override;
    void tick() override;

protected:
    void close() override;

private:
    void add();

    TextField* nameField = nullptr;
    TextField* addressField = nullptr;
    TextField* portField = nullptr;
};
