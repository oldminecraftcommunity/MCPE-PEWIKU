#include "LevelData.h"

LevelData::LevelData()
:	playerDataVersion(-1),
	seed(0),
	xSpawn(128),

	ySpawn(64),
	zSpawn(128),
	time(0),
	lastPlayed(0),
	loadedPlayerTag(nullptr),
	dimension(Dimension::NORMAL),
	gameType(GameType::Default),
	storageVersion(0),
	generatorVersion(SharedConstants::GeneratorVersion)
{
	//LOGI("ctor 1: {}\n", static_cast<const void*>(this));
	spawnMobs = (gameType == GameType::Survival);
}

LevelData::LevelData( const LevelSettings& settings, const std::string& levelName, int generatorVersion /*= -1*/ )
:	playerDataVersion(-1),
	levelName(levelName),
	seed(settings.getSeed()),
	xSpawn(128),
	ySpawn(64),
	zSpawn(128),
	time(0),
	lastPlayed(0),
	loadedPlayerTag(nullptr),
	dimension(Dimension::NORMAL),
	gameType(settings.getGameType())
{
	//LOGI("ctor 2: {}\n", static_cast<const void*>(this));

	if (generatorVersion < 0)
		generatorVersion = SharedConstants::GeneratorVersion;

	this->generatorVersion = generatorVersion;
	spawnMobs = (gameType == GameType::Survival);
}

LevelData::LevelData( CompoundTag* tag )
:	playerDataVersion(-1),
	loadedPlayerTag(nullptr)
{
	//LOGI("ctor 3: {} ({})\n", static_cast<const void*>(this), static_cast<const void*>(tag));
	getTagData(tag);
}

LevelData::LevelData( const LevelData& rhs )
:	playerData(rhs.playerData),
	playerDataVersion(rhs.playerDataVersion),
	levelName(rhs.levelName),
	seed(rhs.seed),
	xSpawn(rhs.xSpawn),
	ySpawn(rhs.ySpawn),
	zSpawn(rhs.zSpawn),
	time(rhs.time),
	lastPlayed(rhs.lastPlayed),
	sizeOnDisk(rhs.sizeOnDisk),
	loadedPlayerTag(nullptr),
	dimension(rhs.dimension),
	gameType(rhs.gameType),
	storageVersion(rhs.storageVersion),
	stopTime(rhs.stopTime),
	spawnMobs(rhs.spawnMobs),
	generatorVersion(rhs.generatorVersion)
{
	//LOGI("c-ctor: {} ({})\n", static_cast<const void*>(this), static_cast<const void*>(&rhs));
	setPlayerTag(rhs.loadedPlayerTag);
	//PlayerData playerData;
}

LevelData& LevelData::operator=( const LevelData& rhs )
{
	//LOGI("as-op: {} ({})\n", static_cast<const void*>(this), static_cast<const void*>(&rhs));
	if (this != &rhs) {
		seed		= rhs.seed;
		gameType	= rhs.gameType;
		levelName	= rhs.levelName;
		xSpawn		= rhs.xSpawn;
		ySpawn		= rhs.ySpawn;
		zSpawn		= rhs.zSpawn;
		lastPlayed	= rhs.lastPlayed;
		sizeOnDisk	= rhs.sizeOnDisk;
		time		= rhs.time;
		stopTime	= rhs.stopTime;
		dimension	= rhs.dimension;
		spawnMobs	= rhs.spawnMobs;
		playerData  = rhs.playerData;
		playerDataVersion	= rhs.playerDataVersion;
		generatorVersion	= rhs.generatorVersion;
		storageVersion		= rhs.storageVersion;
		setPlayerTag(rhs.loadedPlayerTag);
	}

	return *this;
}

LevelData::~LevelData()
{
	//LOGI("dtor: {}\n", static_cast<const void*>(this));
	setPlayerTag(nullptr);
}

// Numbers of v1 have 4 bytes
void LevelData::v1_write( RakNet::BitStream& bitStream )
{
	bitStream.Write(static_cast<int>(seed));
	bitStream.Write(xSpawn);
	bitStream.Write(ySpawn);
	bitStream.Write(zSpawn);
	bitStream.Write(static_cast<int>(time));
	bitStream.Write(static_cast<int>(sizeOnDisk));
	bitStream.Write(static_cast<int>(getEpochTimeS()));
	RakNet::RakString rakName = levelName.c_str();
	bitStream.Write(rakName);
	//LOGI("WBS: {}, {}, {}, {}, {}, {}\n", seed, xSpawn, ySpawn, zSpawn, time, sizeOnDisk);
}

void LevelData::v1_read( RakNet::BitStream& bitStream, int storageVersion )
{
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
	//LOGI("RBS: {}, {}, {}, {}, {}, {}\n", seed, xSpawn, ySpawn, zSpawn, time, sizeOnDisk);
}

// Caller's responsibility to destroy this Tag
CompoundTag* LevelData::createTag()
{
	CompoundTag* tag = new CompoundTag();
	CompoundTag* player = loadedPlayerTag? (CompoundTag*)loadedPlayerTag->copy() : nullptr;
	setTagData(tag, player);
	return tag;
}

CompoundTag* LevelData::createTag( const std::vector<Player*>& players )
{
	for (Player* player : players) {
		if (!player->isLocalPlayer()) continue;

		CompoundTag* tag = new CompoundTag();
		CompoundTag* playerTag = new CompoundTag();
		player->saveWithoutId(playerTag);
		setTagData(tag, playerTag);
		return tag;
	}
	// A dedicated server keeps the player that the world had
	return createTag();
}

void LevelData::setTagData( CompoundTag* tag, CompoundTag* playerTag )
{
	if (!tag) return;
	tag->putLong("RandomSeed", seed);
	tag->putInt("GameType", gameType);
	tag->putInt("SpawnX", xSpawn);
	tag->putInt("SpawnY", ySpawn);
	tag->putInt("SpawnZ", zSpawn);
	tag->putLong("Time", time);
	tag->putInt("DayCycleStopTime", stopTime);
	tag->putLong("SizeOnDisk", sizeOnDisk);
	tag->putLong("LastPlayed", lastPlayed);
	tag->putString("LevelName", levelName);
	tag->putInt("StorageVersion", storageVersion);
	tag->putInt("Platform", 2);

	if (playerTag != nullptr) {
		tag->putCompound("Player", playerTag);
	}
}

void LevelData::getTagData( const CompoundTag* tag )
{
	if (!tag) return;
	seed = (long)tag->getLong("RandomSeed");
	gameType = tag->getInt("GameType");
	xSpawn = tag->getInt("SpawnX");
	ySpawn = tag->getInt("SpawnY");
	zSpawn = tag->getInt("SpawnZ");
	time = (long)tag->getLong("Time");
	stopTime = tag->contains("DayCycleStopTime") ? tag->getInt("DayCycleStopTime") : -1;
	lastPlayed = tag->getLong("LastPlayed");
	sizeOnDisk = (int)tag->getLong("SizeOnDisk");
	levelName = tag->getString("LevelName");
	storageVersion = tag->getInt("StorageVersion");

	spawnMobs = (gameType == GameType::Survival);

	if (tag->contains("Player", Tag::TAG_Compound)) {
		setPlayerTag(tag->getCompound("Player"));

		//dimension = loadedPlayerTag.getInt("Dimension");
	}
}

void LevelData::setPlayerTag( CompoundTag* tag )
{
	if (loadedPlayerTag) {
		loadedPlayerTag->deleteChildren();
		delete loadedPlayerTag;
		loadedPlayerTag = nullptr;
	}
	if (tag)
		loadedPlayerTag = (CompoundTag*)tag->copy();
}

long LevelData::getSeed() const
{
	return seed;
}

int LevelData::getXSpawn() const
{
	return xSpawn;
}

int LevelData::getYSpawn() const
{
	return ySpawn;
}

int LevelData::getZSpawn() const
{
	return zSpawn;
}

long LevelData::getTime() const
{
	return time;
}

long LevelData::getSizeOnDisk() const
{
	return sizeOnDisk;
}

CompoundTag* LevelData::getLoadedPlayerTag()
{
	return loadedPlayerTag;
}

void LevelData::setLoadedPlayerTo( Player* p )
{
	if (playerDataVersion == 1)
		playerData.loadPlayer(p);
}

int LevelData::getDimension()
{
	return dimension;
}

void LevelData::setSeed( long seed )
{
	this->seed = seed;
}

void LevelData::setXSpawn( int xSpawn )
{
	this->xSpawn = xSpawn;
}

void LevelData::setYSpawn( int ySpawn )
{
	this->ySpawn = ySpawn;
}

void LevelData::setZSpawn( int zSpawn )
{
	this->zSpawn = zSpawn;
}

void LevelData::setTime( long time )
{
	this->time = time;
}

void LevelData::setSizeOnDisk( long sizeOnDisk )
{
	this->sizeOnDisk = sizeOnDisk;
}

void LevelData::setLoadedPlayerTag( CompoundTag* playerTag )
{
	LOGI("set-p: {} ({} <- {})\n", static_cast<const void*>(this), static_cast<const void*>(loadedPlayerTag),
		 static_cast<const void*>(playerTag));
	if (loadedPlayerTag) {
		loadedPlayerTag->deleteChildren();
		delete loadedPlayerTag;
	}
	loadedPlayerTag = playerTag;
}

void LevelData::setDimension( int dimension )
{
	this->dimension = dimension;
}

void LevelData::setSpawn( int xSpawn, int ySpawn, int zSpawn )
{
	this->xSpawn = xSpawn;
	this->ySpawn = ySpawn;
	this->zSpawn = zSpawn;
}

std::string LevelData::getLevelName()
{
	return levelName;
}

void LevelData::setLevelName( const std::string& levelName )
{
	this->levelName = levelName;
}

int LevelData::getGeneratorVersion() const
{
	return generatorVersion;
}

void LevelData::setGeneratorVersion( int version )
{
	this->generatorVersion = version;
}

int64_t LevelData::getLastPlayed() const
{
	return lastPlayed;
}

void LevelData::setLastPlayed( int64_t time )
{
	lastPlayed = time;
}

int LevelData::getStorageVersion() const
{
	return storageVersion;
}

void LevelData::setStorageVersion( int version )
{
	storageVersion = version;
}

int LevelData::getGameType() const
{
	return gameType;
}

void LevelData::setGameType( int type )
{
	gameType = type;
	spawnMobs = (gameType == GameType::Survival);
}

bool LevelData::getSpawnMobs() const
{
	return spawnMobs;
}

void LevelData::setSpawnMobs( bool doSpawn )
{
	spawnMobs = doSpawn;
}

int LevelData::getStopTime() const
{
	return stopTime;
}

void LevelData::setStopTime( int time )
{
	stopTime = time;
}
