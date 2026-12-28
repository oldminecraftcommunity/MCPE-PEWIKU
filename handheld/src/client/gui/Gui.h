#ifndef NET_MINECRAFT_CLIENT_GUI__Gui_H__
#define NET_MINECRAFT_CLIENT_GUI__Gui_H__

#include "GuiComponent.h"
#include "Font.h"
#include "GuiScale.h"
#include "hud/CornerButton.h"
#include "hud/Hotbar.h"
#include "hud/PlayerStatus.h"
#include "screens/chat/ChatLines.h"
#include "state/Chat.h"
#include "../renderer/RenderChunk.h"
#include "../IConfigListener.h"

class Minecraft;
struct IntRectangle;

// What the player sees over the game
class Gui : public GuiComponent, IConfigListener
{
public:
    explicit Gui(Minecraft* minecraft);
    ~Gui() override;

    void handleKeyPressed(int key);

    void tick();
    void render(float a);

    void addMessage(const std::string& string);
    void displayClientMessage(const std::string& messageId);
    void postError(int errCode);

    void onConfigChanged(const Config& config) override;
    void onLevelGenerated();

    void setScissorRect(const IntRectangle& rect);
    // Vertical position in the interface, including the fraction within a pixel. Without a finger on the screen it
    // is far above it, where nothing is hovered.
    float pointerY() const;

    Chat chat;
    Hotbar hotbar;
    static GuiScale scale;

private:
    // The latest messages in the corner of the game
    int getChatSpace() const;
    void renderChatMessages();
    // Without a touch screen the button of the chat is only a sign that there are messages to read
    void renderUnreadSign(int screenWidth);
    void renderSleepAnimation(int screenWidth, int screenHeight);
    void renderProgressIndicator(float a);
    void renderDebugInfo();

    Minecraft* minecraft;
    PlayerStatus status;
    ChatLines chatLines{true};
    CornerButton cornerButton;

    RenderChunk rcFeedbackOuter;
    RenderChunk rcFeedbackInner;
};

#endif /*NET_MINECRAFT_CLIENT_GUI__Gui_H__*/
