#if !defined(DEMO_MODE) && !defined(APPLE_DEMO_PROMOTION)

#include "LevelData.h"
#include "ExternalFileLevelStorageSource.h"
#include "ExternalFileLevelStorage.h"
#include "FolderMethods.h"
#include "../../../platform/file.h"
#include "../../../util/StringUtils.h"
#include <cctype>
#include <cstdio>
#include <sys/types.h>

ExternalFileLevelStorageSource::ExternalFileLevelStorageSource(const std::string& externalPath, const std::string& temporaryFilesPath)
:	_hasTempDirectory(temporaryFilesPath != externalPath)
{
#ifndef STANDALONE_SERVER
	const char* p0 = "/games";
	const char* p1 = "/com.mojang";
	const char* p2 = "/minecraftWorlds";
	const char* tree[] = {
		p0, p1, p2
	};

	int treeLength = sizeof(tree) / sizeof(tree[0]);

	createTree(externalPath.c_str(), tree, treeLength);
	
	if (hasTempDirectory())
		createTree(temporaryFilesPath.c_str(), tree, treeLength);

	basePath = externalPath + p0 + p1 + p2;
	tmpBasePath = temporaryFilesPath + p0 + p1 + p2;
#else
	basePath = externalPath;
	tmpBasePath = temporaryFilesPath;
#endif
	cachePath = tmpBasePath + "/_LevelCache";
	createFolderIfNotExists(cachePath.c_str());
}

void ExternalFileLevelStorageSource::addLevelSummaryIfExists(LevelSummaryList& dest, const char* dirName)
{
	std::string directory = basePath;
	directory += "/";
	directory += dirName;

	LevelData levelData;

	if (ExternalFileLevelStorage::readLevelData(directory, levelData))
	{
		LevelSummary summary;
		summary.id = dirName;
		summary.name = levelData.levelName;
		summary.lastPlayed = levelData.getLastPlayed();
		summary.sizeOnDisk = 0;
		for (const char* file : {"level.dat", "level.dat_old", "player.dat", "chunks.dat", "entities.dat"}) {
			const int size = getFileSize((directory + "/" + file).c_str());
			if (size > 0) summary.sizeOnDisk += size;
		}
		summary.gameType = levelData.getGameType();

		dest.push_back(summary);
	}
}

void ExternalFileLevelStorageSource::getLevelList(LevelSummaryList& dest)
{
#ifdef WIN32

	WIN32_FIND_DATAA fileData;
	HANDLE hFind;

	std::string searchString = basePath;
	searchString += "/*";

	hFind = FindFirstFileA(searchString.c_str(), &fileData);
	if (hFind != INVALID_HANDLE_VALUE)  {
		do {
			if (fileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
				addLevelSummaryIfExists(dest, fileData.cFileName);

		} while (FindNextFileA(hFind, &fileData));
		FindClose(hFind);
	} 


#else
	DIR *dp;
	struct dirent *dirp;
	if((dp  = opendir(basePath.c_str())) == NULL) {
		LOGI("Error listing base folder %s: %d", basePath.c_str(), _errno());
		return;
	}

	while ((dirp = readdir(dp)) != NULL) {
		if (dirp->d_type == DT_DIR)
		{
			addLevelSummaryIfExists(dest, dirp->d_name);
		}
	}
	closedir(dp);
#endif

}

LevelStorage* ExternalFileLevelStorageSource::selectLevel(const std::string& levelId, bool createPlayerDir) {
	return new ExternalFileLevelStorage(levelId, getFullPath(levelId));
}

void ExternalFileLevelStorageSource::deleteLevel( const std::string& levelId )
{
	std::string path = getFullPath(levelId);
	if (!DeleteDirectory(path)) { // If we couldn't delete whole folder, try to remove chunks..
		remove((path + "/chunks.dat").c_str());
		remove((path + "/player.dat").c_str());
		remove((path + "/level.dat").c_str());
	}
}

void ExternalFileLevelStorageSource::renameLevel( const std::string& oldLevelId_, const std::string& newLevelName_ )
{
#define _renFULLPATH(s) ((basePath + "/" + s).c_str())
    std::string oldFolder = getFullPath(oldLevelId_);

	if (_access(oldFolder.c_str(), 0) != 0) {
		LOGI("Couldn't access %s\n", oldFolder.c_str());
		return;
	}

	std::string levelId = createUniqueLevelId(newLevelName_);

	bool couldRename = rename(_renFULLPATH(oldLevelId_), _renFULLPATH(levelId)) == 0;
	if (!couldRename) // != 0: fail
		levelId = oldLevelId_; // Try to rewrite the level name anyway

	// Rename the level name and write back to file
	LevelData levelData;
	ExternalFileLevelStorage::readLevelData(_renFULLPATH(levelId), levelData);
	levelData.setLevelName(newLevelName_);
	ExternalFileLevelStorage::saveLevelData(_renFULLPATH(levelId), levelData, NULL);
}

std::string ExternalFileLevelStorageSource::getName()
{
	return "External File Level Storage";
}

bool ExternalFileLevelStorageSource::getLevelData( const std::string& levelId, LevelData& dest )
{
	return ExternalFileLevelStorage::readLevelData(getFullPath(levelId), dest);
}

void ExternalFileLevelStorageSource::setLevelData( const std::string& levelId, LevelData& data )
{
	ExternalFileLevelStorage::saveLevelData(getFullPath(levelId), data, NULL);
}

bool ExternalFileLevelStorageSource::isNewLevelIdAcceptable( const std::string& levelId )
{
	// Windows reserves these names for devices
	const std::string name = Util::toLower(levelId);
	for (const char* device : {"con", "prn", "aux", "nul"})
		if (name == device) return false;
	if (name.length() == 4 && isdigit((unsigned char)name[3]) && (name.compare(0, 3, "com") == 0 || name.compare(0, 3, "lpt") == 0))
		return false;
	return !exists(getFullPath(levelId).c_str());
}

std::string ExternalFileLevelStorageSource::getFullPath(const std::string& levelId) {
    return ((TempLevelId == levelId)? tmpBasePath : basePath) + "/" + levelId;
}

void ExternalFileLevelStorageSource::storeToCache(LevelData* data, const std::string& levelId) {
}

void ExternalFileLevelStorageSource::loadFromCache(LevelData* data, const std::string& levelId) {
}

void ExternalFileLevelStorageSource::clearCache() {
}


#endif /*DEMO_MODE*/
