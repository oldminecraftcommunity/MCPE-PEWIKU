#ifndef NET_MINECRAFT_CLIENT_PLAYER_INPUT_MouseBuildInput_H__
#define NET_MINECRAFT_CLIENT_PLAYER_INPUT_MouseBuildInput_H__

#include "IBuildInput.h"
#include "../../../platform/input/Mouse.h"

/** A Mouse Build input */
class MouseBuildInput : public IBuildInput
{
public:
    MouseBuildInput() = default;

    bool tickBuild(Player* p, BuildActionIntention* bai) override {
        if (Mouse::getButtonState(MouseAction::ACTION_LEFT) != 0) {
            *bai = BuildActionIntention(BuildActionIntention::BAI_REMOVE | BuildActionIntention::BAI_ATTACK);
            return true;
        }
        // The click itself is an event (Minecraft::tickInput), a held button repeats it here
        if (Mouse::getButtonState(MouseAction::ACTION_RIGHT) == 0) {
            buildHoldTicks = 0;
            return false;
        }
        if (buildHoldTicks++ < buildDelayTicks) return false;
        buildHoldTicks = 1;
        *bai = BuildActionIntention(BuildActionIntention::BAI_BUILD | BuildActionIntention::BAI_INTERACT);
        return true;
    }

private:
    int buildHoldTicks = 0;
    int buildDelayTicks = 10;
};

#endif /*NET_MINECRAFT_CLIENT_PLAYER_INPUT_MouseBuildInput_H__*/
