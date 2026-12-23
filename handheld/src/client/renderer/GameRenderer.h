#ifndef NET_MINECRAFT_CLIENT_RENDERER__GameRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER__GameRenderer_H__

//package net.minecraft.client.renderer;

#include "gles.h"
#include "CameraMatrix.h"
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

private:
    void setupFog(int i);
    void beginWorldFog();
    void endWorldFog();
    // Fog by horizontal distance from the camera: none up to FogStart of the radius, full from the
    // radius on. Needs the linear fog of setupFog and the camera's matrix as the modelview; false
    // where it can't be done, and the GL fog is the fallback. With fadeAlpha, alpha goes to zero
    // by the density too.
    bool beginRadialFog(float radius, bool fadeAlpha);
    void setEyeColorMask(int eye);
    // The outline and the cracks of the block that the player looks at, as bright behind water as without
    // it. First its pixels are marked in the stencil buffer, before there is water in the depth buffer.
    void markSelection(Mob* cameraEntity, float a);
    void renderSelection(Mob* cameraEntity, float a);
    void drawSelection(Player* player, float a);
    void endRadialFog();

    void tickFov();
    float fogBrightnessTarget();

    void bobHurt(float a, CameraMatrix& transform);
    void bobView(float a, CameraMatrix& transform);

    bool updateFreeformPickDirection(float a, Vec3& outDir);
    void prepareAndRenderClouds(LevelRenderer* levelRenderer, float a);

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

    float fogBrO = 0, fogBr = 0;

    // Set by setupFog when the fog is linear: not under water or lava, not a foggy dimension
    bool linearFog = false;
    bool radialFogOn = false;
    GLuint radialFogTexture = 0;

    float _rotX = 0;
    float _rotY = 0;
    float _rotXlast = 0;
    float _rotYlast = 0;
    float _lastTickT = 0;

    CameraMatrix projection;
    CameraMatrix modelView;

    int viewWidth = 1, viewHeight = 1; // in pixels of what is drawn to
    bool isPicture = false;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__GameRenderer_H__*/
