#include "FireTile.h"

#include "LeafTile.h"
#include "TntTile.h"
#include "../../../util/Random.h"
#include "../biome/Biome.h"
#include "../material/Material.h"
#include "../Level.h"
#include "../../Difficulty.h"

FireTile::FireTile(int id, int tex) : Tile(id, tex, Material::fire) {
    for (int i = 0; i < 256; ++i)
        flameOdds[i] = burnOdds[i] = 0;

    setFlammable(Tile::wood, FLAME_HARD, BURN_MEDIUM);
    setFlammable(Tile::fence, FLAME_HARD, BURN_MEDIUM);
    setFlammable(Tile::fenceGate, FLAME_HARD, BURN_MEDIUM);
    setFlammable(Tile::sign, FLAME_HARD, BURN_MEDIUM);
    setFlammable(Tile::wallSign, FLAME_HARD, BURN_MEDIUM);
    setFlammable(Tile::stairs_wood, FLAME_HARD, BURN_MEDIUM);
    setFlammable(Tile::treeTrunk, FLAME_HARD, BURN_HARD);
    setFlammable(Tile::leaves, FLAME_EASY, BURN_EASY);
    setFlammable(Tile::cloth, FLAME_EASY, BURN_EASY);
    setFlammable(Tile::bookshelf, FLAME_EASY, BURN_MEDIUM);
    setFlammable(Tile::tnt, FLAME_MEDIUM, BURN_INSTANT);
    setFlammable(Tile::tallgrass, FLAME_INSTANT, BURN_INSTANT);
    setFlammable(Tile::flower, FLAME_EASY, BURN_INSTANT);
    setFlammable(Tile::rose, FLAME_EASY, BURN_INSTANT);

    setTicking(true);
}

AABB* FireTile::getAABB(Level* level, int x, int y, int z) {
    return nullptr;
}

bool FireTile::blocksLight() {
    return false;
}

bool FireTile::isSolidRender() {
    return false;
}

bool FireTile::isCubeShaped() {
    return false;
}

int FireTile::getRenderShape() {
    return Tile::SHAPE_FIRE;
}

int FireTile::getRenderLayer() {
    return Tile::RENDERLAYER_ALPHATEST;
}

int FireTile::getResourceCount(Random* random) {
    return 0;
}

int FireTile::getTickDelay() {
    return 30;
}

void FireTile::tick(Level* level, int x, int y, int z, Random* random) {
    const bool infiniBurn = level->getTile(x, y - 1, z) == Tile::netherrack->id;

    if (!mayPlace(level, x, y, z, 0)) {
        level->setTile(x, y, z, 0);
        return;
    }

    // Rain in 0.12: if (!infiniBurn && Weather::isRaining() && isNearRain(x, y, z)) { removeTile(x, y, z); return; },
    // where isNearRain checks Weather::isRainingAt at (x, y, z), (x + 1, y, z), (x - 1, y, z), (x, y, z - 1) and (x, y, z + 1)

    int age = level->getData(x, y, z);
    if (age < 15) {
        age += random->nextInt(3) / 2;
        level->setDataNoUpdate(x, y, z, age);
    }
    if (!level->instaTick) {
        level->addToTickNextTick(x, y, z, id, getTickDelay() + random->nextInt(10));
    }

    if (!infiniBurn) {
        if (!isValidFireLocation(level, x, y, z)) {
            if (!level->isSolidBlockingTile(x, y - 1, z) || age > 3) level->setTile(x, y, z, 0);
            return;
        }
        if (!canBurn(level, x, y - 1, z) && age == 15 && random->nextInt(4) == 0) {
            level->setTile(x, y, z, 0);
            return;
        }
    }

    if (!level->getRule(WorldRule::FireSpread)) return;

    const bool humid = level->getBiome(x, z)->isHumid();
    const int sideChance = humid ? 250 : 300;
    const int verticalChance = humid ? 200 : 250;
    checkBurn(level, x + 1, y, z, sideChance, random, age);
    checkBurn(level, x - 1, y, z, sideChance, random, age);
    checkBurn(level, x, y - 1, z, verticalChance, random, age);
    checkBurn(level, x, y + 1, z, verticalChance, random, age);
    checkBurn(level, x, y, z - 1, sideChance, random, age);
    checkBurn(level, x, y, z + 1, sideChance, random, age);

    for (int xx = -1; xx <= 1; xx++) {
        for (int zz = -1; zz <= 1; zz++) {
            for (int yy = -1; yy <= 4; yy++) {
                if (xx == 0 && yy == 0 && zz == 0) continue;

                const int rate = yy >= 2 ? yy * 100 : 100;
                const int odds = getFireOdds(level, x + xx, y + yy, z + zz);
                if (odds <= 0) continue;

                int chance = (odds + 40 + Difficulty::getDanger(level->difficulty) * 7) / (age + 30);
                if (humid) chance /= 2;
                // Rain in 0.12: && !(Weather::isRaining() && isNearRain(x + xx, y + yy, z + zz))
                if (chance > 0 && random->nextInt(rate) <= chance) {
                    level->setTileAndData(x + xx, y + yy, z + zz, id, age);
                }
            }
        }
    }
}

bool FireTile::mayPick() {
    return false;
}

bool FireTile::canBurn(LevelSource* level, int x, int y, int z) {
    return flameOdds[level->getTile(x, y, z)] > 0;
}

bool FireTile::mayPlace(Level* level, int x, int y, int z, unsigned char face) {
    return level->isSolidBlockingTile(x, y - 1, z) || isValidFireLocation(level, x, y, z);
}

void FireTile::neighborChanged(Level* level, int x, int y, int z, int type) {
    if (!level->isSolidBlockingTile(x, y - 1, z) && !isValidFireLocation(level, x, y, z)) {
        level->setTile(x, y, z, 0);
    }
}

void FireTile::onPlace(Level* level, int x, int y, int z) {
    if (!level->isSolidBlockingTile(x, y - 1, z) && !isValidFireLocation(level, x, y, z)) {
        level->setTile(x, y, z, 0);
        return;
    }
    level->addToTickNextTick(x, y, z, id, getTickDelay());
}

void FireTile::animateTick(Level* level, int x, int y, int z, Random* random) {
    const float pitch = random->nextFloat() * 0.7f + 0.3f;
    const float volume = 1.0f + random->nextFloat();
    level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "fire.fire", volume, pitch);

    if (level->isSolidBlockingTile(x, y - 1, z) || canBurn(level, x, y - 1, z)) {
        for (int i = 0; i < 3; i++) {
            float xx = x + random->nextFloat();
            float yy = y + random->nextFloat() * 0.5f + 0.5f;
            float zz = z + random->nextFloat();
            level->addParticle(PARTICLETYPE(largesmoke), xx, yy, zz, 0, 0, 0);
        }
    } else {
        if (canBurn(level, x - 1, y, z)) {
            for (int i = 0; i < 2; i++) {
                float xx = x + random->nextFloat() * 0.1f;
                float yy = y + random->nextFloat();
                float zz = z + random->nextFloat();
                level->addParticle(PARTICLETYPE(largesmoke), xx, yy, zz, 0, 0, 0);
            }
        }
        if (canBurn(level, x + 1, y, z)) {
            for (int i = 0; i < 2; i++) {
                float xx = x + 1 - random->nextFloat() * 0.1f;
                float yy = y + random->nextFloat();
                float zz = z + random->nextFloat();
                level->addParticle(PARTICLETYPE(largesmoke), xx, yy, zz, 0, 0, 0);
            }
        }
        if (canBurn(level, x, y, z - 1)) {
            for (int i = 0; i < 2; i++) {
                float xx = x + random->nextFloat();
                float yy = y + random->nextFloat();
                float zz = z + random->nextFloat() * 0.1f;
                level->addParticle(PARTICLETYPE(largesmoke), xx, yy, zz, 0, 0, 0);
            }
        }
        if (canBurn(level, x, y, z + 1)) {
            for (int i = 0; i < 2; i++) {
                float xx = x + random->nextFloat();
                float yy = y + random->nextFloat();
                float zz = z + 1 - random->nextFloat() * 0.1f;
                level->addParticle(PARTICLETYPE(largesmoke), xx, yy, zz, 0, 0, 0);
            }
        }
        if (canBurn(level, x, y + 1, z)) {
            for (int i = 0; i < 2; i++) {
                float xx = x + random->nextFloat();
                float yy = y + 1 - random->nextFloat() * 0.1f;
                float zz = z + random->nextFloat();
                level->addParticle(PARTICLETYPE(largesmoke), xx, yy, zz, 0, 0, 0);
            }
        }
    }
}

void FireTile::setFlammable(Tile* tile, int flame, int burn) {
    flameOdds[tile->id] = flame;
    burnOdds[tile->id] = burn;
}

void FireTile::checkBurn(Level* level, int x, int y, int z, int chance, Random* random, int age) {
    const int t = level->getTile(x, y, z);
    if (random->nextInt(chance) >= burnOdds[t]) return;

    // Rain in 0.12: || Weather::isRainingAt(x, y, z)
    if (random->nextInt(age + 10) > 4) {
        level->setTile(x, y, z, 0);
    } else {
        level->setTileAndData(x, y, z, id, age);
    }
    if (t == Tile::tnt->id) {
        Tile::tnt->destroy(level, x, y, z, TntTile::EXPLODE_BIT);
    }
}

bool FireTile::isValidFireLocation(Level* level, int x, int y, int z) {
    return canBurn(level, x + 1, y, z) || canBurn(level, x - 1, y, z) || canBurn(level, x, y - 1, z) ||
           canBurn(level, x, y + 1, z) || canBurn(level, x, y, z - 1) || canBurn(level, x, y, z + 1);
}

int FireTile::getFireOdds(Level* level, int x, int y, int z) {
    if (!level->isEmptyTile(x, y, z)) return 0;

    int odds = 0;
    odds = getFlammability(level, x + 1, y, z, odds);
    odds = getFlammability(level, x - 1, y, z, odds);
    odds = getFlammability(level, x, y - 1, z, odds);
    odds = getFlammability(level, x, y + 1, z, odds);
    odds = getFlammability(level, x, y, z - 1, odds);
    odds = getFlammability(level, x, y, z + 1, odds);
    return odds;
}

int FireTile::getFlammability(Level* level, int x, int y, int z, int odds) {
    const int f = flameOdds[level->getTile(x, y, z)];
    return f > odds ? f : odds;
}
