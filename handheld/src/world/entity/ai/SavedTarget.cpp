#include "SavedTarget.h"

#include "../Mob.h"
#include "../player/Player.h"
#include "../../level/Level.h"
#include "../../../nbt/Tag.h"

// The target may have moved for a tick
constexpr float SearchRange = 1;

SavedTarget::SavedTarget() : mobType(0) {}

SavedTarget::SavedTarget(Mob& target) : mobType(target.getEntityTypeId()), place(target.x, target.y, target.z) {
    if (target.isPlayer()) playerName = ((Player&)target).name;
}

void SavedTarget::save(CompoundTag& tag) const {
    if (isEmpty()) return;
    CompoundTag targetTag;
    if (isPlayer()) {
        targetTag.putString("Player", playerName);
    } else {
        targetTag.putInt("id", mobType);
        targetTag.put("Pos", ListTag::floats({place.x, place.y, place.z}));
    }
    tag.put("Target", std::move(targetTag));
}

void SavedTarget::load(const CompoundTag& tag) {
    if (!tag.contains("Target", TagType::Compound)) return;
    const CompoundTag& targetTag = tag.getCompound("Target");
    playerName = targetTag.getString("Player");
    mobType = targetTag.getInt("id");
    const ListTag& pos = targetTag.getList("Pos");
    place = Vec3(pos.getFloat(0), pos.getFloat(1), pos.getFloat(2));
}

bool SavedTarget::isEmpty() const {
    return !isPlayer() && mobType == 0;
}

bool SavedTarget::isPlayer() const {
    return !playerName.empty();
}

Mob* SavedTarget::find(Mob* mob) const {
    if (isPlayer()) {
        for (Player* player : mob->level->players)
            if (player->name == playerName) return player;
        return nullptr;
    }

    EntityList others;
    const AABB box(place.x, place.y, place.z, place.x, place.y, place.z);
    mob->level->getEntitiesOfType(mobType, box.grow(SearchRange, SearchRange, SearchRange), others);
    for (Entity* other : others)
        if (other != mob && other->isMob()) return (Mob*)other;
    return nullptr;
}
