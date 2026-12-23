#include "MobPack.h"

#include "../../../nbt/Tag.h"
#include "../../../util/Random.h"

MobPack::MobPack() : heldSlot(NoSlot) {}

ItemInstance* MobPack::getHeld() {
    return heldSlot == NoSlot || slots[heldSlot].item.isNull() ? nullptr : &slots[heldSlot].item;
}

void MobPack::replaceHeld(const ItemInstance& item, bool isLoot) {
    if (heldSlot == NoSlot) heldSlot = 0;
    slots[heldSlot].item = item;
    slots[heldSlot].isLoot = isLoot;
}

bool MobPack::add(const ItemInstance& item, bool isLoot) {
    for (Slot& slot : slots) {
        if (slot.item.isNull() || slot.isLoot != isLoot || !ItemInstance::isStackable(&slot.item, &item)) continue;
        if (slot.item.count + item.count > slot.item.getMaxStackSize()) continue;
        slot.item.count += item.count;
        return true;
    }
    for (Slot& slot : slots) {
        if (!slot.item.isNull()) continue;
        slot.item = item;
        slot.isLoot = isLoot;
        return true;
    }
    return false;
}

ItemInstance* MobPack::find(int itemId) {
    ItemInstance* best = nullptr;
    for (Slot& slot : slots) {
        if (slot.item.isNull() || slot.item.id != itemId) continue;
        if (best == nullptr || slot.item.getDamageValue() < best->getDamageValue()) best = &slot.item;
    }
    return best;
}

int MobPack::getRandomSlot(Random& random) const {
    int chosen = NoSlot;
    int count = 0;
    for (int i = 0; i < Size; i++)
        if (!slots[i].item.isNull() && random.nextInt(++count) == 0) chosen = i;
    return chosen;
}

void MobPack::save(CompoundTag& tag) const {
    ListTag list;
    for (const Slot& slot : slots) {
        CompoundTag itemTag = slot.item.save();
        itemTag.putBoolean("IsLoot", slot.isLoot);
        list.add(std::move(itemTag));
    }
    tag.put("Pack", std::move(list));
    tag.putByte("HeldSlot", (char)heldSlot);
}

void MobPack::load(const CompoundTag& tag) {
    if (!tag.contains("Pack", TagType::List)) return;
    const ListTag& list = tag.getList("Pack");
    for (int i = 0; i < Size && i < list.size(); i++) {
        const CompoundTag* itemTag = list.getCompound(i);
        if (!itemTag) continue;
        slots[i].item.load(*itemTag);
        slots[i].isLoot = itemTag->getBoolean("IsLoot");
    }
    const int held = tag.getByte("HeldSlot");
    heldSlot = held >= 0 && held < Size ? held : NoSlot;
}
