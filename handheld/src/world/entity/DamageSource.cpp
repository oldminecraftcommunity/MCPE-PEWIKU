#include "DamageSource.h"

DamageSource::DamageSource(DamageCause cause, Entity* entity)
:	cause(cause),
	entity(entity)
{
}

bool DamageSource::bypassesArmor() const {
	switch (cause) {
		case DamageCause::Override:
		case DamageCause::Suffocation:
		case DamageCause::Fall:
		case DamageCause::FireTick:
		case DamageCause::Drowning:
		case DamageCause::Void:
			return true;
		default:
			return false;
	}
}
