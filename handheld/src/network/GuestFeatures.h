#pragma once

#include <string>

// How a guest tells the host that it is Pewiku and not MCPE 0.8.1: `Pewiku:7` in LoginPacket::realmsData, which
// 0.8.1 leaves empty and does not read. The number is the sum of what the guest can do
struct GuestFeatures {
    // Understands WorldInfoPacket and DisconnectReasonPacket
    bool knowsWorldInfo = false;
    // Has a window for PasswordRequestPacket
    bool canAnswerPasswords = false;
    // Understands WorldNoticePacket
    bool knowsNotices = false;

    std::string write() const;
    static GuestFeatures read(const std::string& realmsData);
};
