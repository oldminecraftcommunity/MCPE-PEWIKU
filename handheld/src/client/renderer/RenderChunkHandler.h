#ifndef NET_MINECRAFT_CLIENT_RENDERER__RenderChunkHandler_H__
#define NET_MINECRAFT_CLIENT_RENDERER__RenderChunkHandler_H__

#include <vector>
#include "RenderChunk.h"

using ChunkList = std::vector<RenderChunk>;

class RenderChunkHandler
{
public:
    int vboCount;
    ChunkList chunks;

    RenderChunkHandler() {
        vboCount = Tesselator::getVboCount();
    }

    void render() {
    }
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__RenderChunkHandler_H__*/
