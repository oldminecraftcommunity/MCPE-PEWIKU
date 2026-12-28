#include "DeathMessage.h"

#include "../locale/I18n.h"
#include "../world/entity/DamageSource.h"
#include "../world/entity/EntityTypes.h"

namespace {

std::string getName(int entityType) {
    const struct {
        int type;
        const char* name;
    } names[] = {
        {MobTypes::Zombie, "Zombie"}, {MobTypes::Creeper, "Creeper"},     {MobTypes::Skeleton, "Skeleton"},
        {MobTypes::Spider, "Spider"}, {MobTypes::PigZombie, "PigZombie"}, {EntityTypes::IdArrow, "Arrow"},
    };
    for (const auto& [type, name] : names)
        if (type == entityType) return I18n::get(std::string("entity.") + name + ".name");
    return I18n::get("entity.generic.name");
}

const char* getKey(DamageCause cause, bool isAttacked) {
    switch (cause) {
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

std::string
describeDeath(DamageCause cause, const std::string& nick, int attackerType, const std::string& attackerNick) {
    const bool isAttacked = attackerType != 0 || !attackerNick.empty();
    const std::string attacker = attackerNick.empty() ? getName(attackerType) : attackerNick;
    return I18n::format(std::string("death.attack.") + getKey(cause, isAttacked), {nick, attacker});
}
