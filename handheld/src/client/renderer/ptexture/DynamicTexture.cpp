#include "DynamicTexture.h"

#include <cstring>
#include "../Textures.h"

//
// DynamicTexture
//
DynamicTexture::DynamicTexture(int tex_) : tex(tex_), replicate(1) {
    memset(pixels, 0, 16 * 16 * 4);
}

void DynamicTexture::bindTexture(Textures* tex) {
    tex->loadAndBindTexture("terrain.png");
}
