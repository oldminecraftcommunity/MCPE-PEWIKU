#ifndef NET_MINECRAFT_CLIENT_MODEL__SkeletonModel_H__
#define NET_MINECRAFT_CLIENT_MODEL__SkeletonModel_H__

//package net.minecraft.client.model;

#include "ZombieModel.h"
#include "geom/ModelPart.h"

class SkeletonModel : public ZombieModel
{
    using super = ZombieModel;

public:
    SkeletonModel() {
        float g = 0;

        arm0 = ModelPart(24 + 16, 16);
        arm0.setModel(this);
        arm0.addBox(-1, -2, -1, 2, 12, 2, g); // Arm0
        arm0.setPos(-5, 2, 0);
        // Its arm is half as thick
        gripX = 0.375f;
        gripY = 6.25f;

        arm1 = ModelPart(24 + 16, 16);
        arm1.setModel(this);
        arm1.mirror = true;
        arm1.addBox(-1, -2, -1, 2, 12, 2, g); // Arm1
        arm1.setPos(5, 2, 0);

        leg0 = ModelPart(0, 16);
        leg0.setModel(this);
        leg0.addBox(-1, 0, -1, 2, 12, 2, g); // Leg0
        leg0.setPos(-2, 12, 0);

        leg1 = ModelPart(0, 16);
        leg1.setModel(this);
        leg1.mirror = true;
        leg1.addBox(-1, 0, -1, 2, 12, 2, g); // Leg1
        leg1.setPos(2, 12, 0);
    }

    // Without a bow its arms hang and swing as those of a player
    void setupAnim(float time, float r, float bob, float yRot, float xRot, float scale) override {
        bowAndArrow = holdsBow;
        HumanoidModel::setupAnim(time, r, bob, yRot, xRot, scale);
        if (!holdsBow) strike();
    }

private:
    // The turns of the right arm in a blow, in radians
    static constexpr float BlowMiddle = 1.0f;
    static constexpr float BlowReach = 1.1f;
    static constexpr float BlowInward = 0.2f;

    // Up and then down, out of the step and back into it
    void strike() {
        const float fromMiddle = attackTime * 2 - 1;
        const float share = 1 - fromMiddle * fromMiddle * fromMiddle * fromMiddle;
        const float blow = -BlowMiddle - Mth::sin(attackTime * Mth::PI * 2) * BlowReach;
        arm0.xRot += (blow - arm0.xRot) * share;
        arm0.yRot -= BlowInward * share;
    }
};

#endif /*NET_MINECRAFT_CLIENT_MODEL__SkeletonModel_H__*/
