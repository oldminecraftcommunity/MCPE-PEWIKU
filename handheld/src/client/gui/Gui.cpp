#include "Gui.h"
#include "Font.h"
#include "IntRectangle.h"
#include "Screen.h"
#include "style/Sheet.h"
#include "../Minecraft.h"
#include "../player/LocalPlayer.h"
#include "../renderer/Tesselator.h"
#include "../player/input/IInputHolder.h"
#include "../gamemode/GameMode.h"
#include "../renderer/Textures.h"
#include "../renderer/gles.h"
#include "../../locale/I18n.h"
#include "../../platform/input/Mouse.h"
#include "../../platform/input/Multitouch.h"
#include "../../util/Profiler.h"
#include "../../world/entity/player/Inventory.h"
#include "../../world/item/Item.h"
#include "../../world/item/ItemInstance.h"
#include "../../world/level/Level.h"
#include "../../world/PosTranslator.h"
#include <set>

GuiScale Gui::scale(1);

Gui::Gui(Minecraft* minecraft) : hotbar(minecraft), minecraft(minecraft), status(minecraft) {
    glGenBuffers2(1, &rcFeedbackInner.vboId);
    glGenBuffers2(1, &rcFeedbackOuter.vboId);
}

Gui::~Gui() {
    glDeleteBuffers(1, &rcFeedbackInner.vboId);
    glDeleteBuffers(1, &rcFeedbackOuter.vboId);
}

void Gui::render(float a) {
    if (!minecraft->level || !minecraft->player) return;
    PROFILE_ZONE("HUD");

    const int screenWidth = scale.lengthOf(minecraft->width);
    const int screenHeight = scale.lengthOf(minecraft->height);
    blitOffset = -90;
    if (!minecraft->screen) renderProgressIndicator(a);

    glColor4f2(1, 1, 1, 1);

    if (minecraft->gameMode->canHurtPlayer()) status.render();

    if (minecraft->player->getSleepTimer() > 0) {
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_ALPHA_TEST);

        renderSleepAnimation(screenWidth, screenHeight);

        glEnable(GL_ALPHA_TEST);
        glEnable(GL_DEPTH_TEST);
    }

    if (!minecraft->screen) hotbar.render(a, 0.8f);

    glEnable(GL_BLEND);
    // The messages would mix with the text of most screens
    if (!minecraft->screen || minecraft->screen->showsMessages()) renderChatMessages(screenWidth);
    if (!minecraft->screen) hotbar.renderItemName();
#if defined(DEBUG)
    renderDebugInfo();
#endif

    glDisable(GL_BLEND);
    glEnable2(GL_ALPHA_TEST);
}

void Gui::handleKeyPressed(int key) {
    if (key == minecraft->options.keyDrop.key) hotbar.drop(minecraft->player->inventory->selected);
}

void Gui::tick() {
    status.tick();
    chat.tick();
    hotbar.tick();
}

void Gui::addMessage(const std::string& string) {
    chat.add(string);
}

void Gui::displayClientMessage(const std::string& messageId) {
    addMessage(I18n::get(messageId));
}

void Gui::onConfigChanged(const Config& c) {
    Tesselator& t = Tesselator::instance;
    t.begin();

    //
    // Create outer feedback circle
    //
    const float mm = 12;
    const float maxRadius = minecraft->pixelCalcUi.millimetersToPixels(mm);
    const float radius = Mth::Min(80.0f / 2, maxRadius);
    const float radiusInner = radius * 0.95f;

    const int steps = 24;
    const float fstep = Mth::TWO_PI / steps;
    for (int i = 0; i < steps; ++i) {
        float a = i * fstep;
        float b = a + fstep;

        float aCos = Mth::cos(a);
        float bCos = Mth::cos(b);
        float aSin = Mth::sin(a);
        float bSin = Mth::sin(b);
        float x00 = radius * aCos;
        float x01 = radiusInner * aCos;
        float x10 = radius * bCos;
        float x11 = radiusInner * bCos;
        float y00 = radius * aSin;
        float y01 = radiusInner * aSin;
        float y10 = radius * bSin;
        float y11 = radiusInner * bSin;

        t.vertexUV(x01, y01, 0, 0, 1);
        t.vertexUV(x11, y11, 0, 1, 1);
        t.vertexUV(x10, y10, 0, 1, 0);
        t.vertexUV(x00, y00, 0, 0, 0);
    }
    rcFeedbackOuter = t.end(true, rcFeedbackOuter.vboId);

    //
    // Create the inner feedback ring
    //
    t.begin(GL_TRIANGLE_FAN);
    t.vertex(0, 0, 0);
    for (int i = 0; i < steps + 1; ++i) {
        float a = -i * fstep;
        float xx = radiusInner * Mth::cos(a);
        float yy = radiusInner * Mth::sin(a);
        t.vertex(xx, yy, 0);
    }
    rcFeedbackInner = t.end(true, rcFeedbackInner.vboId);

    hotbar.onConfigChanged(c);
}

void Gui::postError(int errCode) {
    static std::set<int> posted;
    if (posted.find(errCode) != posted.end()) return;

    posted.insert(errCode);

    addMessage(I18n::format("gui.error", {std::to_string(errCode)}));
}

float Gui::pointerY() const {
    const float AboveScreen = -10000;
    if (minecraft->supportNonTouchScreen()) return scale.toGui(Mouse::getY());
    const int id = Multitouch::getFirstActivePointerIdEx();
    return id < 0 ? AboveScreen : scale.toGui(Multitouch::getY(id));
}

void Gui::setScissorRect(const IntRectangle& bbox) {
    glScissor(
        scale.value * bbox.x, minecraft->height - scale.value * bbox.bottom(), scale.value * Mth::Max(0, bbox.w),
        scale.value * Mth::Max(0, bbox.h)
    );
}

void Gui::renderProgressIndicator(float a) {
    ItemInstance* currentItem = minecraft->player->inventory->getSelected();
    bool bowEquipped = currentItem != nullptr ? currentItem->getItem() == Item::bow : false;
    bool itemInUse =
        currentItem != nullptr ? currentItem->getItem() == minecraft->player->getUseItem()->getItem() : false;
    if (!minecraft->useTouchscreen() || minecraft->options.isJoyTouchArea || (bowEquipped && itemInUse)) {
        minecraft->textures->loadAndBindTexture(Sheets::Status.name);
        glEnable(GL_BLEND);
        glBlendFunc2(GL_ONE_MINUS_DST_COLOR, GL_ONE_MINUS_SRC_COLOR);
        // The cross is in the middle of the first 15 pixels of the picture
        const float x = scale.align(scale.toGui(minecraft->width / 2.0f) - 7.5f);
        const float y = scale.align(scale.toGui(minecraft->height / 2.0f) - 7.5f);
        blit(x, y, 0, 0, 16.0f, 16.0f);
        glDisable(GL_BLEND);
    } else if (!bowEquipped) {
        const float tprogress = minecraft->gameMode->destroyProgress;
        const float alpha = Mth::clamp(minecraft->inputHolder->alpha, 0.0f, 1.0f);

        if (tprogress <= 0 && minecraft->inputHolder->alpha >= 0) {
            glDisable2(GL_TEXTURE_2D);
            glEnable2(GL_BLEND);
            glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            if (minecraft->hitResult.isHit())
                glColor4f2(1, 1, 1, 0.8f * alpha);
            else
                glColor4f2(1, 1, 1, Mth::Min(0.4f, alpha * 0.4f));

            const float x = scale.toGui(minecraft->inputHolder->mousex);
            const float y = scale.toGui(minecraft->inputHolder->mousey);
            glTranslatef2(x, y, 0);
            drawArrayVT(rcFeedbackOuter.vboId, rcFeedbackOuter.vertexCount);
            glTranslatef2(-x, -y, 0);

            glEnable2(GL_TEXTURE_2D);
            glDisable(GL_BLEND);
        } else if (tprogress > 0) {
            const float oProgress = minecraft->gameMode->oDestroyProgress;
            const float progress = 0.5f * (oProgress + (tprogress - oProgress) * a);

            glDisable2(GL_TEXTURE_2D);
            glColor4f2(1, 1, 1, 0.8f * alpha);
            glEnable(GL_BLEND);
            glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

            const float x = scale.toGui(minecraft->inputHolder->mousex);
            const float y = scale.toGui(minecraft->inputHolder->mousey);
            glPushMatrix2();
            glTranslatef2(x, y, 0);
            drawArrayVT(rcFeedbackOuter.vboId, rcFeedbackOuter.vertexCount);
            glScalef2(0.5f + progress, 0.5f + progress, 1);
            glColor4f2(1, 1, 1, 1);
            glBlendFunc2(GL_ONE_MINUS_DST_COLOR, GL_ONE_MINUS_SRC_COLOR);
            drawArrayVT(rcFeedbackInner.vboId, rcFeedbackInner.vertexCount, VertexSizeBytes, GL_TRIANGLE_FAN);
            glPopMatrix2();

            glDisable(GL_BLEND);
            glEnable2(GL_TEXTURE_2D);
        }
    }
}

static OffsetPosTranslator posTranslator;
void Gui::onLevelGenerated() {
    if (Level* level = minecraft->level) {
        Pos p = level->getSharedSpawnPos();
        posTranslator = OffsetPosTranslator((float)-p.x, (float)-p.y, (float)-p.z);
    }
}

void Gui::renderDebugInfo() {
    static char buf[256];
    float xx = minecraft->player->x;
    float yy = minecraft->player->y - minecraft->player->heightOffset;
    float zz = minecraft->player->z;
    posTranslator.to(xx, yy, zz);
    sprintf(buf, "pos: %3.1f, %3.1f, %3.1f\n", xx, yy, zz);
    Tesselator& t = Tesselator::instance;
    t.beginOverride();
    t.scale2d(scale.toGui(1), scale.toGui(1));
    minecraft->font->draw(buf, 2, (float)minecraft->height - 10, 0xffffff);
    t.resetScale();
    t.endOverrideAndDraw();
}

void Gui::renderSleepAnimation(const int screenWidth, const int screenHeight) {
    int timer = minecraft->player->getSleepTimer();
    float amount = (float)timer / (float)Player::SLEEP_DURATION;
    if (amount > 1) {
        // waking up
        amount = 1.0f - ((float)(timer - Player::SLEEP_DURATION) / (float)Player::WAKE_UP_DURATION);
    }

    int color = (int)(220.0f * amount) << 24 | (0x101020);
    fill(0, 0, screenWidth, screenHeight, color);
}

// Messages are solid most of the time and fade at the end
static int getChatAlpha(int ticks) {
    const float lifeTicks = 10.0f * SharedConstants::TicksPerSecond;
    const float t = Mth::clamp((1 - ticks / lifeTicks) * 10, 0.0f, 1.0f);
    return (int)(255 * t * t);
}

void Gui::renderChatMessages(int screenWidth) {
    if (chat.isHidden() || chat.isOpen()) return;

    const size_t maxLines = 10;
    const float left = 2, top = 27, lineHeight = 9;
    Font* font = minecraft->font;

    std::vector<std::pair<std::string, int>> lines;
    for (const ChatMessage& message : chat.getMessages()) {
        const int alpha = getChatAlpha(message.ticks);
        if (alpha == 0) continue;
        for (const std::string& line : font->wrapWords(message.text, screenWidth - 2 * left))
            lines.emplace_back(line, alpha);
    }
    if (lines.size() > maxLines) lines.erase(lines.begin(), lines.end() - maxLines);

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    float y = top;
    for (const auto& line : lines) {
        const int alpha = line.second;
        fill(left, y - 1, left + screenWidth, y + 8, (alpha / 2) << 24);
        glEnable(GL_BLEND);
        font->drawShadow(line.first, left, y, 0xffffff + (alpha << 24));
        y += lineHeight;
    }
}
