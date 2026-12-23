#include "IConfigListener.h"
#include "Minecraft.h"

Config createConfig(Minecraft* mc) {
    Config c;
    c.width = mc->width;
    c.height = mc->height;
    c.pixelCalc = mc->pixelCalc;
    c.pixelCalcUi = mc->pixelCalcUi;
    c.minecraft = mc;
    c.options = &mc->options;
    return c;
}
