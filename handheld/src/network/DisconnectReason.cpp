#include "DisconnectReason.h"

#include "../locale/I18n.h"

std::string describe(DisconnectReason reason) {
    switch (reason) {
    case DisconnectReason::OldClient: return I18n::get("disconnectionScreen.outdatedClient");
    case DisconnectReason::Kicked: return I18n::get("disconnect.kicked");
    case DisconnectReason::Banned: return I18n::get("disconnect.banned");
    case DisconnectReason::WrongPassword: return I18n::get("disconnect.wrongPassword");
    case DisconnectReason::NameTaken: return I18n::get("disconnect.nameTaken");
    }
    return I18n::get("disconnectionScreen.disconnected");
}
