#include "SaveFile.h"

#include <algorithm>
#include <cstdio>
#include <utility>

#include "FolderMethods.h"
#include "../../../platform/log.h"

SaveFile::SaveFile(std::string path, std::string_view signature, Check isWhole)
    : path(std::move(path)), backupPath(this->path + "_old"), signature(signature), isWhole(isWhole) {}

SaveFile::Content SaveFile::read() const {
    Content content = readFrom(path);
    if (isWhole(content)) return content;

    Content backup = readFrom(backupPath);
    if (isWhole(backup)) {
        LOGW("{} is damaged or missing, its backup is used\n", path);
        return backup;
    }
    if (exists()) LOGE("{} and its backup are damaged, a part of the world is lost\n", path);
    return content;
}

void SaveFile::save(int version, std::span<const unsigned char> data) const {
    const std::string newPath = path + "_new";
    if (!writeTo(newPath, version, data)) {
        LOGE("Could not write {}\n", newPath);
        ::remove(newPath.c_str());
        return;
    }

    if (isWhole(readFrom(path))) {
        ::remove(backupPath.c_str());
        if (rename(path.c_str(), backupPath.c_str()) != 0) {
            LOGE("Could not move {} to {}\n", path, backupPath);
            return;
        }
    }
    ::remove(path.c_str());
    if (rename(newPath.c_str(), path.c_str()) != 0) LOGE("Could not move {} to {}\n", newPath, path);
}

bool SaveFile::exists() const {
    return ::exists(path.c_str()) || ::exists(backupPath.c_str());
}

void SaveFile::remove() const {
    // The backup first: alone it would bring the file back
    ::remove(backupPath.c_str());
    ::remove(path.c_str());
}

SaveFile::Content SaveFile::readFrom(const std::string& name) const {
    Content content;
    FILE* file = fopen(name.c_str(), "rb");
    if (!file) return content;

    std::string start(signature.size(), '\0');
    int size = 0;
    if (fread(start.data(), 1, start.size(), file) == start.size() && start == signature &&
        fread(&content.version, sizeof(content.version), 1, file) == 1 && fread(&size, sizeof(size), 1, file) == 1 &&
        size > 0) {
        content.data.resize((std::min)(size, getRemainingFileSize(file)));
        content.data.resize(fread(content.data.data(), 1, content.data.size(), file));
        content.isComplete = content.data.size() == static_cast<std::size_t>(size);
    }
    fclose(file);
    return content;
}

bool SaveFile::writeTo(const std::string& name, int version, std::span<const unsigned char> data) const {
    FILE* file = fopen(name.c_str(), "wb");
    if (!file) return false;

    const int size = static_cast<int>(data.size());
    const bool written = fwrite(signature.data(), 1, signature.size(), file) == signature.size() &&
                         fwrite(&version, sizeof(version), 1, file) == 1 && fwrite(&size, sizeof(size), 1, file) == 1 &&
                         fwrite(data.data(), 1, data.size(), file) == data.size();
    // A full disk can show only here
    return fclose(file) == 0 && written;
}
