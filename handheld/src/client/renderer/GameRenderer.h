#ifndef NET_MINECRAFT_CLIENT_RENDERER__GameRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER__GameRenderer_H__

//package net.minecraft.client.renderer;

#include "gles.h"
#include "CameraMatrix.h"
#include "sky/CloudRenderer.h"
#include "SmoothFrame.h"
#include "sky/RadialFog.h"
#include "sky/SkyColors.h"
#include "sky/SkyRenderer.h"
#include <cstddef>
#include "../../util/SmoothFloat.h"
#include "../../world/phys/Vec3.h"

class Minecraft;
class Entity;
class Mob;
class Player;
class ItemInHandRenderer;
class LevelRenderer;
class GameRenderer
{
public:
    GameRenderer(Minecraft* mc_);
    ~GameRenderer();

    void pick(float a);

    void updateAllChunks();
    // Ends the fade of the fog brightness, as if the camera had long stood where it is
    void settleFog();

    void zoomRegion(float zoom, float xa, float ya);
    void unZoomRegion();
    void setupGuiScreen(bool clearColorBuffer);

    void tick(int nTick, int maxTick);
    void render(float a);
    void renderLevel(float a);
    // Only the world, without the hand and the outline of the block in reach
    void renderPicture(int width, int height);
    void renderItemInHand(float a, int eye);

    void onGraphicsReset();

    void setupCamera(float a, int eye);
    void moveCameraToPlayer(float a);

    void setupClearColor(float a);
    float getFov(float a, bool applyEffects);

    // Of the last frame
    const SkyColors& getSkyColors() const { return skyColors; }

private:
    void setupFog(int i);
    void beginWorldFog();
    void endWorldFog();
    void setEyeColorMask(int eye);
    // The outline and the cracks of the block that the player looks at, as bright behind water as without
    // it. First its pixels are marked in the stencil buffer, before there is water in the depth buffer.
    void markSelection(Mob* cameraEntity, float a);
    void renderSelection(Mob* cameraEntity, float a);
    void drawSelection(Player* player, float a);

    void tickFov();
    float fogBrightnessTarget();
    // By the light of a place. The darkest settings only make the fog darker
    float getSkyBrightness(float light) const;
    float getFogBrightness(float light) const;

    void bobHurt(float a, CameraMatrix& transform);
    void bobView(float a, CameraMatrix& transform);

    bool updateFreeformPickDirection(float a, Vec3& outDir);

    // Around the drawing of the sky and of the clouds
    void beginSky();
    void endSky();
    void renderSky(float a);
    // What spreads over the ground from the blocks around, see GroundBlend
    void renderGroundCovers(Mob* cameraEntity, float a);
    void renderSnowflakes(const Vec3& camera, float a);
    // camera: the eyes of the player
    void renderClouds(const Vec3& camera, int eye, float a);
    double getCloudTime(float a) const { return cloudTimeO + static_cast<double>(cloudTime - cloudTimeO) * a; }
    float getSunGlare(float sunAngle, float a) const;
    float getCameraHeight(float playerHeight) const;

public:
    ItemInHandRenderer* itemInHandRenderer;

private:
    Minecraft* mc;

    float renderDistance = 0;
    int _tick = 0;
    Vec3 pickDirection;

    // smooth camera movement
    SmoothFloat smoothTurnX;
    SmoothFloat smoothTurnY;

    //    // third-person distance etc
    //    SmoothFloat smoothDistance = /*new*/ SmoothFloat();
    //    SmoothFloat smoothRotation = /*new*/ SmoothFloat();
    //    SmoothFloat smoothTilt = /*new*/ SmoothFloat();
    //    SmoothFloat smoothRoll = /*new*/ SmoothFloat();

    float thirdDistance = 4;
    float thirdDistanceO = 4;
    float thirdRotation = 0;
    float thirdRotationO = 0;
    float thirdTilt = 0;
    float thirdTiltO = 0;

    // zoom
    float zoom = 1;
    float zoom_x = 0;
    float zoom_y = 0;

    // fov modification
    float fov = 1, oFov = 1;
    float fovOffset = 0;
    float fovOffsetO = 0;
    float _setupCameraFov = 0;

    // roll modification
    float cameraRoll = 0;
    float cameraRollO = 0;

    float fr = 0;
    float fg = 0;
    float fb = 0;

    // The light at the camera, follows it slowly
    float fogBrO = 0, fogBr = 0;

    // Set by setupFog when the fog is linear: not under water or lava, not a foggy dimension
    bool linearFog = false;
    bool isWorldFogRadial = false;
    RadialFog radialFog;
    // The world is drawn into the frame when this is on
    bool isFrameSmooth = false;
    SmoothFrame smoothFrame;

    SkyColors skyColors, fogColors;
    SkyRenderer sky;
    CloudRenderer clouds;
    // In ticks, moves the clouds; stands still while textures don't animate
    long cloudTime = 0, cloudTimeO = 0;

    float _rotX = 0;
    float _rotY = 0;
    float _rotXlast = 0;
    float _rotYlast = 0;
    float _lastTickT = 0;

    CameraMatrix projection;
    CameraMatrix skyProjection; // the same, but it reaches farther
    CameraMatrix modelView;

    int viewWidth = 1, viewHeight = 1; // in pixels of what is drawn to
    bool isPicture = false;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__GameRenderer_H__*/
