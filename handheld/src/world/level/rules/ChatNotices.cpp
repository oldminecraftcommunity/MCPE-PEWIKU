#include "ChatNotices.h"

#include <algorithm>

#include "../../../nbt/Tag.h"

const std::array<NoticeTopicInfo, ChatNotices::Count>& ChatNotices::getAll() {
    using enum NoticeLevel;
    static const std::array<NoticeTopicInfo, Count> topics = {{
        {NoticeTopic::World, "worldNotices", {Nobody, Anonymous, Named}, Named},
        {NoticeTopic::Players, "playerNotices", {Nobody, Operators, Anonymous, Named}, Anonymous},
    }};
    return topics;
}

const NoticeTopicInfo* ChatNotices::find(std::string_view key) {
    const auto& all = getAll();
    const auto it = std::ranges::find_if(all, [&](const NoticeTopicInfo& info) { return info.key == key; });
    return it == all.end() ? nullptr : &*it;
}

const char* ChatNotices::getName(NoticeLevel level) {
    switch (level) {
    case NoticeLevel::Nobody: return "nobody";
    case NoticeLevel::Operators: return "operators";
    case NoticeLevel::Anonymous: return "anonymous";
    case NoticeLevel::Named: return "named";
    }
    return "";
}

ChatNotices::ChatNotices() {
    for (const NoticeTopicInfo& info : getAll())
        levels[getIndex(info.topic)] = info.usual;
}

void ChatNotices::set(NoticeTopic topic, NoticeLevel level) {
    if (std::ranges::find(getInfo(topic).levels, level) != getInfo(topic).levels.end()) levels[getIndex(topic)] = level;
}

void ChatNotices::save(CompoundTag& tag) const {
    for (const NoticeTopicInfo& info : getAll())
        if (get(info.topic) != info.usual) tag.putByte(info.key, static_cast<std::int8_t>(get(info.topic)));
}

void ChatNotices::load(const CompoundTag& tag) {
    *this = ChatNotices();
    for (const NoticeTopicInfo& info : getAll())
        if (tag.contains(info.key, TagType::Byte)) set(info.topic, static_cast<NoticeLevel>(tag.getByte(info.key)));
}
