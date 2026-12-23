#include "LightTexture.h"

#include "../../util/Mth.h"
#include "../../world/level/Level.h"
#include "../../world/level/dimension/Dimension.h"

LightColors LightTexture::colors;
GLuint LightTexture::id = 0;
bool LightTexture::isChanged = true;

void LightTexture::update(Level* level, float gamma, float a) {
    const float timeOfDay = level->getTimeOfDay(a);
    if (colors.calculate(timeOfDay, level->dimension->getSunriseColor(timeOfDay, a), gamma)) isChanged = true;
}

void LightTexture::onGraphicsReset() {
    id = 0;
    isChanged = true;
}

LightTexture::Color LightTexture::getColor(const CellLight& light) {
    return colors.blend(light.sky, light.block);
}

void LightTexture::setGlColor(const CellLight& light) {
    const Color color = getColor(light);
    glColor4f2(color.r, color.g, color.b, 1);
}

void LightTexture::setPointer(GLsizei stride, const GLvoid* pointer) {
    glClientActiveTexture(GL_TEXTURE1);
    glTexCoordPointer2(2, GL_SHORT, stride, pointer);
    glClientActiveTexture(GL_TEXTURE0);
}

void LightTexture::enable() {
    glClientActiveTexture(GL_TEXTURE1);
    glEnableClientState2(GL_TEXTURE_COORD_ARRAY);
    glClientActiveTexture(GL_TEXTURE0);

    glActiveTexture(GL_TEXTURE1);
    glEnable2(GL_TEXTURE_2D);
    const bool create = id == 0;
    if (create) {
        glGenTextures(1, &id);
        glBindTexture2(GL_TEXTURE_2D, id);
        glTexParameteri2(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri2(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri2(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri2(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        // A level is a texel, and the colour of a texel is in its middle
        glMatrixMode(GL_TEXTURE);
        glLoadIdentity2();
        glTranslatef2(0.5f / Levels, 0.5f / Levels, 0);
        glScalef2(1.0f / (Levels * UnitsPerLevel), 1.0f / (Levels * UnitsPerLevel), 1);
        glMatrixMode(GL_MODELVIEW);
    } else {
        glBindTexture2(GL_TEXTURE_2D, id);
    }
    if (isChanged) {
        unsigned char pixels[Levels][Levels][3];
        for (int sky = 0; sky < Levels; ++sky) {
            for (int block = 0; block < Levels; ++block) {
                const Color& color = colors.get(sky, block);
                pixels[sky][block][0] = (unsigned char)(color.r * 255 + 0.5f);
                pixels[sky][block][1] = (unsigned char)(color.g * 255 + 0.5f);
                pixels[sky][block][2] = (unsigned char)(color.b * 255 + 0.5f);
            }
        }
        if (create)
            glTexImage2D2(GL_TEXTURE_2D, 0, GL_RGB, Levels, Levels, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
        else
            glTexSubImage2D2(GL_TEXTURE_2D, 0, 0, 0, Levels, Levels, GL_RGB, GL_UNSIGNED_BYTE, pixels);
        isChanged = false;
    }
    glActiveTexture(GL_TEXTURE0);
}

void LightTexture::disable() {
    glActiveTexture(GL_TEXTURE1);
    glDisable2(GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE0);

    glClientActiveTexture(GL_TEXTURE1);
    glDisableClientState2(GL_TEXTURE_COORD_ARRAY);
    glClientActiveTexture(GL_TEXTURE0);
}
