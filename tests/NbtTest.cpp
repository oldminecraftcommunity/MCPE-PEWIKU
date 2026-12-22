#include <doctest/doctest.h>

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <memory>
#include <string>
#include <vector>

#include <raknet/BitStream.h>

#include "nbt/NbtIo.h"
#include "util/RakDataIO.h"

namespace {

using Bytes = std::vector<unsigned char>;

// A tag frees its children only in deleteChildren().
struct DeleteTag {
    void operator()(Tag* tag) const {
        tag->deleteChildren();
        delete tag;
    }
};

template <class T>
using Owned = std::unique_ptr<T, DeleteTag>;

Bytes write(CompoundTag& tag) {
    RakNet::BitStream stream;
    RakDataOutput out(stream);
    REQUIRE(NbtIo::write(&tag, &out));
    const unsigned char* data = stream.GetData();
    return Bytes(data, data + stream.GetNumberOfBytesUsed());
}

// By value: BitStream reads from a non-const buffer.
Owned<CompoundTag> read(Bytes bytes) {
    RakNet::BitStream stream(bytes.data(), static_cast<unsigned int>(bytes.size()), false);
    RakDataInput in(stream);
    return Owned<CompoundTag>(NbtIo::read(&in));
}

std::string hex(const Bytes& bytes) {
    std::string text;
    char byte[4];
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        std::snprintf(byte, sizeof(byte), i == 0 ? "%02x" : " %02x", bytes[i]);
        text += byte;
    }
    return text;
}

ListTag* floats(std::initializer_list<float> values) {
    ListTag* list = new ListTag();
    for (float value : values)
        list->add(new FloatTag("", value));
    return list;
}

std::size_t tagCount(const CompoundTag& tag) {
    std::vector<Tag*> all;
    tag.getAllTags(all);
    return all.size();
}

CompoundTag* everyType() {
    CompoundTag* root = new CompoundTag("root");
    root->putByte("byte", -5);
    unsigned char bytes[] = {1, 2, 3};
    TagMemoryChunk chunk;
    chunk.data = bytes;
    chunk.len = 3;
    root->putByteArray("bytes", chunk);
    CompoundTag* inner = new CompoundTag();
    inner->putInt("x", -1);
    root->putCompound("compound", inner);
    root->putDouble("double", 0.1);
    root->put("empty", new ListTag());
    root->putFloat("float", 1.5f);
    root->putInt("int", 0x12345678);
    root->put("list", floats({1.0f, -2.0f}));
    root->putLong("long", 0x0102030405060708LL);
    root->putShort("short", -2);
    root->putString("string", "hi");
    return root;
}

// everyType() as MCPE writes it: little-endian numbers, a string is a 16-bit length and its bytes,
// a compound writes its tags sorted by name.
const Bytes everyTypeBytes = {
    0x0a, 0x04, 0x00, 'r', 'o', 'o', 't',                                     // compound "root"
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
    0x00,                                                                     // end of "root"
};

} // namespace

TEST_CASE("NBT writes every tag type as the expected bytes") {
    Owned<CompoundTag> root(everyType());
    CHECK(hex(write(*root)) == hex(everyTypeBytes));
}

TEST_CASE("NBT reads its bytes back into the same tags") {
    Owned<CompoundTag> root(everyType());
    const Bytes bytes = write(*root);
    Owned<CompoundTag> loaded = read(bytes);
    REQUIRE(loaded);

    CHECK(loaded->equals(*root));
    CHECK(hex(write(*loaded)) == hex(bytes));

    CHECK(loaded->getByte("byte") == static_cast<char>(-5));
    const TagMemoryChunk array = loaded->getByteArray("bytes");
    REQUIRE(array.len == 3);
    CHECK(std::memcmp(array.data, "\x01\x02\x03", 3) == 0);
    CHECK(loaded->getCompound("compound")->getInt("x") == -1);
    CHECK(loaded->getDouble("double") == 0.1);
    CHECK(loaded->getList("empty")->size() == 0);
    CHECK(loaded->getFloat("float") == 1.5f);
    CHECK(loaded->getInt("int") == 0x12345678);
    ListTag* list = loaded->getList("list");
    REQUIRE(list->size() == 2);
    CHECK(list->getFloat(0) == 1.0f);
    CHECK(list->getFloat(1) == -2.0f);
    CHECK(loaded->getLong("long") == 0x0102030405060708LL);
    CHECK(loaded->getShort("short") == -2);
    CHECK(loaded->getString("string") == "hi");
}

TEST_CASE("NBT equals compares names, types and every value") {
    Owned<CompoundTag> a(everyType());
    Owned<CompoundTag> b(everyType());
    CHECK(a->equals(*b));
    Owned<Tag> copy(a->copy());
    CHECK(copy->equals(*a));

    b->putInt("int", 0);
    CHECK_FALSE(a->equals(*b));

    Owned<ListTag> list(floats({1.0f, -2.0f}));
    Owned<ListTag> same(floats({1.0f, -2.0f}));
    Owned<ListTag> other(floats({3.0f, 4.0f}));
    Owned<ListTag> shorter(floats({1.0f}));
    CHECK(list->equals(*same));
    CHECK_FALSE(list->equals(*other));
    CHECK_FALSE(list->equals(*shorter));

    CHECK_FALSE(IntTag("a", 1).equals(IntTag("b", 1)));
}

TEST_CASE("CompoundTag::put replaces a tag with the same name") {
    Owned<CompoundTag> tag(new CompoundTag());
    tag->putInt("a", 1);
    tag->putString("a", "two");
    CHECK(tag->getString("a") == "two");
    CHECK(tagCount(*tag) == 1);
}

TEST_CASE("A missing compound or list reads as an empty tag") {
    Owned<CompoundTag> tag(new CompoundTag());
    tag->putInt("number", 1);
    CHECK(tag->getCompound("none")->isEmpty());
    CHECK(tag->getList("none")->size() == 0);
    CHECK(tag->getCompound("number")->isEmpty());
    CHECK(tagCount(*tag) == 1);
}

TEST_CASE("ByteArrayTag keeps its own copy of the bytes") {
    unsigned char bytes[] = {1, 2, 3};
    TagMemoryChunk chunk;
    chunk.data = bytes;
    chunk.len = 3;
    Owned<CompoundTag> tag(new CompoundTag());
    tag->putByteArray("a", chunk);
    bytes[0] = 9;
    CHECK(static_cast<unsigned char*>(tag->getByteArray("a").data)[0] == 1);
}

TEST_CASE("NBT strings keep zero bytes and stop at 32767 bytes") {
    const std::string withZero("a\0b", 3);
    Owned<CompoundTag> tag(new CompoundTag());
    tag->putString("long", std::string(40000, 'x'));
    tag->putInt("next", 7);
    tag->putString("zero", withZero);

    Owned<CompoundTag> loaded = read(write(*tag));
    REQUIRE(loaded);
    const std::string text = loaded->getString("long");
    CHECK(text.size() == 32767);
    CHECK(text.find_first_not_of('x') == std::string::npos);
    CHECK(loaded->getInt("next") == 7);
    CHECK(loaded->getString("zero") == withZero);
}

TEST_CASE("toString of a byte and of a new list") {
    CHECK(ByteTag("b", -5).toString() == "-5");
    CHECK(ListTag().toString() == "0 entries of type TAG_End");
}

TEST_CASE("ListTag keeps one element type and checks its indexes") {
    Owned<ListTag> list(floats({1.0f}));
    list->add(new IntTag("", 2));
    CHECK(list->size() == 1);
    CHECK((list->errorState & Tag::TAGERR_BAD_TYPE) != 0);

    CHECK_FALSE(list->get(-1));
    CHECK_FALSE(list->get(1));
    CHECK((list->errorState & Tag::TAGERR_OUT_OF_BOUNDS) != 0);
}

TEST_CASE("NbtIo reads and writes only a compound at the top") {
    const Bytes intAtTop = {0x03, 0x01, 0x00, 'x', 0x05, 0x00, 0x00, 0x00};
    CHECK_FALSE(read(intAtTop).get());

    RakNet::BitStream stream;
    RakDataOutput out(stream);
    CHECK_FALSE(NbtIo::write(nullptr, &out));
}

TEST_CASE("NBT reads cut and broken data without crashing") {
    SUBCASE("data that ends after a tag ends the compound") {
        // The root header, "byte" and "bytes".
        const Bytes cut(everyTypeBytes.begin(), everyTypeBytes.begin() + 30);
        Owned<CompoundTag> loaded = read(cut);
        REQUIRE(loaded);
        CHECK(tagCount(*loaded) == 2);
        CHECK(loaded->getByteArray("bytes").len == 3);
    }
    SUBCASE("a list of an unknown type reads as empty") {
        // Compound "c" with list "l": type 99, 2 tags.
        const Bytes bytes = {0x0a, 0x01, 0x00, 'c', 0x09, 0x01, 0x00, 'l', 99, 0x02, 0x00, 0x00, 0x00, 0x00};
        Owned<CompoundTag> loaded = read(bytes);
        REQUIRE(loaded);
        ListTag* list = loaded->getList("l");
        CHECK(list->size() == 0);
        CHECK((list->errorState & Tag::TAGERR_BAD_TYPE) != 0);
    }
    SUBCASE("a byte array of negative length reads as empty") {
        // Compound "c" with byte array "b" of length -1.
        const Bytes bytes = {0x0a, 0x01, 0x00, 'c', 0x07, 0x01, 0x00, 'b', 0xff, 0xff, 0xff, 0xff, 0x00};
        Owned<CompoundTag> loaded = read(bytes);
        REQUIRE(loaded);
        CHECK(loaded->getByteArray("b").len == 0);
        CHECK((loaded->get("b")->errorState & Tag::TAGERR_BAD_SIZE) != 0);
    }
    SUBCASE("a byte array longer than the data keeps the bytes there are") {
        // Compound "c" with byte array "b" of length 0x7fffffff, then 2 bytes.
        const Bytes bytes = {0x0a, 0x01, 0x00, 'c', 0x07, 0x01, 0x00, 'b', 0xff, 0xff, 0xff, 0x7f, 0x05, 0x06};
        Owned<CompoundTag> loaded = read(bytes);
        REQUIRE(loaded);
        const TagMemoryChunk array = loaded->getByteArray("b");
        REQUIRE(array.len == 2);
        CHECK(std::memcmp(array.data, "\x05\x06", 2) == 0);
        CHECK((loaded->get("b")->errorState & Tag::TAGERR_BAD_SIZE) != 0);
    }
    SUBCASE("a list longer than the data keeps the tags there are") {
        // Compound "c" with list "l": type int, 1000 tags. Then 2 ints and 3 bytes, too few for an int.
        const Bytes bytes = {0x0a, 0x01, 0x00, 'c', 0x09, 0x01, 0x00, 'l', 0x03, 0xe8, 0x03, 0x00, 0x00,
                             0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
        Owned<CompoundTag> loaded = read(bytes);
        REQUIRE(loaded);
        ListTag* list = loaded->getList("l");
        REQUIRE(list->size() == 2);
        CHECK(static_cast<IntTag*>(list->get(1))->data == 2);
        CHECK((list->errorState & Tag::TAGERR_BAD_SIZE) != 0);
    }
    SUBCASE("a list of TAG_End with tags in it reads as empty") {
        // Compound "c" with list "l": type end, 2 tags. Then int "i" 7.
        const Bytes bytes = {0x0a, 0x01, 0x00, 'c', 0x09, 0x01, 0x00, 'l', 0x00, 0x02, 0x00, 0x00, 0x00,
                             0x03, 0x01, 0x00, 'i', 0x07, 0x00, 0x00, 0x00, 0x00};
        Owned<CompoundTag> loaded = read(bytes);
        REQUIRE(loaded);
        ListTag* list = loaded->getList("l");
        CHECK(list->size() == 0);
        CHECK((list->errorState & Tag::TAGERR_BAD_SIZE) != 0);
        CHECK(loaded->getInt("i") == 7);
    }
}
