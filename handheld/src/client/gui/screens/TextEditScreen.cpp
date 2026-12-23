#include "TextEditScreen.h"
#include "../Font.h"
#include "../Gui.h"
#include "../../Minecraft.h"
#include "../../renderer/Textures.h"
#include "../../renderer/gles.h"
#include "../../../AppPlatform.h"
#include "../../../network/RakNetInstance.h"
#include "../../../platform/input/Keyboard.h"
#include "../../../util/Mth.h"
#include "../../../util/StringUtils.h"
#include "../../../world/level/Level.h"
#include "../../../world/level/tile/entity/SignTileEntity.h"

constexpr int SignWidth = 64, SignHeight = 32;
// Pixels of the sign for one pixel of the text
constexpr float TextScale = 8 / 11.0f;

TextEditScreen::TextEditScreen(SignTileEntity* sign) : x(sign->x), y(sign->y), z(sign->z), close(Icons::Close, 20, 20) {
    close.onClick = [this] { handleBackEvent(true); };
    buttons = {&close};
}

void TextEditScreen::init() {
    minecraft->platform()->showKeyboard("");
}

void TextEditScreen::setupPositions() {
    close.x = width - close.width - 4;
    close.y = 4;
}

SignTileEntity* TextEditScreen::findSign() const {
    TileEntity* entity = minecraft->level ? minecraft->level->getTileEntity(x, y, z) : nullptr;
    return TileEntity::isType(entity, TileEntityType::Sign) ? static_cast<SignTileEntity*>(entity) : nullptr;
}

void TextEditScreen::tick() {
    Screen::tick();
    if (!findSign()) handleBackEvent(true);
}

void TextEditScreen::render(int xm, int ym, float a) {
    SignTileEntity* sign = findSign();
    if (!sign) return;
    renderBackground();

    // The sign takes nearly the upper half. A pixel of its text is a whole number of pixels of the window.
    const int textPixel = Mth::Max(1, (int)(minecraft->height * 0.45f / SignHeight * TextScale));
    const float scale = Gui::scale.toGui(textPixel / TextScale);
    glPushMatrix2();
    glTranslatef2(Gui::scale.align(width / 2.0f), 4, 0);
    glScalef2(scale, scale, 1);

    glColor4f2(1, 1, 1, 1);
    minecraft->textures->loadAndBindTexture("item/sign.png");
    blit(-SignWidth / 2, 0, 8, 16, SignWidth, SignHeight, 92, 96);

    glScalef2(TextScale, TextScale, 1);
    for (int i = 0; i < SignTileEntity::NUM_LINES; ++i) {
        const std::string& text = sign->messages[i];
        const bool isMarked = i == line && Util::utf8Length(text) < SignTileEntity::MAX_LINE_LENGTH - 1;
        const std::string shown = isMarked ? "> " + text + " <" : text;
        font->draw(shown, (float)(-font->width(shown) / 2), 3 + 10.0f * i, 0xff000000, false);
    }
    glPopMatrix2();

    Screen::render(xm, ym, a);
}

bool TextEditScreen::handleBackEvent(bool) {
    if (SignTileEntity* sign = findSign()) {
        sign->setChanged();
        minecraft->raknetInstance->send(sign->getUpdatePacket());
    }
    minecraft->platform()->hideKeyboard();
    minecraft->setScreen(nullptr);
    return true;
}

void TextEditScreen::keyPressed(int key) {
    SignTileEntity* sign = findSign();
    if (!sign) return;

    const int lines = SignTileEntity::NUM_LINES;
    if (key == Keyboard::KEY_ESCAPE) {
        handleBackEvent(true);
    } else if (key == Keyboard::KEY_RETURN) {
        line = (line + 1) % lines;
    } else if (key == Keyboard::KEY_BACKSPACE) {
        if (sign->messages[line].empty())
            line = (line + lines - 1) % lines;
        else
            Util::utf8RemoveLast(sign->messages[line]);
    } else {
        Screen::keyPressed(key);
    }
}

void TextEditScreen::keyboardNewChar(char c) {
    SignTileEntity* sign = findSign();
    if (!sign) return;

    const std::string text = sign->messages[line] + c;
    if (Util::utf8Length(text) <= SignTileEntity::MAX_LINE_LENGTH) sign->messages[line] = text;
}
