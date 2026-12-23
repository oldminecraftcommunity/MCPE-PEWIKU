#include "EntityFactory.h"
#include "MobFactory.h"
#include "../../nbt/Tag.h"

#include "item/PrimedTnt.h"
#include "projectile/Arrow.h"
#include "projectile/ThrownEgg.h"
#include "projectile/Snowball.h"
#include "Painting.h"
#include "item/FallingTile.h"

Entity* EntityFactory::CreateEntity(int typeId, Level* level) {
    switch (typeId) {
    case EntityTypes::IdItemEntity: return new ItemEntity(level);
    case EntityTypes::IdFallingTile: return new FallingTile(level);
    case EntityTypes::IdPrimedTnt: return new PrimedTnt(level);
    case EntityTypes::IdArrow: return new Arrow(level);
    case EntityTypes::IdThrownEgg: return new ThrownEgg(level);
    case EntityTypes::IdSnowball: return new Snowball(level);
    case EntityTypes::IdPainting: return new Painting(level);
    }
    return nullptr;
}

Entity* EntityFactory::loadEntity(const CompoundTag& tag, Level* level) {
    if (!tag.contains("id")) return nullptr;
    int id = tag.getInt("id");

    Entity* e = nullptr;

    if (id < 0) {
        LOGE("Negative ItemId: {} at MobFactory::loadEntity\n", id);
    } else if (id < 64) {
        e = MobFactory::CreateMob(id, level);
    } else {
        e = CreateEntity(id, level);
    }

    if (e) {
        e->load(tag);
        if (e->removed) {
            delete e;
            return nullptr;
        }

        // Add "fixes" here :p
        if (e->isItemEntity()) {
            const ItemInstance& item = ((ItemEntity*)e)->item;
            // Remove items out of range, and now invalid
            if (item.isNull() || item.id < 0 || item.id >= Item::MAX_ITEMS || !Item::items[item.id]) {
                delete e;
                e = nullptr;
            }
        }
    }

    return e;
}
