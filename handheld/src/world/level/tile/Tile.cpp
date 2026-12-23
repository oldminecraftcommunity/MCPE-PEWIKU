#include "TileInclude.h"
#include "../Level.h"
#include "../../entity/player/Player.h"
#include "../../entity/item/ItemEntity.h"
#include "../../item/Item.h"
#include "../../item/TileItem.h"

#include "../../../util/Random.h"
//#include "locale/Descriptive.h"
//#include "stats/Stats.h"
#include "../../entity/Entity.h"
#include "../LevelSource.h"
#include "../material/Material.h"
#include "../../phys/AABB.h"
#include "../../phys/HitResult.h"
#include "../../phys/Vec3.h"
#include "../../../locale/I18n.h"
#include "../../item/ClothTileItem.h"

#include "../../item/AuxDataTileItem.h"
#include "../../item/LeafTileItem.h"
#include "../../item/StoneSlabTileItem.h"
#include "../../item/SaplingTileItem.h"
#include "../../item/ItemCategory.h"

const std::string Tile::TILE_DESCRIPTION_PREFIX("tile.");

const Tile::SoundType Tile::SOUND_NORMAL("stone", 1, 1);
const Tile::SoundType Tile::SOUND_WOOD("wood", 1, 1);
const Tile::SoundType Tile::SOUND_GRAVEL("gravel", 1, 1);
const Tile::SoundType Tile::SOUND_GRASS("grass", 0.5f, 1);
const Tile::SoundType Tile::SOUND_STONE("stone", 1, 1);
const Tile::SoundType Tile::SOUND_METAL("stone", 1, 1.5f);
const Tile::SoundType Tile::SOUND_GLASS("stone", "random.glass", 1, 1);
const Tile::SoundType Tile::SOUND_CLOTH("cloth", 1, 1);
const Tile::SoundType Tile::SOUND_SAND("sand", "step.gravel", 1, 1);
const Tile::SoundType Tile::SOUND_SILENT("", 0, 0);

Tile* Tile::tiles[] = {nullptr};
int Tile::lightBlock[] = {0};
int Tile::lightEmission[] = {0};
bool Tile::closesSides[] = {false};
bool Tile::solid[] = {false};
bool Tile::isEntityTile[] = {false};
bool Tile::translucent[] = {true, false}; // @trans: translucent, @trans "asbMax", some more like "*conditon"
bool Tile::shouldTick[] = {false};
bool Tile::sendTileData[] = {false};

Tile* Tile::sand = nullptr;
Tile* Tile::sandStone = nullptr;
const int SANDSTONE_TEXTURES[] = {0 + 16 * 12, 5 + 16 * 14, 6 + 16 * 14};
const int SANDSTONE_TEXTURE_COUNT = 3;

Tile* Tile::stoneBrick = nullptr;
Tile* Tile::redBrick = nullptr;
Tile* Tile::wood = nullptr;
Tile* Tile::sapling = nullptr;
Tile* Tile::glass = nullptr;
Tile* Tile::web = nullptr;
Tile* Tile::thinGlass = nullptr;
Tile* Tile::calmWater = nullptr;
Tile* Tile::calmLava = nullptr;
Tile* Tile::gravel = nullptr;
Tile* Tile::rock = nullptr;
Tile* Tile::unbreakable = nullptr;
Tile* Tile::dirt = nullptr;
Tile* Tile::grass = nullptr;
Tile* Tile::ice = nullptr;
Tile* Tile::clay = nullptr;
Tile* Tile::farmland = nullptr;
Tile* Tile::stoneSlab = nullptr;
Tile* Tile::stoneSlabHalf = nullptr;
Tile* Tile::cloth = nullptr;
Tile* Tile::flower = nullptr;
Tile* Tile::rose = nullptr;
Tile* Tile::mushroom1 = nullptr;
Tile* Tile::mushroom2 = nullptr;
Tile* Tile::topSnow = nullptr;
Tile* Tile::treeTrunk = nullptr;
Tile* Tile::snow = nullptr;
LeafTile* Tile::leaves = nullptr;
Tile* Tile::emeraldOre = nullptr;
Tile* Tile::redStoneOre = nullptr;
Tile* Tile::redStoneOre_lit = nullptr;
Tile* Tile::goldOre = nullptr;
Tile* Tile::ironOre = nullptr;
Tile* Tile::coalOre = nullptr;
Tile* Tile::lapisOre = nullptr;
Tile* Tile::lapisBlock = nullptr;
Tile* Tile::reeds = nullptr;
Tile* Tile::ladder = nullptr;
Tile* Tile::obsidian = nullptr;
Tile* Tile::tnt = nullptr;
Tile* Tile::bookshelf = nullptr;
Tile* Tile::sign = nullptr;
Tile* Tile::wallSign = nullptr;
Tile* Tile::mossStone = nullptr;
Tile* Tile::torch = nullptr;
Tile* Tile::water = nullptr;
Tile* Tile::lava = nullptr;
FireTile* Tile::fire = nullptr;
Tile* Tile::invisible_bedrock = nullptr;
Tile* Tile::goldBlock = nullptr;
Tile* Tile::ironBlock = nullptr;
Tile* Tile::emeraldBlock = nullptr;
Tile* Tile::workBench = nullptr;
Tile* Tile::stonecutterBench = nullptr;
Tile* Tile::crops = nullptr;
Tile* Tile::carrots = nullptr;
Tile* Tile::potatoes = nullptr;
Tile* Tile::beetroot = nullptr;
Tile* Tile::furnace = nullptr;
Tile* Tile::furnace_lit = nullptr;
Tile* Tile::chest = nullptr;
Tile* Tile::lightGem = nullptr;
Tile* Tile::stairs_wood = nullptr;
Tile* Tile::stairs_stone = nullptr;
Tile* Tile::stairs_brick = nullptr;
Tile* Tile::door_wood = nullptr;
Tile* Tile::door_iron = nullptr;
Tile* Tile::cactus = nullptr;

Tile* Tile::melon = nullptr;
Tile* Tile::melonStem = nullptr;

Tile* Tile::bed = nullptr;
Tile* Tile::tallgrass = nullptr;
Tile* Tile::trapdoor = nullptr;
Tile* Tile::stoneBrickSmooth = nullptr;
const int STONE_BRICK_TEXTURES[] = {6 + 16 * 3, 4 + 16 * 6, 5 + 16 * 6};
const int STONE_BRICK_TEXTURE_COUNT = 3;

Tile* Tile::fence = nullptr;
Tile* Tile::fenceGate = nullptr;

Tile* Tile::info_updateGame1 = nullptr;
Tile* Tile::info_updateGame2 = nullptr;
Tile* Tile::info_reserved6 = nullptr;
Tile* Tile::grass_carried = nullptr;

Tile* Tile::netherReactor = nullptr;
Tile* Tile::glowingObsidian = nullptr;

Tile* Tile::stairs_stoneBrickSmooth = nullptr;
Tile* Tile::netherBrick = nullptr;
Tile* Tile::netherrack = nullptr;
Tile* Tile::stairs_netherBricks = nullptr;
Tile* Tile::stairs_sandStone = nullptr;
Tile* Tile::quartzBlock = nullptr;
Tile* Tile::stairs_quartz = nullptr;

/*static*/
void Tile::initTiles() {
    rock = (new StoneTile(1, 1))
               ->init()
               ->setDestroyTime(1.5f)
               ->setExplodeable(10)
               ->setSoundType(SOUND_STONE)
               ->setCategory(ItemCategory::Structures)
               ->setDescriptionId("stone.stone");
    grass = (GrassTile*)(new GrassTile(2))
                ->init()
                ->setDestroyTime(0.6f)
                ->setSoundType(SOUND_GRASS)
                ->setCategory(ItemCategory::Structures)
                ->setDescriptionId("grass");
    dirt = (new DirtTile(3, 2))
               ->init()
               ->setDestroyTime(0.5f)
               ->setSoundType(SOUND_GRAVEL)
               ->setCategory(ItemCategory::Structures)
               ->setDescriptionId("dirt");
    stoneBrick = (new Tile(4, 16, Material::stone))
                     ->init()
                     ->setDestroyTime(2.0f)
                     ->setExplodeable(10)
                     ->setSoundType(SOUND_STONE)
                     ->setCategory(ItemCategory::Structures)
                     ->setDescriptionId("stonebrick");
    wood = (new Tile(5, 4, Material::wood))
               ->init()
               ->setDestroyTime(2.0f)
               ->setExplodeable(5)
               ->setSoundType(SOUND_WOOD)
               ->setCategory(ItemCategory::Structures)
               ->setDescriptionId("wood");
    sapling = (new Sapling(6, 15))
                  ->init()
                  ->setDestroyTime(0.0f)
                  ->setSoundType(SOUND_GRASS)
                  ->setCategory(ItemCategory::Structures)
                  ->setDescriptionId("sapling"); //->sendTileData();
    unbreakable = (new Tile(7, 17, Material::stone))
                      ->init()
                      ->setDestroyTime(-1)
                      ->setExplodeable(6000000)
                      ->setSoundType(SOUND_STONE)
                      ->setCategory(ItemCategory::Structures)
                      ->setDescriptionId("bedrock");
    water = (new LiquidTileDynamic(8, Material::water))
                ->init()
                ->setDestroyTime(100.0f)
                ->setLightBlock(3)
                ->setCategory(ItemCategory::Structures)
                ->setDescriptionId("water");
    calmWater = (new LiquidTileStatic(9, Material::water))
                    ->init()
                    ->setDestroyTime(100.0f)
                    ->setLightBlock(3)
                    ->setCategory(ItemCategory::Structures)
                    ->setDescriptionId("water");
    lava = (new LiquidTileDynamic(10, Material::lava))
               ->init()
               ->setDestroyTime(00.0f)
               ->setLightEmission(1.0f)
               ->setLightBlock(255)
               ->setCategory(ItemCategory::Structures)
               ->setDescriptionId("lava"); // 00.0?
    calmLava = (new LiquidTileStatic(11, Material::lava))
                   ->init()
                   ->setDestroyTime(100.0f)
                   ->setLightEmission(1.0f)
                   ->setLightBlock(255)
                   ->setCategory(ItemCategory::Structures)
                   ->setDescriptionId("lava");
    sand = (new HeavyTile(12, 18))
               ->init()
               ->setDestroyTime(0.5f)
               ->setSoundType(SOUND_SAND)
               ->setCategory(ItemCategory::Structures)
               ->setDescriptionId("sand");
    gravel = (new GravelTile(13, 19))
                 ->init()
                 ->setDestroyTime(0.6f)
                 ->setSoundType(SOUND_GRAVEL)
                 ->setCategory(ItemCategory::Structures)
                 ->setDescriptionId("gravel");
    goldOre = (new OreTile(14, 32))
                  ->init()
                  ->setDestroyTime(3.0f)
                  ->setExplodeable(5)
                  ->setSoundType(SOUND_STONE)
                  ->setCategory(ItemCategory::Decorations)
                  ->setDescriptionId("oreGold");
    ironOre = (new OreTile(15, 33))
                  ->init()
                  ->setDestroyTime(3.0f)
                  ->setExplodeable(5)
                  ->setSoundType(SOUND_STONE)
                  ->setCategory(ItemCategory::Decorations)
                  ->setDescriptionId("oreIron");
    coalOre = (new OreTile(16, 34))
                  ->init()
                  ->setDestroyTime(3.0f)
                  ->setExplodeable(5)
                  ->setSoundType(SOUND_STONE)
                  ->setCategory(ItemCategory::Structures)
                  ->setDescriptionId("oreCoal");
    treeTrunk = (new TreeTile(17))
                    ->init()
                    ->setDestroyTime(2.0f)
                    ->setSoundType(SOUND_WOOD)
                    ->setCategory(ItemCategory::Structures)
                    ->setDescriptionId("log");
    leaves = (LeafTile*)(new LeafTile(18, 4 + 3 * 16))
                 ->init()
                 ->setDestroyTime(0.2f)
                 ->setLightBlock(1)
                 ->setSoundType(SOUND_GRASS)
                 ->setCategory(ItemCategory::Structures)
                 ->setDescriptionId("leaves");

    glass = (new GlassTile(20, 49, Material::glass, false))
                ->init()
                ->setDestroyTime(0.3f)
                ->setSoundType(SOUND_GLASS)
                ->setCategory(ItemCategory::Structures)
                ->setDescriptionId("glass");
    lapisOre = (new OreTile(21, 10 * 16))
                   ->init()
                   ->setDestroyTime(3.0f)
                   ->setExplodeable(5)
                   ->setSoundType(SOUND_STONE)
                   ->setCategory(ItemCategory::Structures)
                   ->setDescriptionId("oreLapis");
    lapisBlock = (new Tile(22, 9 * 16, Material::stone))
                     ->init()
                     ->setDestroyTime(3.0f)
                     ->setExplodeable(5)
                     ->setSoundType(SOUND_STONE)
                     ->setCategory(ItemCategory::Decorations)
                     ->setDescriptionId("blockLapis");
    sandStone = (new SandStoneTile(24, (const int*)&SANDSTONE_TEXTURES, SANDSTONE_TEXTURE_COUNT))
                    ->init()
                    ->setSoundType(SOUND_STONE)
                    ->setDestroyTime(0.8f)
                    ->setCategory(ItemCategory::Structures)
                    ->setDescriptionId("sandStone");
    bed =
        (new BedTile(26))->init()->setDestroyTime(0.2f)->setCategory(ItemCategory::Structures)->setDescriptionId("bed");
    web = (new WebTile(30, 11))
              ->init()
              ->setLightBlock(1)
              ->setDestroyTime(4.0f)
              ->setCategory(ItemCategory::Decorations)
              ->setDescriptionId("web");
    tallgrass = (new TallGrass(31, 2 * 16 + 7))
                    ->init()
                    ->setDestroyTime(0.0f)
                    ->setSoundType(SOUND_GRASS)
                    ->setCategory(ItemCategory::Decorations)
                    ->setDescriptionId("tallgrass");
    cloth = (new ClothTile(35))
                ->init()
                ->setDestroyTime(0.8f)
                ->setSoundType(SOUND_CLOTH)
                ->setCategory(ItemCategory::Decorations)
                ->setDescriptionId("cloth");

    flower = (new Bush(37, 13))
                 ->init()
                 ->setDestroyTime(0.0f)
                 ->setSoundType(SOUND_GRASS)
                 ->setCategory(ItemCategory::Decorations)
                 ->setDescriptionId("flower1.dandelion");
    rose = (new Bush(38, 12))
               ->init()
               ->setDestroyTime(0.0f)
               ->setSoundType(SOUND_GRASS)
               ->setCategory(ItemCategory::Decorations)
               ->setDescriptionId("rose");
    mushroom1 = (new Mushroom(39, 13 + 16))
                    ->init()
                    ->setDestroyTime(0.0f)
                    ->setSoundType(SOUND_GRASS)
                    ->setLightEmission(2 / 16.0f)
                    ->setCategory(ItemCategory::Decorations)
                    ->setDescriptionId("mushroom");
    mushroom2 = (new Mushroom(40, 12 + 16))
                    ->init()
                    ->setDestroyTime(0.0f)
                    ->setSoundType(SOUND_GRASS)
                    ->setCategory(ItemCategory::Decorations)
                    ->setDescriptionId("mushroom");
    goldBlock = (new MetalTile(41, 39 - 16))
                    ->init()
                    ->setDestroyTime(3.0f)
                    ->setExplodeable(10)
                    ->setSoundType(SOUND_METAL)
                    ->setCategory(ItemCategory::Decorations)
                    ->setDescriptionId("blockGold");
    ironBlock = (new MetalTile(42, 38 - 16))
                    ->init()
                    ->setDestroyTime(5.0f)
                    ->setExplodeable(10)
                    ->setSoundType(SOUND_METAL)
                    ->setCategory(ItemCategory::Decorations)
                    ->setDescriptionId("blockIron");
    stoneSlab = (new StoneSlabTile(43, true))
                    ->init()
                    ->setDestroyTime(2.0f)
                    ->setExplodeable(10)
                    ->setSoundType(SOUND_STONE)
                    ->setCategory(ItemCategory::Structures)
                    ->setDescriptionId("stoneSlab");
    stoneSlabHalf = (new StoneSlabTile(44, false))
                        ->init()
                        ->setDestroyTime(2.0f)
                        ->setExplodeable(10)
                        ->setSoundType(SOUND_STONE)
                        ->setCategory(ItemCategory::Structures)
                        ->setDescriptionId("stoneSlab");
    redBrick = (new Tile(45, 7, Material::stone))
                   ->init()
                   ->setDestroyTime(2.0f)
                   ->setExplodeable(10)
                   ->setSoundType(SOUND_STONE)
                   ->setCategory(ItemCategory::Structures)
                   ->setDescriptionId("brick");
    tnt = (new TntTile(46, 8))
              ->init()
              ->setDestroyTime(0.0f)
              ->setSoundType(SOUND_GRASS)
              ->setCategory(ItemCategory::Tools)
              ->setDescriptionId("tnt");
    bookshelf = (new BookshelfTile(47, 35))
                    ->init()
                    ->setDestroyTime(1.5f)
                    ->setSoundType(SOUND_WOOD)
                    ->setCategory(ItemCategory::Decorations)
                    ->setDescriptionId("bookshelf");
    mossStone = (new Tile(48, 36, Material::stone))
                    ->init()
                    ->setDestroyTime(2.0f)
                    ->setExplodeable(10)
                    ->setSoundType(SOUND_STONE)
                    ->setCategory(ItemCategory::Structures)
                    ->setDescriptionId("stoneMoss");
    obsidian = (new ObsidianTile(49, 37, false))
                   ->init()
                   ->setDestroyTime(10.0f)
                   ->setExplodeable(2000)
                   ->setSoundType(SOUND_STONE)
                   ->setCategory(ItemCategory::Structures)
                   ->setDescriptionId("obsidian");
    torch = (new TorchTile(50, 5 * 16))
                ->init()
                ->setDestroyTime(0.0f)
                ->setLightEmission(15 / 16.0f)
                ->setSoundType(SOUND_WOOD)
                ->setCategory(ItemCategory::Structures)
                ->setDescriptionId("torch");

    stairs_wood =
        (new StairTile(53, wood))->init()->setCategory(ItemCategory::Structures)->setDescriptionId("stairsWood");
    chest = (new ChestTile(54))
                ->init()
                ->setCategory(ItemCategory::Structures)
                ->setDestroyTime(2.5f)
                ->setSoundType(SOUND_WOOD)
                ->setDescriptionId("chest"); //->sendTileData();

    emeraldOre = (new OreTile(56, 16 * 3 + 2))
                     ->init()
                     ->setDestroyTime(3.0f)
                     ->setExplodeable(5)
                     ->setSoundType(SOUND_STONE)
                     ->setCategory(ItemCategory::Decorations)
                     ->setDescriptionId("oreDiamond");
    emeraldBlock = (new MetalTile(57, 40 - 16))
                       ->init()
                       ->setDestroyTime(5.0f)
                       ->setExplodeable(10)
                       ->setSoundType(SOUND_METAL)
                       ->setCategory(ItemCategory::Decorations)
                       ->setDescriptionId("blockDiamond");
    workBench = (new WorkbenchTile(58))
                    ->init()
                    ->setDestroyTime(2.5f)
                    ->setSoundType(SOUND_WOOD)
                    ->setCategory(ItemCategory::Structures)
                    ->setDescriptionId("workbench");
    crops = (new CropTile(59, 8 + 5 * 16))
                ->init()
                ->setDestroyTime(0.0f)
                ->setSoundType(SOUND_GRASS)
                ->setCategory(ItemCategory::Structures)
                ->setDescriptionId("crops"); //->sendTileData();
    // Their stages are in cells of terrain.png that MCPE leaves empty
    carrots = (new VegetableTile(141, 8 + 11 * 16, &Item::carrot))
                  ->init()
                  ->setDestroyTime(0.0f)
                  ->setSoundType(SOUND_GRASS)
                  ->setCategory(ItemCategory::Structures)
                  ->setDescriptionId("carrots");
    potatoes = (new VegetableTile(142, 12 + 11 * 16, &Item::potato))
                   ->init()
                   ->setDestroyTime(0.0f)
                   ->setSoundType(SOUND_GRASS)
                   ->setCategory(ItemCategory::Structures)
                   ->setDescriptionId("potatoes");
    beetroot = (new BeetrootTile(244, 8 + 12 * 16))
                   ->init()
                   ->setDestroyTime(0.0f)
                   ->setSoundType(SOUND_GRASS)
                   ->setCategory(ItemCategory::Structures)
                   ->setDescriptionId("beetroot");
    farmland = (new FarmTile(60))
                   ->init()
                   ->setDestroyTime(0.6f)
                   ->setSoundType(SOUND_GRAVEL)
                   ->setCategory(ItemCategory::Structures)
                   ->setDescriptionId("farmland");
    furnace = (new FurnaceTile(61, false))
                  ->init()
                  ->setDestroyTime(3.5f)
                  ->setSoundType(SOUND_STONE)
                  ->setCategory(ItemCategory::Structures)
                  ->setDescriptionId("furnace"); //.sendTileData();
    furnace_lit = (new FurnaceTile(62, true))
                      ->init()
                      ->setDestroyTime(3.5f)
                      ->setSoundType(SOUND_STONE)
                      ->setLightEmission(14 / 16.0f)
                      ->setCategory(ItemCategory::Structures)
                      ->setDescriptionId("furnace"); //.sendTileData();
    sign = (new SignTile(63, TileEntityType::Sign, true))
               ->init()
               ->setDestroyTime(1.0f)
               ->setSoundType(SOUND_WOOD)
               ->setCategory(ItemCategory::Decorations)
               ->setDescriptionId("sign"); //->sendTileData();
    door_wood = (new DoorTile(64, Material::wood))
                    ->init()
                    ->setDestroyTime(3.0f)
                    ->setSoundType(SOUND_WOOD)
                    ->setCategory(ItemCategory::Structures)
                    ->setDescriptionId("doorWood");
    ladder = (new LadderTile(65, 3 + 5 * 16))
                 ->init()
                 ->setDestroyTime(0.4f)
                 ->setSoundType(SOUND_WOOD)
                 ->setCategory(ItemCategory::Structures)
                 ->setDescriptionId("ladder");

    stairs_stone =
        (new StairTile(67, stoneBrick))->init()->setCategory(ItemCategory::Structures)->setDescriptionId("stairsStone");
    wallSign = (new SignTile(68, TileEntityType::Sign, false))
                   ->init()
                   ->setDestroyTime(1.0f)
                   ->setSoundType(SOUND_WOOD)
                   ->setCategory(ItemCategory::Decorations)
                   ->setDescriptionId("sign"); //->sendTileData();

    door_iron = (new DoorTile(71, Material::metal))
                    ->init()
                    ->setDestroyTime(5.0f)
                    ->setSoundType(SOUND_METAL)
                    ->setCategory(ItemCategory::Structures)
                    ->setDescriptionId("doorIron");

    redStoneOre = (new RedStoneOreTile(73, 16 * 3 + 3, false))
                      ->init()
                      ->setDestroyTime(3.0f)
                      ->setExplodeable(5)
                      ->setSoundType(SOUND_STONE)
                      ->setCategory(ItemCategory::Mechanisms)
                      ->setDescriptionId("oreRedstone");
    redStoneOre_lit = (new RedStoneOreTile(74, 16 * 3 + 3, true))
                          ->init()
                          ->setDestroyTime(3.0f)
                          ->setLightEmission(10 / 16.0f)
                          ->setExplodeable(5)
                          ->setSoundType(SOUND_STONE)
                          ->setCategory(ItemCategory::Mechanisms)
                          ->setDescriptionId("oreRedstone");

    topSnow = (new TopSnowTile(78, 16 * 4 + 2))
                  ->init()
                  ->setDestroyTime(0.1f)
                  ->setSoundType(SOUND_CLOTH)
                  ->setCategory(ItemCategory::Structures)
                  ->setDescriptionId("snow");
    ice = (new IceTile(79, 16 * 4 + 3))
              ->init()
              ->setDestroyTime(0.5f)
              ->setLightBlock(3)
              ->setSoundType(SOUND_GLASS)
              ->setCategory(ItemCategory::Structures)
              ->setDescriptionId("ice");
    snow = (new SnowTile(80, 16 * 4 + 2))
               ->init()
               ->setDestroyTime(0.2f)
               ->setSoundType(SOUND_CLOTH)
               ->setCategory(ItemCategory::Structures)
               ->setDescriptionId("snow");
    cactus = (new CactusTile(81, 16 * 4 + 6))
                 ->init()
                 ->setDestroyTime(0.4f)
                 ->setSoundType(SOUND_CLOTH)
                 ->setCategory(ItemCategory::Structures)
                 ->setDescriptionId("cactus");
    clay = (new ClayTile(82, 16 * 4 + 8))
               ->init()
               ->setDestroyTime(0.6f)
               ->setSoundType(SOUND_GRAVEL)
               ->setCategory(ItemCategory::Structures)
               ->setDescriptionId("clay");
    reeds = (new ReedTile(83, 16 * 4 + 9))
                ->init()
                ->setDestroyTime(0.0f)
                ->setSoundType(SOUND_GRASS)
                ->setCategory(ItemCategory::Structures)
                ->setDescriptionId("reeds");

    fence = (new FenceTile(85, 4))
                ->init()
                ->setDestroyTime(2.0f)
                ->setExplodeable(5)
                ->setSoundType(SOUND_WOOD)
                ->setCategory(ItemCategory::Structures)
                ->setDescriptionId("fence");

    netherrack = (new Tile(87, 7 + 6 * 16, Material::stone))
                     ->init()
                     ->setDestroyTime(0.4f)
                     ->setSoundType(SOUND_STONE)
                     ->setCategory(ItemCategory::Structures)
                     ->setDescriptionId("hellrock");
    //hellSand = (new HellSandTile(88, 8 + 6 * 16, Material::sand))->init()->setDestroyTime(0.5f)->setSoundType(SOUND_SAND)->setDescriptionId("hellsand");

    lightGem = (new LightGemTile(89, 9 + 16 * 6, Material::glass))
                   ->init()
                   ->setDestroyTime(0.3f)
                   ->setCategory(ItemCategory::Structures)
                   ->setSoundType(SOUND_GLASS)
                   ->setLightEmission(1.0f)
                   ->setDescriptionId("lightgem");
    invisible_bedrock = (new InvisibleTile(95, 0, Material::stone))
                            ->init()
                            ->setDestroyTime(-1)
                            ->setExplodeable(6000000)
                            ->setCategory(ItemCategory::Structures); //->setSoundType(SOUND_SILENT);
    trapdoor = (new TrapDoorTile(96, Material::wood))
                   ->init()
                   ->setDestroyTime(3.0f)
                   ->setSoundType(SOUND_WOOD)
                   ->setCategory(ItemCategory::Structures)
                   ->setDescriptionId("trapdoor"); //->sendTileData();

    stoneBrickSmooth =
        (new MultiTextureTile(98, (const int*)&STONE_BRICK_TEXTURES, STONE_BRICK_TEXTURE_COUNT, Material::stone))
            ->init()
            ->setDestroyTime(1.5f)
            ->setExplodeable(10)
            ->setSoundType(SOUND_STONE)
            ->setCategory(ItemCategory::Structures)
            ->setDescriptionId("stonebricksmooth");

    thinGlass = (new ThinFenceTile(102, 1 + 3 * 16, 4 + 9 * 16, Material::glass, false))
                    ->init()
                    ->setDestroyTime(0.3f)
                    ->setSoundType(SOUND_GLASS)
                    ->setCategory(ItemCategory::Structures)
                    ->setDescriptionId("thinGlass");
    melon = (new MelonTile(103))
                ->init()
                ->setDestroyTime(1.0f)
                ->setSoundType(SOUND_WOOD)
                ->setCategory(ItemCategory::FoodArmor)
                ->setDescriptionId("melon");
    melonStem = (new StemTile(105, Tile::melon))
                    ->init()
                    ->setDestroyTime(0.0f)
                    ->setSoundType(SOUND_WOOD)
                    ->setCategory(ItemCategory::FoodArmor)
                    ->setDescriptionId("melonStem"); //->sendTileData();
    fenceGate = (new FenceGateTile(107, 4))
                    ->init()
                    ->setDestroyTime(2.0f)
                    ->setExplodeable(5)
                    ->setSoundType(SOUND_WOOD)
                    ->setCategory(ItemCategory::Structures)
                    ->setDescriptionId("fenceGate"); //->sendTileData();
    stairs_brick = (new StairTile(108, Tile::redBrick))
                       ->init()
                       ->setCategory(ItemCategory::Structures)
                       ->setDescriptionId("stairsBrick"); //->sendTileData();

    stairs_stoneBrickSmooth = (new StairTile(109, Tile::stoneBrickSmooth))
                                  ->init()
                                  ->setCategory(ItemCategory::Structures)
                                  ->setDescriptionId("stairsStoneBrickSmooth"); //->sendTileData();
    netherBrick = (new Tile(112, 0 + 14 * 16, Material::stone))
                      ->init()
                      ->setDestroyTime(2.0f)
                      ->setExplodeable(10)
                      ->setSoundType(SOUND_STONE)
                      ->setCategory(ItemCategory::Structures)
                      ->setDescriptionId("netherBrick");
    stairs_netherBricks = (new StairTile(114, Tile::netherBrick))
                              ->init()
                              ->setCategory(ItemCategory::Structures)
                              ->setDescriptionId("stairsNetherBrick"); //->sendTileData();
    stairs_sandStone = (new StairTile(128, Tile::sandStone))
                           ->init()
                           ->setCategory(ItemCategory::Structures)
                           ->setDescriptionId("stairsSandStone"); //->sendTileData();

    quartzBlock = (new QuartzBlockTile(155))
                      ->init()
                      ->setSoundType(SOUND_STONE)
                      ->setDestroyTime(0.8f)
                      ->setCategory(ItemCategory::Structures)
                      ->setDescriptionId("quartzBlock");
    stairs_quartz = (new StairTile(156, Tile::quartzBlock))
                        ->init()
                        ->setCategory(ItemCategory::Structures)
                        ->setDescriptionId("stairsQuartz"); //->sendTileData();

    //
    // Special tiles for Pocket Edition is placed at high IDs
    //
    stonecutterBench = (new StonecutterTile(245))
                           ->init()
                           ->setDestroyTime(2.5f)
                           ->setSoundType(SOUND_STONE)
                           ->setCategory(ItemCategory::Structures)
                           ->setDescriptionId("stonecutter");
    glowingObsidian = (new ObsidianTile(246, 10 + 16 * 13, true))
                          ->init()
                          ->setDestroyTime(10.0f)
                          ->setLightEmission(14 / 16.0f)
                          ->setExplodeable(2000)
                          ->setSoundType(SOUND_STONE)
                          ->setCategory(ItemCategory::Structures)
                          ->setDescriptionId("glowingobsidian");
    netherReactor = (new NetherReactor(247, 10 + 14 * 16, Material::metal))
                        ->init()
                        ->setDestroyTime(3.0f)
                        ->setSoundType(SOUND_METAL)
                        ->setCategory(ItemCategory::Structures)
                        ->setDescriptionId("netherreactor");
    info_updateGame1 = (new Tile(248, 252, Material::dirt))
                           ->init()
                           ->setDestroyTime(1.0f)
                           ->setSoundType(SOUND_GRAVEL)
                           ->setCategory(ItemCategory::Structures)
                           ->setDescriptionId("info_update");
    info_updateGame2 = (new Tile(249, 253, Material::dirt))
                           ->init()
                           ->setDestroyTime(1.0f)
                           ->setSoundType(SOUND_GRAVEL)
                           ->setCategory(ItemCategory::Structures)
                           ->setDescriptionId("info_update");
    grass_carried = (new CarriedTile(253, 3, 12 * 16 + 12))
                        ->init()
                        ->setCategory(ItemCategory::Structures)
                        ->setDescriptionId("grass");
    info_reserved6 = (new Tile(255, Material::dirt))->init()->setCategory(ItemCategory::Structures);

    //
    // Stuff that need to be inited in a specific order (i.e. after the other tiles have been created)
    //
    fire = (FireTile*)(new FireTile(51, 1 * 16 + 15))
               ->init()
               ->setDestroyTime(0.0f)
               ->setLightEmission(1.0f)
               ->setSoundType(SOUND_WOOD)
               ->setCategory(ItemCategory::Structures)
               ->setDescriptionId("fire");

    //
    // Special case for certain items since they can have different icons
    // @note: Make sure those different items are handled in ItemInHandRenderer::renderItem
    //
    const std::vector<std::string> woods = {"oak", "spruce", "birch"};
    Item::items[cloth->id] =
        (new ClothTileItem(cloth->id - 256))->setCategory(ItemCategory::Decorations)->setDescriptionId("cloth");
    Item::items[treeTrunk->id] = (new AuxDataTileItem(treeTrunk->id - 256, treeTrunk))
                                     ->setVariantNames(woods)
                                     ->setCategory(ItemCategory::Structures)
                                     ->setDescriptionId("log");
    Item::items[stoneBrickSmooth->id] = (new AuxDataTileItem(stoneBrickSmooth->id - 256, stoneBrickSmooth))
                                            ->setVariantNames({"default", "mossy", "cracked"})
                                            ->setCategory(ItemCategory::Structures)
                                            ->setDescriptionId("stonebricksmooth");
    Item::items[stoneSlabHalf->id] = (new StoneSlabTileItem(stoneSlabHalf->id - 256))
                                         ->setCategory(ItemCategory::Structures)
                                         ->setDescriptionId("stoneSlab");
    Item::items[sapling->id] = (new SaplingTileItem(sapling->id - 256))
                                   ->setVariantNames(woods)
                                   ->setCategory(ItemCategory::Structures)
                                   ->setDescriptionId("sapling");
    Item::items[leaves->id] = (new LeafTileItem(leaves->id - 256))
                                  ->setVariantNames(woods)
                                  ->setCategory(ItemCategory::Decorations)
                                  ->setDescriptionId("leaves");
    Item::items[tallgrass->id] = (new AuxDataTileItem(tallgrass->id - 256, tallgrass))
                                     ->setVariantNames({"shrub", "grass", "grass", "fern"})
                                     ->setCategory(ItemCategory::Structures)
                                     ->setDescriptionId("tallgrass");
    Item::items[sandStone->id] = (new AuxDataTileItem(sandStone->id - 256, sandStone))
                                     ->setVariantNames({"default", "chiseled", "smooth"})
                                     ->setCategory(ItemCategory::Structures)
                                     ->setDescriptionId("sandStone");

    Item::items[quartzBlock->id] = (new AuxDataTileItem(quartzBlock->id - 256, quartzBlock))
                                       ->setVariantNames({"default", "chiseled", "lines"})
                                       ->setCategory(ItemCategory::Structures)
                                       ->setDescriptionId("quartzBlock");

    const int AllSides = 63, TopAndBottom = 3;
    for (Tile* tile : {dirt, calmLava, sand, obsidian, topSnow, snow, clay, netherrack, lightGem, glowingObsidian})
        tile->turnedSides = AllSides;
    for (Tile* tile : {grass, (Tile*)leaves, tnt, sandStone, stairs_sandStone})
        tile->turnedSides = TopAndBottom;

    for (int i = 0; i < 256; i++) {
        if (Tile::tiles[i] != nullptr) {
            if (Item::items[i] == nullptr) {
                Item::items[i] = new TileItem(i - 256);
                Item::items[i]->category = Tile::tiles[i]->category;
            }
            // Check for missing category
            if (Item::items[i]->category == -1)
                LOGE("Error: Missing category for tile {}: {}\n", tiles[i]->id, tiles[i]->getDescriptionId());
        }
    }
}

/*static*/
void Tile::teardownTiles() {
    for (int i = 0; i < 256; ++i)
        if (Tile::tiles[i]) {
            delete Tile::tiles[i];
            Tile::tiles[i] = nullptr;
        }
}

int Tile::transformToValidBlockId(int blockId) {
    return transformToValidBlockId(blockId, 0, 0, 0);
}

int Tile::transformToValidBlockId(int blockId, int x, int y, int z) {
    if (blockId != 0 && Tile::tiles[blockId] == nullptr)
        return (((x + y + z) & 1) == 1) ? Tile::info_updateGame1->id : Tile::info_updateGame2->id;
    return blockId;
}

Tile::Tile(int id, const Material* material)
    : tex(1),
      id(id),
      xx0(0),
      yy0(0),
      zz0(0),
      xx1(1),
      yy1(1),
      zz1(1),
      soundType(&Tile::SOUND_NORMAL),
      gravity(1.0f),
      material(material),
      friction(0.6f),
      category(-1),
      turnedSides(0),
      tmpBB(0, 0, 0, 1, 1, 1) {
    if (Tile::tiles[id]) {
        LOGE("Tile id {} is already used\n", id);
    }
}

Tile::Tile(int id, int tex, const Material* material)
    : tex(tex),
      id(id),
      xx0(0),
      yy0(0),
      zz0(0),
      xx1(1),
      yy1(1),
      zz1(1),
      soundType(&Tile::SOUND_NORMAL),
      gravity(1.0f),
      material(material),
      friction(0.6f),
      category(-1),
      turnedSides(0),
      tmpBB(0, 0, 0, 1, 1, 1) {
    if (Tile::tiles[id]) {
        LOGE("Tile id {} is already used\n", id);
    }
}

//Tile* sendTileData() {
//    Tile::sendTileData[id] = true;
//    return this;
//}

/*protected*/
Tile* Tile::setLightEmission(float f) {
    Tile::lightEmission[id] = (int)(Level::MAX_BRIGHTNESS * f);
    return this;
}

int Tile::getClosedSidesAt(LevelSource* level, int x, int y, int z) {
    return getClosedSides(level->getData(x, y, z));
}

/*public static*/
bool Tile::isFaceVisible(Level* level, int x, int y, int z, int f) {
    switch (f) {
    case Facing::DOWN: y--; break;
    case Facing::UP: y++; break;
    case Facing::NORTH: z--; break;
    case Facing::SOUTH: z++; break;
    case Facing::WEST: x--; break;
    case Facing::EAST: x++; break;
    }
    return !level->isSolidRenderTile(x, y, z);
}

/* private */
Tile* Tile::init() {
    Tile::tiles[id] = this;
    setShape(xx0, yy0, zz0, xx1, yy1, zz1); // @attn
    solid[id] = isSolidRender();
    lightBlock[id] = isSolidRender() ? 255 : 0;
    translucent[id] = !material->blocksLight();
    closesSides[id] = getClosedSides(0) != 0;
    return this;
}

/*public virtual*/
float Tile::getDestroyProgress(Player* player) {
    if (destroySpeed < 0) return 0;
    if (!player->canDestroy(this)) return 1 / destroySpeed / 100.0f;
    return (player->getDestroySpeed(this) / destroySpeed) / 30.0f;
}

/*public virtual*/
HitResult Tile::clip(Level* level, int xt, int yt, int zt, const Vec3& A, const Vec3& B) {
    updateShape(level, xt, yt, zt);

    Vec3 sub((float)xt, (float)yt, (float)zt);
    Vec3 a = A - sub; //a.add((float)-xt, (float)-yt, (float)-zt);
    Vec3 b = B - sub; //b.add((float)-xt, (float)-yt, (float)-zt);

    Vec3 xh0, xh1, yh0, yh1, zh0, zh1;

    bool bxh0 = a.clipX(b, xx0, xh0);
    bool bxh1 = a.clipX(b, xx1, xh1);

    bool byh0 = a.clipY(b, yy0, yh0);
    bool byh1 = a.clipY(b, yy1, yh1);

    bool bzh0 = a.clipZ(b, zz0, zh0);
    bool bzh1 = a.clipZ(b, zz1, zh1);

    //if (!containsX(xh0)) xh0 = NULL;
    if (!bxh0 || !containsX(xh0)) bxh0 = false;
    if (!bxh1 || !containsX(xh1)) bxh1 = false;
    if (!byh0 || !containsY(yh0)) byh0 = false;
    if (!byh1 || !containsY(yh1)) byh1 = false;
    if (!bzh0 || !containsZ(zh0)) bzh0 = false;
    if (!bzh1 || !containsZ(zh1)) bzh1 = false;
    Vec3* closest = nullptr;

    //if (xh0 != NULL && (closest == NULL || a.distanceToSqr(xh0) < a.distanceToSqr(closest))) closest = xh0;
    if (bxh0 && (closest == nullptr || a.distanceToSqr(xh0) < a.distanceToSqr(*closest))) closest = &xh0;
    if (bxh1 && (closest == nullptr || a.distanceToSqr(xh1) < a.distanceToSqr(*closest))) closest = &xh1;
    if (byh0 && (closest == nullptr || a.distanceToSqr(yh0) < a.distanceToSqr(*closest))) closest = &yh0;
    if (byh1 && (closest == nullptr || a.distanceToSqr(yh1) < a.distanceToSqr(*closest))) closest = &yh1;
    if (bzh0 && (closest == nullptr || a.distanceToSqr(zh0) < a.distanceToSqr(*closest))) closest = &zh0;
    if (bzh1 && (closest == nullptr || a.distanceToSqr(zh1) < a.distanceToSqr(*closest))) closest = &zh1;

    if (closest == nullptr) return HitResult();

    int face = -1;

    if (closest == &xh0) face = 4;
    if (closest == &xh1) face = 5;
    if (closest == &yh0) face = 0;
    if (closest == &yh1) face = 1;
    if (closest == &zh0) face = 2;
    if (closest == &zh1) face = 3;

    return HitResult(xt, yt, zt, face, closest->add((float)xt, (float)yt, (float)zt));
}

/*virtual*/
void Tile::spawnResources(Level* level, int x, int y, int z, int data, float odds) {
    if (level->isClientSide) return;

    int count = getResourceCount(&level->random);
    for (int i = 0; i < count; i++) {
        if (level->random.nextFloat() > odds) continue;
        int type = getResource(data, &level->random);
        if (type <= 0) continue;
        const float s = 0.7f;
        float xo = level->random.nextFloat() * s + (1 - s) * 0.5f;
        float yo = level->random.nextFloat() * s + (1 - s) * 0.5f;
        float zo = level->random.nextFloat() * s + (1 - s) * 0.5f;
        ItemEntity* item =
            new ItemEntity(level, x + xo, y + yo, z + zo, ItemInstance(type, 1, getSpawnResourcesAuxValue(data)));
        item->throwTime = 10;
        level->addEntity(item);
    }
}

void Tile::spawnResources(Level* level, int x, int y, int z, int data) {
    spawnResources(level, x, y, z, data, 1);
}

void Tile::popResource(Level* level, int x, int y, int z, const ItemInstance& itemInstance) {
    if (level->isClientSide || level->getLevelData()->getGameType() == GameType::Creative) return;

    float s = 0.7f;
    float xo = level->random.nextFloat() * s + (1 - s) * 0.5f;
    float yo = level->random.nextFloat() * s + (1 - s) * 0.5f;
    float zo = level->random.nextFloat() * s + (1 - s) * 0.5f;

    ItemEntity* item = new ItemEntity(level, x + xo, y + yo, z + zo, itemInstance);
    item->throwTime = 10;
    level->addEntity(item);
}

void Tile::destroy(Level* level, int x, int y, int z, int data) {}

bool Tile::isCubeShaped() {
    return true;
}

int Tile::getRenderShape() {
    return SHAPE_BLOCK;
}

CellLight Tile::getLight(LevelSource* level, int x, int y, int z) {
    return level->getLight(x, y, z);
}

bool Tile::shouldRenderFace(LevelSource* level, int x, int y, int z, int face) {
    if (face == 0 && y == -1) return false;
    // For fixed size worlds //@todo: external constants rather than magic numbers
    if (face == 2 && z == -1) return false;
    if (face == 3 && z == 256) return false;
    if (face == 4 && x == -1) return false;
    if (face == 5 && x == 256) return false;
    // Common
    if (face == 0 && yy0 > 0) return true;
    if (face == 1 && yy1 < 1) return true;
    if (face == 2 && zz0 > 0) return true;
    if (face == 3 && zz1 < 1) return true;
    if (face == 4 && xx0 > 0) return true;
    if (face == 5 && xx1 < 1) return true;
    Tile* t = Tile::tiles[level->getTile(x, y, z)];
    if (!t) return true;
    if (face == 1 && t->id == topSnow->id) return false;
    return !t->isSolidRender();
    //return (!level->isSolidRenderTile(x, y, z));
}

int Tile::getTexture(LevelSource* level, int x, int y, int z, int face) {
    return getTexture(face, level->getData(x, y, z));
}

int Tile::getTexture(int face, int data) {
    return getTexture(face);
}

int Tile::getTexture(int face) {
    return tex;
}

void Tile::addAABBs(Level* level, int x, int y, int z, const AABB* box, std::vector<AABB>& boxes) {
    AABB* aabb = getAABB(level, x, y, z);
    if (aabb != nullptr && box->intersects(*aabb)) {
        boxes.push_back(*aabb);
    }
}

AABB* Tile::getAABB(Level* level, int x, int y, int z) {
    tmpBB.x0 = x + xx0;
    tmpBB.y0 = y + yy0;
    tmpBB.z0 = z + zz0;
    tmpBB.x1 = x + xx1;
    tmpBB.y1 = y + yy1;
    tmpBB.z1 = z + zz1;
    return &tmpBB;
}

bool Tile::isSolidRender() {
    return true;
}

bool Tile::mayPick(int data, bool liquid) {
    return mayPick();
}

bool Tile::mayPick() {
    return true;
}

int Tile::getTickDelay() {
    return 10;
}

int Tile::getResourceCount(Random* random) {
    return 1;
}

int Tile::getResource(int data, Random* random) {
    return id;
}

bool Tile::isPathfindable(LevelSource* level, const TilePos& from, int x, int y, int z) {
    return !material->blocksMotion();
}

float Tile::getExplosionResistance(Entity* source) {
    return explosionResistance / 5.0f;
}

int Tile::getRenderLayer() {
    return Tile::RENDERLAYER_OPAQUE;
}

bool Tile::use(Level* level, int x, int y, int z, Player* player) {
    return false;
}

bool Tile::spawnBurnResources(Level* level, float x, float y, float z) {
    return false;
}

int Tile::getColor(LevelSource* level, int x, int y, int z) {
    return 0xffffff;
}

bool Tile::getSignal(LevelSource* level, int x, int y, int z) {
    return false;
}

bool Tile::getSignal(LevelSource* level, int x, int y, int z, int dir) {
    return false;
}

bool Tile::isSignalSource() {
    return false;
}

bool Tile::getDirectSignal(Level* level, int x, int y, int z, int dir) {
    return false;
}

void Tile::playerDestroy(Level* level, Player* player, int x, int y, int z, int data) {
    //player.awardStat(Stats.blockMined[id], 1);
    spawnResources(level, x, y, z, data);
}

bool Tile::canSurvive(Level* level, int x, int y, int z) {
    return true;
}

Tile* Tile::setDescriptionId(const std::string& id) {
    descriptionId = TILE_DESCRIPTION_PREFIX + id;
    return this;
}

std::string Tile::getName() const {
    return I18n::get(getDescriptionId() + ".name");
}

std::string Tile::getDescriptionId() const {
    return descriptionId;
}

Tile* Tile::setSoundType(const SoundType& soundType) {
    this->soundType = &soundType;
    return this;
}

Tile* Tile::setLightBlock(int i) {
    lightBlock[id] = i;
    return this;
}

Tile* Tile::setExplodeable(float explosionResistance) {
    this->explosionResistance = explosionResistance * 3;
    return this;
}

Tile* Tile::setDestroyTime(float destroySpeed) {
    this->destroySpeed = destroySpeed;
    if (explosionResistance < destroySpeed * 5) explosionResistance = destroySpeed * 5;
    return this;
}

void Tile::setTicking(bool tick) {
    shouldTick[id] = tick;
}

int Tile::getSpawnResourcesAuxValue(int data) {
    return 0;
}

bool Tile::containsX(const Vec3& v) {
    return v.y >= yy0 && v.y <= yy1 && v.z >= zz0 && v.z <= zz1;
}

bool Tile::containsY(const Vec3& v) {
    return v.x >= xx0 && v.x <= xx1 && v.z >= zz0 && v.z <= zz1;
}

bool Tile::containsZ(const Vec3& v) {
    return v.x >= xx0 && v.x <= xx1 && v.y >= yy0 && v.y <= yy1;
}

/*public*/
AABB Tile::getTileAABB(Level* level, int x, int y, int z) {
    return AABB(x + xx0, y + yy0, z + zz0, x + xx1, y + yy1, z + zz1);
}

/*public*/
void Tile::setShape(float x0, float y0, float z0, float x1, float y1, float z1) {
    this->xx0 = x0;
    this->yy0 = y0;
    this->zz0 = z0;
    this->xx1 = x1;
    this->yy1 = y1;
    this->zz1 = z1;
}

/*public*/
bool Tile::mayPlace(Level* level, int x, int y, int z, unsigned char face) {
    return mayPlace(level, x, y, z);
}

bool Tile::mayPlace(Level* level, int x, int y, int z) {
    int t = level->getTile(x, y, z);
    return t == 0 || Tile::tiles[t]->material->isReplaceable();
}

int Tile::getTextureTurn(int face, int x, int y, int z) const {
    if (!(turnedSides >> face & 1)) return 0;
    // The numbers are those of 0.11
    unsigned int hash = (unsigned int)x * 3129871 ^ (unsigned int)z * 116129781 ^ (unsigned int)y;
    hash = hash * hash * 42317861 + hash * 11;
    return hash >> 24 & 3;
}

Tile* Tile::setCategory(int category) {
    this->category = category;
    return this;
}
