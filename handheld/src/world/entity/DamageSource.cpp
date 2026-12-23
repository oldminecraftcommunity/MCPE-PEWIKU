#include "DamageSource.h"

DamageSource::DamageSource(DamageCause cause, Entity* entity, Entity* attacker)
    : cause(cause), entity(entity), attacker(attacker) {}

bool DamageSource::bypassesArmor() const {
    switch (cause) {
    case DamageCause::Override:
    case DamageCause::Suffocation:
    case DamageCause::Fall:
    case DamageCause::FireTick:
    case DamageCause::Drowning:
    case DamageCause::Void: return true;
    default: return false;
    }
}
