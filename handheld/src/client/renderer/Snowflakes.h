#pragma once

#include "../../world/phys/Vec3.h"

struct CameraMatrix;
class ColdMap;
class Level;

// A few slow flakes around the camera, over the open ground of the cold land
namespace Snowflakes {

// The world is drawn around the camera, view turns it. time: in ticks
void draw(Level& level, ColdMap& coldMap, const Vec3& camera, const CameraMatrix& view, float time, const Vec3& color);

} // namespace Snowflakes
