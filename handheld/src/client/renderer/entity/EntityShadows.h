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

    // The feet are relative to the camera
    void add(const Vec3& feet, float radius, bool isBurning);
    // Draws the added shadows and forgets them
    void render(const Vec3& color, float alpha);

    void onGraphicsReset();

private:
    struct Shadow {
        Vec3 feet;
        float radius;
    };
    using Shadows = std::vector<Shadow>;

    // In the current colour
    void draw(const Shadows& group);
    RenderChunk buildVolumes(const Shadows& group);

    Shadows shadows, burningShadows;
    GLuint bufferId;
    bool hasStencil;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_ENTITY__EntityShadows_H__*/
