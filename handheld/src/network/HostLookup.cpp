#include "HostLookup.h"
#include <mutex>
#include <thread>

// RakNet keeps the found address in a static buffer
static std::mutex lookupMutex;

HostLookup::HostLookup(const std::string& host, int port) : result(std::make_shared<Result>()) {
    std::shared_ptr<Result> result = this->result;
    std::thread([result, host, port] {
        std::lock_guard<std::mutex> lock(lookupMutex);
        result->found = result->address.FromStringExplicitPort(host.c_str(), (unsigned short)port) &&
                        result->address != RakNet::UNASSIGNED_SYSTEM_ADDRESS;
    }).detach();
}

const RakNet::SystemAddress* HostLookup::getAddress() const {
    return result->found ? &result->address : nullptr;
}
