#include "GameRenderer.h"
#include "gles.h"

#include <cmath>
#include <vector>

#include "../../util/Mth.h"
#include "../../util/PerfTimer.h"

#include "LevelRenderer.h"
#include "ItemInHandRenderer.h"
#include "culling/AllowAllCuller.h"
#include "culling/FrustumCuller.h"
#include "entity/EntityRenderDispatcher.h"
#include "../Minecraft.h"
#include "../gamemode/GameMode.h"
#include "../particle/ParticleEngine.h"
#include "../player/LocalPlayer.h"
#include "../gui/Screen.h"
#include "../../world/level/Level.h"
#include "../../world/entity/Mob.h"
#include "../../world/level/chunk/ChunkCache.h"
#include "../../world/level/material/Material.h"
#include "../../world/Facing.h"
#include "../../platform/input/Mouse.h"
#include "../../platform/input/Multitouch.h"
#include "../../NinecraftApp.h"
#include "../../world/level/tile/Tile.h"
#include "../player/input/IInputHolder.h"
#include "Textures.h"
#include "Tesselator.h"

static int _shTicks = -1;

// Narrow enough for things to be seen in a small picture
constexpr float PictureFov = 45;

// Share of the render distance where the fog begins
constexpr float FogStart = 0.3f;
// Blocks from the camera to the edge of the clouds, where they have faded out, at any render distance
constexpr float CloudRadius = 512;

// The fog over the world, the sky and the clouds goes by horizontal distance from the camera, not by
// depth as GL fog does. OpenGL ES counts it in the shader, see FixedFunction.
// On the desktop texture unit 2 holds the density as a radial gradient, texgen maps the camera-relative
// x and z onto it, and the combiner mixes in the fog colour by that density.
constexpr int RadialFogSize = 256;
// The share of the radius where the fog is full: one texel inside the edge of the texture, so that the
// clamped edge beyond is full too
constexpr float RadialFogEnd = 1 - 2.0f / RadialFogSize;

#ifndef OPENGL_ES
static GLuint createRadialFogTexture() {
    // The middle is the camera, the edges are the fog radius away
    std::vector<unsigned char> density(RadialFogSize * RadialFogSize);
    for (int y = 0; y < RadialFogSize; ++y) {
        for (int x = 0; x < RadialFogSize; ++x) {
            const float dx = (x + 0.5f) * 2 / RadialFogSize - 1;
            const float dy = (y + 0.5f) * 2 / RadialFogSize - 1;
            const float f = (std::sqrt(dx * dx + dy * dy) - FogStart) / (RadialFogEnd - FogStart);
            density[y * RadialFogSize + x] = (unsigned char)(Mth::clamp(f, 0.0f, 1.0f) * 255 + 0.5f);
        }
    }

    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, RadialFogSize, RadialFogSize, 0, GL_ALPHA, GL_UNSIGNED_BYTE, &density[0]);
    return id;
}
#endif

GameRenderer::GameRenderer(Minecraft* mc) : mc(mc), pickDirection(1, 0, 0) {
    itemInHandRenderer = new ItemInHandRenderer(mc);

    EntityRenderDispatcher* e = EntityRenderDispatcher::getInstance();
    e->itemInHandRenderer = itemInHandRenderer;
    e->textures = mc->textures;
}

GameRenderer::~GameRenderer() {
    delete itemInHandRenderer;
}

/*private*/
void GameRenderer::setupCamera(float a, int eye) {
    renderDistance = (float)(16 * 16 >> (mc->options.viewDistance));

    const float eyeOffset = mc->options.anaglyph3d ? float(eye * 2 - 1) : 0;
    _setupCameraFov = getFov(a, true);
    projection = CameraMatrix::perspective(
        _setupCameraFov, viewWidth / (float)viewHeight, 0.05f, renderDistance, zoom,
        (zoom != 1 ? zoom_x : 0) - eyeOffset * 0.07f, zoom != 1 ? -zoom_y : 0
    );

    modelView = CameraMatrix{};
    modelView.translate(eyeOffset * 0.1f, 0, 0);
    bobHurt(a, modelView);
    if (mc->options.bobView) bobView(a, modelView);
    moveCameraToPlayer(a);

    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(projection.data);
    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(modelView.data);
}

extern int _t_keepPic;

/*public*/
void GameRenderer::render(float a) {
    viewWidth = mc->width;
    viewHeight = mc->height;
    glViewport(0, 0, viewWidth, viewHeight);
    TIMER_PUSH("mouse");
    if (mc->player && mc->mouseGrabbed) {
        mc->mouseHandler.poll();
        // printf("Controller.x,y : %f,%f\n", Controller::getX(0), Controller::getY(0));

        float ss = mc->options.sensitivity * 0.6f + 0.2f;
        float sens = (ss * ss * ss) * 8;
        float xo = mc->mouseHandler.xd * sens * 4.f;
        float yo = mc->mouseHandler.yd * sens * 4.f;

        const float now = _tick + a;
        float deltaT = now - _lastTickT;
        if (deltaT > 3.0f) deltaT = 3.0f;
        _lastTickT = now;

        _rotX += xo;
        _rotY += yo;

        int yAxis = -1;
        if (mc->options.invertYMouse) yAxis = 1;

        if (!mc->isScreenCovering()) {
            mc->player->turn(deltaT * _rotXlast, deltaT * _rotYlast * yAxis);
        }
    }

    int xMouse = Gui::scale.pixelAt(Mouse::getX());
    int yMouse = Gui::scale.pixelAt(Mouse::getY());
    if (!mc->supportNonTouchScreen()) {
        const int pid = Multitouch::getFirstActivePointerIdEx();
        if (pid >= 0) {
            xMouse = Gui::scale.pixelAt(Multitouch::getX(pid));
            yMouse = Gui::scale.pixelAt(Multitouch::getY(pid));
        } else {
            xMouse = -9999;
            yMouse = -9999;
        }
    }
    TIMER_POP();

    bool hasClearedColorBuffer = false;
    bool hasSetupGuiScreen = false;
    if (mc->isLevelGenerated()) {

        TIMER_PUSH("level");
        if (_t_keepPic < 0) {
            if (!(mc->screen && !mc->screen->renderGameBehind())) {

                renderLevel(a);
                hasClearedColorBuffer = true;

                if (!mc->options.hideGui) {
                    TIMER_POP_PUSH("gui");
                    setupGuiScreen(false);
                    hasSetupGuiScreen = true;
                    mc->gui.render(a);
                }
            }
        }
        TIMER_POP();

    } else {
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity2();
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity2();
        setupGuiScreen(true);
        hasSetupGuiScreen = true;
        hasClearedColorBuffer = true;
    }
    //@todo
    if (!hasSetupGuiScreen) setupGuiScreen(!hasClearedColorBuffer);

    if (mc->player && mc->screen == nullptr) {
        if (mc->inputHolder) mc->inputHolder->render(a);
        if (mc->player->input) mc->player->input->render(a);
    }

    if (mc->screen != nullptr) {
        mc->screen->render(xMouse, yMouse, a);
        if (mc->screen != nullptr) mc->screen->renderTextInput(xMouse, yMouse);
    }
}

void GameRenderer::renderPicture(int width, int height) {
    viewWidth = width;
    viewHeight = height;
    isPicture = true;
    renderLevel(1);
    isPicture = false;
}

/*public*/
void GameRenderer::renderLevel(float a) {

    if (mc->cameraTargetPlayer == nullptr) {
        if (mc->player) {
            mc->cameraTargetPlayer = mc->player;
        } else {
            return;
        }
    }

    TIMER_PUSH("pick");
    pick(a);
    LightTexture::update(mc->level, mc->options.brightness, a);

    Mob* cameraEntity = mc->cameraTargetPlayer;
    LevelRenderer* levelRenderer = mc->levelRenderer;
    ParticleEngine* particleEngine = mc->particleEngine;
    float xOff = cameraEntity->xOld + (cameraEntity->x - cameraEntity->xOld) * a;
    float yOff = cameraEntity->yOld + (cameraEntity->y - cameraEntity->yOld) * a;
    float zOff = cameraEntity->zOld + (cameraEntity->z - cameraEntity->zOld) * a;

    for (int i = 0; i < 2; i++) {
        setEyeColorMask(i);

        TIMER_POP_PUSH("clear");
        glViewport(0, 0, viewWidth, viewHeight);
        setupClearColor(a);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        glEnable2(GL_CULL_FACE);

        TIMER_POP_PUSH("camera");
        setupCamera(a, i);

        //         if(mc->options.fancyGraphics) {
        //          setupFog(-1);
        //          TIMER_POP_PUSH("sky");
        //          glFogf(GL_FOG_START, renderDistance  * 0.2f);
        //          glFogf(GL_FOG_END, renderDistance *0.75);
        //             levelRenderer->renderSky(a);
        //          glFogf(GL_FOG_START, renderDistance  * 0.6f);
        //          glFogf(GL_FOG_END, renderDistance);
        //         }
        glEnable2(GL_FOG);
        setupFog(1);

        if (mc->options.ambientOcclusion) {
            glShadeModel2(GL_SMOOTH);
        }

        TIMER_POP_PUSH("frustrum");
        FrustumCuller frustum(projection.data, modelView.data);
        frustum.prepare(xOff, yOff, zOff);

        TIMER_POP_PUSH("culling");
        mc->levelRenderer->cull(&frustum, a);
        mc->levelRenderer->updateDirtyChunks(cameraEntity, false);

        if (mc->options.fancySkies) {
            prepareAndRenderClouds(levelRenderer, a);
        }

        setupFog(0);
        beginWorldFog();

        mc->textures->loadAndBindTexture("terrain.png");
        glDisable2(GL_ALPHA_TEST);
        glDisable2(GL_BLEND);
        glEnable2(GL_CULL_FACE);
        TIMER_POP_PUSH("terrain-0");
        levelRenderer->render(cameraEntity, 0, a);

        TIMER_POP_PUSH("terrain-1");
        glEnable2(GL_ALPHA_TEST);
        levelRenderer->render(cameraEntity, 1, a);

        glShadeModel2(GL_FLAT);
        TIMER_POP_PUSH("entities");
        mc->levelRenderer->renderEntities(cameraEntity->getPos(a), &frustum, a);
        mc->levelRenderer->renderMobCracks(cameraEntity, a);
        //        setupFog(0);
        TIMER_POP_PUSH("particles");
        particleEngine->render(cameraEntity, a);

        const bool hasSelection = zoom == 1 && !isPicture && cameraEntity->isPlayer() && mc->hitResult.isHit();
        if (hasSelection) {
            glColorMask(false, false, false, false);
            markSelection(cameraEntity, a);
            setEyeColorMask(i);
        }

        glDisable2(GL_BLEND);
        glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        setupFog(0);
        glEnable2(GL_BLEND);
        glDisable2(GL_CULL_FACE);
        glDepthMask(GL_FALSE);
        glDisable2(GL_ALPHA_TEST);
        mc->textures->loadAndBindTexture("terrain.png");
        TIMER_POP_PUSH("terrain-water");
        glEnable2(GL_DEPTH_TEST);
        if (mc->options.ambientOcclusion) glShadeModel2(GL_SMOOTH);
        // Of the faces of the water only the nearest ones show, not those behind them
        glDepthMask(GL_TRUE);
        glColorMask(false, false, false, false);
        const int visibleChunks = levelRenderer->render(cameraEntity, 2, a);
        setEyeColorMask(i);
        glDepthMask(GL_FALSE);
        if (visibleChunks > 0) levelRenderer->renderSameAsLast(2, a);
        glShadeModel2(GL_FLAT);

        glDepthMask(GL_TRUE);
        glEnable2(GL_CULL_FACE);
        glDisable2(GL_BLEND);
        glEnable2(GL_ALPHA_TEST);

        if (hasSelection) renderSelection(cameraEntity, a);

        endWorldFog();
        //
        //        setupFog(0);
        //        glEnable2(GL_FOG);
        ////        levelRenderer->renderClouds(a);
        //        glDisable2(GL_FOG);
        setupFog(1);

        if (zoom == 1 && !isPicture) {
            TIMER_POP_PUSH("hand");
            glClear(GL_DEPTH_BUFFER_BIT);
            renderItemInHand(a, i);
        }

        if (!mc->options.anaglyph3d) {
            TIMER_POP();
            return;
        }
    }
    glColorMask(true, true, true, false);
    TIMER_POP();
}

void GameRenderer::tickFov() {
    if (mc->cameraTargetPlayer != mc->player) return;

    oFov = fov;
    fov += (mc->player->getFieldOfViewModifier() - fov) * 0.5f;
}

/*private*/
float GameRenderer::getFov(float a, bool applyEffects) {
    if (isPicture) return PictureFov;
    Mob* player = mc->cameraTargetPlayer;
    float fov = (float)mc->options.fov;

    if (applyEffects) fov *= this->oFov + (this->fov - this->oFov) * a;

    if (player->isUnderLiquid(Material::water)) {
        // original 60/70 ratio
        fov *= (60.0f / 70.0f);
    }
    if (player->health <= 0) {
        float duration = player->deathTime + a;

        fov /= ((1 - 500 / (duration + 500)) * 2.0f + 1);
    }
    return fov + fovOffsetO + (fovOffset - fovOffsetO) * a;
}

/*private*/
void GameRenderer::moveCameraToPlayer(float a) {
    Entity* player = mc->cameraTargetPlayer;

    float heightOffset = player->heightOffset - 1.62f;

    float x = player->xo + (player->x - player->xo) * a;
    float y = player->yo + (player->y - player->yo) * a - heightOffset;
    // printf("camera y: %f\n", y);
    float z = player->zo + (player->z - player->zo) * a;

    // printf("rot: %f %f\n", cameraRollO, cameraRoll);
    modelView.rotateZ(cameraRollO + (cameraRoll - cameraRollO) * a);

    // LOGI("player. alive, removed: {}, {}\n", player->isAlive(), player->removed);
    if (player->isPlayer() && ((Player*)player)->isSleeping()) {
        heightOffset += 1.0;
        modelView.translate(0.0f, 0.3f, 0);
        if (!mc->options.fixedCamera) {
            int t = mc->level->getTile(Mth::floor(player->x), Mth::floor(player->y), Mth::floor(player->z));
            if (t == Tile::bed->id) {
                int data = mc->level->getData(Mth::floor(player->x), Mth::floor(player->y), Mth::floor(player->z));

                int direction = data & 3;
                modelView.rotateY(float(direction * 90));
            }
            modelView.rotateY(-(player->yRotO + (player->yRot - player->yRotO) * a + 180));
            modelView.rotateX(-(player->xRotO + (player->xRot - player->xRotO) * a));
        }
    } else if (mc->options.thirdPersonView /* || (player->isPlayer() && !player->isAlive())*/) {
        float cameraDist = thirdDistanceO + (thirdDistance - thirdDistanceO) * a;

        if (mc->options.fixedCamera) {

            float rotationY = thirdRotationO + (thirdRotation - thirdRotationO) * a;
            float xRot = thirdTiltO + (thirdTilt - thirdTiltO) * a;

            modelView.translate(0, 0, (float)-cameraDist);
            modelView.rotateX(xRot);
            modelView.rotateY(rotationY);
        } else {
            float yRot = player->yRot;
            float xRot = player->xRot /* + 180.0f*/;
            float xd = -Mth::sin(yRot / 180 * Mth::PI) * Mth::cos(xRot / 180 * Mth::PI) * cameraDist;
            float zd = Mth::cos(yRot / 180 * Mth::PI) * Mth::cos(xRot / 180 * Mth::PI) * cameraDist;
            float yd = -Mth::sin(xRot / 180 * Mth::PI) * cameraDist;

            for (int i = 0; i < 8; i++) {
                float xo = (float)((i & 1) * 2 - 1);
                float yo = (float)(((i >> 1) & 1) * 2 - 1);
                float zo = (float)(((i >> 2) & 1) * 2 - 1);

                xo *= 0.1f;
                yo *= 0.1f;
                zo *= 0.1f;

                HitResult hr = mc->level->clip(
                    Vec3(x + xo, y + yo, z + zo), Vec3(x - xd + xo + zo, y - yd + yo, z - zd + zo)
                ); // newTemp
                if (hr.type != NO_HIT) {
                    float dist = hr.pos.distanceTo(Vec3(x, y, z)); // newTemp
                    if (dist < cameraDist) cameraDist = dist;
                }
            }
            modelView.rotateX(player->xRot - xRot);
            modelView.rotateY(player->yRot - yRot);
            modelView.translate(0, 0, (float)-cameraDist);
            modelView.rotateY(yRot - player->yRot);
            modelView.rotateX(xRot - player->xRot);
        }
    } else {
        modelView.translate(0, 0, -0.1f);
    }

    if (!mc->options.fixedCamera) {
        modelView.rotateX(player->xRotO + (player->xRot - player->xRotO) * a);
        modelView.rotateY(player->yRotO + (player->yRot - player->yRotO) * a + 180);
        // if (_t_keepPic > 0)
    }
    modelView.translate(0, heightOffset, 0);
}

/*private*/
void GameRenderer::bobHurt(float a, CameraMatrix& transform) {
    Mob* player = mc->cameraTargetPlayer;

    float hurt = player->hurtTime - a;

    if (player->health <= 0) {
        float duration = player->deathTime + a;
        transform.rotateZ(40 - (40 * 200) / (duration + 200));
    }

    if (player->hurtTime <= 0) return;

    hurt /= player->hurtDuration;
    hurt = (float)Mth::sin(hurt * hurt * hurt * hurt * Mth::PI);

    float rr = player->hurtDir;

    transform.rotateY(-rr);
    transform.rotateZ(-hurt * 14);
    transform.rotateY(+rr);
}

/*private*/
void GameRenderer::bobView(float a, CameraMatrix& transform) {
    // if (mc->options.thirdPersonView) return;
    if (!(mc->cameraTargetPlayer->isPlayer())) {
        return;
    }
    Player* player = (Player*)mc->cameraTargetPlayer;

    float wda = player->walkDist - player->walkDistO;
    float b = -(player->walkDist + wda * a);
    float bob = player->oBob + (player->bob - player->oBob) * a;
    float tilt = player->oTilt + (player->tilt - player->oTilt) * a;
    transform.translate((float)Mth::sin(b * Mth::PI) * bob * 0.5f, -(float)std::abs(Mth::cos(b * Mth::PI) * bob), 0);
    transform.rotateZ((float)Mth::sin(b * Mth::PI) * bob * 3);
    transform.rotateX((float)std::abs(Mth::cos(b * Mth::PI - 0.2f) * bob) * 5);
    transform.rotateX((float)tilt);
}

/*private*/
void GameRenderer::setupFog(int i) {
    Mob* player = mc->cameraTargetPlayer;
    float fogBuffer[4] = {fr, fg, fb, 1};

    glFogfv(GL_FOG_COLOR, (GLfloat*)fogBuffer);
    glColor4f2(1, 1, 1, 1);

    linearFog = false;
    if (player->isUnderLiquid(Material::water)) {
        glFogx(GL_FOG_MODE, GL_EXP);
        glFogf(GL_FOG_DENSITY, 0.1f); // was 0.06

        //        float rr = 0.4f;
        //        float gg = 0.4f;
        //        float bb = 0.9f;
        //
        //        if (mc->options.anaglyph3d) {
        //            float rrr = (rr * 30 + gg * 59 + bb * 11) / 100;
        //            float ggg = (rr * 30 + gg * 70) / (100);
        //            float bbb = (rr * 30 + bb * 70) / (100);
        //
        //            rr = rrr;
        //            gg = ggg;
        //            bb = bbb;
        //        }
    } else if (player->isUnderLiquid(Material::lava)) {
        glFogx(GL_FOG_MODE, GL_EXP);
        glFogf(GL_FOG_DENSITY, 2.f); // was 0.06
                                     //        float rr = 0.4f;
                                     //        float gg = 0.3f;
                                     //        float bb = 0.3f;
                                     //
                                     //        if (mc->options.anaglyph3d) {
                                     //            float rrr = (rr * 30 + gg * 59 + bb * 11) / 100;
                                     //            float ggg = (rr * 30 + gg * 70) / (100);
                                     //            float bbb = (rr * 30 + bb * 70) / (100);
                                     //
                                     //            rr = rrr;
                                     //            gg = ggg;
                                     //            bb = bbb;
                                     //        }
    } else {
        glFogx(GL_FOG_MODE, GL_LINEAR);
        glFogf(GL_FOG_START, renderDistance * FogStart);
        glFogf(GL_FOG_END, renderDistance);
        if (i < 0) {
            glFogf(GL_FOG_START, 0);
            glFogf(GL_FOG_END, renderDistance * 1.0f);
        }

        if (mc->level->dimension->foggy) {
            glFogf(GL_FOG_START, 0);
        } else {
            linearFog = true;
        }
    }

    glEnable2(GL_COLOR_MATERIAL);
    // glColorMaterial(GL_FRONT, GL_AMBIENT);
}

// Call after setupFog(0), with the camera's matrix as the modelview
void GameRenderer::beginWorldFog() {
    if (!beginRadialFog(renderDistance, false)) glEnable2(GL_FOG);
}

void GameRenderer::endWorldFog() {
    glDisable2(GL_FOG);
    endRadialFog();
}

bool GameRenderer::beginRadialFog(float radius, bool fadeAlpha) {
    radialFogOn = false;
#ifdef OPENGL_ES
    radialFogOn = linearFog;
    if (radialFogOn) FixedFunction::beginRadialFog(radius * FogStart, radius * RadialFogEnd, fadeAlpha);
#else
    radialFogOn = linearFog && GLEW_VERSION_1_3;
    if (!radialFogOn) return false;
    glDisable2(GL_FOG);

    // After the light, see LightTexture
    glActiveTexture(GL_TEXTURE2);
    if (!radialFogTexture) radialFogTexture = createRadialFogTexture();
    glBindTexture(GL_TEXTURE_2D, radialFogTexture);
    glEnable(GL_TEXTURE_2D);

    // GL takes eye planes through the inverse of the current modelview: s and t follow the
    // camera-relative x and z that chunks, entities, particles, the sky and the clouds are drawn in
    const GLfloat scale = 0.5f / radius;
    const GLfloat planeS[4] = {scale, 0, 0, 0.5f};
    const GLfloat planeT[4] = {0, 0, scale, 0.5f};
    glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glTexGenfv(GL_S, GL_EYE_PLANE, planeS);
    glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glTexGenfv(GL_T, GL_EYE_PLANE, planeT);
    glEnable(GL_TEXTURE_GEN_S);
    glEnable(GL_TEXTURE_GEN_T);

    // rgb = fog colour * density + previous * (1 - density)
    const GLfloat fogColor[4] = {fr, fg, fb, 1};
    glTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, fogColor);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_INTERPOLATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_CONSTANT);
    glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_COLOR);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_RGB, GL_PREVIOUS);
    glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_RGB, GL_SRC_COLOR);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE2_RGB, GL_TEXTURE);
    glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND2_RGB, GL_SRC_ALPHA);
    if (fadeAlpha) {
        // alpha = previous * (1 - density)
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
        glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_PREVIOUS);
        glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_ALPHA, GL_SRC_ALPHA);
        glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_ALPHA, GL_TEXTURE);
        glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    } else {
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_REPLACE);
        glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_PREVIOUS);
        glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_ALPHA, GL_SRC_ALPHA);
    }

    glActiveTexture(GL_TEXTURE0);
#endif
    return radialFogOn;
}

void GameRenderer::endRadialFog() {
    if (!radialFogOn) return;
#ifdef OPENGL_ES
    FixedFunction::endRadialFog();
#else
    glActiveTexture(GL_TEXTURE2);
    glDisable(GL_TEXTURE_GEN_S);
    glDisable(GL_TEXTURE_GEN_T);
    glDisable(GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE0);
#endif
    radialFogOn = false;
}

// In anaglyph 3D each eye has its own colours
void GameRenderer::setEyeColorMask(int eye) {
    if (!mc->options.anaglyph3d)
        glColorMask(true, true, true, true);
    else if (eye == 0)
        glColorMask(false, true, true, false);
    else
        glColorMask(true, false, false, false);
}

void GameRenderer::markSelection(Mob* cameraEntity, float a) {
    glEnable2(GL_STENCIL_TEST);
    glStencilFunc(GL_ALWAYS, 1, 0xff);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glDepthMask(GL_FALSE);
    drawSelection((Player*)cameraEntity, a);
    glDepthMask(GL_TRUE);
    glDisable2(GL_STENCIL_TEST);
}

void GameRenderer::renderSelection(Mob* cameraEntity, float a) {
    TIMER_POP_PUSH("select");
    glEnable2(GL_STENCIL_TEST);
    glStencilFunc(GL_EQUAL, 1, 0xff);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);

    // Make the marked pixels as far as can be, so that only the selection itself hides parts of it
    glMatrixMode(GL_PROJECTION);
    glPushMatrix2();
    glLoadIdentity2();
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix2();
    glLoadIdentity2();
    glEnable2(GL_BLEND);
    glBlendFunc2(GL_ZERO, GL_ONE);
    glDisable2(GL_ALPHA_TEST);
    glDisable2(GL_CULL_FACE);
    glDepthFunc(GL_ALWAYS);
    Tesselator& t = Tesselator::instance;
    t.begin();
    t.vertex(-1, -1, 1);
    t.vertex(1, -1, 1);
    t.vertex(1, 1, 1);
    t.vertex(-1, 1, 1);
    t.draw();
    glDepthFunc(GL_LEQUAL);
    glMatrixMode(GL_PROJECTION);
    glPopMatrix2();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix2();
    glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    drawSelection((Player*)cameraEntity, a);
    glDisable2(GL_STENCIL_TEST);
}

void GameRenderer::drawSelection(Player* player, float a) {
    glEnable2(GL_CULL_FACE);
    glDisable2(GL_BLEND);
    glEnable2(GL_ALPHA_TEST);
    if (mc->options.outlineSelection)
        mc->levelRenderer->renderHitOutlineBold(player, mc->hitResult, 0, nullptr, a);
    else
        mc->levelRenderer->renderHitSelect(player, mc->hitResult, 0, nullptr, a);
    mc->levelRenderer->renderHit(player, mc->hitResult, 0, nullptr, a);
}

void GameRenderer::updateAllChunks() {
    mc->levelRenderer->updateDirtyChunks(mc->cameraTargetPlayer, true);
}

void GameRenderer::settleFog() {
    LightTexture::update(mc->level, mc->options.brightness, 0);
    fogBr = fogBrO = fogBrightnessTarget();
}

float GameRenderer::fogBrightnessTarget() {
    const CellLight light = mc->level->getLight(
        Mth::floor(mc->cameraTargetPlayer->x), Mth::floor(mc->cameraTargetPlayer->y),
        Mth::floor(mc->cameraTargetPlayer->z)
    );
    const float brr = LightTexture::getColor(light).brightness();

    float whiteness = (3 - mc->options.viewDistance) / 3.0f;
    return brr * (1 - whiteness) + whiteness;
}

bool GameRenderer::updateFreeformPickDirection(float a, Vec3& outDir) {

    if (!mc->inputHolder->allowPicking()) {
        _shTicks = 1;
        return false;
    }

    Vec3 c = mc->cameraTargetPlayer->getPos(a);

    bool firstPerson = !mc->options.thirdPersonView;
    const float PickingDistance = firstPerson ? 6.0f : 12.0f;

    _shTicks = -1;

    int vp[4] = {0, 0, mc->width, mc->height};
    float pt[3];
    float x = mc->inputHolder->mousex;
    float y = mc->height - mc->inputHolder->mousey;

    // sw.start();

    if (!glhUnProjectf(x, y, 1, modelView.data, projection.data, vp, pt)) {
        return false;
    }
    Vec3 p1(pt[0] + c.x, pt[1] + c.y, pt[2] + c.z);

    glhUnProjectf(x, y, 0, modelView.data, projection.data, vp, pt);
    Vec3 p0(pt[0] + c.x, pt[1] + c.y, pt[2] + c.z);

    outDir = (p1 - p0).normalized();
    p1 = p0 + outDir * PickingDistance;

    // sw.stop();
    // sw.printEvery(30, "unproject ");

    const HitResult& hit = mc->hitResult = mc->level->clip(p0, p1, false);

    // If in 3rd person view - verify that the hit target is within range
    if (!firstPerson && hit.isHit()) {
        const float MaxSqrDist = PickingDistance * PickingDistance;
        if (mc->cameraTargetPlayer->distanceToSqr((float)hit.x, (float)hit.y, (float)hit.z) > MaxSqrDist)
            mc->hitResult.type = NO_HIT;
    }
    return true;
}

/*public*/
void GameRenderer::pick(float a) {
    if (mc->level == nullptr) return;
    if (mc->cameraTargetPlayer == nullptr) return;
    if (!mc->cameraTargetPlayer->isAlive()) return;
    if (mc->isScreenCovering()) {
        mc->hitResult.type = NO_HIT;
        return;
    }

    float range = mc->gameMode->getPickRange();
    bool isPicking = true;

    bool freeform = mc->useTouchscreen() && !mc->options.isJoyTouchArea;
    if (freeform) {
        isPicking = updateFreeformPickDirection(a, pickDirection);
    } else {
        mc->hitResult = mc->cameraTargetPlayer->pick(range, a);
        pickDirection = mc->cameraTargetPlayer->getViewVector(a);
    }

    Vec3 from = mc->cameraTargetPlayer->getPos(a);
    float dist = range;
    if (mc->hitResult.isHit()) {
        dist = mc->hitResult.pos.distanceTo(from);
    }

    if (mc->gameMode->isCreativeType()) {
        /*dist =*/range = 12;
    } else {
        if (dist > 3) dist = 3;
        range = dist;
    }

    Vec3 pv = (pickDirection * range);
    Vec3 to = from + pv;
    mc->cameraTargetPlayer->aimDirection = pickDirection;

    Entity* hovered = nullptr;
    const float g = 1;
    AABB aabb = mc->cameraTargetPlayer->bb.expand(pv.x, pv.y, pv.z).grow(g, g, g);
    EntityList& objects = mc->level->getEntities(mc->cameraTargetPlayer, aabb);
    float nearest = dist;
    for (unsigned int i = 0; i < objects.size(); i++) {
        Entity* e = objects[i];
        if (!e->isPickable()) continue;

        float rr = e->getPickRadius();
        AABB bb = e->bb.grow(rr, rr, rr);
        HitResult p = bb.clip(from, to);
        // printf("Clip Hitresult %d (%d)\n", p.type, p.isHit());

        if (bb.contains(from)) {
            hovered = e;
            nearest = 0;
        } else if (p.isHit()) {
            float dd = from.distanceTo(p.pos);
            if (dd < nearest) {
                hovered = e;
                nearest = dd;
            }
        }
    }

    if (hovered != nullptr) {
        mc->hitResult = HitResult(hovered);
    } else if (isPicking && !mc->hitResult.isHit()) {
        // if we don't have a hit result, attempt to hit the edge of the block we are standing on
        // (this is an pocket edition simplification to help building floors)
        // LOGI("hovered : {} ({:f})\n", mc->hitResult.type, viewVec.y);
        if (pickDirection.y < -.7f) {
            // looking down by more than roughly 45 degrees, fetch a hit to the block standing on
            Vec3 below = from.add(0, -2.0f, 0);

            HitResult downHitResult = mc->level->clip(from, below);
            if (downHitResult.isHit()) {
                mc->hitResult = downHitResult;
                mc->hitResult.indirectHit = true;
                // change face (not up)
                if (std::abs(pickDirection.x) > std::abs(pickDirection.z)) {
                    mc->hitResult.f = (pickDirection.x < 0) ? 4 : 5;
                } else {
                    mc->hitResult.f = (pickDirection.z < 0) ? 2 : 3;
                }
            }
        }
    }
}
/*public*/
void GameRenderer::tick(int nTick, int maxTick) {
    --_t_keepPic;

    if (!mc->player) {
        return;
    }

    if (--_shTicks == 0) mc->hitResult.type = NO_HIT;

    //_rotXlast = _rotX;
    //_rotYlast = _rotY;

    // LOGI("x: {:f}\n", _rotX);

    if (nTick == maxTick) {
        const float tickMult = 1.0f / (float)(1 + maxTick);
        _rotXlast = 0.4f * std::pow(std::abs(_rotX), 1.2f) * tickMult;
        if (_rotX < 0) _rotXlast = -_rotXlast;

        _rotYlast = 0.4f * std::pow(std::abs(_rotY), 1.2f) * tickMult;
        if (_rotY < 0) _rotYlast = -_rotYlast;

        _rotX = 0;
        _rotY = 0;
    }

    fogBrO = fogBr;
    thirdDistanceO = thirdDistance;
    thirdRotationO = thirdRotation;
    thirdTiltO = thirdTilt;
    fovOffsetO = fovOffset;
    cameraRollO = cameraRoll;

    if (mc->cameraTargetPlayer == nullptr) {
        mc->cameraTargetPlayer = mc->player;
    }

    tickFov();

    fogBr += (fogBrightnessTarget() - fogBr) * 0.1f;

    _tick++;

    itemInHandRenderer->tick();
    //    if (mc->isRaining) tickRain();
}

/*private*/
void GameRenderer::setupClearColor(float a) {
    Level* level = mc->level;
    Mob* player = mc->cameraTargetPlayer;

    float whiteness = 1.0f / (4 - mc->options.viewDistance);
    whiteness = 1 - (float)pow(whiteness, 0.25f);

    Vec3 skyColor = level->getSkyColor(mc->cameraTargetPlayer, a);
    float sr = (float)skyColor.x;
    float sg = (float)skyColor.y;
    float sb = (float)skyColor.z;

    Vec3 fogColor = level->getFogColor(a);
    fr = (float)fogColor.x;
    fg = (float)fogColor.y;
    fb = (float)fogColor.z;

    fr += (sr - fr) * whiteness;
    fg += (sg - fg) * whiteness;
    fb += (sb - fb) * whiteness;

    if (player->isUnderLiquid(Material::water)) {
        fr = 0.02f;
        fg = 0.02f;
        fb = 0.2f;
    } else if (player->isUnderLiquid(Material::lava)) {
        fr = 0.6f;
        fg = 0.1f;
        fb = 0.00f;
    }

    float brr = fogBrO + (fogBr - fogBrO) * a;
    fr *= brr;
    fg *= brr;
    fb *= brr;

    if (mc->options.anaglyph3d) {
        float frr = (fr * 30 + fg * 59 + fb * 11) / 100;
        float fgg = (fr * 30 + fg * 70) / (100);
        float fbb = (fr * 30 + fb * 70) / (100);

        fr = frr;
        fg = fgg;
        fb = fbb;
    }

    glClearColor(fr, fg, fb, 1.0f);
}

void GameRenderer::zoomRegion(float zoom, float xa, float ya) {
    this->zoom = zoom;
    this->zoom_x = xa;
    this->zoom_y = ya;
}

void GameRenderer::unZoomRegion() {
    zoom = 1;
}

void GameRenderer::setupGuiScreen(bool clearColorBuffer) {
    // Setup GUI render mode
    GLbitfield clearBits = clearColorBuffer ? GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT : GL_DEPTH_BUFFER_BIT;
    glClear(clearBits);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity2();
    glOrthof(0, Gui::scale.toGui((float)mc->width), Gui::scale.toGui((float)mc->height), 0, 2000, 3000);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity2();
    glTranslatef2(0, 0, -2000);
}

/*private*/
void GameRenderer::renderItemInHand(float a, int eye) {
    glLoadIdentity2();
    if (mc->options.anaglyph3d) glTranslatef2((eye * 2 - 1) * 0.10f, 0, 0);

    glPushMatrix2();
    CameraMatrix hand;
    bobHurt(a, hand);
    if (mc->options.bobView) bobView(a, hand);
    glMultMatrixf(hand.data);

    if (!mc->options.thirdPersonView &&
        (mc->cameraTargetPlayer->isPlayer() && !((Player*)mc->cameraTargetPlayer)->isSleeping())) {
        if (!mc->options.hideGui) {
            const float fov = 70.0f;
            // float fov = getFov(a, false);
            if (fov != _setupCameraFov) {
                glMatrixMode(GL_PROJECTION);
                glLoadIdentity();
                gluPerspective(fov, viewWidth / (float)viewHeight, 0.05f, renderDistance);
                glMatrixMode(GL_MODELVIEW);
            }
            itemInHandRenderer->render(a);
        }
    }

    glPopMatrix2();
    if (!mc->options.thirdPersonView &&
        (mc->cameraTargetPlayer->isPlayer() && !((Player*)mc->cameraTargetPlayer)->isSleeping())) {
        itemInHandRenderer->renderScreenEffect(a);
    }
}

void GameRenderer::onGraphicsReset() {
    if (itemInHandRenderer) itemInHandRenderer->onGraphicsReset();
    radialFogTexture = 0;
}

void GameRenderer::prepareAndRenderClouds(LevelRenderer* levelRenderer, float a) {
    // if(mc->options.isCloudsOn()) {
    TIMER_PUSH("clouds");
    glMatrixMode(GL_PROJECTION);
    glPushMatrix2();
    glLoadIdentity2();
    gluPerspective(_setupCameraFov = getFov(a, true), viewWidth / (float)viewHeight, 2, renderDistance * 512);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix2();
    setupFog(0);
    glDepthMask(false);

    if (beginRadialFog(renderDistance * 0.75f, false)) {
        levelRenderer->renderSky(a);
        endRadialFog();
    } else {
        glEnable2(GL_FOG);
        glFogf(GL_FOG_START, renderDistance * 0.2f);
        glFogf(GL_FOG_END, renderDistance * 0.75f);
        levelRenderer->renderSky(a);
        glDisable2(GL_FOG);
    }

    if (beginRadialFog(CloudRadius, true)) {
        // The alpha test would cut the fading clouds off where their alpha drops to 0.1
        const bool alphaTest = glIsEnabled(GL_ALPHA_TEST) != 0;
        glDisable2(GL_ALPHA_TEST);
        levelRenderer->renderClouds(a, CloudRadius, 2 * CloudRadius);
        if (alphaTest) glEnable2(GL_ALPHA_TEST);
        endRadialFog();
    } else {
        glEnable2(GL_FOG);
        glFogf(GL_FOG_START, renderDistance * 4.2f * 0.6f);
        glFogf(GL_FOG_END, renderDistance * 4.2f);
        levelRenderer->renderClouds(a, 256, 32);
        glDisable2(GL_FOG);
    }
    glDepthMask(true);
    setupFog(1);
    glPopMatrix2();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix2();
    glMatrixMode(GL_MODELVIEW);
    TIMER_POP();
    //}
}
