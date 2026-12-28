#include "Screen.h"
#include "Gui.h"
#include "components/QuestionWindow.h"
#include "components/ScrollList.h"
#include "components/TextField.h"
#include "style/Colors.h"
#include "../Minecraft.h"
#include "../renderer/Tesselator.h"
#include "../../AppPlatform.h"
#include "../../platform/input/Keyboard.h"
#include "../../platform/input/Mouse.h"
#include "../../platform/time.h"
#include "../renderer/Textures.h"
#include "../renderer/gles.h"
#include <algorithm>
#include <cmath>

static const char* panorama_images[] = {
    "gui/background/panorama_0.png", "gui/background/panorama_1.png", "gui/background/panorama_2.png",
    "gui/background/panorama_3.png", "gui/background/panorama_4.png", "gui/background/panorama_5.png",
};
static double panoramaTimer = 0.0;

Screen::Screen()
    : width(1),
      height(1),
      passEvents(false),
      minecraft(nullptr),
      font(nullptr),
      list(nullptr),
      sideList(nullptr),
      tabIndex(0),
      isSelectedByPointer(false),
      focusedTextBox(nullptr),
      pointerX(0),
      pointerY(0) {}

Screen::~Screen() = default;

void Screen::render(int xm, int ym, float a) {
    if (list) list->render(minecraft, xm, ym);
    if (sideList) sideList->render(minecraft, xm, ym);
    for (GuiElement* button : buttons)
        button->render(minecraft, xm, ym);
}

void Screen::init(Minecraft* minecraft, int width, int height) {
    this->minecraft = minecraft;
    this->font = minecraft->font;
    this->width = width;
    this->height = height;
    pointerX = Mouse::getX();
    pointerY = Mouse::getY();
    init();
    place();
    if (isSelectedAtOnce()) selectFirstControl();
}

void Screen::setSize(int width, int height) {
    this->width = width;
    this->height = height;
    place();
}

void Screen::place() {
    setupPositions();
    if (question)
        question->layout(*font, width, height, isTypingInQuestion() && hasScreenKeyboard() ? height / 2 : height);
}

void Screen::tick() {
    closedQuestion.reset();
    if (question) question->tick(minecraft);
    for (ScrollList* scrolled : {list, sideList}) {
        if (!scrolled) continue;
        scrolled->tick(minecraft);
        if (scrolled->isDragged()) releaseControl();
    }
}

void Screen::updateEvents() {
    if (passEvents) return;

    while (Mouse::next())
        mouseEvent();

    while (Keyboard::next())
        keyboardEvent();
    while (Keyboard::nextTextChar())
        keyboardTextEvent();
}

void Screen::mouseEvent() {
    const MouseAction e = Mouse::getEvent();
    const int xm = Gui::scale.pixelAt(e.x);
    const int ym = Gui::scale.pixelAt(e.y);
    const bool isDown = Mouse::getEventButtonState();
    if (hasHotbar()) minecraft->gui.hotbar.trackHold(e);

    if (e.action == MouseAction::ACTION_MOVE) {
        // The system also reports a pointer that stands still
        if (e.x == pointerX && e.y == pointerY) return;
        pointerX = e.x;
        pointerY = e.y;
        if (undecided) chooseDrag(Gui::scale.toGui(e.x), Gui::scale.toGui(e.y));
        // A finger that went away does not point at anything
        hover(minecraft->useTouchscreen() ? nullptr : controlAt(xm, Gui::scale.toGui(e.y)));
    } else if (e.action == MouseAction::ACTION_WHEEL) {
        mouseScrolled(xm, ym, e.dy);
    } else if (e.isButton() && isDown) {
        const float y = Gui::scale.toGui(e.y);
        const GuiControl* touched = controlAt(xm, y);
        // The buttons of a question work while the keyboard is there
        const bool isAnswer = question && touched;
        if (focusedTextBox && !focusedTextBox->pointInside(xm, ym) && !isAnswer) blurTextBox();
        // Without the keyboard something else can be in this place
        if (controlAt(xm, y) == touched) mouseClicked(e);
    } else if (e.isButton()) {
        mouseReleased(e);
    }
}

void Screen::keyboardEvent() {
    if (!Keyboard::getEventKeyState()) return;
    const int key = Keyboard::getEventKey();
    if (question) {
        if (!question->keyPressed(minecraft, key) && focusedTextBox) focusedTextBox->keyPressed(key);
    } else if (!focusedTextBox)
        keyPressed(key);
    else if (key == Keyboard::KEY_RETURN || key == Keyboard::KEY_ESCAPE)
        blurTextBox();
    else
        focusedTextBox->keyPressed(key);
}

void Screen::keyboardTextEvent() {
    if (focusedTextBox)
        focusedTextBox->keyboardNewChar(Keyboard::getChar());
    else if (!question)
        keyboardNewChar(Keyboard::getChar());
}

void Screen::focusTextBox(TextBox* box) {
    if (box == focusedTextBox || !box->canFocus()) return;
    blurTextBox();
    focusedTextBox = box;
    box->setFocus(minecraft);
    if (hasScreenKeyboard()) place();
}

bool Screen::blurTextBox() {
    if (!focusedTextBox) return false;
    TextBox* box = focusedTextBox;
    focusedTextBox = nullptr;
    box->loseFocus(minecraft);
    if (hasScreenKeyboard()) place();
    return true;
}

bool Screen::hasScreenKeyboard() const {
    return minecraft->platform()->supportsTouchscreen();
}

bool Screen::isTypingInQuestion() const {
    return question && focusedTextBox && question->owns(*focusedTextBox);
}

const TextBox* Screen::getBoxOverKeyboard() const {
    return focusedTextBox && !isTypingInQuestion() && hasScreenKeyboard() ? focusedTextBox : nullptr;
}

QuestionWindow& Screen::ask(std::unique_ptr<QuestionWindow> window) {
    releaseControl();
    select(nullptr);
    closeQuestion();
    blurTextBox();
    question = std::move(window);
    if (question->getField() && !hasScreenKeyboard()) focusTextBox(question->getField());
    place();
    return *question;
}

void Screen::closeQuestion() {
    if (!question) return;
    if (isTypingInQuestion()) blurTextBox();
    closedQuestion = std::move(question);
}

bool Screen::leaveInput() {
    if (blurTextBox()) return true;
    if (!question) return false;
    question->keyPressed(minecraft, Keyboard::KEY_ESCAPE);
    return true;
}

void Screen::renderOver(int xm, int ym) {
    if (question) question->render(minecraft, xm, ym);
}

GuiControl* Screen::controlAt(int x, float y) {
    if (question) return question->controlAt(x, Mth::floor(y));
    for (auto it = buttons.rbegin(); it != buttons.rend(); ++it)
        if (GuiControl* control = (*it)->controlAt(x, Mth::floor(y))) return control;
    ScrollList* touched = listAt(x, y);
    return touched ? touched->rowControlAt(x, y) : nullptr;
}

ScrollList* Screen::listAt(int x, float y) const {
    for (ScrollList* scrolled : {sideList, list})
        if (scrolled && scrolled->pointInside(x, Mth::floor(y))) return scrolled;
    return nullptr;
}

void Screen::mouseClicked(const MouseAction& event) {
    const int x = Gui::scale.pixelAt(event.x);
    const float y = Gui::scale.toGui(event.y);
    if (event.action != MouseAction::ACTION_LEFT) return;
    releaseControl();
    GuiControl* control = controlAt(x, y);
    ScrollList* touched = question ? nullptr : listAt(x, y);
    const bool isInList = touched && control && touched->owns(*control);
    const Press press = {x, y, getTimeS() * 1000};
    const bool hasStoppedRows = touched && touched->press(press.x, press.y, press.timeMs);
    if (!control || (hasStoppedRows && isInList)) return;
    pressed = control->getWeakPointer();
    if (isInList && control->takesDrags()) {
        touched->release(y);
        if (minecraft->useTouchscreen()) {
            undecided = press;
            return;
        }
    }
    pressControl();
}

void Screen::pressControl() {
    undecided.reset();
    if (GuiControl* control = pressed.lock().get()) control->press(minecraft);
}

void Screen::chooseDrag(float x, float y) {
    const Press press = *undecided;
    const DragDirection direction = getDragDirection(x - press.x, y - press.y);
    if (direction == DragDirection::Sideways) pressControl();
    if (direction != DragDirection::UpOrDown) return;
    releaseControl();
    if (ScrollList* touched = listAt(press.x, press.y)) touched->press(press.x, press.y, press.timeMs);
}

void Screen::mouseReleased(const MouseAction& event) {
    const int x = Gui::scale.pixelAt(event.x);
    const float y = Gui::scale.toGui(event.y);
    if (event.action != MouseAction::ACTION_LEFT) return;
    if (undecided) chooseDrag(Gui::scale.toGui(event.x), y);
    if (undecided) pressControl(); // a tap moves the thumb
    bool wasDragged = false;
    for (ScrollList* scrolled : {list, sideList})
        if (scrolled && scrolled->release(y)) wasDragged = true;
    GuiControl* control = releaseControl();
    if (control && !wasDragged && control == controlAt(x, y)) control->click(minecraft);
}

void Screen::mouseScrolled(int x, int y, int scrollDelta) {
    const int step = 26;
    ScrollList* scrolled = isSideListWheeled(x, y) ? sideList : list;
    if (!scrolled || question) return;
    releaseControl();
    scrolled->scrollBy(step * scrollDelta);
}

bool Screen::isSideListWheeled(int x, int y) const {
    return sideList && sideList->canScroll() && sideList->pointInside(x, y);
}

GuiControl* Screen::releaseControl() {
    GuiControl* control = pressed.lock().get();
    pressed.reset();
    if (control && !undecided) control->release(minecraft);
    undecided.reset();
    return control;
}

void Screen::lostFocus() {
    releaseControl();
    blurTextBox();
}

void Screen::keyPressed(int eventKey) {
    if (eventKey == Keyboard::KEY_ESCAPE) {
        minecraft->setScreen(nullptr);
        return;
    }
    if (tabOrder.empty()) return;

    const Options& o = minecraft->options;
    const bool isNext = eventKey == o.keyMenuNext.key || eventKey == o.keyMenuRight.key;
    const bool isPrevious = eventKey == o.keyMenuPrevious.key || eventKey == o.keyMenuLeft.key;
    const bool isOk = eventKey == o.keyMenuOk.key;
    if (!isNext && !isPrevious && !isOk) return;

    GuiControl* control = tabOrder[tabIndex];
    if (!control->selected)
        walk(0); // the first key only shows where the selection is
    else if (!isOk)
        walk(isNext ? 1 : -1);
    else if (control->active)
        control->click(minecraft);
}

void Screen::walk(int step) {
    const int count = (int)tabOrder.size();
    for (int i = 0; i < count; ++i) {
        tabIndex = (tabIndex + step + count) % count;
        if (tabOrder[tabIndex]->active) break;
        if (step == 0) step = 1;
    }
    GuiControl* control = tabOrder[tabIndex];
    select(control);
    isSelectedByPointer = false;
    for (ScrollList* scrolled : {list, sideList})
        if (scrolled && scrolled->owns(*control)) scrolled->scrollTo(*control);
}

void Screen::selectFirstControl() {
    if (tabIndex >= (int)tabOrder.size()) tabIndex = 0;
    if (!tabOrder.empty() && !minecraft->useTouchscreen()) walk(0);
}

void Screen::select(GuiControl* control) {
    if (GuiControl* last = selected.lock().get()) last->selected = false;
    selected.reset();
    if (!control) return;
    selected = control->getWeakPointer();
    control->selected = true;
}

void Screen::hover(GuiControl* control) {
    // Outside the controls the pointer takes back only its own selection
    if (!control && !isSelectedByPointer) return;
    select(control);
    isSelectedByPointer = control != nullptr;
    const auto it = std::find(tabOrder.begin(), tabOrder.end(), control);
    if (it != tabOrder.end()) tabIndex = (int)(it - tabOrder.begin());
}

void Screen::renderBackground() {
    fillGradient(0, 0, width, height, Colors::SignTop, Colors::SignBottom);
}

void Screen::renderMenuBackground() {
    double dt = minecraft->deltaTime;
    if (dt > 0.1) dt = 0.1;
    panoramaTimer += dt * 30.0;
    float pitch = (float)(std::sin(panoramaTimer / 400.0) * 25.0) + 20.0f;
    float yaw = (float)std::fmod(-panoramaTimer * 0.1, 360.0);

    glDisable2(GL_FOG);
    glDisable2(GL_CULL_FACE);
    glDisable2(GL_DEPTH_TEST);
    glDisable2(GL_BLEND);

    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable2(GL_TEXTURE_2D);

    // Stretches the panorama horizontally by 1.05x to 1.45x
    float aspect = minecraft->height > 0 ? (float)minecraft->width / (float)minecraft->height : 1.0f;
    float stretch = (aspect - 1.0f) * 0.4f;
    if (stretch < 0.05f) stretch = 0.05f;
    if (stretch > 0.45f) stretch = 0.45f;

    glMatrixMode(GL_PROJECTION);
    glPushMatrix2();
    glLoadIdentity2();
    gluPerspective(120.0f, aspect / (1.0f + stretch), 0.05f, 10.0f);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix2();
    glLoadIdentity2();
    glColor4f2(1.0f, 1.0f, 1.0f, 1.0f);

    glRotatef2(180.0f, 1.0f, 0.0f, 0.0f);
    glRotatef2(pitch, 1.0f, 0.0f, 0.0f);
    glRotatef2(yaw, 0.0f, 1.0f, 0.0f);

    for (int i = 0; i < 6; ++i) {
        glPushMatrix2();
        if (i == 1) glRotatef2(90.0f, 0.0f, 1.0f, 0.0f);
        if (i == 2) glRotatef2(180.0f, 0.0f, 1.0f, 0.0f);
        if (i == 3) glRotatef2(-90.0f, 0.0f, 1.0f, 0.0f);
        if (i == 4) glRotatef2(90.0f, 1.0f, 0.0f, 0.0f);
        if (i == 5) glRotatef2(-90.0f, 1.0f, 0.0f, 0.0f);

        minecraft->textures->bind(minecraft->textures->loadTexture(panorama_images[i], true, true));

        Tesselator& t = Tesselator::instance;
        t.begin(GL_QUADS);
        t.noColor();
        t.vertexUV(-1.0f, -1.0f, 1.0f, 0.0f, 0.0f);
        t.vertexUV(1.0f, -1.0f, 1.0f, 1.0f, 0.0f);
        t.vertexUV(1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
        t.vertexUV(-1.0f, 1.0f, 1.0f, 0.0f, 1.0f);
        t.draw();

        glPopMatrix2();
    }

    glMatrixMode(GL_PROJECTION);
    glPopMatrix2();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix2();

    glEnable2(GL_CULL_FACE);
    glEnable2(GL_DEPTH_TEST);

    // Gradient overlay
    glEnable2(GL_BLEND);
    glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    int startColor = (0x59 << 24) | (0xFF << 16) | (0xFF << 8) | 0xFF;
    int endColor = (0x59 << 24) | 0;
    fillGradient(0, 0, width, height, startColor, endColor);
}
