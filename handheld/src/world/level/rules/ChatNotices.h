#pragma once

#include <array>
#include <cstddef>
#include <string_view>
#include <vector>

class CompoundTag;

// What the host and the operators change
enum class NoticeTopic { World, Players };

// Who reads about it in the chat. The numbers are in level.dat and in WorldInfoPacket
enum class NoticeLevel : unsigned char { Nobody, Operators, Anonymous, Named };

struct NoticeTopicInfo {
    NoticeTopic topic;
    // In level.dat and gamerules.properties; "gamerule." and the key is the name in the languages
    const char* key;
    // Those that make sense for the topic
    std::vector<NoticeLevel> levels;
    NoticeLevel usual;
};

// Who reads in the chat what the host and the operators do. Only the host decides it, like the rules of entry
class ChatNotices
{
public:
    static constexpr int Count = 2;
    static const std::array<NoticeTopicInfo, Count>& getAll();
    static const NoticeTopicInfo& getInfo(NoticeTopic topic) { return getAll()[getIndex(topic)]; }
    /// Null when there is no topic with this key
    static const NoticeTopicInfo* find(std::string_view key);
    /// In gamerules.properties; "gamerules.notices." and the name is the text in the languages
    static const char* getName(NoticeLevel level);

    ChatNotices();

    NoticeLevel get(NoticeTopic topic) const { return levels[getIndex(topic)]; }
    /// Does nothing when the topic lacks the level
    void set(NoticeTopic topic, NoticeLevel level);
    bool operator==(const ChatNotices&) const = default;

    /// Only what differs from the usual
    void save(CompoundTag& tag) const;
    void load(const CompoundTag& tag);

private:
    static std::size_t getIndex(NoticeTopic topic) { return static_cast<std::size_t>(topic); }

    std::array<NoticeLevel, Count> levels;
};
