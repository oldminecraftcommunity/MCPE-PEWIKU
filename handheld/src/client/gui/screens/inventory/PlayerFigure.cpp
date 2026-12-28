#include "PlayerFigure.h"

#include <utility>

#include "FigurePose.h"
#include "../../../Minecraft.h"
#include "../../../player/LocalPlayer.h"
#include "../../../renderer/EntityShading.h"
#include "../../../renderer/gles.h"
#include "../../../renderer/entity/EntityRenderDispatcher.h"
#include "../../../../platform/time.h"

namespace {

// Another value for a field of the player while the figure is drawn
class Posed
{
public:
    Posed(float& field, float value) : field(field), real(std::exchange(field, value)) {}
    ~Posed() { field = real; }
    Posed(const Posed&) = delete;
    Posed& operator=(const Posed&) = delete;

private:
    float& field;
    float real;
};

/// What is nearer than the point gets larger, as for an eye at this distance from it. The point keeps its place
void addPerspective(float x, float y, float z, float distance) {
    // clang-format off
    const GLfloat perspective[] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, -1 / distance,
        0, 0, 0, 1
    };
    // clang-format on
    glTranslatef2(x, y, z);
    glMultMatrixf(perspective);
    glTranslatef2(-x, -y, -z);
}

} // namespace

PlayerFigure::PlayerFigure() : startTime(getTimeS()) {}

void PlayerFigure::render(Minecraft* minecraft, float x, float feetY, float scale, float a) const {
    constexpr float EyeDistance = 4.5f, MiddleHeight = 1; // in blocks
    constexpr float Tilt = 8;                             // the eye is a little higher
    // Behind the flat parts of the interface, which start at the depth of GameRenderer::setupGuiScreen()
    constexpr float ScreenZ = -2000, FigureZ = -200;

    Player* player = minecraft->player;
    const FigurePose pose = FigurePose::at(getTimeS() - startTime);
    const Posed posed[] = {
        {player->yBodyRot, pose.bodyTurn},
        {player->yBodyRotO, pose.bodyTurn},
        {player->yRot, pose.headTurn},
        {player->yRotO, pose.headTurn},
        {player->xRot, pose.headTilt},
        {player->xRotO, pose.headTilt},
        {player->walkAnimSpeed, FigurePose::WalkSpeed},
        {player->walkAnimSpeedO, FigurePose::WalkSpeed},
        // The renderer takes the rest of the tick away
        {player->walkAnimPos, pose.walk + FigurePose::WalkSpeed * (1 - a)},
    };

    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable2(GL_DEPTH_TEST);
    // The list leaves it off, and clear texels would hide the sides of the held item
    glEnable2(GL_ALPHA_TEST);
    const float middleY = feetY - MiddleHeight * scale;
    glMatrixMode(GL_PROJECTION);
    glPushMatrix2();
    addPerspective(x, middleY, ScreenZ + FigureZ, EyeDistance * scale);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix2();
    glTranslatef2(x, middleY, FigureZ);
    glScalef2(-scale, scale, scale);
    glRotatef2(180, 0, 0, 1);
    if (minecraft->options.fancyGraphics) EntityShading::begin();
    glRotatef2(Tilt, 1, 0, 0);
    glTranslatef2(0, player->heightOffset - MiddleHeight, 0);

    EntityRenderDispatcher* renderer = EntityRenderDispatcher::getInstance();
    renderer->playerRotY = 180;
    const LightTexture::Color fullLight = {1, 1, 1};
    renderer->render(player, 0, 0, 0, 0, a, fullLight);
    EntityShading::end();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix2();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix2();
    glDisable2(GL_DEPTH_TEST);
}
