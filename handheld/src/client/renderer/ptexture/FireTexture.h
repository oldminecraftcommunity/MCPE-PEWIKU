#ifndef NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__FireTexture_H__
#define NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__FireTexture_H__

#include "DynamicTexture.h"
#include "../../../util/Random.h"

// Flames rising from a hot bottom row hidden below the image
class FireTexture : public DynamicTexture
{
    using super = DynamicTexture;

public:
    FireTexture();
    ~FireTexture() override;

    void tick() override;

private:
    static constexpr int W = 16;
    static constexpr int H = 20;

    float* current;
    float* next;
    Random random;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__FireTexture_H__*/
