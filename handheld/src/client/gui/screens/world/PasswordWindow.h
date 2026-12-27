#pragma once

#include "../../components/QuestionWindow.h"
#include "../../../../world/settings/WorldSettings.h"
#include <functional>
#include <string>

class Minecraft;
class Screen;

// Asks for a password. The green answer waits until there is one
class PasswordWindow : public QuestionWindow
{
public:
    /// @param showsLetters At first, the eye in the field changes it
    PasswordWindow(const std::string& title, const std::string& text, const std::string& hint, bool showsLetters);

    void setText(const std::string& typed);
    /// After the other answers
    void addEnter(const std::string& text, const std::function<void(const std::string& password)>& onEnter);
    void tick(Minecraft* minecraft) override;

private:
    TextButton* enter = nullptr;
};

/// A new password of the server or of the operators
/// @param onSaved Not after "Cancel"
void askHostPassword(
    Screen& screen, WorldSettings& world, HostPassword password, const std::function<void()>& onSaved = {}
);

/// The question of the host for this player, see PasswordPrompt
/// @param onCancel The host gets no answer
void answerHost(Screen& screen, Minecraft& minecraft, bool isShaded, const std::function<void()>& onCancel);
