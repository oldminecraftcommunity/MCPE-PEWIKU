#include "MobAttributes.h"

#include <algorithm>

#include "../../nbt/Tag.h"

Attribute::Attribute(const char* name, float base) : name(name), base(base), value(base) {}

void Attribute::setBase(float base) {
    this->base = base;
    updateValue();
}

void Attribute::setModifier(const std::string& name, float amount, Operation operation) {
    removeModifier(name);
    modifiers.push_back({name, amount, operation});
    updateValue();
}

void Attribute::removeModifier(const std::string& name) {
    modifiers.erase(
        std::remove_if(
            modifiers.begin(), modifiers.end(), [&](const Modifier& modifier) { return modifier.name == name; }
        ),
        modifiers.end()
    );
    updateValue();
}

void Attribute::updateValue() {
    float sum = base;
    float share = 1;
    float factor = 1;
    for (const Modifier& modifier : modifiers) {
        if (modifier.operation == Add)
            sum += modifier.amount;
        else if (modifier.operation == MultiplyBase)
            share += modifier.amount;
        else if (modifier.operation == MultiplyTotal)
            factor *= 1 + modifier.amount;
    }
    value = sum * share * factor;
}

CompoundTag Attribute::save() const {
    ListTag modifierTags;
    for (const Modifier& modifier : modifiers) {
        CompoundTag modifierTag;
        modifierTag.putString("Name", modifier.name);
        modifierTag.putFloat("Amount", modifier.amount);
        modifierTag.putInt("Operation", modifier.operation);
        modifierTags.add(std::move(modifierTag));
    }

    CompoundTag tag;
    tag.putString("Name", name);
    tag.putFloat("Base", base);
    tag.putFloat("Current", value);
    tag.put("Modifiers", std::move(modifierTags));
    return tag;
}

void Attribute::load(const CompoundTag& tag) {
    base = tag.getFloat("Base");
    modifiers.clear();
    const ListTag& modifierTags = tag.getList("Modifiers");
    for (int i = 0; i < modifierTags.size(); ++i) {
        const CompoundTag* modifier = modifierTags.getCompound(i);
        if (!modifier) continue;
        modifiers.push_back({modifier->getString("Name"), modifier->getFloat("Amount"), modifier->getInt("Operation")});
    }
    updateValue();
}

MobAttributes::MobAttributes()
    : movementSpeed("generic.movementSpeed", 0.25f),
      followRange("generic.followRange", 16),
      knockbackResistance("generic.knockbackResistance", 0) {}

ListTag MobAttributes::save() const {
    ListTag list;
    for (const Attribute* attribute : {&movementSpeed, &followRange, &knockbackResistance})
        list.add(attribute->save());
    return list;
}

void MobAttributes::load(const ListTag& list) {
    for (int i = 0; i < list.size(); ++i) {
        const CompoundTag* tag = list.getCompound(i);
        if (!tag) continue;
        for (Attribute* attribute : {&movementSpeed, &followRange, &knockbackResistance})
            if (attribute->getName() == tag->getString("Name")) attribute->load(*tag);
    }
}
