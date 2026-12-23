#include "ChestTileEntity.h"
#include "../ChestTile.h"
#include "../StoneSlabTile.h"
#include "../../Level.h"
#include "../../LevelSettings.h"
#include "../../material/Material.h"
#include "../../../Facing.h"
#include "../../../entity/player/Player.h"
#include "../../../../SharedConstants.h"
#include "../../../../nbt/Tag.h"
#include "../../../../network/packet/EntityDataPacket.h"
#include "../../../../util/Mth.h"
#include <cstdlib>

constexpr int OpenDelay = 6;
constexpr int SyncInterval = 4 * SharedConstants::TicksPerSecond;
constexpr float LidSpeed = 0.1f;

ChestTileEntity::ChestTileEntity()
    : super(TileEntityType::Chest),
      FillingContainer(HalfSize, 0, ContainerType::CONTAINER, false),
      pair(nullptr),
      isMainHalf(true),
      isPairSaved(false),
      xPair(0),
      zPair(0),
      openCount(0),
      openness(0),
      oOpenness(0),
      openerId(0),
      openDelay(0),
      syncDelay(SyncInterval) {
    rendererId = TR_CHEST_RENDERER;
}

//
// Container
//
int ChestTileEntity::getContainerSize() const {
    return pair ? 2 * HalfSize : HalfSize;
}

int ChestTileEntity::getMaxStackSize() const {
    return Container::LARGE_MAX_STACK_SIZE;
}

std::string ChestTileEntity::getName() const {
    return pair ? "container.chestDouble" : "container.chest";
}

const ChestTileEntity::ItemList& ChestTileEntity::getSlotList(int& slot) const {
    const ChestTileEntity* main = isMainHalf ? this : pair;
    if (slot < HalfSize) return main->items;
    slot -= HalfSize;
    return main->pair->items;
}

bool ChestTileEntity::stillValid(Player* player) {
    if (level->getTileEntity(x, y, z) != this) return false;
    return player->distanceToSqr(x + 0.5f, y + 0.5f, z + 0.5f) <= 8 * 8;
}

//
// Saving
//
bool ChestTileEntity::shouldSave() {
    return true;
}

void ChestTileEntity::load(const CompoundTag& tag) {
    super::load(tag);
    loadPair(tag);

    const ListTag& list = tag.getList("Items");
    for (int i = 0; i < list.size(); i++) {
        const CompoundTag* itemTag = list.getCompound(i);
        if (!itemTag) continue;
        const int slot = itemTag->getByte("Slot") & 0xff;
        if (slot >= HalfSize) continue;
        if (!items[slot]) items[slot] = new ItemInstance();
        items[slot]->load(*itemTag);
    }
}

bool ChestTileEntity::save(CompoundTag& tag) {
    if (!super::save(tag)) return false;
    savePair(tag);

    ListTag list;
    for (int i = 0; i < HalfSize; i++) {
        if (!items[i] || items[i]->isNull()) continue;
        CompoundTag itemTag = items[i]->save();
        itemTag.putByte("Slot", (char)i);
        list.add(std::move(itemTag));
    }
    tag.put("Items", std::move(list));
    return true;
}

void ChestTileEntity::savePair(CompoundTag& tag) const {
    if (!isMainHalf || (!pair && !isPairSaved)) return;
    tag.putInt("pairx", xPair);
    tag.putInt("pairz", zPair);
}

void ChestTileEntity::loadPair(const CompoundTag& tag) {
    if (pair || !tag.contains("pairx")) return;
    isPairSaved = true;
    xPair = tag.getInt("pairx");
    zPair = tag.getInt("pairz");
}

Packet* ChestTileEntity::getUpdatePacket() {
    EntityDataPacket* packet = new EntityDataPacket(x, y, z);
    super::save(packet->data);
    savePair(packet->data);
    return packet;
}

void ChestTileEntity::onUpdatePacket(const CompoundTag& tag) {
    if (level->isClientSide) loadPair(tag);
}

//
// Pair
//
bool ChestTileEntity::canPairWith(TileEntity* other) const {
    if (!isType(other, TileEntityType::Chest)) return false;
    if (pair || static_cast<ChestTileEntity*>(other)->pair) return false;

    const int facing = getData();
    if (other->y != y || other->getData() != facing) return false;
    const bool isAlongX = facing == Facing::NORTH || facing == Facing::SOUTH;
    return std::abs(other->x - x) == (isAlongX ? 1 : 0) && std::abs(other->z - z) == (isAlongX ? 0 : 1);
}

void ChestTileEntity::pairWith(ChestTileEntity* second) {
    // The slots get other numbers
    closeMenus();
    second->closeMenus();
    pair = second;
    xPair = second->x;
    zPair = second->z;
    isPairSaved = false;
    second->pair = this;
    second->isMainHalf = false;
    second->isPairSaved = false;
    second->openCount = second->openDelay = 0;
}

void ChestTileEntity::unpair() {
    if (!pair) return;
    closeMenus();
    for (ChestTileEntity* half : {pair, this}) {
        half->pair = nullptr;
        half->isMainHalf = true;
    }
}

void ChestTileEntity::onNeighborChanged(int xSource, int ySource, int zSource) {
    TileEntity* other = level->getTileEntity(xSource, ySource, zSource);
    if (!canPairWith(other)) return;
    // The placed chest is the main half
    static_cast<ChestTileEntity*>(other)->pairWith(this);
    level->sendTileUpdated(xSource, ySource, zSource);
}

void ChestTileEntity::setRemoved() {
    closeMenus();
    unpair();
    super::setRemoved();
}

//
// Opening
//
bool ChestTileEntity::isBlocked() const {
    const int id = level->getTile(x, y + 1, z);
    Tile* above = Tile::tiles[id];
    if (!above || !above->material->isSolidBlocking()) return false;
    if (id == Tile::stoneSlabHalf->id) return (level->getData(x, y + 1, z) & StoneSlabTile::TOP_SLOT_BIT) == 0;
    return above->isCubeShaped();
}

bool ChestTileEntity::canOpen() const {
    return !isBlocked() && !(pair && pair->isBlocked());
}

void ChestTileEntity::openBy(const Player* player) {
    if (!isMainHalf) return pair->openBy(player);
    if (openDelay > 0) return;
    openerId = player->entityId;
    openDelay = OpenDelay;
    startOpen();
}

void ChestTileEntity::startOpen() {
    if (!isMainHalf) return pair->startOpen();
    // The host tells the guests
    if (!level->isClientSide) level->tileEvent(x, y, z, ChestTile::EVENT_SET_OPEN_COUNT, openCount + 1);
}

void ChestTileEntity::stopOpen() {
    if (!isMainHalf) return pair->stopOpen();
    if (!level->isClientSide) level->tileEvent(x, y, z, ChestTile::EVENT_SET_OPEN_COUNT, openCount - 1);
}

void ChestTileEntity::triggerEvent(int b0, int b1) {
    if (b0 == ChestTile::EVENT_SET_OPEN_COUNT) openCount = b1;
}

float ChestTileEntity::getOpenness(float a) const {
    return oOpenness + (openness - oOpenness) * a;
}

void ChestTileEntity::tick() {
    if (isPairSaved) {
        TileEntity* second = level->getTileEntity(xPair, y, zPair);
        if (canPairWith(second)) pairWith(static_cast<ChestTileEntity*>(second));
    }
    // For the guests who came after the opening
    if (!level->isClientSide && openCount > 0 && --syncDelay <= 0) {
        syncDelay = SyncInterval;
        level->tileEvent(x, y, z, ChestTile::EVENT_SET_OPEN_COUNT, openCount);
    }
    tickOpening();
    tickLid();
}

void ChestTileEntity::tickOpening() {
    if (openDelay == 0 || --openDelay > 0) return;

    // In the creative mode the lid only moves
    Entity* opener = level->getEntity(openerId);
    if (opener && opener->isPlayer() && opener->isAlive() && level->getLevelData()->getGameType() != GameType::Creative)
        static_cast<Player*>(opener)->openContainer(this);
    stopOpen();
}

void ChestTileEntity::tickLid() {
    oOpenness = openness;
    if (openCount > 0) {
        if (openness == 0) playLidSound("random.chestopen");
        openness = Mth::Min(openness + LidSpeed, 1.0f);
    } else if (openness > 0) {
        openness = Mth::Max(openness - LidSpeed, 0.0f);
        if (openness < 0.5f && oOpenness >= 0.5f) playLidSound("random.chestclosed");
    }
}

void ChestTileEntity::playLidSound(const std::string& name) {
    const float xc = (pair ? (x + pair->x) / 2.0f : x) + 0.5f;
    const float zc = (pair ? (z + pair->z) / 2.0f : z) + 0.5f;
    level->playSound(xc, y + 0.5f, zc, name, 0.5f, level->random.nextFloat() * 0.1f + 0.9f);
}
