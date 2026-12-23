#ifndef NET_MINECRAFT_CLIENT_MODEL__HumanoidModel_H__
#define NET_MINECRAFT_CLIENT_MODEL__HumanoidModel_H__

//package net.minecraft.client.model;

#include "Model.h"
#include "geom/ModelPart.h"
class ItemInstance;
class HumanoidModel : public Model
{
public:
    HumanoidModel(float g = 0, float yOffset = 0);

    void setupAnim(float time, float r, float bob, float yRot, float xRot, float scale) override;

    void render(HumanoidModel* model, float scale);
    void render(Entity* e, float time, float r, float bob, float yRot, float xRot, float scale) override;
    void renderHorrible(float time, float r, float bob, float yRot, float xRot, float scale) override;
    void onGraphicsReset() override;
    // For armour: takes the pose of the model it covers rather than working one out
    void followPose(const HumanoidModel* model) { poseSource = model; }

    ModelPart head, /*hair,*/ body, arm0, arm1, leg0, leg1; //, ear;
    bool holdingLeftHand = false;
    bool holdingRightHand = false;
    bool sneaking = false;
    bool bowAndArrow = false;
    // Where the right hand closes on an item, in the pixels of its arm
    float gripX = -1;
    float gripY = 7;

private:
    void copyPose(const HumanoidModel& model);
    void renderParts(float scale);

    const HumanoidModel* poseSource = nullptr;
};

#endif /*NET_MINECRAFT_CLIENT_MODEL__HumanoidModel_H__*/
