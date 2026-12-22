#ifndef COM_MOJANG_NBT__IntTag_H__
#define COM_MOJANG_NBT__IntTag_H__

//package com.mojang.nbt;

#include "Tag.h"
#include <sstream>
/* import java.io.* */

class IntTag: public Tag {
	using super = Tag;
public:
    int data;

    IntTag(const std::string& name)
	:	super(name),
		data(0)
	{
    }

    IntTag(const std::string& name, int data)
	:	super(name),
		data(data)
	{
    }

    void write(IDataOutput* dos) override /*throws IOException*/ {
        dos->writeInt(data);
    }

    void load(IDataInput* dis) override /*throws IOException*/ {
        data = dis->readInt();
    }

    char getId() const override {
        return TAG_Int;
    }

    std::string toString() const override {
        std::stringstream ss;
        ss << data;
        return ss.str();
    }

    //@Override
    Tag* copy() const override {
        return new IntTag(getName(), data);
    }

    //@Override
    bool equals(const Tag& rhs) const override {
        if (super::equals(rhs)) {
            return data == ((IntTag&)rhs).data;
        }
        return false;
    }
};

#endif /*COM_MOJANG_NBT__IntTag_H__*/
