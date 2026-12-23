#include <doctest/doctest.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "nbt/NbtIo.h"

namespace {

using Bytes = std::vector<unsigned char>;

std::string hex(const Bytes& bytes) {
    std::string text;
    char byte[4];
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        std::snprintf(byte, sizeof(byte), i == 0 ? "%02x" : " %02x", bytes[i]);
        text += byte;
    }
    return text;
}

CompoundTag everyType() {
    CompoundTag inner;
    inner.putInt("x", -1);

    CompoundTag root;
    root.putByte("byte", -5);
    root.put("bytes", Tag::ByteArray{1, 2, 3});
    root.put("compound", inner);
    root.putDouble("double", 0.1);
    root.put("empty", ListTag());
    root.putFloat("float", 1.5f);
    root.putInt("int", 0x12345678);
    root.put("list", ListTag::floats({1.0f, -2.0f}));
    root.putLong("long", 0x0102030405060708LL);
    root.putShort("short", -2);
    root.putString("string", "hi");
    return root;
}

// everyType() as MCPE writes it: little-endian numbers, a string is a 16-bit length and its bytes,
// a compound writes its tags sorted by name.
// clang-format off
const Bytes everyTypeBytes = {
    0x0a, 0x00, 0x00,                                                         // compound ""
    0x01, 0x04, 0x00, 'b', 'y', 't', 'e', 0xfb,                               // byte -5
    0x07, 0x05, 0x00, 'b', 'y', 't', 'e', 's', 0x03, 0x00, 0x00, 0x00,       // byte array, 3 bytes:
    0x01, 0x02, 0x03,                                                         //   1 2 3
    0x0a, 0x08, 0x00, 'c', 'o', 'm', 'p', 'o', 'u', 'n', 'd',                 // compound "compound"
    0x03, 0x01, 0x00, 'x', 0xff, 0xff, 0xff, 0xff,                            //   int x -1
    0x00,                                                                     //   end
    0x06, 0x06, 0x00, 'd', 'o', 'u', 'b', 'l', 'e',                           // double 0.1
    0x9a, 0x99, 0x99, 0x99, 0x99, 0x99, 0xb9, 0x3f,
    0x09, 0x05, 0x00, 'e', 'm', 'p', 't', 'y', 0x01, 0x00, 0x00, 0x00, 0x00,  // empty list: type byte, 0 tags
    0x05, 0x05, 0x00, 'f', 'l', 'o', 'a', 't', 0x00, 0x00, 0xc0, 0x3f,       // float 1.5
    0x03, 0x03, 0x00, 'i', 'n', 't', 0x78, 0x56, 0x34, 0x12,                  // int 0x12345678
    0x09, 0x04, 0x00, 'l', 'i', 's', 't', 0x05, 0x02, 0x00, 0x00, 0x00,      // list: type float, 2 tags:
    0x00, 0x00, 0x80, 0x3f, 0x00, 0x00, 0x00, 0xc0,                           //   1.0 -2.0
    0x04, 0x04, 0x00, 'l', 'o', 'n', 'g',                                     // long 0x0102030405060708
    0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01,
    0x02, 0x05, 0x00, 's', 'h', 'o', 'r', 't', 0xfe, 0xff,                    // short -2
    0x08, 0x06, 0x00, 's', 't', 'r', 'i', 'n', 'g', 0x02, 0x00, 'h', 'i',     // string "hi"
    0x00,                                                                     // end of the root
};
// clang-format on

CompoundTag readTag(const Bytes& bytes) {
    const std::optional<CompoundTag> tag = NbtIo::read(bytes);
    REQUIRE(tag);
    return *tag;
}

const Tag::ByteArray* bytesOf(const CompoundTag& tag, const std::string& name) {
    return tag.getTags().at(name).as<Tag::ByteArray>();
}

// `depth` compounds, each inside the one before
Bytes nested(int depth) {
    Bytes bytes;
    for (int i = 0; i < depth; ++i)
        bytes.insert(bytes.end(), {0x0a, 0x00, 0x00});
    bytes.insert(bytes.end(), depth, 0x00);
    return bytes;
}

int depthOf(const CompoundTag& root) {
    int depth = 1;
    for (const CompoundTag* tag = &root; tag->contains("", TagType::Compound); tag = &tag->getCompound(""))
        ++depth;
    return depth;
}

} // namespace

TEST_CASE("NBT writes every tag type as the expected bytes") {
    CHECK(hex(NbtIo::write(everyType())) == hex(everyTypeBytes));
}

TEST_CASE("NBT reads its bytes back into the same tags") {
    const CompoundTag loaded = readTag(everyTypeBytes);
    CHECK(loaded == everyType());
    CHECK(hex(NbtIo::write(loaded)) == hex(everyTypeBytes));

    CHECK(loaded.getByte("byte") == -5);
    REQUIRE(bytesOf(loaded, "bytes"));
    CHECK(*bytesOf(loaded, "bytes") == Tag::ByteArray{1, 2, 3});
    CHECK(loaded.getCompound("compound").getInt("x") == -1);
    CHECK(loaded.getDouble("double") == 0.1);
    CHECK(loaded.contains("empty", TagType::List));
    CHECK(loaded.getList("empty").size() == 0);
    CHECK(loaded.getFloat("float") == 1.5f);
    CHECK(loaded.getInt("int") == 0x12345678);
    const ListTag& list = loaded.getList("list");
    REQUIRE(list.size() == 2);
    CHECK(list.getFloat(0) == 1.0f);
    CHECK(list.getFloat(1) == -2.0f);
    CHECK(loaded.getLong("long") == 0x0102030405060708LL);
    CHECK(loaded.getShort("short") == -2);
    CHECK(loaded.getString("string") == "hi");
}

TEST_CASE("NBT tags are equal with the same names, types and values") {
    const CompoundTag a = everyType();
    CompoundTag b = a;
    CHECK(a == b);
    b.putInt("int", 0);
    CHECK_FALSE(a == b);
    CHECK(a.getInt("int") == 0x12345678);

    CHECK(ListTag::floats({1, 2}) == ListTag::floats({1, 2}));
    CHECK_FALSE(ListTag::floats({1, 2}) == ListTag::floats({1, 3}));
    CHECK_FALSE(ListTag::floats({1, 2}) == ListTag::floats({1}));

    CompoundTag byte, integer;
    byte.putByte("a", 1);
    integer.putInt("a", 1);
    CHECK_FALSE(byte == integer);
}

TEST_CASE("CompoundTag::put replaces a tag with the same name") {
    CompoundTag tag;
    tag.putInt("a", 1);
    tag.putString("a", "two");
    CHECK(tag.getString("a") == "two");
    CHECK(tag.getTags().size() == 1);
}

TEST_CASE("A missing tag or one of another type reads as an empty value") {
    CompoundTag tag;
    tag.putInt("number", 1);
    CHECK(tag.contains("number"));
    CHECK(tag.contains("number", TagType::Int));
    CHECK_FALSE(tag.contains("number", TagType::Short));
    CHECK(tag.getShort("number") == 0);
    CHECK(tag.getString("number") == "");
    CHECK(tag.getCompound("number").isEmpty());
    CHECK(tag.getCompound("none").isEmpty());
    CHECK(tag.getList("none").size() == 0);
    CHECK(tag.getTags().size() == 1);
}

TEST_CASE("NBT strings keep zero bytes and stop at 32767 bytes") {
    const std::string withZero("a\0b", 3);
    CompoundTag tag;
    tag.putString("long", std::string(40000, 'x'));
    tag.putInt("next", 7);
    tag.putString("zero", withZero);

    const CompoundTag loaded = readTag(NbtIo::write(tag));
    CHECK(loaded.getString("long") == std::string(32767, 'x'));
    CHECK(loaded.getInt("next") == 7);
    CHECK(loaded.getString("zero") == withZero);
}

TEST_CASE("ListTag keeps one element type and checks its indexes") {
    ListTag list = ListTag::floats({1.0f});
    list.add(std::int32_t(2));
    CHECK(list.size() == 1);
    CHECK(list.getFloat(-1) == 0);
    CHECK(list.getFloat(1) == 0);
    CHECK_FALSE(list.getCompound(0));
    CHECK_FALSE(list.getCompound(1));

    ListTag compounds;
    compounds.add(everyType());
    REQUIRE(compounds.getCompound(0));
    CHECK(compounds.getCompound(0)->getShort("short") == -2);
}

TEST_CASE("NbtIo reads only a compound at the top") {
    CHECK_FALSE(NbtIo::read(Bytes{0x03, 0x01, 0x00, 'x', 0x05, 0x00, 0x00, 0x00}));
    CHECK_FALSE(NbtIo::read(Bytes()));
    CHECK_FALSE(NbtIo::read(Bytes{0x0a, 0x05}));
}

TEST_CASE("NBT reads cut and broken data without crashing") {
    SUBCASE("data cut anywhere keeps the tags before the cut") {
        for (std::size_t size = 3; size < everyTypeBytes.size(); ++size) {
            const CompoundTag loaded = readTag(Bytes(everyTypeBytes.begin(), everyTypeBytes.begin() + size));
            CHECK(loaded.contains("byte") == (size >= 11));
            CHECK(loaded.getString("string") == (size >= everyTypeBytes.size() - 1 ? "hi" : ""));
        }
    }
    SUBCASE("a list of an unknown type reads as empty") {
        // List "l": type 99, 2 tags.
        const CompoundTag loaded = readTag({0x0a, 0x00, 0x00, 0x09, 0x01, 0x00, 'l', 99, 0x02, 0x00, 0x00, 0x00, 0x00});
        CHECK(loaded.contains("l", TagType::List));
        CHECK(loaded.getList("l").size() == 0);
    }
    SUBCASE("a byte array of negative length reads as empty") {
        // Byte array "b" of length -1. Then int "i" 7.
        const CompoundTag loaded = readTag({0x0a, 0x00, 0x00, 0x07, 0x01, 0x00, 'b',  0xff, 0xff, 0xff,
                                            0xff, 0x03, 0x01, 0x00, 'i',  0x07, 0x00, 0x00, 0x00, 0x00});
        REQUIRE(bytesOf(loaded, "b"));
        CHECK(bytesOf(loaded, "b")->empty());
        CHECK(loaded.getInt("i") == 7);
    }
    SUBCASE("a byte array longer than the data keeps the bytes there are") {
        // Byte array "b" of length 0x7fffffff, then 2 bytes.
        const CompoundTag loaded =
            readTag({0x0a, 0x00, 0x00, 0x07, 0x01, 0x00, 'b', 0xff, 0xff, 0xff, 0x7f, 0x05, 0x06});
        REQUIRE(bytesOf(loaded, "b"));
        CHECK(*bytesOf(loaded, "b") == Tag::ByteArray{5, 6});
    }
    SUBCASE("a list longer than the data keeps the tags there are") {
        // List "l": type float, 1000 tags. Then 2 floats and 3 bytes, too few for a float.
        const CompoundTag loaded = readTag({0x0a, 0x00, 0x00, 0x09, 0x01, 0x00, 'l',  0x05, 0xe8, 0x03, 0x00, 0x00,
                                            0x00, 0x00, 0x80, 0x3f, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00});
        CHECK(loaded.getList("l") == ListTag::floats({1, 2}));
    }
    SUBCASE("a list of TAG_End with tags in it reads as empty") {
        // List "l": type end, 2 tags. Then int "i" 7.
        const CompoundTag loaded = readTag({0x0a, 0x00, 0x00, 0x09, 0x01, 0x00, 'l',  0x00, 0x02, 0x00, 0x00,
                                            0x00, 0x03, 0x01, 0x00, 'i',  0x07, 0x00, 0x00, 0x00, 0x00});
        CHECK(loaded.getList("l").size() == 0);
        CHECK(loaded.getInt("i") == 7);
    }
}

TEST_CASE("NBT data is whole only with all of its bytes") {
    CHECK(NbtIo::isWhole(everyTypeBytes));
    for (std::size_t size = 0; size < everyTypeBytes.size(); ++size) {
        CAPTURE(size);
        CHECK_FALSE(NbtIo::isWhole(Bytes(everyTypeBytes.begin(), everyTypeBytes.begin() + size)));
    }

    Bytes longer = everyTypeBytes;
    longer.push_back(0);
    CHECK_FALSE(NbtIo::isWhole(longer));

    // As after a power failure
    Bytes zeros = everyTypeBytes;
    std::fill(zeros.begin() + zeros.size() / 2, zeros.end(), 0);
    CHECK_FALSE(NbtIo::isWhole(zeros));
}

TEST_CASE("NBT stops at tags nested too deep") {
    // The root and 128 tags inside it
    const int deepest = 129;
    CHECK(depthOf(readTag(nested(deepest))) == deepest);
    CHECK(depthOf(readTag(nested(deepest + 1))) == deepest);
    CHECK(depthOf(readTag(nested(1000000))) == deepest);
}
