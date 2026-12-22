#include "MobPack.h"

#include "../../../nbt/CompoundTag.h"
#include "../../../nbt/ListTag.h"
#include "../../../util/Random.h"

MobPack::MobPack()
:	heldSlot(NoSlot)
{
}

ItemInstance* MobPack::getHeld()
{
	return heldSlot == NoSlot || slots[heldSlot].item.isNull() ? nullptr : &slots[heldSlot].item;
}

void MobPack::replaceHeld(const ItemInstance& item, bool isLoot)
{
	if (heldSlot == NoSlot) heldSlot = 0;
	slots[heldSlot].item = item;
	slots[heldSlot].isLoot = isLoot;
}

bool MobPack::add(const ItemInstance& item, bool isLoot)
{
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

ItemInstance* MobPack::find(int itemId)
{
	ItemInstance* best = nullptr;
	for (Slot& slot : slots) {
		if (slot.item.isNull() || slot.item.id != itemId) continue;
		if (best == nullptr || slot.item.getDamageValue() < best->getDamageValue()) best = &slot.item;
	}
	return best;
}

int MobPack::getRandomSlot(Random& random) const
{
	int chosen = NoSlot;
	int count = 0;
	for (int i = 0; i < Size; i++)
		if (!slots[i].item.isNull() && random.nextInt(++count) == 0) chosen = i;
	return chosen;
}

void MobPack::save(CompoundTag* tag)
{
	ListTag* list = new ListTag();
	for (Slot& slot : slots) {
		CompoundTag* itemTag = slot.item.save(new CompoundTag());
		itemTag->putBoolean("IsLoot", slot.isLoot);
		list->add(itemTag);
	}
	tag->put("Pack", list);
	tag->putByte("HeldSlot", (char) heldSlot);
}

void MobPack::load(CompoundTag* tag)
{
	if (!tag->contains("Pack", Tag::TAG_List)) return;
	ListTag* list = tag->getList("Pack");
	for (int i = 0; i < Size && i < list->size(); i++) {
		Tag* itemTag = list->get(i);
		if (itemTag->getId() != Tag::TAG_Compound) continue;
		slots[i].item.load((CompoundTag*) itemTag);
		slots[i].isLoot = ((CompoundTag*) itemTag)->getBoolean("IsLoot");
	}
	const int held = tag->getByte("HeldSlot");
	heldSlot = held >= 0 && held < Size ? held : NoSlot;
}
