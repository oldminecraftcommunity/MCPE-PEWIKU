#pragma once

#include <memory>
#include "PortForwarding.h"

/// The router of this network through UPnP IGD (miniupnpc). Asks it on the calling thread
std::unique_ptr<PortRouter> makeUpnpRouter();
