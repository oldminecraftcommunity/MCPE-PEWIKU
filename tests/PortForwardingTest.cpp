#include <doctest/doctest.h>

#include "LanguageAssets.h"
#include "locale/I18n.h"
#include "network/PortForwarding.h"
#include <chrono>
#include <map>
#include <mutex>
#include <thread>
#include <vector>

namespace {
// UPnP error codes
const int ConflictInMappingEntry = 718;
const int OnlyPermanentLeasesSupported = 725;

// The router and its list of ports, shared with PortForwarding's thread
struct Network {
    std::mutex mutex;
    PortRouter::Found found = PortRouter::Connected;
    std::string localAddress = "192.168.1.2";
    std::string externalAddress = "203.0.113.7";
    std::map<int, PortRouter::Mapping> mappings;
    bool isPermanentOnly = false;
    // Some routers refuse a port that already goes to the same computer
    bool refusesAnyTaken = false;
    int error = 0;
    std::vector<std::string> calls;

    std::vector<std::string> getCalls() {
        std::lock_guard<std::mutex> lock(mutex);
        return calls;
    }
    size_t countMappings() {
        std::lock_guard<std::mutex> lock(mutex);
        return mappings.size();
    }
};

class FakeRouter : public PortRouter
{
public:
    explicit FakeRouter(std::shared_ptr<Network> network) : network(network) {}

    Found find(std::string& localAddress, std::string& externalAddress) override {
        std::lock_guard<std::mutex> lock(network->mutex);
        localAddress = network->localAddress;
        externalAddress = network->externalAddress;
        return network->found;
    }

    int addMapping(int port, const std::string& localAddress, int leaseSeconds) override {
        std::lock_guard<std::mutex> lock(network->mutex);
        network->calls.push_back("add " + std::to_string(port) + " " + std::to_string(leaseSeconds));
        if (network->error) return network->error;
        if (network->isPermanentOnly && leaseSeconds != 0) return OnlyPermanentLeasesSupported;
        const auto taken = network->mappings.find(port);
        if (taken != network->mappings.end() &&
            (network->refusesAnyTaken || taken->second.localAddress != localAddress))
            return ConflictInMappingEntry;
        network->mappings[port] = {localAddress, Description};
        return 0;
    }

    int deleteMapping(int port) override {
        std::lock_guard<std::mutex> lock(network->mutex);
        network->calls.push_back("delete " + std::to_string(port));
        network->mappings.erase(port);
        return 0;
    }

    Mapping getMapping(int port) override {
        std::lock_guard<std::mutex> lock(network->mutex);
        const auto taken = network->mappings.find(port);
        return taken == network->mappings.end() ? Mapping() : taken->second;
    }

private:
    std::shared_ptr<Network> network;
};

PortForwardingSteps::Result openPort(Network& shared, int port = 19132) {
    std::shared_ptr<Network> network(&shared, [](Network*) {});
    FakeRouter router(network);
    return PortForwardingSteps::open(router, port);
}

PortForwarding::RouterFactory routerOf(std::shared_ptr<Network> network) {
    return [network] { return std::unique_ptr<PortRouter>(new FakeRouter(network)); };
}

// The status comes from another thread
bool waitFor(PortForwarding& forwarding, PortForwardingStatus::State state, int port) {
    for (int i = 0; i < 2000; ++i) {
        const PortForwardingStatus status = forwarding.getStatus();
        if (status.state == state && status.port == port) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return false;
}
} // namespace

TEST_CASE("PortForwarding opens the port with a lease and tells the external address") {
    Network network;
    const PortForwardingSteps::Result opened = openPort(network);
    CHECK(opened.status.state == PortForwardingStatus::Open);
    CHECK(opened.status.port == 19132);
    CHECK(opened.status.address == "203.0.113.7");
    CHECK(opened.isAdded);
    CHECK(network.mappings[19132].localAddress == "192.168.1.2");
    CHECK(network.calls == std::vector<std::string>{"add 19132 3600"});
}

TEST_CASE("PortForwarding tells why the router did not open the port") {
    Network network;
    SUBCASE("no router") {
        network.found = PortRouter::None;
        CHECK(openPort(network).status.state == PortForwardingStatus::NoRouter);
    }
    SUBCASE("no internet") {
        network.found = PortRouter::NotConnected;
        CHECK(openPort(network).status.state == PortForwardingStatus::NotConnected);
    }
    SUBCASE("a private address behind the provider's NAT") {
        network.found = PortRouter::PrivateAddress;
        network.externalAddress = "100.64.0.5";
        const PortForwardingStatus status = openPort(network).status;
        CHECK(status.state == PortForwardingStatus::PrivateAddress);
        CHECK(status.address == "100.64.0.5");
    }
    SUBCASE("an error") {
        network.error = 501;
        const PortForwardingStatus status = openPort(network).status;
        CHECK(status.state == PortForwardingStatus::Failed);
        CHECK(status.error == 501);
        CHECK(status.address.empty());
    }
    CHECK(network.mappings.empty());
}

TEST_CASE("PortForwarding asks for a permanent port if the router keeps only those") {
    Network network;
    network.isPermanentOnly = true;
    CHECK(openPort(network).status.state == PortForwardingStatus::Open);
    CHECK(network.calls == std::vector<std::string>{"add 19132 3600", "add 19132 0"});
}

TEST_CASE("PortForwarding leaves a port that goes to another computer") {
    Network network;
    network.mappings[19132] = {"192.168.1.5", "Pewiku"};
    CHECK(openPort(network).status.state == PortForwardingStatus::PortTaken);
    CHECK(network.mappings[19132].localAddress == "192.168.1.5");
}

TEST_CASE("PortForwarding takes back the port that the game left") {
    Network network;
    network.refusesAnyTaken = true;
    network.mappings[19132] = {"192.168.1.2", "Pewiku"};
    const PortForwardingSteps::Result opened = openPort(network);
    CHECK(opened.status.state == PortForwardingStatus::Open);
    CHECK(opened.isAdded);
    CHECK(network.calls == std::vector<std::string>{"add 19132 3600", "delete 19132", "add 19132 3600"});
}

TEST_CASE("PortForwarding leaves a rule made by hand") {
    Network network;
    SUBCASE("to this computer") {
        network.mappings[19132] = {"192.168.1.2", "Minecraft"};
        const PortForwardingSteps::Result opened = openPort(network);
        CHECK(opened.status.state == PortForwardingStatus::Open);
        CHECK(opened.status.address == "203.0.113.7");
        CHECK_FALSE(opened.isAdded);
    }
    SUBCASE("to another computer") {
        network.mappings[19132] = {"192.168.1.5", "Minecraft"};
        CHECK(openPort(network).status.state == PortForwardingStatus::PortTaken);
    }
    CHECK(network.calls.empty());
}

TEST_CASE("PortForwarding opens the port in the background and closes it") {
    std::shared_ptr<Network> network = std::make_shared<Network>();
    {
        PortForwarding forwarding(routerOf(network));
        PortForwardingStatus status;
        CHECK_FALSE(forwarding.takeChange(status));

        forwarding.open(19132);
        CHECK(forwarding.getStatus().state != PortForwardingStatus::Off);
        REQUIRE(waitFor(forwarding, PortForwardingStatus::Open, 19132));
        CHECK(forwarding.takeChange(status));
        CHECK(status.address == "203.0.113.7");
        CHECK_FALSE(forwarding.takeChange(status));

        // Already open
        forwarding.open(19132);
        forwarding.close();
        CHECK(forwarding.getStatus().state == PortForwardingStatus::Off);
    }
    // The destructor waited for the port to close
    CHECK(network->countMappings() == 0);
    CHECK(network->getCalls() == std::vector<std::string>{"add 19132 3600", "delete 19132"});
}

TEST_CASE("PortForwarding closes the old port before it opens a new one") {
    std::shared_ptr<Network> network = std::make_shared<Network>();
    {
        PortForwarding forwarding(routerOf(network));
        forwarding.open(19132);
        REQUIRE(waitFor(forwarding, PortForwardingStatus::Open, 19132));
        forwarding.open(19133);
        REQUIRE(waitFor(forwarding, PortForwardingStatus::Open, 19133));
    }
    CHECK(network->countMappings() == 0);
    CHECK(
        network->getCalls() ==
        std::vector<std::string>{"add 19132 3600", "delete 19132", "add 19133 3600", "delete 19133"}
    );
}

TEST_CASE("PortForwarding does not delete a port that it did not open") {
    std::shared_ptr<Network> network = std::make_shared<Network>();
    SUBCASE("to another computer") {
        network->mappings[19132] = {"192.168.1.5", "Pewiku"};
        {
            PortForwarding forwarding(routerOf(network));
            forwarding.open(19132);
            REQUIRE(waitFor(forwarding, PortForwardingStatus::PortTaken, 19132));
        }
        CHECK(network->getCalls() == std::vector<std::string>{"add 19132 3600"});
    }
    SUBCASE("made by hand") {
        network->mappings[19132] = {"192.168.1.2", "Minecraft"};
        {
            PortForwarding forwarding(routerOf(network));
            forwarding.open(19132);
            REQUIRE(waitFor(forwarding, PortForwardingStatus::Open, 19132));
        }
        CHECK(network->getCalls().empty());
    }
    CHECK(network->countMappings() == 1);
}

TEST_CASE("PortForwarding hints at a rule made by hand when the router refuses the port") {
    LanguageAssets assets;
    assets.files["lang/en_US.lang"] =
        "multiplayer.upnp.failed=Error %s\nmultiplayer.upnp.maybeTaken=Port %s may be taken\n";
    I18n::loadLanguage(&assets, "en_US");

    PortForwardingStatus status;
    status.state = PortForwardingStatus::Failed;
    status.port = 19132;
    status.error = 501;
    CHECK(describePortForwarding(status) == "Port 19132 may be taken");
    status.error = 402;
    CHECK(describePortForwarding(status) == "Error 402");
}
