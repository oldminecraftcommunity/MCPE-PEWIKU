#include <doctest/doctest.h>

#include "LanguageAssets.h"
#include "SharedConstants.h"
#include "client/gui/state/Chat.h"
#include "locale/I18n.h"
#include "network/ChatText.h"
#include "network/packet/ChatPacket.h"
#include "network/packet/MessagePacket.h"
#include "util/StringUtils.h"

static const int MaxLength = SharedConstants::MaxChatLength;
static const size_t MaxMessages = Chat::MAX_MESSAGES;

static std::string repeat(const std::string& text, int count) {
    std::string result;
    for (int i = 0; i < count; ++i)
        result += text;
    return result;
}

// What the other side reads
template <class PacketType> static PacketType sendThroughStream(PacketType sent) {
    RakNet::BitStream stream;
    sent.write(&stream);
    RakNet::MessageID id;
    stream.Read(id);
    PacketType received;
    received.read(&stream);
    return received;
}

// The packet of a guest that does not limit its text
static std::string readChatPacket(const std::string& text, unsigned short writtenLength) {
    RakNet::BitStream stream;
    stream.Write(writtenLength);
    if (!text.empty()) stream.WriteAlignedBytes((const unsigned char*)text.data(), (unsigned)text.size());
    ChatPacket packet;
    packet.read(&stream);
    return packet.message;
}

TEST_CASE("chat text is cut by characters") {
    CHECK(ChatText::clean(repeat("я", MaxLength)) == repeat("я", MaxLength));
    CHECK(ChatText::clean(repeat("я", MaxLength + 1)) == repeat("я", MaxLength));
    CHECK(ChatText::clean('a' + repeat("я", MaxLength)) == 'a' + repeat("я", MaxLength - 1));
}

TEST_CASE("chat text is one plain line") {
    CHECK(ChatText::clean("  Привет, мир!  ") == "Привет, мир!");
    CHECK(ChatText::clean("a\nb\tc\x7f") == "abc");
    CHECK(ChatText::clean("§4red \xa7lbold") == "4red lbold");
    CHECK(ChatText::clean("\xd0") == "");
    CHECK(ChatText::clean("\xff\xfeok\xd0") == "ok");
    CHECK(ChatText::clean(" \r\n ") == "");
    CHECK(ChatText::clean("/help") == "/help");
}

TEST_CASE("a chat line starts with the name of the player") {
    CHECK(ChatText::format("", "Bob left the game") == "Bob left the game");
    CHECK(ChatText::format("Steve", "hi") == "<Steve> hi");
    CHECK(ChatText::format("Али\nса§4", "hi") == "<Алиса4> hi");
    CHECK(ChatText::format(repeat("я", 40), "hi") == '<' + repeat("я", 16) + "> hi");
}

TEST_CASE("a chat line knows who speaks") {
    const ChatLine player = ChatText::read("Steve", "[server] hi");
    CHECK(player.speaker == ChatSpeaker::Player);
    CHECK(player.name == "Steve");
    CHECK(ChatText::format(player) == "<Steve> [server] hi");
    const ChatLine server = ChatText::read("", ChatText::fromServer("hi"));
    CHECK(server.speaker == ChatSpeaker::Server);
    CHECK(server.text == "hi");
    CHECK(ChatText::format(server) == "[server] hi");
    const ChatLine game = ChatText::read("", "Bob left the game");
    CHECK(game.speaker == ChatSpeaker::Game);
    CHECK(ChatText::format(game) == "Bob left the game");
}

TEST_CASE("a line about a change begins with the one who has made it") {
    LanguageAssets assets;
    assets.files["lang/en_US.lang"] = "players.operator=Operator\n";
    I18n::loadLanguage(&assets, "en_US");
    CHECK(ChatText::format({ChatSpeaker::Operator, "Steve", "fall damage - no"}) == "Steve: fall damage - no");
    CHECK(ChatText::format({ChatSpeaker::Operator, "", "Alex is banned"}) == "Operator: Alex is banned");
    CHECK(ChatText::format({ChatSpeaker::Server, "Steve", "hi"}) == "[server] Steve: hi");
}

TEST_CASE("a name has one color in every game") {
    CHECK(ChatText::getColorIndex("", 8) == 5);
    CHECK(ChatText::getColorIndex("a", 1000) == 220);
    CHECK(ChatText::getColorIndex("Игорь", 8) == 2);
}

TEST_CASE("the chat counts what came while the list is scrolled up") {
    Chat chat;
    chat.setOpen(true);
    chat.add("seen");
    CHECK(chat.countNew() == 0);
    chat.setAtEnd(false);
    chat.add({ChatSpeaker::Player, "Steve", "one"});
    chat.add("two");
    CHECK(chat.countNew() == 2);
    chat.setAtEnd(true);
    CHECK(chat.countNew() == 0);
    chat.setAtEnd(false);
    chat.add("three");
    // The list is at the end the next time
    chat.setOpen(false);
    chat.add("four");
    CHECK(chat.countNew() == 0);
}

TEST_CASE("a chat packet keeps its text") {
    CHECK(sendThroughStream(ChatPacket("Привет, 100% %s %n")).message == "Привет, 100% %s %n");
    CHECK(ChatPacket(repeat("я", 500)).message == repeat("я", MaxLength));
}

TEST_CASE("a chat packet of any length is read safely") {
    const std::string longText(60000, 'x');
    CHECK(readChatPacket(longText, 60000) == longText);
    CHECK(ChatText::clean(readChatPacket(longText, 60000)) == std::string(MaxLength, 'x'));
    CHECK(readChatPacket("short", 60000) == "");
    CHECK(readChatPacket("", 0) == "");
    RakNet::BitStream empty;
    ChatPacket packet;
    packet.read(&empty);
    CHECK(packet.message == "");
}

TEST_CASE("a message packet does not treat its text as a format") {
    const MessagePacket received = sendThroughStream(MessagePacket("%s%n", "100% %s %n %d"));
    CHECK(std::string(received.source.C_String()) == "%s%n");
    CHECK(std::string(received.message.C_String()) == "100% %s %n %d");
}

TEST_CASE("the chat keeps the latest messages") {
    Chat chat;
    chat.add("first");
    chat.tick();
    chat.add("second");
    REQUIRE(chat.getMessages().size() == 2);
    CHECK(chat.getMessages()[0].text == "first");
    CHECK(chat.getMessages()[0].ticks == 1);
    CHECK(chat.getMessages()[1].ticks == 0);
    for (int tick = 1; tick < 180; ++tick)
        chat.tick();
    CHECK(chat.getMessages()[0].getOpacity() == 1);
    for (int tick = 0; tick < 10; ++tick)
        chat.tick();
    CHECK(chat.getMessages()[0].getOpacity() == doctest::Approx(0.25));
    for (int tick = 0; tick < 10; ++tick)
        chat.tick();
    CHECK(chat.getMessages()[0].getOpacity() == 0);

    const int revision = chat.getRevision();
    for (size_t i = 0; i < MaxMessages; ++i)
        chat.add(std::to_string(i));
    CHECK(chat.getRevision() != revision);
    CHECK(chat.getMessages().size() == MaxMessages);
    CHECK(chat.getMessages().front().text == "0");

    chat.draft = "unsent";
    chat.clear();
    CHECK(chat.getMessages().empty());
    CHECK(chat.draft.empty());
}

TEST_CASE("only messages that the player could not see are unread") {
    Chat chat;
    chat.add("seen");
    CHECK_FALSE(chat.hasUnread());
    chat.setHidden(true);
    CHECK_FALSE(chat.hasUnread());
    chat.add("not seen");
    CHECK(chat.hasUnread());
    chat.setOpen(true);
    CHECK_FALSE(chat.hasUnread());
    chat.add("seen on the screen");
    chat.setOpen(false);
    CHECK_FALSE(chat.hasUnread());
}

TEST_CASE("the player's own message is not unread when the host gives it back") {
    Chat chat;
    chat.setHidden(true);
    chat.addSent("hello");
    chat.add({ChatSpeaker::Player, "Tester", "hello"});
    CHECK_FALSE(chat.hasUnread());
    chat.add({ChatSpeaker::Operator, "Tester", "fall damage - no", {}, true});
    CHECK_FALSE(chat.hasUnread());
    chat.add({ChatSpeaker::Player, "Hoster", "hello"});
    CHECK(chat.hasUnread());
}

TEST_CASE("the sent lines come back with the unsent one at the end") {
    SentMessages sent;
    std::string line = "unsent";
    CHECK_FALSE(sent.older(line));
    CHECK_FALSE(sent.newer(line));
    CHECK(line == "unsent");

    sent.add("one");
    sent.add("two");
    CHECK(sent.older(line));
    CHECK(line == "two");
    CHECK(sent.older(line));
    CHECK(line == "one");
    CHECK_FALSE(sent.older(line));
    CHECK(sent.newer(line));
    CHECK(line == "two");
    CHECK(sent.newer(line));
    CHECK(line == "unsent");
    CHECK_FALSE(sent.newer(line));

    for (size_t i = 0; i < SentMessages::MAX_LINES; ++i)
        sent.add(std::to_string(i));
    while (sent.older(line)) {
    }
    CHECK(line == "0");
}
