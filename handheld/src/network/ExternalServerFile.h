#pragma once

#include <string>
#include <vector>

struct ExternalServer {
    int id;
    std::string name;
    std::string address;
    int port;
};

// The servers that the player added by address. The file has a line "id:name:address:port" for each.
class ExternalServerFile
{
public:
    void load(const std::string& path);

    const std::vector<ExternalServer>& getServers() const { return servers; }
    void add(const std::string& name, const std::string& address, int port);
    void remove(int id);

    // Neither the name nor the address is empty, the port exists, and the file can keep them
    static bool isValid(const std::string& name, const std::string& address, int port);
    static bool parse(const std::string& line, ExternalServer& out);
    static std::string format(const ExternalServer& server);

private:
    void save() const;

    std::string path;
    std::vector<ExternalServer> servers;
};
