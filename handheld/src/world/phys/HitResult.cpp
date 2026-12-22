#include "HitResult.h"
#include "../entity/Entity.h"


HitResult::HitResult()
:	type(NO_HIT),
	entity(NULL),
	indirectHit(false)
{}

HitResult::HitResult(int x, int y, int z, int f, const Vec3& pos)
:	type(TILE),
	x(x),
	y(y),
	z(z),
	f(f),
	pos(pos),
	entity(NULL),
	indirectHit(false)
{
}

HitResult::HitResult(Entity* entity)
:	type(ENTITY),
	pos(entity->x, entity->y, entity->z),
	entity(entity),
	indirectHit(false)
{
}

HitResult::HitResult(const HitResult& hr)
	:	type(hr.type),
	x(hr.x),
	y(hr.y),
	z(hr.z),
	f(hr.f),
	pos(hr.pos),
	entity(hr.entity),
	indirectHit(hr.indirectHit)
{
}


float HitResult::distanceTo(Entity* entity) const {
    float xd = pos.x - entity->x;
    float yd = pos.y - entity->y;
    float zd = pos.z - entity->z;
    return xd * xd + yd * yd + zd * zd;
}
