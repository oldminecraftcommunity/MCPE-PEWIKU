#pragma once

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "world/level/storage/ExternalFileLevelStorage.h"
#include "world/level/storage/LevelStorageSource.h"

// An empty folder that is there while a test runs
struct TestFolder {
    TestFolder() {
        std::filesystem::remove_all(path);
        std::filesystem::create_directory(path);
    }
    ~TestFolder() {
        std::error_code error;
        std::filesystem::remove_all(path, error);
    }

    // As if the owner did it some time ago or later
    void write(const std::string& name, const std::string& text) const {
        std::ofstream(path + '/' + name, std::ios::binary) << text;
        static int written = 0;
        std::filesystem::last_write_time(
            path + '/' + name, std::filesystem::file_time_type::clock::now() + std::chrono::seconds(++written)
        );
    }
    std::string read(const std::string& name) const {
        std::ifstream file(path + '/' + name);
        return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    }

    // Windows takes a moment to give back the name of a removed folder
    static std::string makeName() {
        static int count = 0;
        return "test_folder_" + std::to_string(++count);
    }

    const std::string path = makeName();
};

// The world in a folder, without the parts of ExternalFileLevelStorageSource that each program compiles itself
class OneWorld : public LevelStorageSource
{
public:
    explicit OneWorld(const std::string& folder) : folder(folder) {}

    std::string getName() override { return "one"; }
    bool getLevelData(const std::string&, LevelData& dest) override {
        return ExternalFileLevelStorage::readLevelData(folder, dest);
    }
    void setLevelData(const std::string&, LevelData& data) override {
        ExternalFileLevelStorage::saveLevelData(folder, data, nullptr);
    }
    std::string getLevelFolder(const std::string&) override { return folder; }
    LevelStorage* selectLevel(const std::string&, bool) override { return nullptr; }
    bool isNewLevelIdAcceptable(const std::string&) override { return true; }
    void clearAll() override {}
    void deleteLevel(const std::string&) override {}
    void renameLevel(const std::string&, const std::string&) override {}
    bool isConvertible(const std::string&) override { return false; }
    bool requiresConversion(const std::string&) override { return false; }
    bool convertLevel(const std::string&, ProgressListener*) override { return false; }

private:
    const std::string folder;
};
