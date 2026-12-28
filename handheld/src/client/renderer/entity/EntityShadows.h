#ifndef NET_MINECRAFT_CLIENT_RENDERER_ENTITY__EntityShadows_H__
#define NET_MINECRAFT_CLIENT_RENDERER_ENTITY__EntityShadows_H__

#include "../RenderChunk.h"
#include "../gles.h"
#include "../../../world/phys/Vec3.h"
#include <vector>

// Round shadows that fall from entities on whatever has been drawn under them
class EntityShadows
{
public:
    EntityShadows();

    struct Shadow {
        // Relative to the camera
        Vec3 feet;
        float radius;
        Vec3 color;
        float alpha;
    };

    void add(const Shadow& shadow);
    // Draws the added shadows and forgets them. isSoft: they fade out towards their edges
    void render(bool isSoft);

    void onGraphicsReset();

private:
    // Each shadow is made of rings, one in another
    void draw(int rings);
    RenderChunk buildVolumes(int rings);

    std::vector<Shadow> shadows;
    GLuint bufferId;
    bool hasStencil;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_ENTITY__EntityShadows_H__*/
