#pragma once

#include <string>

// What the player can do about a connection that failed or was lost
struct DisconnectAdvice {
    const char* hintKey; // empty for a reason that is not known
    bool canRetry;

    // The network code gives the reason as a translated text, so a known reason is found by its text
    static DisconnectAdvice find(const std::string& reason);
};
