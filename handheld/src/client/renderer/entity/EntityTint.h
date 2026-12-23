#ifndef NET_MINECRAFT_CLIENT_RENDERER_ENTITY__EntityTint_H__
#define NET_MINECRAFT_CLIENT_RENDERER_ENTITY__EntityTint_H__

//package net.minecraft.client.renderer.entity;

// A colour laid over a drawn entity: red for a hit, orange for fire, white before an explosion
struct EntityTint {
    static EntityTint none() { return {0, 0, 0, 0}; }

    bool isVisible() const { return a > 0; }

    float r, g, b;
    // How much of the entity it hides
    float a;
};

// While it exists, an entity drawn again with its texture gets the tint
class EntityTintPass
{
public:
    EntityTintPass(const EntityTint& tint);
    ~EntityTintPass();

    // Needed after a layer that sets its own colour
    void setColor() const;

private:
    EntityTint tint;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_ENTITY__EntityTint_H__*/
