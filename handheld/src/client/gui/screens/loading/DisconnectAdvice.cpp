#include "DisconnectAdvice.h"
#include "../../../../locale/I18n.h"

namespace {
struct KnownReason {
    const char* reasonKey;
    DisconnectAdvice advice;
};

const KnownReason Known[] = {
    {"disconnectionScreen.cantConnect", {"disconnectionScreen.hint.noAnswer", true}},
    {"disconnectionScreen.disconnected", {"disconnectionScreen.hint.lost", true}},
    {"disconnectionScreen.outdatedClient", {"disconnectionScreen.hint.newerServer", false}},
    {"disconnectionScreen.outdatedServer", {"disconnectionScreen.hint.olderServer", false}},
};
} // namespace

DisconnectAdvice DisconnectAdvice::find(const std::string& reason) {
    for (const KnownReason& known : Known)
        if (I18n::get(known.reasonKey) == reason) return known.advice;
    return {"", true};
}
