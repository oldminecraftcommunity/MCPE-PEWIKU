#ifndef COM_MOJANG_NBT__CompoundTag_H__
#define COM_MOJANG_NBT__CompoundTag_H__

//package com.mojang.nbt;

#include "Tag.h"
#include <map>
#include <vector>
#include <iterator>
#include <algorithm>
#include "../util/CollectionUtils.h"

#include "ByteTag.h"
#include "ShortTag.h"
#include "IntTag.h"
#include "LongTag.h"
#include "FloatTag.h"
#include "DoubleTag.h"
#include "ListTag.h"
#include "StringTag.h"
#include "ByteArrayTag.h"

class CompoundTag: public Tag
{
	using super = Tag;
	using TagMap = std::map<std::string, Tag*>;
public:
    CompoundTag()
	:	super("")
	{
    }

    CompoundTag(const std::string& name)
    :   super(name)
	{
    }

	~CompoundTag() override {
		for (size_t i = 0; i < emptyTags.size(); ++i) {
			emptyTags[i]->deleteChildren();
			delete emptyTags[i];
		}
	}

	CompoundTag(const CompoundTag&) = delete;
	CompoundTag& operator=(const CompoundTag&) = delete;

    void write(IDataOutput* dos) override /*throws IOException*/ {
		for (TagMap::iterator it = tags.begin(); it != tags.end(); ++it) {
            Tag::writeNamedTag(it->second, dos);
        }
        dos->writeByte(Tag::TAG_End);
    }

    void load(IDataInput* dis) override /*throws IOException*/ {
        deleteChildren();
        Tag* tag = nullptr;

        while ((tag = Tag::readNamedTag(dis)) && tag->getId() != Tag::TAG_End) {
			set(tag->getName(), tag);
        }
		// <tag> is now of type TAG_End (that's new'ed). Delete it.
		delete tag;
    }

    void getAllTags(std::vector<Tag*>& tags_) const {
		//std::transform(tags.begin(), tags.end(), std::back_inserter(tags_), PairValueFunctor());
		for (TagMap::const_iterator it = tags.begin(); it != tags.end(); ++it) {
			tags_.push_back(it->second);
		}
    }

    char getId() const override {
        return TAG_Compound;
    }

    void put(const std::string& name, Tag* tag) {
        set(name, tag->setName(name));
    }

    void putByte(const std::string& name, char value) {
        set(name, new ByteTag(name, value));
    }

    void putShort(const std::string& name, short value) {
        set(name, new ShortTag(name, value));
    }

    void putInt(const std::string& name, int value) {
        set(name, new IntTag(name, value));
    }

    void putLong(const std::string& name, long long value) {
        set(name, new LongTag(name, value));
    }

    void putFloat(const std::string& name, float value) {
        set(name, new FloatTag(name, value));
    }

    void putDouble(const std::string& name, double value) {
        set(name, new DoubleTag(name, value));
    }

    void putString(const std::string& name, const std::string& value) {
        set(name, new StringTag(name, value));
    }

    // The tag copies the bytes.
    void putByteArray(const std::string& name, TagMemoryChunk mem) {
        set(name, new ByteArrayTag(name, mem));
    }

    void putCompound(const std::string& name, CompoundTag* value) {
        set(name, value->setName(name));
    }

    void putBoolean(const std::string& string, bool val) {
        putByte(string, val ? (char) 1 : 0);
    }

    Tag* get(const std::string& name) const {
		TagMap::const_iterator it = tags.find(name);
		if (it == tags.end())
			return nullptr;
		return it->second;
    }

    __inline bool contains(const std::string& name) const {
		return tags.find(name) != tags.end();
	}
	bool contains(const std::string& name, int type) const {
		Tag* tag = get(name);
		return tag && tag->getId() == type;
	}

    char getByte(const std::string& name) const {
        if (!contains(name, TAG_Byte)) return (char) 0;
        return ((ByteTag*) get(name))->data;
    }

    short getShort(const std::string& name) const {
        if (!contains(name, TAG_Short)) return (short) 0;
        return ((ShortTag*) get(name))->data;
    }

    int getInt(const std::string& name) const {
        if (!contains(name, TAG_Int)) return (int) 0;
        return ((IntTag*) get(name))->data;
    }

    long long getLong(const std::string& name) const {
        if (!contains(name, TAG_Long)) return (long long) 0;
        return ((LongTag*) get(name))->data;
    }

    float getFloat(const std::string& name) const {
        if (!contains(name, TAG_Float)) return (float) 0;
        return ((FloatTag*) get(name))->data;
    }

    double getDouble(const std::string& name) const {
        if (!contains(name, TAG_Double)) return (double) 0;
        return ((DoubleTag*) get(name))->data;
    }

    std::string getString(const std::string& name) const {
        if (!contains(name, TAG_String)) return "";
        return ((StringTag*) get(name))->data;
    }

    TagMemoryChunk getByteArray(const std::string& name) const {
        if (!contains(name, TAG_Byte_Array)) return TagMemoryChunk();
        return ((ByteArrayTag*) get(name))->data;
    }

    CompoundTag* getCompound(const std::string& name) const {
        if (!contains(name, TAG_Compound)) return addEmptyTag(new CompoundTag(name));
        return (CompoundTag*) get(name);
    }

    ListTag* getList(const std::string& name) const {
        if (!contains(name, TAG_List)) return addEmptyTag(new ListTag(name));
        return (ListTag*) get(name);
    }

    bool getBoolean(const std::string& string) const {
        return getByte(string) != 0;
    }

    std::string toString() const override {
        std::stringstream ss;
        ss << tags.size() << " entries";
        return ss.str();
    }

    void print(const std::string& prefix_, PrintStream& out) const override {
        super::print(prefix_, out);
		std::string prefix = prefix_;
		out.print(prefix); out.println("{");
        prefix += "   ";
		for (TagMap::const_iterator it = tags.begin(); it != tags.end(); ++it) {
			(it->second)->print(prefix, out);
		}
        out.print(prefix_);
		out.println("}");
    }

    bool isEmpty() const {
		return tags.empty();
    }

    Tag* copy() const override {
        CompoundTag* tag = new CompoundTag(getName());
        for (TagMap::const_iterator it = tags.begin(); it != tags.end(); ++it) {
			//tag->put(it->first, get(it->first)->copy());
			tag->put(it->first, it->second->copy());
        }
        return tag;
    }

    //@Override
    bool equals(const Tag& obj) const override {
        if (super::equals(obj)) {
            CompoundTag& o = (CompoundTag&) obj;

			if (tags.size() != o.tags.size())
				return false;

			for (TagMap::const_iterator it = tags.begin(), jt = o.tags.begin(); it != tags.end(); ++it, ++jt) {
				if (it->first != jt->first) return false;
				if (!it->second->equals(*jt->second)) return false;
			}

			return true;
        }
        return false;
    }

	void deleteChildren() override {
		TagMap::iterator it = tags.begin();
		for (; it != tags.end(); ++it) {
			if (!it->second)
				continue;
			it->second->deleteChildren();
			delete it->second;
		}
		tags.clear();
	}
private:
	// Replaces a tag with the same name, as Java's put does.
	void set(const std::string& name, Tag* tag) {
		Tag*& slot = tags[name];
		if (slot && slot != tag) {
			slot->deleteChildren();
			delete slot;
		}
		slot = tag;
	}

	// Stand-ins for a missing compound or list; this tag deletes them.
	template <class T>
	T* addEmptyTag(T* tag) const {
		emptyTags.push_back(tag);
		return tag;
	}

     TagMap tags;
	mutable std::vector<Tag*> emptyTags;
};

#endif /*COM_MOJANG_NBT__CompoundTag_H__*/
