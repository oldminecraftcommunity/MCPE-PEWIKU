#include "UpnpRouter.h"
#include <cstdint>
#include <vector>
#include <miniupnpc/miniupnpc.h>
#include <miniupnpc/upnpcommands.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#else
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#endif

namespace {

const int DiscoverMilliseconds = 2000;
const char* const Protocol = "UDP";

bool isPrivate(in_addr address) {
    const uint32_t value = ntohl(address.s_addr);
    return (value >> 24) == 10 || (value >> 20) == 0xac1 || (value >> 16) == 0xc0a8;
}

// Not reachable from the internet: private, the provider's NAT (100.64.0.0/10), link-local and the like
bool isReserved(const char* text) {
    in_addr address;
    if (inet_pton(AF_INET, text, &address) != 1) return false;
    const uint32_t value = ntohl(address.s_addr);
    return isPrivate(address) || (value >> 24) == 0 || (value >> 24) == 127 || (value >> 22) == (100 << 2 | 1) ||
           (value >> 16) == 0xa9fe;
}

void addPrivate(std::vector<std::string>& addresses, const sockaddr* address) {
    if (!address || address->sa_family != AF_INET) return;
    const in_addr ip = reinterpret_cast<const sockaddr_in*>(address)->sin_addr;
    char text[INET_ADDRSTRLEN] = "";
    if (!isPrivate(ip) || !inet_ntop(AF_INET, &ip, text, sizeof text)) return;
    for (const std::string& known : addresses)
        if (known == text) return;
    addresses.push_back(text);
}

// Addresses of the networks where the router can be. A VPN may take the default route, and the search for the
// router would go into the tunnel
std::vector<std::string> findLocalAddresses() {
    std::vector<std::string> addresses;
#ifdef _WIN32
    std::vector<unsigned char> buffer;
    ULONG size = 16 * 1024, result = ERROR_BUFFER_OVERFLOW;
    const ULONG flags =
        GAA_FLAG_INCLUDE_GATEWAYS | GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER;
    for (int attempt = 0; attempt < 3 && result == ERROR_BUFFER_OVERFLOW; ++attempt) {
        buffer.resize(size);
        result = GetAdaptersAddresses(
            AF_INET, flags, nullptr, reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buffer.data()), &size
        );
    }
    if (result != NO_ERROR) return addresses;
    for (const IP_ADAPTER_ADDRESSES* adapter = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buffer.data()); adapter;
         adapter = adapter->Next) {
        // The router is the gateway of its network
        if (adapter->OperStatus != IfOperStatusUp || !adapter->FirstGatewayAddress) continue;
        for (const IP_ADAPTER_UNICAST_ADDRESS* unicast = adapter->FirstUnicastAddress; unicast; unicast = unicast->Next)
            addPrivate(addresses, unicast->Address.lpSockaddr);
    }
#else
    ifaddrs* list = nullptr;
    if (getifaddrs(&list) != 0) return addresses;
    const unsigned int needed = IFF_UP | IFF_RUNNING | IFF_MULTICAST;
    for (const ifaddrs* item = list; item; item = item->ifa_next) {
        // Tunnels are point to point
        if ((item->ifa_flags & needed) != needed || (item->ifa_flags & (IFF_LOOPBACK | IFF_POINTOPOINT))) continue;
        addPrivate(addresses, item->ifa_addr);
    }
    freeifaddrs(list);
#endif
    return addresses;
}

class UpnpRouter : public PortRouter
{
public:
    UpnpRouter() {
#ifdef _WIN32
        // RakNet may shut down sockets while the port is still being closed
        WSADATA winsock;
        hasWinsock = WSAStartup(MAKEWORD(2, 2), &winsock) == 0;
#endif
    }

    ~UpnpRouter() override {
        freeUrls();
#ifdef _WIN32
        if (hasWinsock) WSACleanup();
#endif
    }

    Found find(std::string& localAddress, std::string& externalAddress) override {
        // The interface of the default route is the last guess
        std::vector<std::string> interfaces = findLocalAddresses();
        interfaces.push_back("");
        for (const std::string& interfaceAddress : interfaces) {
            const int igd = discover(interfaceAddress, localAddress, externalAddress);
            if (igd == UPNP_PRIVATEIP_IGD) return PrivateAddress;
            if (igd == UPNP_DISCONNECTED_IGD) return NotConnected;
            if (igd == UPNP_CONNECTED_IGD) return Connected;
        }
        return None;
    }

    int addMapping(int port, const std::string& localAddress, int leaseSeconds) override {
        if (!hasUrls) return UPNPCOMMAND_INVALID_ARGS;
        const std::string portText = std::to_string(port), lease = std::to_string(leaseSeconds);
        return UPNP_AddPortMapping(
            urls.controlURL, data.first.servicetype, portText.c_str(), portText.c_str(), localAddress.c_str(),
            Description, Protocol, nullptr, lease.c_str()
        );
    }

    int deleteMapping(int port) override {
        if (!hasUrls) return UPNPCOMMAND_INVALID_ARGS;
        const std::string portText = std::to_string(port);
        return UPNP_DeletePortMapping(urls.controlURL, data.first.servicetype, portText.c_str(), Protocol, nullptr);
    }

    Mapping getMapping(int port) override {
        Mapping mapping;
        if (!hasUrls) return mapping;
        const std::string portText = std::to_string(port);
        char client[16] = "", localPort[6] = "", description[80] = "", enabled[4] = "", lease[16] = "";
        const int result = UPNP_GetSpecificPortMappingEntry(
            urls.controlURL, data.first.servicetype, portText.c_str(), Protocol, nullptr, client, localPort,
            description, enabled, lease
        );
        if (result == UPNPCOMMAND_SUCCESS) {
            mapping.localAddress = client;
            mapping.description = description;
        }
        return mapping;
    }

private:
    /// @param interfaceAddress Empty for the interface of the default route
    /// @return What UPNP_GetValidIGD found
    int discover(const std::string& interfaceAddress, std::string& localAddress, std::string& externalAddress) {
        freeUrls();
        int error = 0;
        UPNPDev* devices = upnpDiscover(
            DiscoverMilliseconds, interfaceAddress.empty() ? nullptr : interfaceAddress.c_str(), nullptr,
            UPNP_LOCAL_PORT_ANY, 0, 2, &error
        );
        if (!devices) return UPNP_NO_IGD;
        char lan[64] = "", wan[64] = "";
        int igd = UPNP_GetValidIGD(devices, &urls, &data, lan, sizeof lan, wan, sizeof wan);
        freeUPNPDevlist(devices);
        // Any other answer fills the URLs
        hasUrls = igd != UPNP_NO_IGD;
        if (igd == UPNP_UNKNOWN_DEVICE) igd = checkUndescribedRouter();
        if (igd == UPNP_NO_IGD || igd == UPNP_UNKNOWN_DEVICE) return igd;

        localAddress = lan;
        externalAddress = wan;
        if (externalAddress.empty()) {
            char address[16] = "";
            if (UPNP_GetExternalIPAddress(urls.controlURL, data.first.servicetype, address) == UPNPCOMMAND_SUCCESS)
                externalAddress = address;
        }
        return igd;
    }

    // Some routers do not describe WANCommonInterfaceConfig, and miniupnpc does not take them for routers
    int checkUndescribedRouter() {
        const std::string service = data.first.servicetype;
        if (service.find(":WANIPConnection:") == std::string::npos &&
            service.find(":WANPPPConnection:") == std::string::npos)
            return UPNP_UNKNOWN_DEVICE;
        if (!UPNPIGD_IsConnected(&urls, &data)) return UPNP_DISCONNECTED_IGD;
        char address[16] = "";
        if (UPNP_GetExternalIPAddress(urls.controlURL, data.first.servicetype, address) == UPNPCOMMAND_SUCCESS &&
            isReserved(address))
            return UPNP_PRIVATEIP_IGD;
        return UPNP_CONNECTED_IGD;
    }

    void freeUrls() {
        if (hasUrls) FreeUPNPUrls(&urls);
        hasUrls = false;
    }

    UPNPUrls urls = {};
    IGDdatas data = {};
    bool hasUrls = false;
#ifdef _WIN32
    bool hasWinsock = false;
#endif
};

} // namespace

std::unique_ptr<PortRouter> makeUpnpRouter() {
    return std::unique_ptr<PortRouter>(new UpnpRouter());
}
