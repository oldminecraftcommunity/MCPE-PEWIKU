#pragma once

#include "PlayerCardLayout.h"
#include "../../components/GuiElementContainer.h"
#include "../../../../world/settings/WorldPlayers.h"
#include <functional>
#include <string>
#include <vector>

class Font;
class MarkRow;
class TextButton;
class ToggleRow;

// What the host or an operator can do with a player, inside the group with its name. Only the actions that
// WorldPlayers allows are there, and the switch of an operator: without the password of the operators it cannot act
// yet, and the page has to ask for one.
class PlayerCard : public GuiElementContainer
{
public:
    /// @param canMakeOperators Only the host, while the world is being played
    PlayerCard(Font& font, const WorldPlayers& players, const WorldPlayer& player, bool canMakeOperators);

    // Undefined for the mode of the world
    std::function<void(int gameType)> onGameType;
    // The switch of an operator asks for MakeOperator or TakeOperator
    std::function<void(PlayerAction)> onAction;

    void setupPositions() override;
    void render(Minecraft* minecraft, int xm, int ym) override;

private:
    void addModes(const WorldPlayers& players, const WorldPlayer& player);
    void addActions(const WorldPlayers& players, const WorldPlayer& player);
    void addOperator(const WorldPlayers& players, const WorldPlayer& player);
    TextButton& addButton(const char* textId, PlayerAction action);

    Font& font;
    std::vector<MarkRow*> modes;
    std::vector<std::vector<TextButton*>> actionRows;
    PlayerCardLayout::Bottom bottom = PlayerCardLayout::Bottom::Nothing;
    ToggleRow* operatorSwitch = nullptr;
    TextButton* forgetPassword = nullptr;
    const std::string modesCaption, actionsCaption;
    std::string note;
    std::vector<std::string> noteLines;
    PlayerCardLayout::Layout layout = {};
};
