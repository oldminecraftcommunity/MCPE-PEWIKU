#include "ChatLines.h"
#include "../../Font.h"
#include "../../components/PlayerFace.h"
#include "../../state/Chat.h"
#include "../../style/Icons.h"
#include "../../style/Colors.h"
#include "../../../Minecraft.h"
#include "../../../renderer/states/EnableState.h"
#include <algorithm>
#include <iterator>

constexpr int NameGap = 5;
constexpr float ServerIconX = 5, ServerIconY = -2; // of the whole square, the drawing stands where a face does

// The first line is shorter: a name stands before it
static std::vector<std::string> wrapAfterName(Font& font, const std::string& text, int nameWidth, int width) {
    std::vector<std::string> lines = font.wrapWords(text, (float)(width - nameWidth));
    if (nameWidth == 0 || lines.size() < 2) return lines;
    const size_t rest = text.find_first_not_of(' ', lines.front().size());
    lines.resize(1);
    if (rest == std::string::npos) return lines;
    for (const std::string& line : font.wrapWords(text.substr(rest), (float)width))
        lines.push_back(line);
    return lines;
}

ChatLines::ChatLines(bool isInGame) : isInGame(isInGame), steps(isInGame ? ChatLayout::InGame : ChatLayout::Open) {}

void ChatLines::setNewest(Font& font, const std::deque<ChatMessage>& messages, int textWidth, int space) {
    // A message takes a line or more
    const auto most = (size_t)(std::max)(space / steps.line, 1);
    size_t first = messages.size() > most ? messages.size() - most : 0;
    set(font, messages, textWidth, first);
    while (getHeight() > space && first + 1 < messages.size())
        set(font, messages, textWidth, ++first);
}

void ChatLines::set(Font& font, const std::deque<ChatMessage>& messages, int textWidth, size_t first) {
    lines.clear();
    starts.clear();
    const ChatMessage* last = nullptr;
    for (size_t i = first; i < messages.size(); ++i) {
        const ChatMessage& message = messages[i];
        const float opacity = isInGame ? message.getOpacity() : 1;
        if (opacity == 0) continue;
        const bool isGame = message.speaker == ChatSpeaker::Game;
        const bool isNext = last && !isGame && last->speaker == message.speaker && last->name == message.name;
        last = &message;

        std::string name;
        if (!isNext && !isGame) name = message.speaker == ChatSpeaker::Server ? ChatText::ServerName : message.name;
        const int nameWidth = name.empty() ? 0 : font.width(name) + NameGap;
        bool isFirst = true;
        for (const std::string& text : wrapAfterName(font, message.text, nameWidth, textWidth)) {
            lines.push_back(
                {isFirst ? name : "", message.speaker, text, ChatLayout::TextX + (isFirst ? nameWidth : 0), opacity}
            );
            starts.push_back(isFirst && !isNext);
            isFirst = false;
        }
    }
}

int ChatLines::getHeight() const {
    int height = (int)lines.size() * steps.line;
    for (size_t i = 1; i < starts.size(); ++i)
        if (starts[i]) height += steps.group;
    return height;
}

void ChatLines::render(Minecraft* minecraft, int first, int y, const IntRectangle& area) {
    for (int i = first; i < (int)lines.size() && y <= area.bottom(); ++i) {
        if (i > first && starts[i]) y += steps.group;
        if (y + steps.line >= area.y) renderLine(minecraft, lines[i], y);
        y += steps.line;
    }
}

void ChatLines::renderLine(Minecraft* minecraft, const Line& line, int y) {
    constexpr int StripX = 4, StripEnd = 5;
    Font* font = minecraft->font;
    const auto fade = [&line](int color) { return Colors::withOpacity(color, line.opacity); };
    if (isInGame) {
        const int right = line.textX + font->width(line.text) + StripEnd;
        fill(StripX, y, right, y + steps.line, fade(ChatColors::InGame));
    }
    EnableState blend(GL_BLEND);
    glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    if (!line.name.empty()) {
        const bool isServer = line.speaker == ChatSpeaker::Server;
        const int color = isServer
                              ? ChatColors::Server
                              : ChatColors::Names[ChatText::getColorIndex(line.name, std::size(ChatColors::Names))];
        if (isServer)
            Icons::drawWithShadow(minecraft, Icons::Message, ServerIconX, y + ServerIconY, fade(color));
        else
            PlayerFace::draw(minecraft, ChatLayout::FaceX, y, PlayerFace::SizeInChat, line.opacity);
        drawString(font, line.name, ChatLayout::TextX, y + 1, fade(color));
    }
    const int textColor = line.speaker == ChatSpeaker::Game ? ChatColors::Game : Colors::White;
    drawString(font, line.text, line.textX, y + 1, fade(textColor));
}
