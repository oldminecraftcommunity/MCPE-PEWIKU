#include "ServerPlatform.h"
#include <fstream>
#include <iterator>
#ifdef WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

std::string getExecutableFolder() {
    char path[1024] = "";
#ifdef WIN32
    GetModuleFileNameA(nullptr, path, sizeof(path) - 1);
#else
    if (readlink("/proc/self/exe", path, sizeof(path) - 1) < 0) return ".";
#endif
    const std::string file(path);
    const size_t slash = file.find_last_of("/\\");
    return slash == std::string::npos ? "." : file.substr(0, slash);
}

} // namespace

ServerPlatform::ServerPlatform() : dataFolder(getExecutableFolder() + "/data/"), consoleCodePage(0) {
#ifdef WIN32
    consoleCodePage = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);
#endif
}

ServerPlatform::~ServerPlatform() {
#ifdef WIN32
    SetConsoleOutputCP(consoleCodePage);
#endif
}

BinaryBlob ServerPlatform::readAssetFile(const std::string& filename) {
    std::ifstream file((dataFolder + filename).c_str(), std::ios::binary);
    if (!file) return BinaryBlob();

    const std::string bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    unsigned char* data = new unsigned char[bytes.size()];
    std::copy(bytes.begin(), bytes.end(), data);
    return BinaryBlob(data, (unsigned int)bytes.size());
}
