#ifndef COM_MOJANG_NBT__FloatTag_H__
#define COM_MOJANG_NBT__FloatTag_H__

//package com.mojang.nbt;

/* import java.io.* */

#include "Tag.h"
#include <sstream>

class FloatTag: public Tag {
	typedef Tag super;
public:
    float data;

    FloatTag(const std::string& name)
	:	super(name),
		data(0)
	{
    }

    FloatTag(const std::string& name, float data)
	:	super(name),
		data(data)
	{
    }

    void write(IDataOutput* dos) override /*throws IOException*/ {
        dos->writeFloat(data);
    }

    void load(IDataInput* dis) override /*throws IOException*/ {
        data = dis->readFloat();
    }

    char getId() const override {
        return TAG_Float;
    }

    std::string toString() const override {
        std::stringstream ss;
        ss << data;
        return ss.str();
    }

    //@Override
    Tag* copy() const override {
        return new FloatTag(getName(), data);
    }

    //@Override
    bool equals(const Tag& rhs) const override {
        if (super::equals(rhs)) {
            return data == ((FloatTag&)rhs).data;
        }
        return false;
    }
};

#endif /*COM_MOJANG_NBT__FloatTag_H__*/
