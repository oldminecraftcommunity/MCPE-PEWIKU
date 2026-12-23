#ifndef NET_MINECRAFT_CLIENT_MODEL__Model_H__
#define NET_MINECRAFT_CLIENT_MODEL__Model_H__

//package net.minecraft.client.model;

#include <vector>
#include "geom/ModelPart.h"

class Mob;
class Entity;

class Model
{
protected:
    Model() = default;

public:
    virtual ~Model() = default;

    virtual void onGraphicsReset() {
        for (unsigned int i = 0; i < cubes.size(); ++i)
            cubes[i]->onGraphicsReset();
    }

    virtual void render(Entity* e, float time, float r, float bob, float yRot, float xRot, float scale) {}
    virtual void renderHorrible(float time, float r, float bob, float yRot, float xRot, float scale) {}
    virtual void setupAnim(float time, float r, float bob, float yRot, float xRot, float scale) {}
    virtual void prepareMobModel(Mob* mob, float time, float r, float a) {}

    float attackTime = 0;
    bool riding = false;

    int texWidth = 64;
    int texHeight = 32;

    std::vector<ModelPart*> cubes;
    bool young = true;

private:
    //Map<String, TexOffs> mappedTexOffs = new HashMap<String, TexOffs>();
};

#endif /*NET_MINECRAFT_CLIENT_MODEL__Model_H__*/
