#pragma once

#include "AppPlatform.h"
#include <cstring>
#include <map>
#include <string>

// Serves language files from memory
class LanguageAssets : public AppPlatform {
public:
    std::map<std::string, std::string> files;

    BinaryBlob readAssetFile(const std::string& path) override {
        const auto it = files.find(path);
        if (it == files.end()) return {};
        const auto& text = it->second;
        auto* bytes = new unsigned char[text.size()];
        std::memcpy(bytes, text.data(), text.size());
        return BinaryBlob(bytes, static_cast<unsigned int>(text.size()));
    }
#ifdef __APPLE__
    bool isSuperFast() override { return true; }
#endif
};
