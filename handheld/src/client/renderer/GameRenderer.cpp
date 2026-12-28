#include "GameRenderer.h"
#include "ChunkShader.h"
#include "Snowflakes.h"
#include "sky/CloudShades.h"
#include "surface/ColdMap.h"
#include "gles.h"

#include <cmath>

#include "../../util/Mth.h"
#include "../../util/Profiler.h"

#include "Chunk.h"
#include "HeldLight.h"
#include "LevelRenderer.h"
#include "ItemInHandRenderer.h"
#include "culling/AllowAllCuller.h"
#include "culling/FrustumCuller.h"
#include "entity/EntityRenderDispatcher.h"
#include "../Minecraft.h"
#include "../Sensitivity.h"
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

constexpr float NearDistance = 0.05f;
// Blocks to the far end of the sky and the clouds
constexpr float SkyDistance = 1024;
// Of the sea and of nearly all lakes, for what they mirror
constexpr float SeaSurface = 62.9f;

// Narrow enough for things to be seen in a small picture
constexpr float PictureFov = 45;

GameRenderer::GameRenderer(Minecraft* mc) : mc(mc), pickDirection(1, 0, 0), sky(mc->textures) {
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
    const auto getProjection = [&](float farDistance) {
        return CameraMatrix::perspective(
            _setupCameraFov, viewWidth / (float)viewHeight, NearDistance, farDistance, zoom,
            (zoom != 1 ? zoom_x : 0) - eyeOffset * 0.07f, zoom != 1 ? -zoom_y : 0
        );
    };
    projection = getProjection(renderDistance);
    skyProjection = getProjection(SkyDistance);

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
    PROFILE_ZONE("render");
    viewWidth = mc->width;
    viewHeight = mc->height;
    glViewport(0, 0, viewWidth, viewHeight);
    if (mc->player && mc->mouseGrabbed) {
        mc->mouseHandler.poll();

        const float speed = Sensitivity::toSpeed(mc->options.sensitivity);
        float xo = mc->mouseHandler.xd * speed * 4.f;
        float yo = mc->mouseHandler.yd * speed * 4.f;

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

    bool hasClearedColorBuffer = false;
    bool hasSetupGuiScreen = false;
    if (mc->isLevelGenerated()) {

        if (_t_keepPic < 0) {
            if (!(mc->screen && !mc->screen->renderGameBehind())) {

                isFrameSmooth = mc->options.smoothing && smoothFrame.begin(viewWidth, viewHeight);
                renderLevel(a);
                if (isFrameSmooth) smoothFrame.end();
                isFrameSmooth = false;
                hasClearedColorBuffer = true;

                if (!mc->options.hideGui) {
                    setupGuiScreen(false);
                    hasSetupGuiScreen = true;
                    mc->gui.render(a);
                }
            }
        }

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

    if (mc->player && mc->screen == nullptr && mc->player->input) mc->player->input->render(a);

    if (mc->screen != nullptr) {
        mc->screen->render(xMouse, yMouse, a);
        if (mc->screen != nullptr) mc->screen->renderOver(xMouse, yMouse);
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
    PROFILE_ZONE("render level");
    if (mc->cameraTargetPlayer == nullptr) {
        if (mc->player) {
            mc->cameraTargetPlayer = mc->player;
        } else {
            return;
        }
    }

    pick(a);
    LightTexture::update(mc->level, mc->options.brightness, mc->options.sunsetLight, a);

    Mob* cameraEntity = mc->cameraTargetPlayer;
    if (mc->options.heldLight)
        HeldLight::update(*mc->level, cameraEntity->getPos(a), a);
    else
        HeldLight::clear();
    if (mc->options.cloudShadows && mc->options.fancySkies && !mc->level->dimension->foggy &&
        ChunkShader::isSupported()) {
        const float daylight = LightTexture::getColor(CellLight(0, Level::MAX_BRIGHTNESS)).brightness();
        CloudShades::update(
            static_cast<int>(mc->level->getSeed()), cameraEntity->getPos(a), getCloudTime(a), (std::min)(daylight, 1.0f)
        );
    } else {
        CloudShades::clear();
    }
    LevelRenderer* levelRenderer = mc->levelRenderer;
    ParticleEngine* particleEngine = mc->particleEngine;
    float xOff = cameraEntity->xOld + (cameraEntity->x - cameraEntity->xOld) * a;
    float yOff = cameraEntity->yOld + (cameraEntity->y - cameraEntity->yOld) * a;
    float zOff = cameraEntity->zOld + (cameraEntity->z - cameraEntity->zOld) * a;

    for (int i = 0; i < 2; i++) {
        setEyeColorMask(i);

        glViewport(0, 0, viewWidth, viewHeight);
        setupClearColor(a);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        glEnable2(GL_CULL_FACE);

        setupCamera(a, i);

        //         if(mc->options.fancyGraphics) {
        //          setupFog(-1);
        //          glFogf(GL_FOG_START, renderDistance  * 0.2f);
        //          glFogf(GL_FOG_END, renderDistance *0.75);
        //             levelRenderer->renderSky(a);
        //          glFogf(GL_FOG_START, renderDistance  * 0.6f);
        //          glFogf(GL_FOG_END, renderDistance);
        //         }
        glEnable2(GL_FOG);
        setupFog(1);

        FrustumCuller frustum(projection.data, modelView.data);
        frustum.prepare(xOff, yOff, zOff);

        mc->levelRenderer->cull(&frustum, a);
        mc->levelRenderer->updateDirtyChunks(*cameraEntity);

        const Vec3 camera(xOff, yOff, zOff);
        // Clouds over the camera are behind the world, those under it are in front
        const bool areCloudsUnder = getCameraHeight(yOff) > CloudRenderer::Height;
        if (mc->options.fancySkies) {
            renderSky(a);
            if (!areCloudsUnder) {
                renderClouds(camera, i, a);
                // They would cut off a head that is up in a cloud
                glClear(GL_DEPTH_BUFFER_BIT);
            }
        }

        setupFog(0);
        beginWorldFog();
        const bool isTerrainSmooth = mc->options.smoothing && ChunkShader::isSupported();
        ChunkShader::setSmoothPixels(isTerrainSmooth);
        if (mc->options.ambientOcclusion) glShadeModel2(GL_SMOOTH);
        // Its projection ends nearer than that of the clouds. With this the same distance has the same depth
        glDepthRangef(0, (1 - NearDistance / renderDistance) / (1 - NearDistance / SkyDistance));

        mc->textures->bindTerrain(isTerrainSmooth);
        glDisable2(GL_ALPHA_TEST);
        glDisable2(GL_BLEND);
        glEnable2(GL_CULL_FACE);
        levelRenderer->render(cameraEntity, 0, a);
        renderGroundCovers(cameraEntity, a);

        glEnable2(GL_ALPHA_TEST);
        if (isFrameSmooth) {
            // The more solid a pixel is, the more of its samples it takes
            glAlphaFunc(GL_GREATER, 0.02f);
            glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        } else {
            // As TileCopies counts
            glAlphaFunc(GL_GREATER, 0.5f);
        }
        levelRenderer->render(cameraEntity, 1, a);
        glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        glAlphaFunc(GL_GREATER, 0.1f);

        glShadeModel2(GL_FLAT);
        mc->levelRenderer->renderEntities(cameraEntity->getPos(a), &frustum, a);
        mc->levelRenderer->renderMobCracks(cameraEntity, a);
        //        setupFog(0);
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
        mc->textures->bindTerrain(isTerrainSmooth);
        glEnable2(GL_DEPTH_TEST);
        if (mc->options.ambientOcclusion) glShadeModel2(GL_SMOOTH);
        // Of the faces of the water only the nearest ones show, not those behind them
        glDepthMask(GL_TRUE);
        glColorMask(false, false, false, false);
        const int visibleChunks = levelRenderer->render(cameraEntity, 2, a);
        setEyeColorMask(i);
        glDepthMask(GL_FALSE);
        if (visibleChunks > 0) {
            if (isWorldFogRadial) {
                radialFog.mirror(yOff - SeaSurface);
                ChunkShader::setFog(ChunkShader::Fog::Mirror);
            }
            levelRenderer->renderSameAsLast(2, a);
            if (isWorldFogRadial) beginWorldFog();
        }
        glShadeModel2(GL_FLAT);

        glDepthMask(GL_TRUE);
        glEnable2(GL_CULL_FACE);
        glDisable2(GL_BLEND);
        glEnable2(GL_ALPHA_TEST);

        if (hasSelection) renderSelection(cameraEntity, a);

        renderSnowflakes(camera, a);
        endWorldFog();
        glDepthRangef(0, 1);
        if (mc->options.fancySkies && areCloudsUnder) renderClouds(camera, i, a);
        setupFog(1);

        if (zoom == 1 && !isPicture) {
            glClear(GL_DEPTH_BUFFER_BIT);
            renderItemInHand(a, i);
        }

        if (!mc->options.anaglyph3d) return;
    }
    glColorMask(true, true, true, false);
}

void GameRenderer::renderSnowflakes(const Vec3& camera, float a) {
    if (!linearFog) return;
    const LightTexture::Color light = LightTexture::getColor(CellLight(0, Level::MAX_BRIGHTNESS));
    const Vec3 haze = skyColors.getHaze(0);
    const auto getLight = [](float light, float haze) { return (std::min)(0.65f * (light + haze), 1.0f); };
    Snowflakes::draw(
        *mc->level, mc->levelRenderer->getColdMap(), camera, modelView, _tick + a,
        Vec3(getLight(light.r, haze.x), getLight(light.g, haze.y), getLight(light.b, haze.z))
    );
}

void GameRenderer::renderGroundCovers(Mob* cameraEntity, float a) {
    glEnable2(GL_BLEND);
    glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    // They lie in the planes of the blocks, but are cut into other triangles, whose depth is rounded differently. The
    // offset is enough far away. Near the camera a step of the depth is much smaller than that of the coordinates:
    // there the covers come closer by a share of their distance.
    constexpr float Closer = 0.0003f;
    CameraMatrix closer = projection;
    closer.data[14] *= 1 + Closer;
    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(closer.data);
    glMatrixMode(GL_MODELVIEW);
    glEnable2(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1, -1);
    mc->levelRenderer->render(cameraEntity, Chunk::CoverLayer, a);
    glPolygonOffset(0, 0);
    glDisable2(GL_POLYGON_OFFSET_FILL);
    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(projection.data);
    glMatrixMode(GL_MODELVIEW);
    glDepthMask(GL_TRUE);
    glDisable2(GL_BLEND);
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
    float z = player->zo + (player->z - player->zo) * a;

    modelView.rotateZ(cameraRollO + (cameraRoll - cameraRollO) * a);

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
        glFogf(GL_FOG_START, renderDistance * RadialFog::Start);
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
    isWorldFogRadial = linearFog && radialFog.begin(renderDistance, fogColors, false);
    if (!isWorldFogRadial) glEnable2(GL_FOG);
    ChunkShader::setFog(isWorldFogRadial ? ChunkShader::Fog::Radial : ChunkShader::Fog::Exponential);
}

void GameRenderer::endWorldFog() {
    if (isWorldFogRadial)
        radialFog.end();
    else
        glDisable2(GL_FOG);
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
    mc->levelRenderer->updateVisibleChunks();
}

void GameRenderer::settleFog() {
    LightTexture::update(mc->level, mc->options.brightness, mc->options.sunsetLight, 0);
    fogBr = fogBrO = fogBrightnessTarget();
}

float GameRenderer::fogBrightnessTarget() {
    const CellLight light = mc->level->getLight(
        Mth::floor(mc->cameraTargetPlayer->x), Mth::floor(mc->cameraTargetPlayer->y),
        Mth::floor(mc->cameraTargetPlayer->z)
    );
    return LightTexture::getColor(light).brightness();
}

float GameRenderer::getSkyBrightness(float light) const {
    const float whiteness = (3 - mc->options.viewDistance) / 3.0f;
    return light * (1 - whiteness) + whiteness;
}

float GameRenderer::getFogBrightness(float light) const {
    const float whiteness = (3 - mc->options.viewDistance) / 3.0f;
    return light * (1 - whiteness) + whiteness * LightColors::getFogShare(mc->options.brightness, light);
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

    if (!glhUnProjectf(x, y, 1, modelView.data, projection.data, vp, pt)) {
        return false;
    }
    Vec3 p1(pt[0] + c.x, pt[1] + c.y, pt[2] + c.z);

    glhUnProjectf(x, y, 0, modelView.data, projection.data, vp, pt);
    Vec3 p0(pt[0] + c.x, pt[1] + c.y, pt[2] + c.z);

    outDir = (p1 - p0).normalized();
    p1 = p0 + outDir * PickingDistance;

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

    if (nTick == maxTick) {
        const float tickMult = 1.0f / (float)(1 + maxTick);
        _rotXlast = 0.4f * std::pow(std::abs(_rotX), 1.2f) * tickMult;
        if (_rotX < 0) _rotXlast = -_rotXlast;

        _rotYlast = 0.4f * std::pow(std::abs(_rotY), 1.2f) * tickMult;
        if (_rotY < 0) _rotYlast = -_rotYlast;

        _rotX = 0;
        _rotY = 0;
    }

    cloudTimeO = cloudTime;
    // Players of a world see the same clouds. Where the day is stopped, guests get the same time again and again
    if (mc->options.animateTextures)
        cloudTime = mc->level->getLevelData()->getStopTime() < 0 ? mc->level->getTime() : cloudTime + 1;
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

    skyColors = SkyColors(level->getTimeOfDay(a), whiteness);
    skyColors.chill(
        mc->levelRenderer->getColdMap().get(Mth::floor(player->x), Mth::floor(player->y), Mth::floor(player->z), 0.03f)
    );
    // Without the sky the background has one colour, and the fog goes into it
    if (!mc->options.fancySkies) skyColors.evenOut();

    const float light = fogBrO + (fogBr - fogBrO) * a, brr = getFogBrightness(light);
    // They already are those of the time of day, only a dark place makes them darker
    const float openSky = LightTexture::getColor(CellLight(0, Level::MAX_BRIGHTNESS)).brightness();
    fogColors = skyColors;
    skyColors.dim(Mth::Min(getSkyBrightness(light) / getSkyBrightness(openSky), 1.0f));
    fogColors.dim(Mth::Min(brr / getFogBrightness(openSky), 1.0f));

    Vec3 color = fogColors.getHaze(0);
    if (player->isUnderLiquid(Material::water))
        color = Vec3(0.02f, 0.02f, 0.2f) * brr;
    else if (player->isUnderLiquid(Material::lava))
        color = Vec3(0.6f, 0.1f, 0) * brr;
    fr = color.x;
    fg = color.y;
    fb = color.z;

    if (mc->options.anaglyph3d) {
        float frr = (fr * 30 + fg * 59 + fb * 11) / 100;
        float fgg = (fr * 30 + fg * 70) / (100);
        float fbb = (fr * 30 + fb * 70) / (100);

        fr = frr;
        fg = fgg;
        fb = fbb;
        skyColors.toAnaglyph();
        fogColors.toAnaglyph();
    }

    // Without the sky it is the background
    const bool isInAir = !player->isUnderLiquid(Material::water) && !player->isUnderLiquid(Material::lava);
    const Vec3 background = isInAir ? skyColors.getHaze(0) : Vec3(fr, fg, fb);
    glClearColor(background.x, background.y, background.z, 1.0f);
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
    radialFog.onGraphicsReset();
    smoothFrame = SmoothFrame();
    sky.onGraphicsReset();
    clouds.onGraphicsReset();
    CloudShades::onGraphicsReset();
}

void GameRenderer::beginSky() {
    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(skyProjection.data);
    glMatrixMode(GL_MODELVIEW);
    setupFog(0);
    glDisable2(GL_FOG);
    glDepthMask(false);
    // It would cut off what has almost faded out
    glDisable2(GL_ALPHA_TEST);
    glShadeModel2(GL_SMOOTH);
}

void GameRenderer::endSky() {
    glShadeModel2(GL_FLAT);
    glEnable2(GL_ALPHA_TEST);
    glDepthMask(true);
    glColor4f2(1, 1, 1, 1);
    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(projection.data);
    glMatrixMode(GL_MODELVIEW);
}

void GameRenderer::renderSky(float a) {
    if (mc->level->dimension->foggy) return;
    PROFILE_ZONE("sky");

    beginSky();
    const float hazeRadius = renderDistance * 0.75f;
    if (linearFog) {
        sky.renderColors(skyColors, hazeRadius);
        const float sunAngle = mc->level->getSunAngle(a);
        sky.renderBodies(
            {sunAngle, getSunGlare(sunAngle, a), mc->level->getMoonPhase(), mc->level->getStarBrightness(a)}
        );
    } else {
        // Seen through water or lava
        glEnable2(GL_FOG);
        sky.renderColors(skyColors, hazeRadius);
        glDisable2(GL_FOG);
    }
    endSky();
}

void GameRenderer::renderClouds(const Vec3& camera, int eye, float a) {
    if (!linearFog) return;
    PROFILE_ZONE("clouds");

    beginSky();
    clouds.setSeed(static_cast<int>(mc->level->getSeed()));
    clouds.update(camera, getCloudTime(a), skyColors);

    glDisable2(GL_TEXTURE_2D);
    // As with the water, only the nearest faces show
    glDepthMask(true);
    glColorMask(false, false, false, false);
    clouds.draw();
    setEyeColorMask(eye);
    glDepthMask(false);

    const bool isFogOn = radialFog.begin(CloudRenderer::Radius, skyColors, true);
    glEnable2(GL_BLEND);
    glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    clouds.draw();
    glDisable2(GL_BLEND);
    if (isFogOn) radialFog.end();
    glEnable2(GL_TEXTURE_2D);
    endSky();
}

// As in MCPE 0.11: from 0, when the sun is aside, to 1, when the player looks right at it
float GameRenderer::getSunGlare(float sunAngle, float a) const {
    const Vec3 sun(-std::sin(sunAngle), std::cos(sunAngle), 0);
    const float height = Mth::clamp(1 + 10 * sun.y, 0.0f, 1.0f);
    const float nearness = (mc->cameraTargetPlayer->getViewVector(a).dot(sun) + 1) / 2 * height;
    return Mth::clamp((nearness - 0.9f) / 0.1f, 0.0f, 1.0f);
}

// The camera of the third person view is away from the player
float GameRenderer::getCameraHeight(float playerHeight) const {
    const float* m = modelView.data;
    return playerHeight - (m[4] * m[12] + m[5] * m[13] + m[6] * m[14]);
}
