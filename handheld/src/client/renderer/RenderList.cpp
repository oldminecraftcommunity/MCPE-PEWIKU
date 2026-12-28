#include "RenderList.h"

#include "ChunkShader.h"
#include "gles.h"
#include "RenderChunk.h"
#include "VertexArrays.h"

RenderList::RenderList() : inited(false), rendered(false) {
    rlists = new RenderChunk[MAX_NUM_OBJECTS];

    for (int i = 0; i < MAX_NUM_OBJECTS; ++i)
        rlists[i].vboId = static_cast<GLuint>(-1);
}

RenderList::~RenderList() {
    delete[] rlists;
}

void RenderList::init(float xOff, float yOff, float zOff) {
    inited = true;
    listIndex = 0;

    this->xOff = (float)xOff;
    this->yOff = (float)yOff;
    this->zOff = (float)zOff;
}

void RenderList::addR(const RenderChunk& chunk) {
    rlists[listIndex] = chunk;
}

void RenderList::render() {

    if (!inited) return;
    if (!rendered) {
        bufferLimit = listIndex;
        listIndex = 0;
        rendered = true;
    }
    if (listIndex < bufferLimit) {
        glPushMatrix2();
        glTranslatef2(-xOff, -yOff, -zOff);

        renderChunks();
        glPopMatrix2();
    }
}

void RenderList::renderChunks() {
    const VertexArrays arrays(VertexArrays::Texture | VertexArrays::Color | VertexArrays::Light);
    const ChunkShader shader;
    // The vertices are in world coordinates. A matrix for each chunk would round the edges that two
    // chunks share differently, and the sky would show through.
    for (int i = 0; i < bufferLimit; ++i)
        arrays.draw(rlists[i]);
}

void RenderList::clear() {
    inited = false;
    rendered = false;
}
