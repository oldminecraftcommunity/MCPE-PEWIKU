#ifndef NET_MINECRAFT_CLIENT_RENDERER__GameRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER__GameRenderer_H__

//package net.minecraft.client.renderer;

#include "gles.h"
#include <cstddef>
#include "../../util/SmoothFloat.h"
#include "../../world/phys/Vec3.h"
#include "../gui/IntRectangle.h"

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
	

	void bobHurt(float a);
	void bobView(float a);

	bool updateFreeformPickDirection(float a, Vec3& outDir);
	void prepareAndRenderClouds(LevelRenderer* levelRenderer, float a);

public:
	ItemInHandRenderer* itemInHandRenderer;

private:
	Minecraft* mc;

	float renderDistance;
	int _tick;
	Vec3 pickDirection;

	// smooth camera movement
	SmoothFloat smoothTurnX;
	SmoothFloat smoothTurnY;

	//    // third-person distance etc
	//    SmoothFloat smoothDistance = /*new*/ SmoothFloat();
	//    SmoothFloat smoothRotation = /*new*/ SmoothFloat();
	//    SmoothFloat smoothTilt = /*new*/ SmoothFloat();
	//    SmoothFloat smoothRoll = /*new*/ SmoothFloat();

	float thirdDistance;
	float thirdDistanceO;
	float thirdRotation;
	float thirdRotationO;
	float thirdTilt;
	float thirdTiltO;

	// zoom
	float zoom;
	float zoom_x;
	float zoom_y;

	// fov modification
	float fov, oFov;
	float fovOffset;
	float fovOffsetO;
	float _setupCameraFov;

	// roll modification
	float cameraRoll;
	float cameraRollO;

	float fr;
	float fg;
	float fb;

	float fogBrO, fogBr;

	// Set by setupFog when the fog is linear: not under water or lava, not a foggy dimension
	bool linearFog;
	bool radialFogOn;
	GLuint radialFogTexture;

	float _rotX;
	float _rotY;
	float _rotXlast;
	float _rotYlast;
	float _lastTickT;

	void saveMatrices();
	float lastProjMatrix[16];
	float lastModelMatrix[16];

	// Scissor area that Minecraft::screen defines
	bool useScreenScissor;
	IntRectangle screenScissorArea;

	int viewWidth, viewHeight; // in pixels of what is drawn to
	bool isPicture;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__GameRenderer_H__*/
