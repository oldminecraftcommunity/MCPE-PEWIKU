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
        const bool isEmptyItem = e->isItemEntity() && static_cast<ItemEntity*>(e)->item.isNull();
        if (e->removed || isEmptyItem) {
            delete e;
            return nullptr;
        }
    }

    return e;
}
