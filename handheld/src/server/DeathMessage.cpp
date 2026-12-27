#include "DeathMessage.h"

#include "../locale/I18n.h"
#include "../world/entity/DamageSource.h"
#include "../world/entity/EntityTypes.h"
#include "../world/entity/player/Player.h"

namespace {

std::string getName(Entity& entity) {
    if (entity.isPlayer()) return static_cast<Player&>(entity).name;

    const struct {
        int type;
        const char* name;
    } names[] = {
        {MobTypes::Zombie, "Zombie"}, {MobTypes::Creeper, "Creeper"},     {MobTypes::Skeleton, "Skeleton"},
        {MobTypes::Spider, "Spider"}, {MobTypes::PigZombie, "PigZombie"}, {EntityTypes::IdArrow, "Arrow"},
    };
    for (const auto& [type, name] : names)
        if (type == entity.getEntityTypeId()) return I18n::get(std::string("entity.") + name + ".name");
    return I18n::get("entity.generic.name");
}

const char* getKey(const DamageSource& source, bool isAttacked) {
    switch (source.getCause()) {
    case DamageCause::Contact: return "cactus";
    case DamageCause::Suffocation: return "inWall";
    case DamageCause::Fall: return "fall";
    case DamageCause::Fire: return "inFire";
    case DamageCause::FireTick: return "onFire";
    case DamageCause::Lava: return "lava";
    case DamageCause::Drowning: return "drown";
    case DamageCause::Void: return "outOfWorld";
    case DamageCause::BlockExplosion:
    case DamageCause::EntityExplosion: return isAttacked ? "explosion.player" : "explosion";
    case DamageCause::EntityAttack: return isAttacked ? "mob" : "generic";
    case DamageCause::Projectile: return isAttacked ? "arrow" : "generic";
    case DamageCause::Override: break;
    }
    return "generic";
}

} // namespace

std::string describeDeath(Player& player, const DamageSource& source) {
    Entity* attacker = source.getAttacker();
    if (attacker == &player) attacker = nullptr;
    return I18n::format(
        std::string("death.attack.") + getKey(source, attacker != nullptr),
        {player.name, attacker ? getName(*attacker) : ""}
    );
}
