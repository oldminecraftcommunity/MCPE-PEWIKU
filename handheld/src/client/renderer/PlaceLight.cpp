#include "PlaceLight.h"

#include "HeldLight.h"
#include "sky/CloudShades.h"

LightTexture::Color getPlaceLight(const CellLight& light, const Vec3& place) {
    return CloudShades::shade(LightTexture::getColor(HeldLight::add(light, place)), light.sky, place);
}
