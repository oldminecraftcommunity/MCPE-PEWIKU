#ifndef NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__WaterSideTexture_H__
#define NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__WaterSideTexture_H__

#include "DynamicTexture.h"

class WaterSideTexture : public DynamicTexture
{
    using super = DynamicTexture;
    int _tick;
    int _frame;
    int _tickCount;

    float* current;
    float* next;
    float* heat;
    float* heata;

public:
    WaterSideTexture();
    ~WaterSideTexture() override;

    void tick() override;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__WaterSideTexture_H__*/
