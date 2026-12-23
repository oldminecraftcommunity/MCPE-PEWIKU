#pragma once

#include <cstddef>

#include "RenderChunk.h"
#include "gles.h"

// Draws what the Tesselator has put into a buffer
class VertexArrays
{
public:
    // What the draws take besides the positions, to be joined with |
    enum Part { Texture = 1, Color = 2, Light = 4, Normal = 8 };

    // For a new context
    static void init();

    // The parts are on while the object lives
    explicit VertexArrays(int parts = 0);
    ~VertexArrays();
    VertexArrays(const VertexArrays&) = delete;
    VertexArrays& operator=(const VertexArrays&) = delete;

    void draw(const RenderChunk& mesh, GLenum mode = GL_QUADS) const;

private:
    void setPointers(std::size_t firstVertex) const;

    const int parts;
};
