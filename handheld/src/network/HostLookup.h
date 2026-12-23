#pragma once

#include <raknet/RakNetTypes.h>
#include <atomic>
#include <memory>
#include <string>

// Finds the address of a host on another thread: a DNS request can take seconds
class HostLookup
{
public:
    HostLookup(const std::string& host, int port);

    // Null until the address is known
    const RakNet::SystemAddress* getAddress() const;

private:
    struct Result {
        std::atomic<bool> found{false};
        RakNet::SystemAddress address;
    };
    std::shared_ptr<Result> result;
};
