#include "SavedTarget.h"

#include "../Mob.h"
#include "../player/Player.h"
#include "../../level/Level.h"
#include "../../../nbt/CompoundTag.h"
#include "../../../nbt/ListTag.h"

// The target may have moved for a tick
static const float SearchRange = 1;

SavedTarget::SavedTarget()
:	mobType(0)
{
}

SavedTarget::SavedTarget(Mob& target)
:	mobType(target.getEntityTypeId()),
	place(target.x, target.y, target.z)
{
	if (target.isPlayer()) playerName = ((Player&) target).name;
}

void SavedTarget::save(CompoundTag* tag) const
{
	if (isEmpty()) return;
	CompoundTag* targetTag = new CompoundTag();
	if (isPlayer()) {
		targetTag->putString("Player", playerName);
	} else {
		targetTag->putInt("id", mobType);
		targetTag->put("Pos", ListTagFloatAdder (place.x) (place.y) (place.z).tag);
	}
	tag->put("Target", targetTag);
}

void SavedTarget::load(CompoundTag* tag)
{
	if (!tag->contains("Target", Tag::TAG_Compound)) return;
	const CompoundTag* targetTag = tag->getCompound("Target");
	playerName = targetTag->getString("Player");
	mobType = targetTag->getInt("id");
	ListTag* pos = targetTag->getList("Pos");
	place = Vec3(pos->getFloat(0), pos->getFloat(1), pos->getFloat(2));
}

bool SavedTarget::isEmpty() const
{
	return !isPlayer() && mobType == 0;
}

bool SavedTarget::isPlayer() const
{
	return !playerName.empty();
}

Mob* SavedTarget::find(Mob* mob) const
{
	if (isPlayer()) {
		for (Player* player : mob->level->players)
			if (player->name == playerName) return player;
		return nullptr;
	}

	EntityList others;
	const AABB box(place.x, place.y, place.z, place.x, place.y, place.z);
	mob->level->getEntitiesOfType(mobType, box.grow(SearchRange, SearchRange, SearchRange), others);
	for (Entity* other : others)
		if (other != mob && other->isMob()) return (Mob*) other;
	return nullptr;
}
