#pragma once

#include <functional>
#include <memory>
#include <string>

// What the router answered to the request to forward the host's port
struct PortForwardingStatus {
    enum State {
        Off,
        Opening,
        // Guests from the internet connect to `address`
        Open,
        // No router answered: it has no UPnP or it is off
        NoRouter,
        // The router has no internet connection
        NotConnected,
        // The router's own address is private: the provider's NAT or a second router, a port on it does not help
        PrivateAddress,
        // The router forwards the port elsewhere: to another device or by a rule made by hand
        PortTaken,
        // `error` is the UPnP error code
        Failed
    };

    State state = Off;
    int port = 0;
    // External IP address of the router, empty if it did not tell
    std::string address;
    int error = 0;

    bool operator==(const PortForwardingStatus& other) const;
    bool operator!=(const PortForwardingStatus& other) const { return !(*this == other); }
};

/// @return A line for the player, empty for Off
std::string describePortForwarding(const PortForwardingStatus& status);

// The requests to the router that forwarding a port needs, apart so that tests answer them without a router
class PortRouter
{
public:
    enum Found { None, Connected, PrivateAddress, NotConnected };
    struct Mapping {
        // Empty if the port goes nowhere
        std::string localAddress;
        std::string description;
    };
    // Marks the mappings that this game adds
    static constexpr const char* Description = "Pewiku";

    virtual ~PortRouter() = default;
    /// Looks for the router, takes a few seconds
    /// @param localAddress This computer's address in the router's network
    virtual Found find(std::string& localAddress, std::string& externalAddress) = 0;
    /// @param leaseSeconds 0 keeps the mapping until it is deleted
    /// @return 0 or a UPnP error code
    virtual int addMapping(int port, const std::string& localAddress, int leaseSeconds) = 0;
    virtual int deleteMapping(int port) = 0;
    virtual Mapping getMapping(int port) = 0;
};

namespace PortForwardingSteps {
// The router keeps the port this long without a renewal: a game that crashed does not hold it forever
const int LeaseSeconds = 3600;
const int RenewSeconds = LeaseSeconds / 3;

struct Result {
    PortForwardingStatus status;
    // Closing deletes only a mapping that this game added: a rule made by hand stays
    bool isAdded = false;
};

/// Finds the router and forwards the port to this computer
Result open(PortRouter& router, int port);
} // namespace PortForwardingSteps

// Keeps a UDP port of the router forwarded to this computer. The router is asked on another thread: finding it
// takes seconds
class PortForwarding
{
public:
    using RouterFactory = std::function<std::unique_ptr<PortRouter>()>;

    explicit PortForwarding(RouterFactory makeRouter);
    // Waits a few seconds for the port to close
    ~PortForwarding();

    /// Does nothing while this port is open or opening
    void open(int port);
    /// Returns at once, the port closes in the background
    void close();

    PortForwardingStatus getStatus() const;
    /// @return Whether the status changed since the last call; `status` gets the new one
    bool takeChange(PortForwardingStatus& status);

private:
    struct Job;
    static void run(std::shared_ptr<Job> job, std::shared_ptr<Job> previous, RouterFactory makeRouter);

    RouterFactory makeRouter;
    std::shared_ptr<Job> job;
    // The next job waits for it: deleting the old mapping must not come after adding the new one
    std::shared_ptr<Job> closingJob;
    PortForwardingStatus lastTaken;
};
