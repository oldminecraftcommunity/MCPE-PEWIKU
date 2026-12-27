#ifndef COM_MOJANG_NBT__Tag_H__
#define COM_MOJANG_NBT__Tag_H__

#include <concepts>
#include <cstdint>
#include <initializer_list>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

class Tag;
class CompoundTag;

enum class TagType : std::uint8_t { End, Byte, Short, Int, Long, Float, Double, ByteArray, String, List, Compound };

// All items have one type
class ListTag
{
public:
    static ListTag floats(std::initializer_list<float> values);

    // An item of another type is not added
    void add(Tag item);

    int size() const;
    const std::vector<Tag>& getItems() const { return items; }
    // 0 when there is no float
    float getFloat(int index) const;
    // nullptr when there is no compound
    const CompoundTag* getCompound(int index) const;

    bool operator==(const ListTag& other) const;

private:
    std::vector<Tag> items;
};

// Tags by name
class CompoundTag
{
public:
    using TagMap = std::map<std::string, Tag, std::less<>>;

    // Replaces a tag with the same name
    void put(std::string_view name, Tag tag);
    void remove(std::string_view name);
    void putByte(std::string_view name, std::int8_t value);
    void putShort(std::string_view name, std::int16_t value);
    void putInt(std::string_view name, std::int32_t value);
    void putLong(std::string_view name, std::int64_t value);
    void putFloat(std::string_view name, float value);
    void putDouble(std::string_view name, double value);
    void putString(std::string_view name, std::string value);
    void putBoolean(std::string_view name, bool value);

    bool isEmpty() const { return tags.empty(); }
    bool contains(std::string_view name) const;
    bool contains(std::string_view name, TagType type) const;
    const TagMap& getTags() const { return tags; }

    // 0, "" or an empty tag when there is no tag of this name and type
    std::int8_t getByte(std::string_view name) const;
    std::int16_t getShort(std::string_view name) const;
    std::int32_t getInt(std::string_view name) const;
    std::int64_t getLong(std::string_view name) const;
    float getFloat(std::string_view name) const;
    double getDouble(std::string_view name) const;
    std::string getString(std::string_view name) const;
    bool getBoolean(std::string_view name) const;
    const ListTag& getList(std::string_view name) const;
    const CompoundTag& getCompound(std::string_view name) const;

    bool operator==(const CompoundTag& other) const;

private:
    template <class T> const T* find(std::string_view name) const;

    TagMap tags;
};

template <class T, class Variant> constexpr bool isAlternative = false;
template <class T, class... Types>
constexpr bool isAlternative<T, std::variant<Types...>> = (std::same_as<T, Types> || ...);

class Tag
{
public:
    using ByteArray = std::vector<std::int8_t>;
    // In the order of TagType, from Byte
    using Value = std::variant<
        std::int8_t, std::int16_t, std::int32_t, std::int64_t, float, double, ByteArray, std::string, ListTag,
        CompoundTag>;

    // Only the exact types: a wider or an unsigned number would silently change the type of the tag
    template <class T>
        requires isAlternative<T, Value>
    Tag(T value) : value(std::move(value)) {}

    TagType getType() const { return static_cast<TagType>(value.index() + 1); }
    const Value& getValue() const { return value; }
    // nullptr when the tag has another type
    template <class T> const T* as() const { return std::get_if<T>(&value); }

    bool operator==(const Tag& other) const = default;

private:
    Value value;
};

#endif /*COM_MOJANG_NBT__Tag_H__*/
