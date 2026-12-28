#pragma once

#include "LightTexture.h"
#include "../../world/phys/Vec3.h"

// The colour of the light at a place, with what is only drawn: HeldLight and CloudShades
LightTexture::Color getPlaceLight(const CellLight& light, const Vec3& place);
