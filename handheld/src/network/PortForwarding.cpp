#include "PortForwarding.h"
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include "../locale/I18n.h"
#ifndef _WIN32
#include <pthread.h>
#include <signal.h>
#endif

namespace {

// UPnP error codes
// Some routers answer it for a port forwarded by hand, others for any failure
const int ActionFailed = 501;
const int ConflictInMappingEntry = 718;
const int OnlyPermanentLeasesSupported = 725;

const int CloseWaitSeconds = 3;

// Some routers keep ports only until they are deleted
int addMapping(PortRouter& router, int port, const std::string& localAddress) {
    const int error = router.addMapping(port, localAddress, PortForwardingSteps::LeaseSeconds);
    return error == OnlyPermanentLeasesSupported ? router.addMapping(port, localAddress, 0) : error;
}

} // namespace

bool PortForwardingStatus::operator==(const PortForwardingStatus& other) const {
    return state == other.state && port == other.port && address == other.address && error == other.error;
}

std::string describePortForwarding(const PortForwardingStatus& status) {
    const std::string port = std::to_string(status.port);
    switch (status.state) {
    case PortForwardingStatus::Off: return "";
    case PortForwardingStatus::Opening: return I18n::format("multiplayer.upnp.opening", {port});
    case PortForwardingStatus::Open:
        return status.address.empty() ? I18n::format("multiplayer.upnp.openNoAddress", {port})
                                      : I18n::format("multiplayer.upnp.open", {status.address + ':' + port});
    case PortForwardingStatus::NoRouter: return I18n::get("multiplayer.upnp.noRouter");
    case PortForwardingStatus::NotConnected: return I18n::get("multiplayer.upnp.notConnected");
    case PortForwardingStatus::PrivateAddress: return I18n::get("multiplayer.upnp.privateAddress");
    case PortForwardingStatus::PortTaken: return I18n::format("multiplayer.upnp.portTaken", {port});
    case PortForwardingStatus::Failed:
        if (status.error == ActionFailed) return I18n::format("multiplayer.upnp.maybeTaken", {port});
        return I18n::format("multiplayer.upnp.failed", {std::to_string(status.error)});
    }
    return "";
}

PortForwardingSteps::Result PortForwardingSteps::open(PortRouter& router, int port) {
    Result result;
    PortForwardingStatus& status = result.status;
    status.port = port;
    std::string localAddress, externalAddress;
    switch (router.find(localAddress, externalAddress)) {
    case PortRouter::None: status.state = PortForwardingStatus::NoRouter; return result;
    case PortRouter::NotConnected: status.state = PortForwardingStatus::NotConnected; return result;
    case PortRouter::PrivateAddress:
        status.state = PortForwardingStatus::PrivateAddress;
        status.address = externalAddress;
        return result;
    case PortRouter::Connected: break;
    }

    const PortRouter::Mapping existing = router.getMapping(port);
    const bool isFromGame = existing.description == PortRouter::Description;
    if (!existing.localAddress.empty() && !isFromGame) {
        // Made by hand or by another program: some routers would let the game replace it, and closing would delete it
        if (existing.localAddress == localAddress) {
            status.state = PortForwardingStatus::Open;
            status.address = externalAddress;
        } else {
            status.state = PortForwardingStatus::PortTaken;
        }
        return result;
    }

    int error = addMapping(router, port, localAddress);
    if (error == ConflictInMappingEntry && isFromGame && existing.localAddress == localAddress) {
        // Left by this game when it closed without deleting it
        router.deleteMapping(port);
        error = addMapping(router, port, localAddress);
    }
    if (error == ConflictInMappingEntry) {
        status.state = PortForwardingStatus::PortTaken;
    } else if (error) {
        status.state = PortForwardingStatus::Failed;
        status.error = error;
    } else {
        status.state = PortForwardingStatus::Open;
        status.address = externalAddress;
        result.isAdded = true;
    }
    return result;
}

struct PortForwarding::Job {
    explicit Job(int port) : port(port) {
        status.state = PortForwardingStatus::Opening;
        status.port = port;
    }

    const int port;
    std::mutex mutex;
    std::condition_variable changed;
    bool isStopping = false;
    bool isFinished = false;
    PortForwardingStatus status;
};

PortForwarding::PortForwarding(RouterFactory makeRouter) : makeRouter(std::move(makeRouter)) {}

PortForwarding::~PortForwarding() {
    close();
    if (!closingJob) return;
    std::unique_lock<std::mutex> lock(closingJob->mutex);
    closingJob->changed.wait_for(lock, std::chrono::seconds(CloseWaitSeconds), [this] {
        return closingJob->isFinished;
    });
}

void PortForwarding::open(int port) {
    if (job && job->port == port) return;
    close();
    job = std::make_shared<Job>(port);
    std::thread(run, job, closingJob, makeRouter).detach();
}

void PortForwarding::close() {
    if (!job) return;
    {
        std::lock_guard<std::mutex> lock(job->mutex);
        job->isStopping = true;
    }
    job->changed.notify_all();
    closingJob = std::move(job);
}

PortForwardingStatus PortForwarding::getStatus() const {
    if (!job) return PortForwardingStatus();
    std::lock_guard<std::mutex> lock(job->mutex);
    return job->status;
}

bool PortForwarding::takeChange(PortForwardingStatus& status) {
    status = getStatus();
    if (status == lastTaken) return false;
    lastTaken = status;
    return true;
}

void PortForwarding::run(std::shared_ptr<Job> job, std::shared_ptr<Job> previous, RouterFactory makeRouter) {
#ifndef _WIN32
    // The router may close a connection that is still written to, and SIGPIPE would end the game
    sigset_t brokenPipe;
    sigemptyset(&brokenPipe);
    sigaddset(&brokenPipe, SIGPIPE);
    pthread_sigmask(SIG_BLOCK, &brokenPipe, nullptr);
#endif
    if (previous) {
        std::unique_lock<std::mutex> lock(previous->mutex);
        previous->changed.wait(lock, [&] { return previous->isFinished; });
    }
    previous.reset();

    std::unique_ptr<PortRouter> router = makeRouter();
    bool isAdded = false;
    std::unique_lock<std::mutex> lock(job->mutex);
    while (!job->isStopping) {
        lock.unlock();
        const PortForwardingSteps::Result opened = PortForwardingSteps::open(*router, job->port);
        isAdded = isAdded || opened.isAdded;
        lock.lock();
        job->status = opened.status;
        job->changed.wait_for(lock, std::chrono::seconds(PortForwardingSteps::RenewSeconds), [&] {
            return job->isStopping;
        });
    }
    lock.unlock();
    if (isAdded) router->deleteMapping(job->port);
    router.reset();

    lock.lock();
    job->isFinished = true;
    job->changed.notify_all();
}
