#ifndef NINECRAFTAPP_H__
#define NINECRAFTAPP_H__

#include "world/Pos.h"
#include "App.h"
#include "client/Minecraft.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include <string>

class Level;
class LocalPlayer;
class ExternalFileLevelStorageSource;
class CaptureMode;

class NinecraftApp : public Minecraft
{
public:
    NinecraftApp();
    ~NinecraftApp() override;

    void init() override;
    void teardown();

    void update() override;

    bool handleBack(bool isDown) override;

protected:
    void onGraphicsReset() override;

private:
    void initGLStates();
    void restartServer();

    void updateStats();

    int _frames = 0;
    // Set when PEWIKU_CAPTURE asks for screenshots (client only)
    CaptureMode* _capture = nullptr;

    static bool _hasInitedStatics;
};

#endif //NINECRAFTAPP_H__
