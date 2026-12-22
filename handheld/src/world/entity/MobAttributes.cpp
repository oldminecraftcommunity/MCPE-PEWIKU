#include "MobAttributes.h"

#include <algorithm>

#include "../../nbt/CompoundTag.h"
#include "../../nbt/ListTag.h"

Attribute::Attribute(const char* name, float base)
:	name(name),
	base(base),
	value(base)
{
}

void Attribute::setBase(float base)
{
	this->base = base;
	updateValue();
}

void Attribute::setModifier(const std::string& name, float amount, Operation operation)
{
	removeModifier(name);
	modifiers.push_back({ name, amount, operation });
	updateValue();
}

void Attribute::removeModifier(const std::string& name)
{
	modifiers.erase(std::remove_if(modifiers.begin(), modifiers.end(),
		[&](const Modifier& modifier) { return modifier.name == name; }), modifiers.end());
	updateValue();
}

void Attribute::updateValue()
{
	float sum = base;
	float share = 1;
	float factor = 1;
	for (const Modifier& modifier : modifiers) {
		if (modifier.operation == Add) sum += modifier.amount;
		else if (modifier.operation == MultiplyBase) share += modifier.amount;
		else if (modifier.operation == MultiplyTotal) factor *= 1 + modifier.amount;
	}
	value = sum * share * factor;
}

CompoundTag* Attribute::save() const
{
	ListTag* modifierTags = new ListTag();
	for (const Modifier& modifier : modifiers) {
		CompoundTag* modifierTag = new CompoundTag();
		modifierTag->putString("Name", modifier.name);
		modifierTag->putFloat("Amount", modifier.amount);
		modifierTag->putInt("Operation", modifier.operation);
		modifierTags->add(modifierTag);
	}

	CompoundTag* tag = new CompoundTag();
	tag->putString("Name", name);
	tag->putFloat("Base", base);
	tag->putFloat("Current", value);
	tag->put("Modifiers", modifierTags);
	return tag;
}

void Attribute::load(const CompoundTag& tag)
{
	base = tag.getFloat("Base");
	modifiers.clear();
	const ListTag* modifierTags = tag.getList("Modifiers");
	for (int i = 0; i < modifierTags->size(); ++i) {
		const Tag* modifierTag = modifierTags->get(i);
		if (modifierTag->getId() != Tag::TAG_Compound) continue;
		const CompoundTag& modifier = *(const CompoundTag*) modifierTag;
		modifiers.push_back({ modifier.getString("Name"), modifier.getFloat("Amount"), modifier.getInt("Operation") });
	}
	updateValue();
}

MobAttributes::MobAttributes()
:	movementSpeed("generic.movementSpeed", 0.25f),
	followRange("generic.followRange", 16),
	knockbackResistance("generic.knockbackResistance", 0)
{
}

ListTag* MobAttributes::save() const
{
	ListTag* list = new ListTag();
	for (const Attribute* attribute : { &movementSpeed, &followRange, &knockbackResistance }) list->add(attribute->save());
	return list;
}

void MobAttributes::load(const ListTag& list)
{
	for (int i = 0; i < list.size(); ++i) {
		if (list.get(i)->getId() != Tag::TAG_Compound) continue;
		const CompoundTag& tag = *(const CompoundTag*) list.get(i);
		for (Attribute* attribute : { &movementSpeed, &followRange, &knockbackResistance })
			if (attribute->getName() == tag.getString("Name")) attribute->load(tag);
	}
}
