#ifndef NET_MINECRAFT_CLIENT_MODEL__PigModel_H__
#define NET_MINECRAFT_CLIENT_MODEL__PigModel_H__

//package net.minecraft.client.model;

#include "QuadrupedModel.h"

class PigModel : public QuadrupedModel
{
    using super = QuadrupedModel;

public:
    PigModel(float g = 0);
};

#endif /*NET_MINECRAFT_CLIENT_MODEL__PigModel_H__*/
