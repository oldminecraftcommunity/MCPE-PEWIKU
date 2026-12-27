#pragma once

#include <string>

// The game that a HostWorld runs in, on its side of the network
class WorldHost
{
public:
    virtual ~WorldHost() = default;

    virtual void sayAsServer(const std::string& text) = 0;
    /// The world has changed
    virtual void tellGuests() = 0;
};
