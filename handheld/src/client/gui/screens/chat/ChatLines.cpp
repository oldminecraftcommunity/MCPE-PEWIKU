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

namespace {

constexpr int NameGap = 5;
constexpr float SignX = 5, SignY = -2; // of the whole square, the drawing stands where a face does

struct Word {
    std::string text;
    int color;
};

int getNickColor(const std::string& nick) {
    return ChatColors::Names[ChatText::getColorIndex(nick, std::size(ChatColors::Names))];
}

// Who speaks, for the beginning of the first line
std::vector<Word> getTitle(const ChatMessage& message) {
    const std::string& name = message.name;
    switch (message.speaker) {
    case ChatSpeaker::Player: return {{name, getNickColor(name)}};
    case ChatSpeaker::Operator:
        return {{name + ':', name == ChatText::ServerName ? (int)ChatColors::Server : getNickColor(name)}};
    case ChatSpeaker::Server:
        if (name.empty()) return {{ChatText::ServerName, ChatColors::Server}};
        return {{ChatText::ServerName, ChatColors::Server}, {name + ':', getNickColor(name)}};
    case ChatSpeaker::Game: break;
    }
    return {};
}

int getTextColor(const ChatMessage& message) {
    const bool isOfGame = message.speaker == ChatSpeaker::Game || message.speaker == ChatSpeaker::Operator;
    return isOfGame ? (int)ChatColors::Game : Colors::White;
}

// The first line is shorter: a name stands before it
std::vector<std::string> wrapAfterName(Font& font, const std::string& text, int nameWidth, int width) {
    std::vector<std::string> lines = font.wrapWords(text, (float)(width - nameWidth));
    if (nameWidth == 0 || lines.size() < 2) return lines;
    const size_t rest = text.find_first_not_of(' ', lines.front().size());
    lines.resize(1);
    if (rest == std::string::npos) return lines;
    for (const std::string& line : font.wrapWords(text.substr(rest), (float)width))
        lines.push_back(line);
    return lines;
}

} // namespace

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
        const bool isNext = last && last->speaker == message.speaker && last->name == message.name;
        last = &message;
        add(font, message, !isNext, textWidth, opacity);
    }
}

void ChatLines::add(Font& font, const ChatMessage& message, bool isFirstOfGroup, int textWidth, float opacity) {
    Line line = {Sign::None, {}, ChatLayout::TextX, opacity};
    if (isFirstOfGroup) {
        line.sign = getSign(message.speaker);
        for (const Word& word : getTitle(message)) {
            line.parts.push_back({word.text, line.right, word.color});
            line.right += font.width(word.text) + NameGap;
        }
    }

    size_t end = 0;
    bool isFirstLine = true;
    for (const std::string& text : wrapAfterName(font, message.text, line.right - ChatLayout::TextX, textWidth)) {
        const size_t start = message.text.find(text, end);
        if (start == std::string::npos) {
            // Several spaces in a row have become one
            line.parts.push_back({text, line.right, getTextColor(message)});
            line.right += font.width(text);
        } else {
            end = start + text.size();
            addText(font, message, start, text.size(), line);
        }
        lines.push_back(std::move(line));
        starts.push_back(isFirstOfGroup && isFirstLine);
        isFirstLine = false;
        line = {Sign::None, {}, ChatLayout::TextX, opacity};
    }
}

void ChatLines::addText(Font& font, const ChatMessage& message, size_t start, size_t length, Line& line) {
    const size_t end = start + length;
    const auto addPart = [&](size_t from, size_t to, int color) {
        if (from == to) return;
        const std::string text = message.text.substr(from, to - from);
        line.parts.push_back({text, line.right, color});
        line.right += font.advance(text);
    };
    size_t place = start;
    for (const ChatLine::Nick& nick : message.nicks) {
        const size_t nickStart = std::clamp(nick.start, place, end);
        const size_t nickEnd = std::clamp(nick.start + nick.length, nickStart, end);
        addPart(place, nickStart, getTextColor(message));
        addPart(nickStart, nickEnd, getNickColor(message.text.substr(nick.start, nick.length)));
        place = nickEnd;
    }
    addPart(place, end, getTextColor(message));
}

ChatLines::Sign ChatLines::getSign(ChatSpeaker speaker) {
    switch (speaker) {
    case ChatSpeaker::Player: return Sign::Face;
    case ChatSpeaker::Server: return Sign::Server;
    case ChatSpeaker::Operator: return Sign::Action;
    case ChatSpeaker::Game: return Sign::Event;
    }
    return Sign::None;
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
    if (isInGame) fill(StripX, y, line.right + StripEnd, y + steps.line, fade(ChatColors::InGame));
    EnableState blend(GL_BLEND);
    glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    const auto drawSign = [&](const Icon& icon, int color) {
        Icons::drawWithShadow(minecraft, icon, SignX, y + SignY, fade(color));
    };
    switch (line.sign) {
    case Sign::Face: PlayerFace::draw(minecraft, ChatLayout::FaceX, y, PlayerFace::SizeInChat, line.opacity); break;
    case Sign::Server: drawSign(Icons::Message, ChatColors::Server); break;
    case Sign::Action: drawSign(Icons::Shield, ChatColors::Server); break;
    case Sign::Event: drawSign(Icons::Diamond, ChatColors::Game); break;
    case Sign::None: break;
    }
    for (const Part& part : line.parts)
        drawString(font, part.text, part.x, y + 1, fade(part.color));
}
