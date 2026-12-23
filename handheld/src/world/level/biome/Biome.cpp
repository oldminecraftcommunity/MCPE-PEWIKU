#include "BiomeInclude.h"

#include "../levelgen/feature/TreeFeature.h"
#include "../levelgen/feature/TallgrassFeature.h"

#include "../../entity/EntityTypes.h"
#include "../../entity/MobCategory.h"
#include "../../level/tile/TallGrass.h"

Biome* Biome::rainForest = nullptr;
Biome* Biome::swampland = nullptr;
Biome* Biome::seasonalForest = nullptr;
Biome* Biome::forest = nullptr;
Biome* Biome::savanna = nullptr;
Biome* Biome::shrubland = nullptr;
Biome* Biome::taiga = nullptr;
Biome* Biome::desert = nullptr;
Biome* Biome::plains = nullptr;
Biome* Biome::iceDesert = nullptr;
Biome* Biome::tundra = nullptr;

/*static*/
Biome::MobList Biome::_emptyMobList;
int Biome::defaultTotalEnemyWeight = 0;
int Biome::defaultTotalFriendlyWeight = 0;

/*static*/
Biome* Biome::map[64 * 64];

Biome::Biome()
    : topMaterial(static_cast<char>(((Tile*)Tile::grass)->id)),
      material(static_cast<char>(((Tile*)Tile::dirt)->id)),
      leafColor(0x4EE031),
      humid(false) {
    _friendlies.insert(_friendlies.end(), MobSpawnerData(MobTypes::Sheep, 12, 2, 3));
    _friendlies.insert(_friendlies.end(), MobSpawnerData(MobTypes::Pig, 10, 1, 3));
    _friendlies.insert(_friendlies.end(), MobSpawnerData(MobTypes::Chicken, 10, 2, 4));
    _friendlies.insert(_friendlies.end(), MobSpawnerData(MobTypes::Cow, 8, 2, 3));

    _enemies.insert(_enemies.end(), MobSpawnerData(MobTypes::Spider, 8, 2, 3));
    _enemies.insert(_enemies.end(), MobSpawnerData(MobTypes::Zombie, 12, 2, 4));
    _enemies.insert(_enemies.end(), MobSpawnerData(MobTypes::Skeleton, 6, 1, 3));
    _enemies.insert(_enemies.end(), MobSpawnerData(MobTypes::Creeper, 4, 1, 1));
    //_enemies.insert(_enemies.end(), MobSpawnerData(Slime.class, 10, 4, 4));
    //_enemies.insert(_enemies.end(), MobSpawnerData(EnderMan.class, 1, 1, 4));

    // wolves are added to forests and taigas
    // _friendlies.insert(_friendlies.end(), new MobSpawnerData(Wolf.class, 2));

    //_waterFriendlies.insert(_waterFriendlies.end(), (new MobSpawnerData(Squid.class, 10, 4, 4));

    //
    // Sum up the weights
    //
    defaultTotalEnemyWeight = 0;
    for (MobList::const_iterator cit = _enemies.begin(); cit != _enemies.end(); ++cit)
        defaultTotalEnemyWeight += cit->randomWeight;

    defaultTotalFriendlyWeight = 0;
    for (MobList::const_iterator cit = _friendlies.begin(); cit != _friendlies.end(); ++cit)
        defaultTotalFriendlyWeight += cit->randomWeight;
}

Biome* Biome::setName(const std::string& name) {
    this->name = name;
    return this;
}

Biome* Biome::setLeafColor(int leafColor) {
    this->leafColor = leafColor;
    return this;
}

Biome* Biome::setSnowCovered() {
    return this;
}

Biome* Biome::setHumid() {
    humid = true;
    return this;
}

Biome* Biome::addFriendly(const MobSpawnerData& data) {
    _friendlies.push_back(data);
    return this;
}

Biome* Biome::clearMobs(bool friendlies /*= true*/, bool waterFriendlies /*= true*/, bool enemies /*= true*/) {
    if (friendlies) _friendlies.clear();
    if (waterFriendlies) _waterFriendlies.clear();
    if (enemies) _enemies.clear();
    return this;
}

/*static*/
void Biome::recalc() {
    for (int a = 0; a < 64; a++) {
        for (int b = 0; b < 64; b++) {
            map[a + b * 64] = _getBiome(a / 63.0f, b / 63.0f);
        }
    }

    Biome::desert->topMaterial = Biome::desert->material = (char)Tile::sand->id;
    Biome::iceDesert->topMaterial = Biome::iceDesert->material = (char)Tile::sand->id;
}

/*static*/
void Biome::initBiomes() {
    rainForest = (new RainforestBiome())
                     ->setName("Rainforest")
                     ->setLeafColor(0x1FF458)
                     ->setHumid()
                     ->addFriendly(MobSpawnerData(MobTypes::Chicken, 10, 4, 4));
    swampland = (new SwampBiome())->setName("Swampland")->setLeafColor(0x8BAF48)->setHumid();
    seasonalForest = (new Biome())->setName("Seasonal Forest")->addFriendly(MobSpawnerData(MobTypes::Sheep, 5, 4, 4));
    forest = (new ForestBiome())
                 ->setName("Forest")
                 ->setLeafColor(0x4EBA31)
                 ->addFriendly(MobSpawnerData(MobTypes::Sheep, 5, 4, 4));
    savanna = (new FlatBiome())->setName("Savanna");
    shrubland = (new Biome())->setName("Shrubland");
    taiga = (new TaigaBiome())->setName("Taiga")->setSnowCovered()->setLeafColor(0x7BB731);
    desert = (new FlatBiome())->clearMobs(true, true, false)->setName("Desert");
    plains = (new FlatBiome())->setName("Plains");
    iceDesert = (new FlatBiome())
                    ->clearMobs(true, false, false)
                    ->setName("Ice Desert")
                    ->setSnowCovered()
                    ->setLeafColor(0xC4D339);
    tundra = (new Biome())->setName("Tundra")->setSnowCovered()->setLeafColor(0xC4D339);

    recalc();
}
/*static*/
void Biome::teardownBiomes() {
    delete rainForest;
    rainForest = nullptr;
    delete swampland;
    swampland = nullptr;
    delete seasonalForest;
    seasonalForest = nullptr;
    delete forest;
    forest = nullptr;
    delete savanna;
    savanna = nullptr;
    delete shrubland;
    shrubland = nullptr;
    delete taiga;
    taiga = nullptr;
    delete desert;
    desert = nullptr;
    delete plains;
    plains = nullptr;
    delete iceDesert;
    iceDesert = nullptr;
    delete tundra;
    tundra = nullptr;
}

Feature* Biome::getTreeFeature(Random* random) {
    if (random->nextInt(10) == 0) {
        //return /*new*/ BasicTree();
    }
    return new TreeFeature(false);
}
Feature* Biome::getGrassFeature(Random* random) {
    return new TallgrassFeature(Tile::tallgrass->id, TallGrass::TALL_GRASS);
}

Biome* Biome::getBiome(float temperature, float downfall) {
    int a = (int)(temperature * 63);
    int b = (int)(downfall * 63);

    //printf("Getting biome: %s\n", map[a + b * 64]->name.c_str());

    return map[a + b * 64];
}

Biome* Biome::_getBiome(float temperature, float downfall) {
    downfall *= (temperature);
    if (temperature < 0.10f) {
        return Biome::tundra;
    } else if (downfall < 0.20f) {
        if (temperature < 0.50f) {
            return Biome::tundra;
        } else if (temperature < 0.95f) {
            return Biome::savanna;
        } else {
            return Biome::desert;
        }
    } else if (downfall > 0.5f && temperature < 0.7f) {
        return Biome::swampland;
    } else if (temperature < 0.50f) {
        return Biome::taiga;
    } else if (temperature < 0.97f) {
        if (downfall < 0.35f) {
            return Biome::shrubland;
        } else {
            return Biome::forest;
        }
    } else {
        if (downfall < 0.45f) {
            return Biome::plains;
        } else if (downfall < 0.90f) {
            return Biome::seasonalForest;
        } else {
            return Biome::rainForest;
        }
    }
}

float Biome::adjustScale(float scale) {
    return scale;
}

float Biome::adjustDepth(float depth) {
    return depth;
}

int Biome::getSkyColor(float temp) {
    //  temp /= 3.f;
    //  if (temp < -1) temp = -1;
    //  if (temp > 1) temp = 1;
    return 0x80808080;
    //return Color.getHSBColor(224 / 360.0f - temp * 0.05f, 0.50f + temp * 0.1f, 1.0f).getRGB();
}

Biome::MobList& Biome::getMobs(const MobCategory& category) {
    if (&category == &MobCategory::monster) return _enemies;
    if (&category == &MobCategory::creature) return _friendlies;
    if (&category == &MobCategory::waterCreature) return _waterFriendlies;

    LOGE("Unknown MobCategory!");
    return _emptyMobList;
}

float Biome::getCreatureProbability() {
    return 0.08f;
}
