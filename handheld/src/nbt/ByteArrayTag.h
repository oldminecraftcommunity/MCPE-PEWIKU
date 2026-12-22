#ifndef COM_MOJANG_NBT__ByteArrayTag_H__
#define COM_MOJANG_NBT__ByteArrayTag_H__

//package com.mojang.nbt;

/* import java.io.* */

#include "Tag.h"
#include <string>

typedef struct TagMemoryChunk {
	TagMemoryChunk()
	:	data(nullptr),
		len(0)
	{}
	void* data;
	int len;
} TagMemoryChunk;

class ByteArrayTag: public Tag
{
	typedef Tag super;
public:
    // The tag owns these bytes.
    TagMemoryChunk data;

    ByteArrayTag(const std::string& name)
    :   super(name)
	{
    }

    // Copies the bytes.
    ByteArrayTag(const std::string& name, TagMemoryChunk bytes)
    :   super(name)
	{
		assign(bytes.data, bytes.len);
    }

	~ByteArrayTag() override {
		delete[] static_cast<char*>(data.data);
	}

	ByteArrayTag(const ByteArrayTag&) = delete;
	ByteArrayTag& operator=(const ByteArrayTag&) = delete;

    char getId() const override {
        return TAG_Byte_Array;
    }

    std::string toString() const override {
        std::stringstream ss;
        ss << "[" << data.len << " bytes]";
        return ss.str();
    }

    //@Override
    bool equals(const Tag& rhs) const override {
        if (super::equals(rhs)) {
			ByteArrayTag& o = (ByteArrayTag&) rhs;
			if (data.len != o.data.len)
				return false;

			return data.len == 0 || memcmp(data.data, o.data.data, data.len) == 0;
        }
        return false;
    }

    //@Override
    Tag* copy() const override {
        return new ByteArrayTag(getName(), data);
    }

    void write(IDataOutput* dos) override /*throws IOException*/ {
        dos->writeInt(data.len);
        dos->writeBytes(data.data, data.len);
    }

    void load(IDataInput* dis) override /*throws IOException*/ {
        int length = dis->readInt();
        const int left = dis->bytesLeft();
        if (length < 0 || length > left) {
            errorState |= TAGERR_BAD_SIZE;
            length = length < 0 ? 0 : left;
        }
        assign(nullptr, length);
        dis->readBytes(data.data, length);
    }

private:
	void assign(const void* bytes, int len) {
		delete[] static_cast<char*>(data.data);
		data.data = new char[len];
		data.len = len;
		if (bytes && len > 0)
			memcpy(data.data, bytes, len);
	}
};

#endif /*COM_MOJANG_NBT__ByteArrayTag_H__*/
