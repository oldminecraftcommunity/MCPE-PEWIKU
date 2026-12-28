#ifndef NET_MINECRAFT_CLIENT_RENDERER__Textures_H__
#define NET_MINECRAFT_CLIENT_RENDERER__Textures_H__

//package net.minecraft.client.renderer;

#include <string>
#include <map>
#include <utility>
#include "gles.h"
#include "TextureData.h"
#include "surface/TerrainTexture.h"

class DynamicTexture;
class Options;
class AppPlatform;

using TextureId = GLuint;
using TextureMap = std::map<std::string, TextureId>;
using TextureImageMap = std::map<TextureId, TextureData>;

//@todo: Should probably delete the data buffers with image data
//       after we've created an OpenGL-texture, and rewrite the
//       getTemporaryTextureData() to actually load from file IF
//       it's only read ~once anyway.
class Textures
{
public:
    Textures(Options* options_, AppPlatform* platform_);
    ~Textures();

    void addDynamicTexture(DynamicTexture* dynamicTexture);

    __inline void bind(TextureId id) {
        if (id != Textures::InvalidId && lastBoundTexture != id) {
            glBindTexture2(GL_TEXTURE_2D, id);
            lastBoundTexture = id;
        } else if (id == Textures::InvalidId) {
            LOGI("invalidId!\n");
        }
    }
    // A smooth texture is blurred when it is stretched and does not repeat; the first load decides
    TextureId loadTexture(const std::string& resourceName, bool inTextureFolder = true, bool isSmooth = false);
    TextureId loadAndBindTexture(const std::string& resourceName);
    // For the chunks, see TerrainTexture::bind
    void bindTerrain(bool isSmooth);

    TextureId assignTexture(const std::string& resourceName, const TextureData& img, bool isSmooth = false);
    // Deletes a texture that is not needed any more
    void release(const std::string& resourceName);
    const TextureData* getTemporaryTextureData(TextureId id);

    void tick(bool uploadToGraphicsCard);

    void clear();
    void reloadAll();

    __inline static bool isTextureIdValid(TextureId t) { return t != Textures::InvalidId; }

private:
    int smoothBlend(int c0, int c1);
    int crispBlend(int c0, int c1);

public:
    static bool MIPMAP;
    static const TextureId InvalidId = static_cast<TextureId>(-1);

private:
    TextureMap idMap;
    TextureImageMap loadedImages;

    Options* options;
    AppPlatform* platform;

    TerrainTexture terrain;
    // On the water in it
    bool hasRipples = true;
    TextureId lastBoundTexture;
    std::vector<DynamicTexture*> dynamicTextures;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__Textures_H__*/
