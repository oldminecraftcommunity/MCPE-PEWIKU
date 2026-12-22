#include "HitResult.h"
#include "../entity/Entity.h"


HitResult::HitResult(int x, int y, int z, int f, const Vec3& pos)
:	type(TILE),
	x(x),
	y(y),
	z(z),
	f(f),
	pos(pos)
{
}

HitResult::HitResult(Entity* entity)
:	type(ENTITY),
	pos(entity->x, entity->y, entity->z),
	entity(entity)
{
}

float HitResult::distanceTo(Entity* entity) const {
    float xd = pos.x - entity->x;
    float yd = pos.y - entity->y;
    float zd = pos.z - entity->z;
    return xd * xd + yd * yd + zd * zd;
}
