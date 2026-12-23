#include "EntityTint.h"

#include "../gles.h"

EntityTintPass::EntityTintPass(const EntityTint& tint) : tint(tint) {
    glDisable2(GL_TEXTURE_2D);
    glDisable2(GL_ALPHA_TEST);
    glEnable2(GL_BLEND);
    glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthFunc(GL_EQUAL);
    setColor();
}

EntityTintPass::~EntityTintPass() {
    glDepthFunc(GL_LEQUAL);
    glDisable2(GL_BLEND);
    glEnable2(GL_ALPHA_TEST);
    glEnable2(GL_TEXTURE_2D);
    glColor4f2(1, 1, 1, 1);
}

void EntityTintPass::setColor() const {
    glColor4f2(tint.r, tint.g, tint.b, tint.a);
}
