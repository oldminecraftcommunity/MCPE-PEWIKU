#pragma once

#include "../FormScreen.h"

class TextField;

// Asks for the name of the copy of the host's world
class CopyWorldScreen : public FormScreen
{
public:
    explicit CopyWorldScreen(const std::string& levelId);
    void init() override;
    void tick() override;

protected:
    void close() override;

private:
    void save();

    const std::string levelId;
    TextField* nameField = nullptr;
    HeaderButton action;
};
