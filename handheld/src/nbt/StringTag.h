#ifndef COM_MOJANG_NBT__StringTag_H__
#define COM_MOJANG_NBT__StringTag_H__

//package com.mojang.nbt;

#include "Tag.h"
#include <sstream>

class StringTag: public Tag
{
	typedef Tag super;
public:
    std::string data;

    StringTag(const std::string& name)
	:	super(name)
	{
    }

    StringTag(const std::string& name, const std::string& data)
	:	super(name),
		data(data)
	{
    }

    void write(IDataOutput* dos) override /*throws IOException*/ {
        dos->writeString(data);
    }

    void load(IDataInput* dis) override /*throws IOException*/ {
		data = dis->readString(); // just a tiny bit slower, but safer
    }

    char getId() const override {
        return TAG_String;
    }

    std::string toString() const override {
        std::stringstream ss;
        ss << data;
        return ss.str();
    }

    //@Override
    Tag* copy() const override {
        return new StringTag(getName(), data);
    }

    //@Override
    bool equals(const Tag& rhs) const override {
        if (super::equals(rhs)) {
            StringTag& o = (StringTag&) rhs;
			return data == o.data;
        }
        return false;
    }
};

#endif /*COM_MOJANG_NBT__StringTag_H__*/
