#include "ArmorItem.h"

//
// ArmorMaterial
//
ArmorItem::ArmorMaterial::ArmorMaterial(int tier, int durabilityMultiplier, int p0, int p1, int p2, int p3)
    : tier(tier), durabilityMultiplier(durabilityMultiplier) {
    slotProtections[0] = p0;
    slotProtections[1] = p1;
    slotProtections[2] = p2;
    slotProtections[3] = p3;
    //this->enchantmentValue = enchantmentValue;
}

int ArmorItem::ArmorMaterial::getHealthForSlot(int slot) const {
    return healthPerSlot[slot] * durabilityMultiplier;
}

int ArmorItem::ArmorMaterial::getDefenseForSlot(int slot) const {
    return slotProtections[slot];
}

//
// ArmorItem
//
const int ArmorItem::healthPerSlot[4] = {11, 16, 15, 13};

Item* ArmorItem::getArmorForSlot(int slot, int tier) {
    if (slot < SLOT_HEAD || slot > SLOT_FEET || tier < 0 || tier >= NumTiers) return nullptr;
    Item* const tiers[NumTiers][4] = {
        {Item::helmet_cloth, Item::chestplate_cloth, Item::leggings_cloth, Item::boots_cloth},
        {Item::helmet_gold, Item::chestplate_gold, Item::leggings_gold, Item::boots_gold},
        {Item::helmet_chain, Item::chestplate_chain, Item::leggings_chain, Item::boots_chain},
        {Item::helmet_iron, Item::chestplate_iron, Item::leggings_iron, Item::boots_iron},
        {Item::helmet_diamond, Item::chestplate_diamond, Item::leggings_diamond, Item::boots_diamond},
    };
    return tiers[tier][slot];
}

ArmorItem::ArmorItem(int id, const ArmorMaterial& armorType, int icon, int slot)
    : super(id), slot(slot), defense(armorType.getDefenseForSlot(slot)), modelIndex(icon), armorType(armorType) {
    setMaxDamage(armorType.getHealthForSlot(slot));
    maxStackSize = 1;
}

bool ArmorItem::isArmor() const {
    return true;
}

//
// Singleton ArmorMaterials
//

// The tier, the durability, the protection of the four slots, the enchantment value
const ArmorItem::ArmorMaterial ArmorItem::CLOTH(0, 5, 1, 3, 2, 1);    //, 15);
const ArmorItem::ArmorMaterial ArmorItem::CHAIN(2, 15, 2, 5, 4, 1);   //, 12);
const ArmorItem::ArmorMaterial ArmorItem::IRON(3, 15, 2, 6, 5, 2);    //, 9);
const ArmorItem::ArmorMaterial ArmorItem::GOLD(1, 7, 2, 5, 3, 1);     //, 25);
const ArmorItem::ArmorMaterial ArmorItem::DIAMOND(4, 33, 3, 8, 6, 3); //, 10);
