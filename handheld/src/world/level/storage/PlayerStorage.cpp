#include "PlayerStorage.h"

#include <cstdio>
#include <cstring>
#include <vector>

#include "FolderMethods.h"
#include "../../entity/player/Player.h"
#include "../../../nbt/CompoundTag.h"
#include "../../../nbt/NbtIo.h"
#include "../../../util/RakDataIO.h"

static const char Header[4] = {'P', 'L', 'R', '\0'};
static const int Version = 1;

PlayerStorage::PlayerStorage(const std::string& levelPath)
:	folder(levelPath + "/players")
{
}

std::string PlayerStorage::getFileName(const Player& player) const
{
	return folder + "/" + std::to_string(player.clientId) + ".dat";
}

void PlayerStorage::save(Player& player) const
{
	if (player.clientId == 0 || !createFolderIfNotExists(folder.c_str())) return;

	CompoundTag tag;
	player.saveWithoutId(&tag);
	// A guest that comes back is not in the bed
	tag.putBoolean("Sleeping", false);
	RakNet::BitStream stream;
	RakDataOutput output(stream);
	NbtIo::write(&tag, &output);
	tag.deleteChildren();
	const int size = stream.GetNumberOfBytesUsed();

	// A crash must not leave half a file instead of the old one
	const std::string fileName = getFileName(player);
	const std::string newFileName = fileName + "_new";
	FILE* file = fopen(newFileName.c_str(), "wb");
	if (!file) return;
	const bool written = fwrite(Header, sizeof(Header), 1, file) == 1
		&& fwrite(&Version, sizeof(Version), 1, file) == 1
		&& fwrite(&size, sizeof(size), 1, file) == 1
		&& fwrite(stream.GetData(), size, 1, file) == 1;
	if (fclose(file) != 0 || !written) {
		LOGE("Could not save the player %s\n", player.name.c_str());
		return;
	}
	remove(fileName.c_str());
	rename(newFileName.c_str(), fileName.c_str());
}

bool PlayerStorage::load(Player& player) const
{
	if (player.clientId == 0) return false;

	FILE* file = fopen(getFileName(player).c_str(), "rb");
	if (!file) return false;

	char header[sizeof(Header)];
	int version = 0, size = 0;
	const bool known = fread(header, sizeof(header), 1, file) == 1
		&& memcmp(header, Header, sizeof(Header)) == 0
		&& fread(&version, sizeof(version), 1, file) == 1
		&& version == Version
		&& fread(&size, sizeof(size), 1, file) == 1
		&& size > 0 && size <= getRemainingFileSize(file);
	std::vector<unsigned char> data(known ? size : 0);
	const bool complete = known && fread(data.data(), size, 1, file) == 1;
	fclose(file);
	if (!complete) return false;

	RakNet::BitStream stream(data.data(), size, false);
	RakDataInput input(stream);
	CompoundTag* tag = NbtIo::read(&input);
	if (!tag) return false;
	player.load(tag);
	tag->deleteChildren();
	delete tag;
	return true;
}
