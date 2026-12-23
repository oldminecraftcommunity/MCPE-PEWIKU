#include "ExternalServerFile.h"
#include "../util/StringUtils.h"
#include <algorithm>
#include <cstdlib>
#include <fstream>

void ExternalServerFile::load(const std::string& path) {
    this->path = path;
    servers.clear();
    std::ifstream file(path);
    ExternalServer server;
    for (std::string line; std::getline(file, line);)
        if (parse(Util::stringTrim(line), server)) servers.push_back(server);
}

void ExternalServerFile::save() const {
    std::ofstream file(path);
    for (const ExternalServer& server : servers)
        file << format(server) << '\n';
}

void ExternalServerFile::add(const std::string& name, const std::string& address, int port) {
    int id = 0;
    for (const ExternalServer& server : servers)
        id = (std::max)(id, server.id + 1);
    servers.push_back({id, name, address, port});
    save();
}

void ExternalServerFile::remove(int id) {
    servers.erase(
        std::remove_if(servers.begin(), servers.end(), [id](const ExternalServer& server) { return server.id == id; }),
        servers.end()
    );
    save();
}

bool ExternalServerFile::isValid(const std::string& name, const std::string& address, int port) {
    return !name.empty() && !address.empty() && address.find(':') == std::string::npos && port > 0 && port <= 65535;
}

bool ExternalServerFile::parse(const std::string& line, ExternalServer& out) {
    // The name can contain colons
    const size_t nameStart = line.find(':');
    const size_t portStart = line.rfind(':');
    if (nameStart == std::string::npos || portStart <= nameStart) return false;
    const size_t addressStart = line.rfind(':', portStart - 1);
    if (addressStart <= nameStart) return false;

    out.id = atoi(line.c_str());
    out.name = line.substr(nameStart + 1, addressStart - nameStart - 1);
    out.address = line.substr(addressStart + 1, portStart - addressStart - 1);
    out.port = atoi(line.c_str() + portStart + 1);
    return isValid(out.name, out.address, out.port);
}

std::string ExternalServerFile::format(const ExternalServer& server) {
    return std::to_string(server.id) + ':' + server.name + ':' + server.address + ':' + std::to_string(server.port);
}
