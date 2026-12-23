#include "LoadingProbe.h"
#include "../../../Minecraft.h"
#include "../../../../network/NetEventCallback.h"
#include "../../../../network/RakNetInstance.h"
#include <raknet/RakPeerInterface.h>

using Loading::Stage;
using Loading::State;

// By the ids that Minecraft::prepareLevel goes through: 1, 3, 2, then 0 again
static State readGeneration(Minecraft& minecraft) {
    switch (minecraft.getProgressStatusId()) {
    case 3: return {Stage::Saving};
    case 2: return {Stage::Preparing};
    default: {
        const int percentage = minecraft.progressStagePercentage;
        return {Stage::Terrain, percentage > 0 ? percentage : 0, 100};
    }
    }
}

State LoadingProbe::read(Minecraft& minecraft) {
    if (!minecraft.level) {
        RakNet::RakPeerInterface* peer = minecraft.raknetInstance->getPeer();
        return {peer && peer->NumberOfConnections() > 0 ? Stage::LoggingIn : Stage::Connecting};
    }
    if (!minecraft.isLevelGenerated()) return readGeneration(minecraft);

    int received = 0, total = 0;
    if (minecraft.netCallback && minecraft.netCallback->getNearChunkProgress(received, total) && received < total)
        return {Stage::ReceivingWorld, received, total};
    return {Stage::Done};
}
