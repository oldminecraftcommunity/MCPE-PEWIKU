#include "ChunkShader.h"

#include "HeldLight.h"
#include "gles.h"
#include "sky/CloudShadeMap.h"
#include "sky/CloudShades.h"

// As in the shaders
static_assert(CloudShadeMap::Width == 1024);
static_assert(sizeof(HeldLight::Lamps) == HeldLight::MaxLamps * 4 * sizeof(GLfloat));

ChunkShader::Fog ChunkShader::fog = Fog::Radial;
bool ChunkShader::hasSmoothPixels = false;

// Of CloudShadeMap
constexpr GLenum ShadeUnit = GL_TEXTURE3;

static void bindShades() {
    if (!CloudShades::isAnywhere()) return;
    glActiveTexture(ShadeUnit);
    CloudShades::bind();
    glActiveTexture(GL_TEXTURE0);
}

bool ChunkShader::isNeeded() {
    return HeldLight::isAnywhere() || CloudShades::isAnywhere() || hasSmoothPixels;
}

#ifdef OPENGL_ES

bool ChunkShader::isSupported() {
    return true;
}

ChunkShader::ChunkShader() : isOn(isNeeded()) {
    if (!isOn) return;
    FixedFunction::setHeldLamps(&HeldLight::getLamps()[0].x);
    FixedFunction::setSmoothPixels(hasSmoothPixels);
    bindShades();
    const Vec3& place = CloudShades::getPlace();
    FixedFunction::setCloudShades(place.x, place.z, CloudShades::getStrength());
}

ChunkShader::~ChunkShader() {
    constexpr HeldLight::Lamps None;
    if (!isOn) return;
    FixedFunction::setHeldLamps(&None[0].x);
    FixedFunction::setSmoothPixels(false);
    FixedFunction::setCloudShades(0, 0, 0);
}

void ChunkShader::onGraphicsReset() {}

#else

namespace {

// Besides the lamps, all is as OpenGL 1 does it: the texture matrices and the texgen of RadialFog
constexpr char VertexText[] = R"(#version 120
uniform vec4 lamps[8]; // HeldLight::Lamp
uniform vec3 shadePlace; // CloudShades: x, z, strength
varying vec3 shadePoint;

void main() {
    gl_Position = ftransform();
    vec4 eye = gl_ModelViewMatrix * gl_Vertex;
    gl_FogFragCoord = abs(eye.z);
    gl_FrontColor = gl_Color;
    gl_TexCoord[0] = gl_TextureMatrix[0] * gl_MultiTexCoord0;

    float light = 0.0;
    for (int i = 0; i < 8; ++i) light = max(light, lamps[i].w - distance(gl_Vertex.xyz, lamps[i].xyz));
    vec4 lightPoint = gl_MultiTexCoord1;
    lightPoint.x = max(lightPoint.x, light * 256.0); // LightTexture::UnitsPerLevel
    gl_TexCoord[1] = gl_TextureMatrix[1] * lightPoint;

    float openness = mod(lightPoint.y / 256.0, 16.0) / 15.0; // LightTexture::getSkyLevel
    // 1024: CloudShadeMap::Width
    shadePoint = vec3((gl_Vertex.xz + shadePlace.xy) / 1024.0, openness * openness * shadePlace.z);

    gl_TexCoord[2] = vec4(dot(eye, gl_EyePlaneS[2]), dot(eye, gl_EyePlaneT[2]), 0.0, 1.0);
}
)";

// Besides the pixels of the blocks, all is as LightTexture and RadialFog set the texture units
constexpr char PixelText[] = R"(#version 120
uniform sampler2D terrain, lightMap, fogMap, shades;
varying vec3 shadePoint;
uniform bool smoothPixels;
uniform int fogKind; // ChunkShader::Fog

vec4 takeTerrain(vec2 place) {
    if (smoothPixels) {
        const float Size = 512.0; // of TerrainTexture
        vec2 pixel = place * Size;
        vec2 edge = floor(pixel + 0.5);
        vec2 width = clamp(fwidth(pixel), 0.0001, 1.0);
        place = (edge + clamp((pixel - edge) / width, -0.5, 0.5)) / Size;
    }
    return texture2D(terrain, place);
}

void main() {
    vec4 color = gl_Color * takeTerrain(gl_TexCoord[0].xy);
    color.rgb *= texture2D(lightMap, gl_TexCoord[1].xy).rgb;
    if (shadePoint.z > 0.0)
        color.rgb *= 1.0 - shadePoint.z * texture2D(shades, shadePoint.xy).r * vec3(1.0, 0.92, 0.7); // CloudShades::shade
    vec4 fog = fogKind == 2 ? vec4(gl_Fog.color.rgb, 1.0 - exp(-gl_Fog.density * gl_FogFragCoord))
                            : texture2D(fogMap, gl_TexCoord[2].xy);
    if (fogKind == 1) color.a = mix(color.a, 1.0, fog.a);
    gl_FragColor = vec4(mix(color.rgb, fog.rgb, fog.a), color.a);
}
)";

struct Program {
    GLuint id = 0;
    GLint lamps = -1, smoothPixels = -1, fogKind = -1, shadePlace = -1;
    bool isTried = false;
} program;

GLuint compile(GLenum type, const char* text) {
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    GLint isCompiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &isCompiled);
    if (isCompiled) return shader;

    char log[1024] = {};
    glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
    LOGE("The shader of the chunks: {}\n", log);
    glDeleteShader(shader);
    return 0;
}

GLuint link(GLuint vertex, GLuint pixel) {
    const GLuint id = glCreateProgram();
    glAttachShader(id, vertex);
    glAttachShader(id, pixel);
    glLinkProgram(id);
    GLint isLinked = GL_FALSE;
    glGetProgramiv(id, GL_LINK_STATUS, &isLinked);
    if (isLinked) return id;

    char log[1024] = {};
    glGetProgramInfoLog(id, sizeof(log), nullptr, log);
    LOGE("The program of the chunks: {}\n", log);
    glDeleteProgram(id);
    return 0;
}

// Stays without an id where it can't be made
void create() {
    program.isTried = true;
    if (!GLEW_VERSION_2_1) return;

    const GLuint vertex = compile(GL_VERTEX_SHADER, VertexText), pixel = compile(GL_FRAGMENT_SHADER, PixelText);
    if (vertex && pixel) program.id = link(vertex, pixel);
    glDeleteShader(vertex);
    glDeleteShader(pixel);
    if (program.id == 0) return;

    const auto find = [](const char* name) { return glGetUniformLocation(program.id, name); };
    program.lamps = find("lamps");
    program.smoothPixels = find("smoothPixels");
    program.fogKind = find("fogKind");
    program.shadePlace = find("shadePlace");
    glUseProgram(program.id);
    glUniform1i(find("terrain"), 0);
    glUniform1i(find("lightMap"), 1);
    glUniform1i(find("fogMap"), 2);
    glUniform1i(find("shades"), ShadeUnit - GL_TEXTURE0);
    glUseProgram(0);
}

} // namespace

bool ChunkShader::isSupported() {
    if (!program.isTried) create();
    return program.id != 0;
}

ChunkShader::ChunkShader() : isOn(isNeeded() && isSupported()) {
    if (!isOn) return;
    bindShades();
    glUseProgram(program.id);
    const Vec3& place = CloudShades::getPlace();
    glUniform3f(program.shadePlace, place.x, place.z, CloudShades::getStrength());
    glUniform4fv(program.lamps, HeldLight::MaxLamps, &HeldLight::getLamps()[0].x);
    glUniform1i(program.smoothPixels, hasSmoothPixels);
    glUniform1i(program.fogKind, static_cast<int>(fog));
}

ChunkShader::~ChunkShader() {
    if (isOn) glUseProgram(0);
}

void ChunkShader::onGraphicsReset() {
    program = {};
}

#endif
