#ifndef CONFIGLISTENER_H__
#define CONFIGLISTENER_H__

#include "PixelCalc.h"
class Minecraft;
class Options;

class Config
{
public:
    int width;
    int height;

    PixelCalc pixelCalc;
    PixelCalc pixelCalcUi;

    Minecraft* minecraft;
    Options* options;
};

Config createConfig(Minecraft* mc);

// Interface for Configuration-Changed listener
// This can mean (for instance);
// - Screen has changed dimensions, or rotation if rotations are enabled
// - New input device or control mechanism
class IConfigListener
{
public:
    virtual ~IConfigListener() = default;
    virtual void onConfigChanged(const Config& config) = 0;
};

#endif /*CONFIGLISTENER_H__*/
