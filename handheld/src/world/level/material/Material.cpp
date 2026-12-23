#include "Material.h"
#include "GasMaterial.h"
#include "LiquidMaterial.h"
#include "DecorationMaterial.h"
#include "WebMaterial.h"
#include <cstdlib>

const Material* Material::air = nullptr;
const Material* Material::dirt = nullptr;
const Material* Material::wood = nullptr;
const Material* Material::stone = nullptr;
const Material* Material::metal = nullptr;
const Material* Material::water = nullptr;
const Material* Material::lava = nullptr;
const Material* Material::leaves = nullptr;
const Material* Material::plant = nullptr;
const Material* Material::replaceable_plant = nullptr;
const Material* Material::sponge = nullptr;
const Material* Material::cloth = nullptr;
const Material* Material::fire = nullptr;
const Material* Material::sand = nullptr;
const Material* Material::decoration = nullptr;
const Material* Material::glass = nullptr;
const Material* Material::explosive = nullptr;
const Material* Material::coral = nullptr;
const Material* Material::ice = nullptr;
const Material* Material::topSnow = nullptr;
const Material* Material::snow = nullptr;
const Material* Material::cactus = nullptr;
const Material* Material::clay = nullptr;
const Material* Material::vegetable = nullptr;
const Material* Material::portal = nullptr;
const Material* Material::cake = nullptr;
const Material* Material::web = nullptr;

/*static*/
void Material::initMaterials() {
    air = new GasMaterial();
    dirt = new Material();
    wood = (new Material())->flammable();
    stone = (new Material())->notAlwaysDestroyable();
    metal = (new Material())->notAlwaysDestroyable();
    water = new LiquidMaterial();
    lava = new LiquidMaterial();
    leaves = (new Material())->flammable()->neverBuildable();
    plant = new DecorationMaterial();
    replaceable_plant = (new DecorationMaterial())->replaceable()->flammable();
    sponge = new Material();
    cloth = (new Material())->flammable();
    fire = new GasMaterial();
    sand = new Material();
    decoration = new DecorationMaterial();
    glass = (new Material())->neverBuildable();
    explosive = (new Material())->flammable()->neverBuildable();
    coral = new Material();
    ice = (new Material())->neverBuildable();
    topSnow = (new DecorationMaterial())->neverBuildable()->notAlwaysDestroyable()->replaceable();
    snow = (new Material())->notAlwaysDestroyable();
    cactus = (new Material())->neverBuildable();
    clay = new Material();
    vegetable = new Material();
    portal = new Material();
    cake = new Material();
    web = (new WebMaterial());
}

#define SAFEDEL(x)                                                                                                     \
    if (x) {                                                                                                           \
        delete x;                                                                                                      \
        x = nullptr;                                                                                                   \
    }

/*static*/
void Material::teardownMaterials() {
    SAFEDEL(air);
    SAFEDEL(dirt);
    SAFEDEL(wood);
    SAFEDEL(stone);
    SAFEDEL(metal);
    SAFEDEL(water);
    SAFEDEL(lava);
    SAFEDEL(leaves);
    SAFEDEL(plant);
    SAFEDEL(replaceable_plant);
    SAFEDEL(sponge);
    SAFEDEL(cloth);
    SAFEDEL(fire);
    SAFEDEL(sand);
    SAFEDEL(decoration);
    SAFEDEL(glass);
    SAFEDEL(explosive);
    SAFEDEL(coral);
    SAFEDEL(ice);
    SAFEDEL(topSnow);
    SAFEDEL(snow);
    SAFEDEL(cactus);
    SAFEDEL(clay);
    SAFEDEL(vegetable);
    SAFEDEL(portal);
    SAFEDEL(cake);
    SAFEDEL(web);
}
