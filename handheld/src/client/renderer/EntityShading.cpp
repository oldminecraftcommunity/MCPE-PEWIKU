#include "EntityShading.h"

#include <algorithm>

#include "Tesselator.h"

// The sides of MCPE 0.11: 0.725 + 0.275 * y, with 0.1 more towards z and 0.1 less towards x
static const GLfloat AmbientLight = 0.725f;

// clang-format off
static const struct {
    GLfloat direction[4];
    GLfloat light;
} Lights[] = {
    { {  0,  1,  0, 0 },  0.275f },
    { {  0, -1,  0, 0 }, -0.275f },
    { {  1,  0,  0, 0 }, -0.1f },
    { { -1,  0,  0, 0 }, -0.1f },
    { {  0,  0,  1, 0 },  0.1f },
    { {  0,  0, -1, 0 },  0.1f }
};
// clang-format on
constexpr int NumLights = sizeof(Lights) / sizeof(Lights[0]);

bool EntityShading::isOn = false;

void EntityShading::begin() {
    static const GLfloat black[4] = {0, 0, 0, 1};
    for (int i = 0; i < NumLights; ++i) {
        const GLenum id = GL_LIGHT0 + i;
        const GLfloat light[4] = {Lights[i].light, Lights[i].light, Lights[i].light, 1};
        glLightfv(id, GL_POSITION, Lights[i].direction);
        glLightfv(id, GL_DIFFUSE, light);
        glLightfv(id, GL_AMBIENT, black);
        glLightfv(id, GL_SPECULAR, black);
        glEnable2(id);
    }
    const GLfloat ambient[4] = {AmbientLight, AmbientLight, AmbientLight, 1};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);
    // Mobs are drawn without culling
    glLightModelf(GL_LIGHT_MODEL_TWO_SIDE, 1);
    glEnable2(GL_COLOR_MATERIAL);
    glEnable2(GL_NORMALIZE);
    isOn = true;
}

void EntityShading::end() {
    glDisable2(GL_NORMALIZE);
    isOn = false;
}

float EntityShading::getLight(const Vec3& normal) {
    if (!isOn) return 1;
    float sum = AmbientLight;
    for (const auto& light : Lights)
        sum += light.light * (std::max)(0.0f, light.direction[0] * normal.x + light.direction[1] * normal.y +
                                                  light.direction[2] * normal.z);
    return sum;
}

void EntityShading::enableNormals(GLsizei stride, const GLvoid* pointer) {
    if (!isOn) return;
    glNormalPointer(GL_BYTE, stride, pointer);
    glEnableClientState2(GL_NORMAL_ARRAY);
    glEnable2(GL_LIGHTING);
}

void EntityShading::disableNormals() {
    if (!isOn) return;
    glDisable2(GL_LIGHTING);
    glDisableClientState2(GL_NORMAL_ARRAY);
}

void EntityShading::draw(GLuint bufferId, GLsizei vertices) {
    glBindBuffer2(GL_ARRAY_BUFFER, bufferId);
    enableNormals(VertexSizeBytes, Tesselator::NormalOffset);
    drawArrayVT(bufferId, vertices, VertexSizeBytes);
    disableNormals();
}
