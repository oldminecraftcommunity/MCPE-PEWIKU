#include "Tag.h"

#include <utility>

namespace {

// Ready even for the static objects of other files
template <class T> const T& emptyTag() {
    static const T tag;
    return tag;
}

} // namespace

//
// ListTag
//
ListTag ListTag::floats(std::initializer_list<float> values) {
    ListTag list;
    list.items.assign(values.begin(), values.end());
    return list;
}

void ListTag::add(Tag item) {
    if (!items.empty() && item.getType() != items.front().getType()) return;
    items.push_back(std::move(item));
}

int ListTag::size() const {
    return static_cast<int>(items.size());
}

float ListTag::getFloat(int index) const {
    const float* value = index >= 0 && index < size() ? items[index].as<float>() : nullptr;
    return value ? *value : 0;
}

const CompoundTag* ListTag::getCompound(int index) const {
    return index >= 0 && index < size() ? items[index].as<CompoundTag>() : nullptr;
}

bool ListTag::operator==(const ListTag& other) const {
    return items == other.items;
}

//
// CompoundTag
//
template <class T> const T* CompoundTag::find(std::string_view name) const {
    const auto it = tags.find(name);
    return it != tags.end() ? it->second.as<T>() : nullptr;
}

void CompoundTag::put(std::string_view name, Tag tag) {
    tags.insert_or_assign(std::string(name), std::move(tag));
}
void CompoundTag::remove(std::string_view name) {
    if (const auto it = tags.find(name); it != tags.end()) tags.erase(it);
}
void CompoundTag::putByte(std::string_view name, std::int8_t value) {
    put(name, value);
}
void CompoundTag::putShort(std::string_view name, std::int16_t value) {
    put(name, value);
}
void CompoundTag::putInt(std::string_view name, std::int32_t value) {
    put(name, value);
}
void CompoundTag::putLong(std::string_view name, std::int64_t value) {
    put(name, value);
}
void CompoundTag::putFloat(std::string_view name, float value) {
    put(name, value);
}
void CompoundTag::putDouble(std::string_view name, double value) {
    put(name, value);
}
void CompoundTag::putString(std::string_view name, std::string value) {
    put(name, std::move(value));
}
void CompoundTag::putBoolean(std::string_view name, bool value) {
    putByte(name, value ? 1 : 0);
}

bool CompoundTag::contains(std::string_view name) const {
    return tags.find(name) != tags.end();
}

bool CompoundTag::contains(std::string_view name, TagType type) const {
    const auto it = tags.find(name);
    return it != tags.end() && it->second.getType() == type;
}

std::int8_t CompoundTag::getByte(std::string_view name) const {
    const std::int8_t* value = find<std::int8_t>(name);
    return value ? *value : 0;
}

std::int16_t CompoundTag::getShort(std::string_view name) const {
    const std::int16_t* value = find<std::int16_t>(name);
    return value ? *value : 0;
}

std::int32_t CompoundTag::getInt(std::string_view name) const {
    const std::int32_t* value = find<std::int32_t>(name);
    return value ? *value : 0;
}

std::int64_t CompoundTag::getLong(std::string_view name) const {
    const std::int64_t* value = find<std::int64_t>(name);
    return value ? *value : 0;
}

float CompoundTag::getFloat(std::string_view name) const {
    const float* value = find<float>(name);
    return value ? *value : 0;
}

double CompoundTag::getDouble(std::string_view name) const {
    const double* value = find<double>(name);
    return value ? *value : 0;
}

std::string CompoundTag::getString(std::string_view name) const {
    const std::string* value = find<std::string>(name);
    return value ? *value : std::string();
}

bool CompoundTag::getBoolean(std::string_view name) const {
    return getByte(name) != 0;
}

const ListTag& CompoundTag::getList(std::string_view name) const {
    const ListTag* list = find<ListTag>(name);
    return list ? *list : emptyTag<ListTag>();
}

const CompoundTag& CompoundTag::getCompound(std::string_view name) const {
    const CompoundTag* compound = find<CompoundTag>(name);
    return compound ? *compound : emptyTag<CompoundTag>();
}

bool CompoundTag::operator==(const CompoundTag& other) const {
    return tags == other.tags;
}
