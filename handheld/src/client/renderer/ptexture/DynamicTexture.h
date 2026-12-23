#ifndef NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__DynamicTexture_H__
#define NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__DynamicTexture_H__

class Textures;

class DynamicTexture
{
public:
    int tex;
    int replicate;
    unsigned char pixels[16 * 16 * 4];

    DynamicTexture(int tex_);
    virtual ~DynamicTexture() = default;

    virtual void tick() = 0;
    virtual void bindTexture(Textures* tex);
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__DynamicTexture_H__*/
