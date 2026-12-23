#pragma once

#include "../FormScreen.h"

class ChoiceButton;

// What the forms of a new world and of an existing one have in common
class WorldFormScreen : public FormScreen
{
protected:
    WorldFormScreen(const std::string& titleId, int gameType);

    void close() override;
    void addGameTypes();
    void chooseGameType(int type);
    virtual void gameTypeChanged() {}

    static constexpr int MaxNameLength = 16;

    int gameType;
    FieldRow* gameTypes = nullptr;

private:
    ChoiceButton* survival = nullptr;
    ChoiceButton* creative = nullptr;
};
