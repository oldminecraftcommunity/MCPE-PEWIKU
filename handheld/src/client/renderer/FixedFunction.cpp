#include "FixedFunction.h"
#include "CameraMatrix.h"
#include "HeldLight.h"
#include "../../platform/log.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

// In this file these are the functions of the driver
#undef glEnable
#undef glDisable
#undef glIsEnabled
#undef glActiveTexture
#undef glHint
#undef glDrawArrays
#undef glDrawElements

namespace {

constexpr char VertexShader[] = R"(
#if __VERSION__ >= 300
#define ATTRIBUTE in
#define VARYING out
flat out vec4 faceTint;
#else
#define ATTRIBUTE attribute
#define VARYING varying
#endif
ATTRIBUTE vec3 position;
ATTRIBUTE vec2 uv;
ATTRIBUTE vec4 color;
ATTRIBUTE vec2 lightUv;
ATTRIBUTE vec3 normal;

uniform mat4 projection, modelView, lightMatrix;
uniform bool lighting;
uniform float ambientLight;
uniform vec3 lightDirections[6];
uniform float lightStrengths[6];
uniform vec4 fogPlanes[2];
uniform vec4 heldLamps[8]; // HeldLight::Lamp
uniform vec3 shadePlace; // CloudShades: x, z, strength

VARYING vec2 atlasPoint;
VARYING vec2 lightPoint;
VARYING vec4 tint;
VARYING vec2 fogPoint;
VARYING vec3 shadePoint;

float getLight(vec3 eye) {
    vec3 n = normalize((modelView * vec4(normal, 0.0)).xyz);
    // The side that the viewer sees. Only a perspective projection has a -1 here
    vec3 sight = projection[2][3] < 0.0 ? eye : vec3(0.0, 0.0, -1.0);
    if (dot(n, sight) > 0.0) n = -n;

    float light = ambientLight;
    for (int i = 0; i < 6; ++i) light += lightStrengths[i] * max(dot(n, lightDirections[i]), 0.0);
    return light;
}

void main() {
    vec4 eye = modelView * vec4(position, 1.0);
    gl_Position = projection * eye;
    fogPoint = vec2(dot(fogPlanes[0], eye), dot(fogPlanes[1], eye));
    atlasPoint = uv;
    float light = 0.0;
    for (int i = 0; i < 8; ++i) light = max(light, heldLamps[i].w - distance(position, heldLamps[i].xyz));
    // 256: LightTexture::UnitsPerLevel
    lightPoint = (lightMatrix * vec4(max(lightUv.x, light * 256.0), lightUv.y, 0.0, 1.0)).xy;
    // As in ChunkShader
    float openness = mod(lightUv.y / 256.0, 16.0) / 15.0;
    shadePoint = vec3((position.xz + shadePlace.xy) / 1024.0, openness * openness * shadePlace.z);
    tint = color;
    if (lighting) tint.rgb = clamp(tint.rgb * getLight(eye.xyz), 0.0, 1.0);
#if __VERSION__ >= 300
    faceTint = tint;
#endif
}
)";

constexpr char FragmentShader[] = R"(
#ifdef GL_FRAGMENT_PRECISION_HIGH
precision highp float;
#else
precision mediump float;
#endif
#if __VERSION__ >= 300
#define VARYING in
#define SAMPLE texture
flat in vec4 faceTint;
out vec4 pixel;
#else
#define VARYING varying
#define SAMPLE texture2D
#define pixel gl_FragColor
#endif
VARYING vec2 atlasPoint;
VARYING vec2 lightPoint;
VARYING vec4 tint;
VARYING vec2 fogPoint; // its length is the distance
VARYING vec3 shadePoint;

uniform sampler2D atlas, lightMap, shades;
uniform bool textured, lightMapped, flatColor, fogFadesAlpha, smoothPixels;
uniform float alphaCutoff;
uniform vec3 fogColor, sunFogColor; // away from the sun and at its side
uniform float sunSide;
uniform vec3 fog; // start, 1 / length, density of the exponential fog
uniform float mirrorHeight; // RadialFog::mirror, 0 for what is not water

// Smaller copies come later than they would, where the texture has them
vec4 takeAtlas(vec2 place) {
#if __VERSION__ >= 300
    if (smoothPixels) {
        // As in ChunkShader
        vec2 size = vec2(textureSize(atlas, 0));
        vec2 texel = place * size;
        vec2 edge = floor(texel + 0.5);
        vec2 width = clamp(fwidth(texel), 0.0001, 1.0);
        place = (edge + clamp((texel - edge) / width, -0.5, 0.5)) / size;
    }
#endif
    return SAMPLE(atlas, place, -0.5);
}

void main() {
#if __VERSION__ >= 300
    vec4 color = flatColor ? faceTint : tint;
#else
    vec4 color = tint;
#endif
    if (textured) color *= takeAtlas(atlasPoint);
    if (color.a <= alphaCutoff) discard;
    if (lightMapped) color.rgb *= SAMPLE(lightMap, lightPoint).rgb;
    if (shadePoint.z > 0.0) color.rgb *= 1.0 - shadePoint.z * SAMPLE(shades, shadePoint.xy).r * vec3(1.0, 0.92, 0.7);
    float far = length(fogPoint);
    float fade = fog.z > 0.0 ? 1.0 - exp(-far * fog.z) : clamp((far - fog.x) * fog.y, 0.0, 1.0);
    if (mirrorHeight > 0.0) {
        float flatness = 1.0 - mirrorHeight / length(vec2(mirrorHeight, far));
        fade = 1.0 - (1.0 - fade) * (1.0 - 0.8 * pow(flatness, 5.0));
        color.a = mix(color.a, 1.0, fade);
    }
    // As in SkyColors
    float glow = 0.5 + 0.5 * sunSide * fogPoint.x / max(far, 0.0001);
    vec3 haze = mix(fogColor, sunFogColor, glow * glow);
    pixel = vec4(mix(color.rgb, haze, fade), fogFadesAlpha ? color.a * (1.0 - fade) : color.a);
}
)";

enum Attribute : GLuint { Position, Uv, Color, LightUv, Normal };

// As in the vertex shader
const int NumLights = 6;

struct MatrixStack {
    CameraMatrix current;
    std::vector<CameraMatrix> saved;
    GLint location = -1;
    bool isChanged = true;

    void upload() {
        if (isChanged) glUniformMatrix4fv(location, 1, GL_FALSE, current.data);
        isChanged = false;
    }
};

struct Pipeline {
    MatrixStack projection, modelView, lightMatrix;
    MatrixStack* matrix = &modelView;

    GLint textured = -1, lightMapped = -1, flatColor = -1, alphaCutoff = -1;
    GLint fog = -1, fogColor = -1, sunFogColor = -1, sunSide = -1, fogPlanes = -1, fogFadesAlpha = -1;
    GLint mirrorHeight = -1;
    GLint lighting = -1, ambientLight = -1, lightDirections = -1, lightStrengths = -1;
    GLint heldLamps = -1, smoothPixels = -1, shadePlace = -1;

    GLenum textureUnit = GL_TEXTURE0;
    GLuint coordinates = Uv;
    bool hasTexture = false, hasAlphaTest = false, hasFog = false;
    float alphaReference = 0;
    bool isFogExponential = false, isFogRadial = false;
    float fogStart = 0, fogEnd = 1, fogDensity = 1;
    float evenFogColor[3] = {};
    float color[4] = {1, 1, 1, 1};

    GLfloat directions[NumLights][3] = {};
    GLfloat strengths[NumLights] = {};
    bool areLightsChanged = false;

    void uploadFog() const {
        if (isFogRadial) return;
        const bool isLinear = hasFog && !isFogExponential && fogEnd != fogStart;
        glUniform3f(fog, fogStart, isLinear ? 1 / (fogEnd - fogStart) : 0, hasFog && isFogExponential ? fogDensity : 0);
    }

    void uploadFogColor() const {
        if (isFogRadial) return;
        glUniform3fv(fogColor, 1, evenFogColor);
        glUniform3fv(sunFogColor, 1, evenFogColor);
    }

    void uploadLights() {
        if (areLightsChanged) {
            glUniform3fv(lightDirections, NumLights, directions[0]);
            glUniform1fv(lightStrengths, NumLights, strengths);
        }
        areLightsChanged = false;
    }

    // Before a draw
    void upload() {
        projection.upload();
        modelView.upload();
        lightMatrix.upload();
        uploadLights();
    }

    // Returns false when the capability belongs to the driver
    bool set(GLenum capability, bool isOn) {
        switch (capability) {
        case GL_TEXTURE_2D:
            if (textureUnit == GL_TEXTURE0) {
                hasTexture = isOn;
                glUniform1i(textured, isOn);
            } else {
                glUniform1i(lightMapped, isOn);
            }
            return true;
        case GL_ALPHA_TEST:
            hasAlphaTest = isOn;
            glUniform1f(alphaCutoff, isOn ? alphaReference : -1);
            return true;
        case GL_FOG:
            hasFog = isOn;
            uploadFog();
            return true;
        case GL_LIGHTING: glUniform1i(lighting, isOn); return true;
        // The shader always does these
        case GL_COLOR_MATERIAL:
        case GL_NORMALIZE: return true;
        default: return capability >= GL_LIGHT0 && capability < GL_LIGHT0 + NumLights;
        }
    }
};

Pipeline state;

CameraMatrix& changeMatrix() {
    state.matrix->isChanged = true;
    return state.matrix->current;
}

GLuint getAttribute(GLenum array) {
    switch (array) {
    case GL_TEXTURE_COORD_ARRAY: return state.coordinates;
    case GL_COLOR_ARRAY: return Color;
    case GL_NORMAL_ARRAY: return Normal;
    default: return Position;
    }
}

GLuint compile(GLenum type, const char* text) {
    const auto* version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    const char* source[] = {std::strstr(version, "OpenGL ES 3") ? "#version 300 es\n" : "#version 100\n", text};
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 2, source, nullptr);
    glCompileShader(shader);
    GLint isCompiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &isCompiled);
    if (isCompiled) return shader;

    char log[1024] = {};
    glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
    LOGE("Shader: {}\n", log);
    glDeleteShader(shader);
    return 0;
}

GLuint link(GLuint vertex, GLuint fragment) {
    const GLuint program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glBindAttribLocation(program, Position, "position");
    glBindAttribLocation(program, Uv, "uv");
    glBindAttribLocation(program, Color, "color");
    glBindAttribLocation(program, LightUv, "lightUv");
    glBindAttribLocation(program, Normal, "normal");
    glLinkProgram(program);
    GLint isLinked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &isLinked);
    if (isLinked) return program;

    char log[1024] = {};
    glGetProgramInfoLog(program, sizeof(log), nullptr, log);
    LOGE("Program: {}\n", log);
    glDeleteProgram(program);
    return 0;
}

} // namespace

bool FixedFunction::initialize() {
    state = Pipeline();
    state.matrix = &state.modelView;

    const GLuint vertex = compile(GL_VERTEX_SHADER, VertexShader);
    const GLuint fragment = compile(GL_FRAGMENT_SHADER, FragmentShader);
    const GLuint program = vertex && fragment ? link(vertex, fragment) : 0;
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    if (!program) return false;

    glUseProgram(program);
    const auto find = [program](const char* name) { return glGetUniformLocation(program, name); };
    state.projection.location = find("projection");
    state.modelView.location = find("modelView");
    state.lightMatrix.location = find("lightMatrix");
    state.textured = find("textured");
    state.lightMapped = find("lightMapped");
    state.flatColor = find("flatColor");
    state.alphaCutoff = find("alphaCutoff");
    state.fog = find("fog");
    state.fogColor = find("fogColor");
    state.sunFogColor = find("sunFogColor");
    state.sunSide = find("sunSide");
    state.fogPlanes = find("fogPlanes");
    state.fogFadesAlpha = find("fogFadesAlpha");
    state.mirrorHeight = find("mirrorHeight");
    state.lighting = find("lighting");
    state.ambientLight = find("ambientLight");
    state.lightDirections = find("lightDirections");
    state.lightStrengths = find("lightStrengths");
    state.heldLamps = find("heldLamps");
    state.smoothPixels = find("smoothPixels");
    state.shadePlace = find("shadePlace");
    glUniform1i(find("atlas"), 0);
    glUniform1i(find("lightMap"), 1);
    glUniform1i(find("shades"), 3);
    state.set(GL_ALPHA_TEST, false);
    FixedFunction::endRadialFog();
    glVertexAttrib4fv(Color, state.color);
    LOGI(
        "Renderer: {} ({})\n", reinterpret_cast<const char*>(glGetString(GL_RENDERER)),
        reinterpret_cast<const char*>(glGetString(GL_VERSION))
    );
    return true;
}

void FixedFunction::enable(GLenum capability) {
    if (!state.set(capability, true)) glEnable(capability);
}

void FixedFunction::disable(GLenum capability) {
    if (!state.set(capability, false)) glDisable(capability);
}

GLboolean FixedFunction::isEnabled(GLenum capability) {
    switch (capability) {
    case GL_TEXTURE_2D: return state.hasTexture;
    case GL_ALPHA_TEST: return state.hasAlphaTest;
    case GL_FOG: return state.hasFog;
    default: return glIsEnabled(capability);
    }
}

void FixedFunction::activeTexture(GLenum unit) {
    state.textureUnit = unit;
    glActiveTexture(unit);
}

void FixedFunction::hint(GLenum target, GLenum mode) {
    if (target != GL_PERSPECTIVE_CORRECTION_HINT) glHint(target, mode);
}

void FixedFunction::drawArrays(GLenum mode, GLint first, GLsizei count) {
    state.upload();
    glDrawArrays(mode, first, count);
}

void FixedFunction::drawElements(GLenum mode, GLsizei count, GLenum type, const GLvoid* indices) {
    state.upload();
    glDrawElements(mode, count, type, indices);
}

void FixedFunction::beginRadialFog(
    float start, float end, const GLfloat* haze, const GLfloat* sunHaze, float sunSide, bool fadeAlpha
) {
    // The x and z that the matrix turns and moves into eye space, in shares of the end distance
    const float* m = state.modelView.current.data;
    GLfloat planes[2][4];
    for (int i = 0; i < 2; ++i) {
        const float* axis = m + i * 8;
        for (int j = 0; j < 3; ++j)
            planes[i][j] = axis[j] / end;
        planes[i][3] = -(axis[0] * m[12] + axis[1] * m[13] + axis[2] * m[14]) / end;
    }
    glUniform4fv(state.fogPlanes, 2, planes[0]);
    glUniform3f(state.fog, start / end, end / (end - start), 0);
    glUniform1i(state.fogFadesAlpha, fadeAlpha);
    glUniform1f(state.mirrorHeight, 0);
    glUniform3fv(state.fogColor, 1, haze);
    glUniform3fv(state.sunFogColor, 1, sunHaze);
    glUniform1f(state.sunSide, sunSide);
    state.isFogRadial = true;
}

void FixedFunction::endRadialFog() {
    const GLfloat depth[2][4] = {{0, 0, 1, 0}, {0, 0, 0, 0}};
    glUniform4fv(state.fogPlanes, 2, depth[0]);
    glUniform1i(state.fogFadesAlpha, false);
    glUniform1f(state.mirrorHeight, 0);
    state.isFogRadial = false;
    state.uploadFog();
    state.uploadFogColor();
}

void FixedFunction::setFogMirror(float height) {
    glUniform1f(state.mirrorHeight, height);
}

void FixedFunction::setHeldLamps(const GLfloat* lamps) {
    glUniform4fv(state.heldLamps, HeldLight::MaxLamps, lamps);
}

void FixedFunction::setSmoothPixels(bool isOn) {
    glUniform1i(state.smoothPixels, isOn);
}

void FixedFunction::setCloudShades(float x, float z, float strength) {
    glUniform3f(state.shadePlace, x, z, strength);
}

void glMatrixMode(GLenum mode) {
    state.matrix = mode == GL_PROJECTION ? &state.projection
                   : mode == GL_TEXTURE  ? &state.lightMatrix
                                         : &state.modelView;
}

void glLoadIdentity() {
    changeMatrix() = CameraMatrix();
}

void glLoadMatrixf(const GLfloat* data) {
    std::copy_n(data, 16, changeMatrix().data);
}

void glMultMatrixf(const GLfloat* data) {
    const CameraMatrix left = state.matrix->current;
    CameraMatrix& result = changeMatrix();
    for (int column = 0; column < 16; column += 4)
        for (int row = 0; row < 4; ++row)
            result.data[column + row] = left.data[row] * data[column] + left.data[row + 4] * data[column + 1] +
                                        left.data[row + 8] * data[column + 2] + left.data[row + 12] * data[column + 3];
}

void glPushMatrix() {
    state.matrix->saved.push_back(state.matrix->current);
}

void glPopMatrix() {
    std::vector<CameraMatrix>& saved = state.matrix->saved;
    if (saved.empty()) {
        LOGE("glPopMatrix without glPushMatrix\n");
        return;
    }
    changeMatrix() = saved.back();
    saved.pop_back();
}

void glTranslatef(GLfloat x, GLfloat y, GLfloat z) {
    changeMatrix().translate(x, y, z);
}

void glScalef(GLfloat x, GLfloat y, GLfloat z) {
    float* m = changeMatrix().data;
    for (int i = 0; i < 4; ++i) {
        m[i] *= x;
        m[4 + i] *= y;
        m[8 + i] *= z;
    }
}

void glRotatef(GLfloat degrees, GLfloat x, GLfloat y, GLfloat z) {
    if (y == 0 && z == 0 && x != 0) return changeMatrix().rotateX(x < 0 ? -degrees : degrees);
    if (x == 0 && z == 0 && y != 0) return changeMatrix().rotateY(y < 0 ? -degrees : degrees);
    if (x == 0 && y == 0 && z != 0) return changeMatrix().rotateZ(z < 0 ? -degrees : degrees);

    const float length = std::sqrt(x * x + y * y + z * z);
    if (length == 0) return;
    x /= length;
    y /= length;
    z /= length;
    const float angle = degrees * 0.017453292519943295f;
    const float s = std::sin(angle), c = std::cos(angle), k = 1 - c;
    // clang-format off
    const GLfloat rotation[] = {
        x * x * k + c, x * y * k + z * s, x * z * k - y * s, 0,
        x * y * k - z * s, y * y * k + c, y * z * k + x * s, 0,
        x * z * k + y * s, y * z * k - x * s, z * z * k + c, 0,
        0, 0, 0, 1
    };
    // clang-format on
    glMultMatrixf(rotation);
}

void glOrthof(GLfloat left, GLfloat right, GLfloat bottom, GLfloat top, GLfloat zNear, GLfloat zFar) {
    const float width = right - left, height = top - bottom, depth = zFar - zNear;
    glTranslatef(-(right + left) / width, -(top + bottom) / height, -(zFar + zNear) / depth);
    glScalef(2 / width, 2 / height, -2 / depth);
}

void glColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a) {
    state.color[0] = r;
    state.color[1] = g;
    state.color[2] = b;
    state.color[3] = a;
    glVertexAttrib4fv(Color, state.color);
}

void glNormal3f(GLfloat x, GLfloat y, GLfloat z) {
    glVertexAttrib3f(Normal, x, y, z);
}

void glShadeModel(GLenum mode) {
    glUniform1i(state.flatColor, mode == GL_FLAT);
}

void glAlphaFunc(GLenum, GLfloat reference) {
    state.alphaReference = reference;
    state.set(GL_ALPHA_TEST, state.hasAlphaTest);
}

void glFogf(GLenum parameter, GLfloat value) {
    if (parameter == GL_FOG_START)
        state.fogStart = value;
    else if (parameter == GL_FOG_END)
        state.fogEnd = value;
    else if (parameter == GL_FOG_DENSITY)
        state.fogDensity = value;
    state.uploadFog();
}

void glFogx(GLenum parameter, GLint value) {
    if (parameter == GL_FOG_MODE) state.isFogExponential = value == GL_EXP;
    state.uploadFog();
}

void glFogfv(GLenum parameter, const GLfloat* values) {
    if (parameter != GL_FOG_COLOR) return;
    std::copy_n(values, 3, state.evenFogColor);
    state.uploadFogColor();
}

void glLightfv(GLenum light, GLenum parameter, const GLfloat* values) {
    const int index = light - GL_LIGHT0;
    if (parameter == GL_POSITION) {
        // As in OpenGL, the matrix of this moment turns the light
        const float* m = state.modelView.current.data;
        GLfloat* direction = state.directions[index];
        for (int i = 0; i < 3; ++i)
            direction[i] = m[i] * values[0] + m[4 + i] * values[1] + m[8 + i] * values[2];
        const float length = std::hypot(direction[0], direction[1], direction[2]);
        for (int i = 0; i < 3; ++i)
            direction[i] /= length;
    } else if (parameter == GL_DIFFUSE) {
        state.strengths[index] = values[0];
    }
    state.areLightsChanged = true;
}

void glLightModelf(GLenum, GLfloat) {}

void glLightModelfv(GLenum parameter, const GLfloat* values) {
    if (parameter == GL_LIGHT_MODEL_AMBIENT) glUniform1f(state.ambientLight, values[0]);
}

void glClientActiveTexture(GLenum unit) {
    state.coordinates = unit == GL_TEXTURE0 ? Uv : LightUv;
}

void glEnableClientState(GLenum array) {
    glEnableVertexAttribArray(getAttribute(array));
}

void glDisableClientState(GLenum array) {
    const GLuint attribute = getAttribute(array);
    glDisableVertexAttribArray(attribute);
    if (attribute == Color) glVertexAttrib4fv(Color, state.color);
}

void glVertexPointer(GLint size, GLenum type, GLsizei stride, const GLvoid* pointer) {
    glVertexAttribPointer(Position, size, type, GL_FALSE, stride, pointer);
}

void glTexCoordPointer(GLint size, GLenum type, GLsizei stride, const GLvoid* pointer) {
    glVertexAttribPointer(state.coordinates, size, type, GL_FALSE, stride, pointer);
}

void glColorPointer(GLint size, GLenum type, GLsizei stride, const GLvoid* pointer) {
    glVertexAttribPointer(Color, size, type, GL_TRUE, stride, pointer);
}

void glNormalPointer(GLenum type, GLsizei stride, const GLvoid* pointer) {
    glVertexAttribPointer(Normal, 3, type, GL_TRUE, stride, pointer);
}
