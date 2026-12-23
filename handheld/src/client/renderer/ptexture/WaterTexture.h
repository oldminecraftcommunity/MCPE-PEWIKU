#ifndef NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__WaterTexture_H__
#define NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__WaterTexture_H__

#include "DynamicTexture.h"

class WaterTexture : public DynamicTexture
{
    using super = DynamicTexture;
    int _tick;
    int _frame;

    float* current;
    float* next;
    float* heat;
    float* heata;

public:
    WaterTexture();
    ~WaterTexture() override;

    void tick() override;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__WaterTexture_H__*/
