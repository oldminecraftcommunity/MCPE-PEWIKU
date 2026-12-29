#ifndef PEWIKU_TESTS_VERTEXRECORDER_H
#define PEWIKU_TESTS_VERTEXRECORDER_H

#include <vector>

// Stands in for the tesselator of the client: keeps the vertices, draws nothing
namespace VertexRecorder {

struct Vertex {
    float x, y, z;
    float u, v;
};

// Since the last call. Four make a side
std::vector<Vertex> take();

} // namespace VertexRecorder

#endif
