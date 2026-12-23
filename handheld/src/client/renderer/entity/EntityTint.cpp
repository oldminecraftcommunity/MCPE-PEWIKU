#include "EntityTint.h"

#include "../gles.h"

EntityTintPass::EntityTintPass(const EntityTint& tint) : tint(tint) {
#ifdef OPENGL_ES
    glDisable2(GL_TEXTURE_2D);
    glDisable2(GL_ALPHA_TEST);
    glDepthFunc(GL_EQUAL);
#else
    // Drivers may give the second draw slightly different depths: it goes a little nearer
    glEnable2(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(0, -4);
    // The texture only cuts out its holes
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_REPLACE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_PRIMARY_COLOR);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_PRIMARY_COLOR);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_ALPHA, GL_TEXTURE);
#endif
    glEnable2(GL_BLEND);
    glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    setColor();
}

EntityTintPass::~EntityTintPass() {
    glDisable2(GL_BLEND);
#ifdef OPENGL_ES
    glDepthFunc(GL_LEQUAL);
    glEnable2(GL_ALPHA_TEST);
    glEnable2(GL_TEXTURE_2D);
#else
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glPolygonOffset(0, 0);
    glDisable2(GL_POLYGON_OFFSET_FILL);
#endif
    glColor4f2(1, 1, 1, 1);
}

void EntityTintPass::setColor() const {
    glColor4f2(tint.r, tint.g, tint.b, tint.a);
}
