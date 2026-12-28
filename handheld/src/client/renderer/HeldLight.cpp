#include "HeldLight.h"

#include <algorithm>
#include <vector>

#include "../../world/entity/player/Player.h"
#include "../../world/item/ItemInstance.h"
#include "../../world/level/Level.h"
#include "../../world/level/material/Material.h"
#include "../../world/level/tile/Tile.h"

HeldLight::Lamps HeldLight::lamps;

HeldLight::Lamp HeldLight::getLamp(Player& player, float a) {
    const ItemInstance* item = player.getCarriedItem();
    if (!item || item->count <= 0 || item->id >= Tile::NUM_BLOCK_TYPES) return {};
    // Water puts it out
    if (item->id == Tile::torch->id && player.isUnderLiquid(Material::water)) return {};

    constexpr float HandHeight = 1.1f;
    const Vec3 place = player.getPos(a);
    return {
        place.x, place.y - player.heightOffset + HandHeight, place.z, static_cast<float>(Tile::lightEmission[item->id])
    };
}

void HeldLight::update(const Level& level, const Vec3& camera, float a) {
    std::vector<Lamp> found;
    for (Player* player : level.players) {
        const Lamp lamp = getLamp(*player, a);
        if (lamp.light > 0) found.push_back(lamp);
    }
    const auto toCamera = [&camera](const Lamp& lamp) { return camera.distanceToSqr(Vec3(lamp.x, lamp.y, lamp.z)); };
    std::ranges::sort(found, {}, toCamera);
    if (found.size() > MaxLamps) found.resize(MaxLamps);

    clear();
    std::ranges::copy(found, lamps.begin());
}

CellLight HeldLight::add(const CellLight& light, const Vec3& place) {
    CellLight result = light;
    for (const Lamp& lamp : lamps) {
        if (lamp.light <= 0) break;
        result.block = (std::max)(result.block, lamp.light - place.distanceTo(Vec3(lamp.x, lamp.y, lamp.z)));
    }
    return result;
}
