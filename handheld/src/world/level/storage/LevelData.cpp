#include "LevelData.h"

#include <utility>

#include "../../Difficulty.h"
#include "../../../util/Mth.h"

LevelData::LevelData(const LevelSettings& settings, const std::string& levelName, int generatorVersion /*= -1*/)
    : levelName(levelName), seed(settings.getSeed()), gameType(settings.getGameType()) {
    if (settings.getDifficulty()) setDifficulty(*settings.getDifficulty());
    setRules(settings.getRules());
    if (generatorVersion >= 0) this->generatorVersion = generatorVersion;
}

LevelData::LevelData(const CompoundTag& tag) {
    getTagData(tag);
}

// Numbers of v1 have 4 bytes
void LevelData::v1_write(RakNet::BitStream& bitStream) {
    bitStream.Write(static_cast<int>(seed));
    bitStream.Write(xSpawn);
    bitStream.Write(ySpawn);
    bitStream.Write(zSpawn);
    bitStream.Write(static_cast<int>(time));
    bitStream.Write(static_cast<int>(sizeOnDisk));
    bitStream.Write(static_cast<int>(getEpochTimeS()));
    RakNet::RakString rakName = levelName.c_str();
    bitStream.Write(rakName);
}

void LevelData::v1_read(RakNet::BitStream& bitStream, int storageVersion) {
    this->storageVersion = storageVersion;
    int seed32 = 0, time32 = 0, sizeOnDisk32 = 0, lastPlayed32 = 0;
    bitStream.Read(seed32);
    bitStream.Read(xSpawn);
    bitStream.Read(ySpawn);
    bitStream.Read(zSpawn);
    bitStream.Read(time32);
    bitStream.Read(sizeOnDisk32);
    bitStream.Read(lastPlayed32);
    seed = seed32;
    time = time32;
    sizeOnDisk = sizeOnDisk32;
    lastPlayed = lastPlayed32;
    RakNet::RakString rakName;
    bitStream.Read(rakName);
    levelName = rakName.C_String();
}

CompoundTag LevelData::createTag() const {
    return createTagWith(loadedPlayerTag);
}

CompoundTag LevelData::createTag(const std::vector<Player*>& players) const {
    for (Player* player : players) {
        if (!player->isLocalPlayer()) continue;

        CompoundTag playerTag;
        player->saveWithoutId(playerTag);
        return createTagWith(std::move(playerTag));
    }
    // A dedicated server keeps the player that the world had
    return createTag();
}

CompoundTag LevelData::createTagWith(std::optional<CompoundTag> playerTag) const {
    CompoundTag tag;
    tag.putLong("RandomSeed", seed);
    tag.putInt("GameType", gameType);
    tag.putInt("SpawnX", xSpawn);
    tag.putInt("SpawnY", ySpawn);
    tag.putInt("SpawnZ", zSpawn);
    tag.putLong("Time", time);
    tag.putInt("DayCycleStopTime", stopTime);
    if (difficulty) tag.putInt("Difficulty", *difficulty);
    if (CompoundTag ruleTags = rules.save(); !ruleTags.isEmpty()) tag.put("Rules", std::move(ruleTags));
    tag.putLong("SizeOnDisk", sizeOnDisk);
    tag.putLong("LastPlayed", lastPlayed);
    tag.putString("LevelName", levelName);
    tag.putInt("StorageVersion", storageVersion);
    tag.putInt("Platform", 2);
    if (playerTag) tag.put("Player", *std::move(playerTag));
    return tag;
}

void LevelData::getTagData(const CompoundTag& tag) {
    seed = (long)tag.getLong("RandomSeed");
    setGameType(tag.getInt("GameType"));
    xSpawn = tag.getInt("SpawnX");
    ySpawn = tag.getInt("SpawnY");
    zSpawn = tag.getInt("SpawnZ");
    time = (long)tag.getLong("Time");
    stopTime = tag.contains("DayCycleStopTime") ? tag.getInt("DayCycleStopTime") : -1;
    if (tag.contains("Difficulty", TagType::Int)) setDifficulty(tag.getInt("Difficulty"));
    rules.load(tag.getCompound("Rules"));
    lastPlayed = tag.getLong("LastPlayed");
    sizeOnDisk = (int)tag.getLong("SizeOnDisk");
    levelName = tag.getString("LevelName");
    storageVersion = tag.getInt("StorageVersion");
    if (tag.contains("Player", TagType::Compound)) loadedPlayerTag = tag.getCompound("Player");
}

long LevelData::getSeed() const {
    return seed;
}

int LevelData::getXSpawn() const {
    return xSpawn;
}

int LevelData::getYSpawn() const {
    return ySpawn;
}

int LevelData::getZSpawn() const {
    return zSpawn;
}

long LevelData::getTime() const {
    return time;
}

long LevelData::getSizeOnDisk() const {
    return sizeOnDisk;
}

const std::optional<CompoundTag>& LevelData::getLoadedPlayerTag() const {
    return loadedPlayerTag;
}

void LevelData::setLoadedPlayerTo(Player* p) {
    if (playerDataVersion == 1) playerData.loadPlayer(p);
}

int LevelData::getDimension() {
    return dimension;
}

void LevelData::setSeed(long seed) {
    this->seed = seed;
}

void LevelData::setXSpawn(int xSpawn) {
    this->xSpawn = xSpawn;
}

void LevelData::setYSpawn(int ySpawn) {
    this->ySpawn = ySpawn;
}

void LevelData::setZSpawn(int zSpawn) {
    this->zSpawn = zSpawn;
}

void LevelData::setTime(long time) {
    this->time = time;
}

void LevelData::setSizeOnDisk(long sizeOnDisk) {
    this->sizeOnDisk = sizeOnDisk;
}

void LevelData::setLoadedPlayerTag(std::optional<CompoundTag> playerTag) {
    loadedPlayerTag = std::move(playerTag);
}

void LevelData::setDimension(int dimension) {
    this->dimension = dimension;
}

void LevelData::setSpawn(int xSpawn, int ySpawn, int zSpawn) {
    this->xSpawn = xSpawn;
    this->ySpawn = ySpawn;
    this->zSpawn = zSpawn;
}

std::string LevelData::getLevelName() const {
    return levelName;
}

void LevelData::setLevelName(const std::string& levelName) {
    this->levelName = levelName;
}

int LevelData::getGeneratorVersion() const {
    return generatorVersion;
}

void LevelData::setGeneratorVersion(int version) {
    this->generatorVersion = version;
}

int64_t LevelData::getLastPlayed() const {
    return lastPlayed;
}

void LevelData::setLastPlayed(int64_t time) {
    lastPlayed = time;
}

int LevelData::getStorageVersion() const {
    return storageVersion;
}

void LevelData::setStorageVersion(int version) {
    storageVersion = version;
}

int LevelData::getGameType() const {
    return gameType;
}

void LevelData::setGameType(int type) {
    gameType = type;
}

int LevelData::getDifficulty() const {
    return difficulty.value_or(Difficulty::NORMAL);
}

void LevelData::setDifficulty(int difficulty) {
    this->difficulty = Mth::clamp(difficulty, Difficulty::PEACEFUL, Difficulty::NIGHTMARE);
}

bool LevelData::getRule(WorldRule rule) const {
    return rule == WorldRule::DayCycle ? stopTime < 0 : rules.get(rule, gameType);
}

void LevelData::setRule(WorldRule rule, bool isOn) {
    if (rule != WorldRule::DayCycle)
        rules.set(rule, isOn, gameType);
    else if (isOn)
        stopTime = -1;
    else if (stopTime < 0)
        stopTime = AlwaysDayTime;
}

WorldRules LevelData::getRules() const {
    WorldRules all = rules;
    all.set(WorldRule::DayCycle, getRule(WorldRule::DayCycle), gameType);
    return all;
}

void LevelData::setRules(const WorldRules& rules) {
    for (const WorldRuleInfo& info : WorldRules::getAll())
        setRule(info.rule, rules.get(info.rule, gameType));
    setNotices(rules.getNotices());
}

bool LevelData::getSpawnMobs() const {
    return getRule(WorldRule::MobSpawning);
}

void LevelData::setSpawnMobs(bool doSpawn) {
    setRule(WorldRule::MobSpawning, doSpawn);
}

int LevelData::getStopTime() const {
    return stopTime;
}

void LevelData::setStopTime(int time) {
    stopTime = time;
}
