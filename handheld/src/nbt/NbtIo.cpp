#include "NbtIo.h"

#include <algorithm>
#include <array>
#include <bit>
#include <type_traits>
#include <utility>

namespace {

// A level of nested tags takes up to 4 KB of the stack in a Debug build
constexpr int MaxDepth = 128;
// Vanilla reads the length of a string as a signed number
constexpr std::size_t MaxWrittenString = 0x7fff;

class Writer
{
public:
    std::vector<unsigned char> bytes;

    void writeType(TagType type) { writeNumber(static_cast<std::uint8_t>(type)); }

    void writeString(std::string_view text) {
        text = text.substr(0, MaxWrittenString);
        writeNumber(static_cast<std::uint16_t>(text.size()));
        bytes.insert(bytes.end(), text.begin(), text.end());
    }

    void write(const CompoundTag& compound) {
        for (const auto& [name, tag] : compound.getTags()) {
            writeType(tag.getType());
            writeString(name);
            write(tag);
        }
        writeType(TagType::End);
    }

private:
    template <class T> void writeNumber(T value) {
        auto raw = std::bit_cast<std::array<unsigned char, sizeof(T)>>(value);
        if constexpr (std::endian::native == std::endian::big) std::ranges::reverse(raw);
        bytes.insert(bytes.end(), raw.begin(), raw.end());
    }

    void write(const ListTag& list) {
        // The items of an empty list are bytes, as in vanilla
        writeType(list.size() == 0 ? TagType::Byte : list.getItems().front().getType());
        writeNumber(static_cast<std::int32_t>(list.size()));
        for (const Tag& item : list.getItems())
            write(item);
    }

    void write(const Tag::ByteArray& array) {
        writeNumber(static_cast<std::int32_t>(array.size()));
        bytes.insert(bytes.end(), array.begin(), array.end());
    }

    void write(const Tag& tag) {
        std::visit(
            [this](const auto& value) {
                using T = std::decay_t<decltype(value)>;
                if constexpr (std::is_arithmetic_v<T>)
                    writeNumber(value);
                else if constexpr (std::is_same_v<T, std::string>)
                    writeString(value);
                else
                    write(value);
            },
            tag.getValue()
        );
    }
};

class Reader
{
public:
    explicit Reader(std::span<const unsigned char> bytes) : bytes(bytes) {}

    std::optional<CompoundTag> readRoot() {
        if (readType() != TagType::Compound || !readString()) return std::nullopt;
        return readCompound(0);
    }

    bool isAtEnd() const { return !isBroken && bytes.empty(); }

private:
    std::optional<TagType> readType() {
        const std::optional<std::uint8_t> type = readNumber<std::uint8_t>();
        if (!type) return std::nullopt;
        return static_cast<TagType>(*type);
    }

    std::optional<std::string> readString() {
        // Unsigned: other games write up to 65535 bytes
        const std::optional<std::uint16_t> size = readNumber<std::uint16_t>();
        if (!size) return std::nullopt;
        const std::span<const unsigned char> text = take(*size);
        if (text.size() < *size) return std::nullopt;
        return std::string(text.begin(), text.end());
    }

    CompoundTag readCompound(int depth) {
        CompoundTag compound;
        while (!isBroken) {
            const std::optional<TagType> type = readType();
            if (!type || *type == TagType::End) break;
            const std::optional<std::string> name = readString();
            if (!name) break;
            if (std::optional<Tag> tag = readTag(*type, depth + 1)) compound.put(*name, *std::move(tag));
        }
        return compound;
    }

    // Fewer bytes than asked mean that the data has ended
    std::span<const unsigned char> take(std::size_t count) {
        if (count > bytes.size()) {
            isBroken = true;
            count = bytes.size();
        }
        const std::span<const unsigned char> taken = bytes.first(count);
        bytes = bytes.subspan(count);
        return taken;
    }

    template <class T> std::optional<T> readNumber() {
        const std::span<const unsigned char> taken = take(sizeof(T));
        if (taken.size() < sizeof(T)) return std::nullopt;
        std::array<unsigned char, sizeof(T)> raw;
        std::ranges::copy(taken, raw.begin());
        if constexpr (std::endian::native == std::endian::big) std::ranges::reverse(raw);
        return std::bit_cast<T>(raw);
    }

    std::optional<Tag> readTag(TagType type, int depth) {
        if (depth <= MaxDepth) {
            switch (type) {
            case TagType::Byte: return readNumber<std::int8_t>();
            case TagType::Short: return readNumber<std::int16_t>();
            case TagType::Int: return readNumber<std::int32_t>();
            case TagType::Long: return readNumber<std::int64_t>();
            case TagType::Float: return readNumber<float>();
            case TagType::Double: return readNumber<double>();
            case TagType::ByteArray: return readByteArray();
            case TagType::String: return readString();
            case TagType::List: return readList(depth);
            case TagType::Compound: return readCompound(depth);
            case TagType::End: break;
            }
        }
        // Without the size of the tag there is no way to the next one
        isBroken = true;
        return std::nullopt;
    }

    Tag::ByteArray readByteArray() {
        const std::int32_t size = readNumber<std::int32_t>().value_or(0);
        if (size <= 0) return {};
        const std::span<const unsigned char> array = take(static_cast<std::size_t>(size));
        return Tag::ByteArray(array.begin(), array.end());
    }

    ListTag readList(int depth) {
        ListTag list;
        const TagType type = readType().value_or(TagType::End);
        const std::int32_t size = readNumber<std::int32_t>().value_or(0);
        // An empty list may have this type
        if (type == TagType::End) return list;
        for (std::int32_t i = 0; i < size && !isBroken; ++i)
            if (std::optional<Tag> item = readTag(type, depth + 1)) list.add(*std::move(item));
        return list;
    }

    std::span<const unsigned char> bytes;
    bool isBroken = false;
};

} // namespace

std::vector<unsigned char> NbtIo::write(const CompoundTag& root) {
    Writer writer;
    writer.writeType(TagType::Compound);
    writer.writeString("");
    writer.write(root);
    return std::move(writer.bytes);
}

std::optional<CompoundTag> NbtIo::read(std::span<const unsigned char> bytes) {
    return Reader(bytes).readRoot();
}

bool NbtIo::isWhole(std::span<const unsigned char> bytes) {
    Reader reader(bytes);
    return reader.readRoot() && reader.isAtEnd();
}
