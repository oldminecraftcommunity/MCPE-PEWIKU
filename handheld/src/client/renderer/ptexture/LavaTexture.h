#ifndef NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__LavaTexture_H__
#define NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__LavaTexture_H__

#include "DynamicTexture.h"

// Still lava: hot spots that flare up and spread out
class LavaTexture : public DynamicTexture
{
    using super = DynamicTexture;

public:
    LavaTexture();
    ~LavaTexture() override;

    void tick() override;

protected:
    LavaTexture(int tex);

    void step();
    // Writes the pixels with the image moved down by the given rows
    void draw(int rowShift);

private:
    float* current;
    float* next;
    float* heat;
    float* heata;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__LavaTexture_H__*/
