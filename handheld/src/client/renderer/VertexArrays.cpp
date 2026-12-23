#include "VertexArrays.h"

#include <algorithm>
#include <vector>

#include "EntityShading.h"
#include "LightTexture.h"
#include "Tesselator.h"

// A quad is drawn as two triangles. Indices have 16 bits: not every device with OpenGL ES 2 takes longer ones.
constexpr int MaxIndexedVertices = 1 << 16;
constexpr int QuadVertices = 4;
constexpr int QuadIndices[] = {0, 1, 2, 0, 2, 3};

void VertexArrays::init() {
    std::vector<GLushort> indices;
    for (int first = 0; first < MaxIndexedVertices; first += QuadVertices)
        for (const int index : QuadIndices)
            indices.push_back(static_cast<GLushort>(first + index));

    // It stays bound: nothing else has indices
    GLuint buffer = 0;
    glGenBuffers2(1, &buffer);
    glBindBuffer2(GL_ELEMENT_ARRAY_BUFFER, buffer);
    glBufferData2(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLushort), indices.data(), GL_STATIC_DRAW);
}

VertexArrays::VertexArrays(int parts) : parts(parts) {
    glEnableClientState2(GL_VERTEX_ARRAY);
    if (parts & Texture) glEnableClientState2(GL_TEXTURE_COORD_ARRAY);
    if (parts & Color) glEnableClientState2(GL_COLOR_ARRAY);
    if (parts & Light) LightTexture::enable();
    if (parts & Normal) EntityShading::enableNormals();
}

VertexArrays::~VertexArrays() {
    if (parts & Normal) EntityShading::disableNormals();
    if (parts & Light) LightTexture::disable();
    if (parts & Color) glDisableClientState2(GL_COLOR_ARRAY);
    if (parts & Texture) glDisableClientState2(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState2(GL_VERTEX_ARRAY);
}

void VertexArrays::draw(const RenderChunk& mesh, GLenum mode) const {
    glBindBuffer2(GL_ARRAY_BUFFER, mesh.vboId);
    if (mode != GL_QUADS) {
        setPointers(0);
        glDrawArrays2(mode, 0, mesh.vertexCount);
        return;
    }
    for (int first = 0; first < mesh.vertexCount; first += MaxIndexedVertices) {
        setPointers(first);
        const int quads = (std::min)(mesh.vertexCount - first, MaxIndexedVertices) / QuadVertices;
        glDrawElements2(GL_TRIANGLES, quads * static_cast<int>(std::size(QuadIndices)), GL_UNSIGNED_SHORT, nullptr);
    }
}

void VertexArrays::setPointers(std::size_t firstVertex) const {
    const auto pointerTo = [firstVertex](std::size_t member) {
        return reinterpret_cast<const GLvoid*>(firstVertex * sizeof(VERTEX) + member);
    };
    constexpr GLsizei Stride = sizeof(VERTEX);
    glVertexPointer2(3, GL_FLOAT, Stride, pointerTo(offsetof(VERTEX, x)));
    if (parts & Texture) glTexCoordPointer2(2, GL_FLOAT, Stride, pointerTo(offsetof(VERTEX, u)));
    if (parts & Color) glColorPointer2(4, GL_UNSIGNED_BYTE, Stride, pointerTo(offsetof(VERTEX, color)));
    if (parts & Light) LightTexture::setPointer(Stride, pointerTo(offsetof(VERTEX, light)));
    if (parts & Normal) glNormalPointer(GL_BYTE, Stride, pointerTo(offsetof(VERTEX, color)));
}
