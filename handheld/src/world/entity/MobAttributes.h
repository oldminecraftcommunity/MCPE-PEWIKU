#ifndef NET_MINECRAFT_WORLD_ENTITY__MobAttributes_H__
#define NET_MINECRAFT_WORLD_ENTITY__MobAttributes_H__

#include <string>
#include <vector>

class CompoundTag;
class ListTag;

// A number that describes a mob, such as its speed, and the named changes to it
class Attribute
{
public:
    // In the order they are applied; the numbers are those of the save format
    enum Operation { Add = 0, MultiplyBase = 1, MultiplyTotal = 2 };

    Attribute(const char* name, float base);

    const std::string& getName() const { return name; }
    float getValue() const { return value; }
    void setBase(float base);

    // In place of one with the same name
    void setModifier(const std::string& name, float amount, Operation operation);
    void removeModifier(const std::string& name);

    CompoundTag save() const;
    void load(const CompoundTag& tag);

private:
    struct Modifier {
        std::string name;
        float amount;
        int operation;
    };

    void updateValue();

    std::string name;
    float base;
    float value;
    std::vector<Modifier> modifiers;
};

// The attributes of a mob, with the names of 0.12
class MobAttributes
{
public:
    MobAttributes();

    ListTag save() const;
    void load(const ListTag& list);

    Attribute movementSpeed;
    Attribute followRange;
    // The chance to shrug off a knockback
    Attribute knockbackResistance;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY__MobAttributes_H__*/
