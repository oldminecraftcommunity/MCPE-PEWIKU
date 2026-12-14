#include "Screen.h"
#include "components/buttons/Button.h"
#include "components/TextBox.h"
#include "../Minecraft.h"
#include "../renderer/Tesselator.h"
#include "../sound/SoundEngine.h"
#include "../../platform/input/Keyboard.h"
#include "../../platform/input/Mouse.h"
#include "../renderer/Textures.h"
#include "../renderer/gles.h"
#include "../renderer/states/DisableState.h"
#include "../renderer/states/EnableState.h"
#include <algorithm>
#include <cmath>

static const char* panorama_images[] = {
	"gui/background/panorama_0.png",
	"gui/background/panorama_1.png",
	"gui/background/panorama_2.png",
	"gui/background/panorama_3.png",
	"gui/background/panorama_4.png",
	"gui/background/panorama_5.png"
};
static double panoramaTimer = 0.0;

Screen::Screen()
:   passEvents(false),
	clickedButton(NULL),
	clickedTextBox(NULL),
	focusedTextBox(NULL),
	pointerX(0),
	pointerY(0),
	isSelectedByPointer(false),
	tabButtonIndex(0),
	width(1),
	height(1),
	minecraft(NULL),
	font(NULL)
{
}

void Screen::render( int xm, int ym, float a )
{
	for (unsigned int i = 0; i < buttons.size(); i++) {
		Button* button = buttons[i];
		button->render(minecraft, xm, ym);
	}
}

void Screen::init( Minecraft* minecraft, int width, int height )
{
	//particles = /*new*/ GuiParticles(minecraft);
	this->minecraft = minecraft;
	this->font = minecraft->font;
	this->width = width;
	this->height = height;
	pointerX = Mouse::getX();
	pointerY = Mouse::getY();
	init();
	setupPositions();
	if (!minecraft->useTouchscreen())
		updateTabButtonSelection();
}

void Screen::init()
{
}

void Screen::setSize( int width, int height )
{
	this->width = width;
	this->height = height;
	setupPositions();
}

bool Screen::handleBackEvent( bool isDown )
{
	return false;
}

void Screen::updateEvents()
{
	if (passEvents)
		return;

	while (Mouse::next())
		mouseEvent();

	while (Keyboard::next())
		keyboardEvent();
	while (Keyboard::nextTextChar())
		keyboardTextEvent();
}

void Screen::mouseEvent()
{
	// coords -> gui scale
	const MouseAction& e = Mouse::getEvent();
	int xm = e.x * width / minecraft->width;
	int ym = e.y * height / minecraft->height - 1;

	if (focusedTextBox && focusedTextBox->suppressOtherGUI()) {
		if (e.action == MouseAction::ACTION_LEFT) {
			if (Mouse::getEventButtonState())
				focusedTextBox->focusuedMouseClicked(minecraft, xm, ym, e.action);
			else
				focusedTextBox->focusuedMouseReleased(minecraft, xm, ym, e.action);
		}
		return;
	}

	if (e.action == MouseAction::ACTION_MOVE) {
		// The system also reports a pointer that stands still
		if (e.x == pointerX && e.y == pointerY) return;
		pointerX = e.x;
		pointerY = e.y;
		hover(hoveredButtonAt(xm, ym));
		return;
	}

	if (e.action == MouseAction::ACTION_WHEEL) {
		mouseScrolled(xm, ym, e.dy);
		return;
	}

	if (!e.isButton())
		return;
	
	// handle clicking
	if (Mouse::getEventButtonState()) {
		if (focusedTextBox && !focusedTextBox->pointInside(xm, ym))
			blurTextBox();
		mouseClicked(xm, ym, Mouse::getEventButton());
	} else {
		mouseReleased(xm, ym, Mouse::getEventButton());
	}
}

void Screen::keyboardEvent()
{
	if (Keyboard::getEventKeyState()) {
		//if (Keyboard.getEventKey() == Keyboard.KEY_F11) {
		//    minecraft->toggleFullScreen();
		//    return;
		//}
		const int key = Keyboard::getEventKey();
		if (!focusedTextBox)
			keyPressed(key);
		else if (key == Keyboard::KEY_RETURN || key == Keyboard::KEY_ESCAPE)
			blurTextBox();
		else
			focusedTextBox->keyPressed(minecraft, key);
	}
}
void Screen::keyboardTextEvent()
{
	if (focusedTextBox)
		focusedTextBox->keyboardNewChar(minecraft, std::string(1, Keyboard::getChar()), false);
	else
		keyboardNewChar(Keyboard::getChar());
}

void Screen::focusTextBox(TextBox* box)
{
	if (box == focusedTextBox || !box->canFocus()) return;
	blurTextBox();
	focusedTextBox = box;
	box->setFocus(minecraft);
}

bool Screen::blurTextBox()
{
	if (!focusedTextBox) return false;
	TextBox* box = focusedTextBox;
	focusedTextBox = NULL;
	box->loseFocus(minecraft);
	textBoxUpdated(box);
	return true;
}

void Screen::renderTextInput(int xm, int ym)
{
	if (focusedTextBox)
		focusedTextBox->topRender(minecraft, xm, ym);
}

void Screen::renderBackground()
{
	renderBackground(0);
}

void Screen::renderBackground( int vo )
{
	if (minecraft->isLevelGenerated()) {
		fillGradient(0, 0, width, height, 0xc0101010, 0xd0101010);
	} else {
		renderDirtBackground(vo);
	}
}

void Screen::renderDirtBackground( int vo )
{
	//glDisable2(GL_LIGHTING);
	glDisable2(GL_FOG);
	Tesselator& t = Tesselator::instance;
	minecraft->textures->loadAndBindTexture("gui/background.png");
	glColor4f2(1, 1, 1, 1);
	float s = 32;
	float fvo = (float) vo;
	t.begin();
	t.color(0x404040);
	t.vertexUV(0, (float)height, 0, 0, height / s + fvo);
	t.vertexUV((float)width, (float)height, 0, width / s, (float)height / s + fvo);
	t.vertexUV((float)width, 0, 0, (float)width / s, 0 + fvo);
	t.vertexUV(0, 0, 0, 0, 0 + fvo);
	t.draw();
}

void Screen::renderMenuBackground()
{
	double dt = minecraft->deltaTime;
	if (dt > 0.1) dt = 0.1;
	panoramaTimer += dt * 30.0;
	float pitch = (float)(std::sin(panoramaTimer / 400.0) * 25.0) + 20.0f;
	float yaw = (float)std::fmod(-panoramaTimer * 0.1, 360.0);
	for(int i = 0; i < 6; ++i) {
		minecraft->textures->loadTexture(panorama_images[i]);
	}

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

		minecraft->textures->loadAndBindTexture(panorama_images[i]);
		glTexParameteri2(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri2(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri2(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri2(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		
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
	int endColor   = (0x59 << 24) | 0;
	fillGradient(0, 0, width, height, startColor, endColor);
}

bool Screen::renderGameBehind(){
	return true; // minecraft->options.fancyGraphics;
}


bool Screen::isPauseScreen()
{
	return true;
}

bool Screen::isErrorScreen()
{
	return false;
}

bool Screen::isInGameScreen()
{
	return true;
}

bool Screen::closeOnPlayerHurt() {
    return false;
}

void Screen::keyPressed( int eventKey )
{
	if (eventKey == Keyboard::KEY_ESCAPE) {
		minecraft->setScreen(NULL);
		//minecraft->grabMouse();
	}

	// "Tabbing" the buttons (walking with keys)
	const int tabButtonCount = tabButtons.size();
	if (!tabButtonCount)
		return;
	if (tabButtonIndex >= tabButtonCount)
		tabButtonIndex = 0;

	Options& o = minecraft->options;
	const bool isNext = eventKey == o.keyMenuNext.key || eventKey == o.keyMenuRight.key;
	const bool isPrevious = eventKey == o.keyMenuPrevious.key || eventKey == o.keyMenuLeft.key;
	const bool isOk = eventKey == o.keyMenuOk.key;
	Button* button = tabButtons[tabButtonIndex];
	if ((isNext || isPrevious || isOk) && !button->selected) {
		// The first key only shows where the selection is
		updateTabButtonSelection();
	} else if (isNext || isPrevious) {
		tabButtonIndex = (tabButtonIndex + (isNext ? 1 : tabButtonCount - 1)) % tabButtonCount;
		updateTabButtonSelection();
	} else if (isOk && button->active) {
		minecraft->soundEngine->playUI("random.click", 1, 1);
		buttonClicked(button);
	}
}

void Screen::updateTabButtonSelection()
{
	selectOnly(tabButtons.empty() ? nullptr : tabButtons[tabButtonIndex]);
	isSelectedByPointer = false;
}

void Screen::selectOnly(Button* selected)
{
	for (Button* button : buttons) button->selected = button == selected;
	for (Button* button : tabButtons) button->selected = button == selected;
}

void Screen::hover(Button* button)
{
	// Outside the buttons the pointer takes back only its own selection
	if (!button && !isSelectedByPointer) return;
	selectOnly(button);
	isSelectedByPointer = button != nullptr;
	const auto it = std::find(tabButtons.begin(), tabButtons.end(), button);
	if (it != tabButtons.end()) tabButtonIndex = (int)(it - tabButtons.begin());
}

Button* Screen::hoveredButtonAt(int x, int y)
{
	return buttonAt(x, y);
}

Button* Screen::buttonAt(int x, int y)
{
	// The last one is on top
	for (auto it = buttons.rbegin(); it != buttons.rend(); ++it)
		if ((*it)->clicked(minecraft, x, y)) return *it;
	return nullptr;
}

void Screen::mouseClicked( int x, int y, int buttonNum )
{
	if (buttonNum != MouseAction::ACTION_LEFT) return;
	releasePressedButton(x, y);
	releaseTextBox();
	clickedButton = buttonAt(x, y);
	if (clickedButton) clickedButton->setPressed();
	clickedTextBox = textBoxAt(x, y);
	if (clickedTextBox) clickedTextBox->held = true;
}

TextBox* Screen::textBoxAt(int x, int y) {
	for (TextBox* box : textBoxes)
		if (box->visible && box->pointInside(x, y)) return box;
	return nullptr;
}

TextBox* Screen::releaseTextBox() {
	TextBox* box = clickedTextBox;
	clickedTextBox = nullptr;
	if (box) box->held = false;
	return box;
}

Button* Screen::releasePressedButton(int x, int y) {
	Button* button = clickedButton;
	clickedButton = nullptr;
	if (!button || std::find(buttons.begin(), buttons.end(), button) == buttons.end())
		return nullptr;
	button->released(x, y);
	return button;
}

void Screen::mouseReleased( int x, int y, int buttonNum )
{
	if (buttonNum != MouseAction::ACTION_LEFT) return;
	TextBox* box = releaseTextBox();
	if (box && box == textBoxAt(x, y))
		focusTextBox(box);
	Button* button = releasePressedButton(x, y);
	if (!button || !button->clicked(minecraft, x, y)) return;
	minecraft->soundEngine->playUI("random.click", 1, 1);
	// The callback can replace the screen and destroy its buttons.
	buttonClicked(button);
}


bool Screen::hasClippingArea( IntRectangle& out )
{
	return false;
}

void Screen::lostFocus() {
	releasePressedButton(-1, -1);
	releaseTextBox();
	blurTextBox();
}

void Screen::toGUICoordinate( int& x, int& y ) {
	x = x * width / minecraft->width;
	y = y * height / minecraft->height - 1;
}
