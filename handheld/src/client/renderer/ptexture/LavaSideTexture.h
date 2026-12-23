#ifndef NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__LavaSideTexture_H__
#define NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__LavaSideTexture_H__

#include "LavaTexture.h"

// Flowing lava: the still lava image sliding down
class LavaSideTexture : public LavaTexture
{
    using super = LavaTexture;

public:
    LavaSideTexture();

    void tick() override;

private:
    int tickCount;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__LavaSideTexture_H__*/
