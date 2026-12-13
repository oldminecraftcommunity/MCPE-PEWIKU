#include "OptionsScreen.h"
#include "OptionsScreenLayout.h"
#include "../../Minecraft.h"
#include "../../../AppPlatform.h"
#include "../../../locale/I18n.h"
#include "../../../platform/input/Keyboard.h"
#include "../components/CategoryButton.h"
#include "../components/FrameSprites.h"
#include "../components/OptionsGroup.h"
#include "../components/OptionsPane.h"

static const int ID_BACK = 1;
static const int ID_FIRST_CATEGORY = 2;

OptionsScreen::OptionsScreen(bool fromPause)
:	fromPause(fromPause),
	header(0, ""),
	back(ID_BACK)
{
}

OptionsScreen::~OptionsScreen() = default;

void OptionsScreen::init() {
	header.msg = I18n::get("options.title");
	buttons = { &header, &back };
	createCategoryButtons();
	generateOptionScreens();
	selectCategory(0);
}

void OptionsScreen::createCategoryButtons() {
	const int size = OptionsScreenLayout::categorySize;
	const IntRectangle icons[] = {
		IntRectangle(134, 0, size, size),  // Game
		IntRectangle(106, 0, size, size),  // Controls
		IntRectangle(134, 28, size, size), // Graphics
	};
	for (const IntRectangle& icon : icons) {
		ImageDef image;
		image.name = "gui/touchgui2.png";
		image.width = image.height = (float)size;
		image.setSrc(icon);
		const int id = ID_FIRST_CATEGORY + (int)categories.size();
		categories.emplace_back(new CategoryButton(id, &selectedButton));
		categories.back()->init(minecraft, FrameSprites::Raised, FrameSprites::Sunken);
		categories.back()->setImageDef(image, true);
		buttons.push_back(categories.back().get());
	}
}

void OptionsScreen::generateOptionScreens() {
	for (size_t i = 0; i < categories.size(); ++i)
		panes.emplace_back(new OptionsPane());

	OptionsGroup& game = panes[0]->createOptionsGroup("options.group.game");
	// Other players already know the name
	if (!fromPause)
		game.addOptionItem(&Options::Option::NAME, minecraft);
	game.addOptionItem(&Options::Option::SOUND, minecraft)
		.addOptionItem(&Options::Option::MUSIC, minecraft)
		.addOptionItem(&Options::Option::DIFFICULTY, minecraft)
		.addOptionItem(&Options::Option::THIRD_PERSON, minecraft)
		.addOptionItem(&Options::Option::SERVER_VISIBLE, minecraft);

	panes[1]->createOptionsGroup("options.group.input")
		.addOptionItem(&Options::Option::SENSITIVITY, minecraft)
		.addOptionItem(&Options::Option::INVERT_MOUSE, minecraft)
		.addOptionItem(&Options::Option::USE_TOUCHSCREEN, minecraft)
		.addOptionItem(&Options::Option::LEFT_HANDED, minecraft)
		.addOptionItem(&Options::Option::USE_TOUCH_JOYPAD, minecraft)
		.addOptionItem(&Options::Option::DPAD_SCALE, minecraft)
		.addOptionItem(&Options::Option::PIXELS_PER_MILLIMETER, minecraft);
	if (minecraft->platform()->supportsVibration())
		panes[1]->createOptionsGroup("options.group.feedback")
			.addOptionItem(&Options::Option::DESTROY_VIBRATION, minecraft);

	panes[2]->createOptionsGroup("options.group.graphics")
		.addOptionItem(&Options::Option::GAMMA, minecraft)
		.addOptionItem(&Options::Option::RENDER_DISTANCE, minecraft)
		.addOptionItem(&Options::Option::VIEW_BOBBING, minecraft)
		.addOptionItem(&Options::Option::GRAPHICS, minecraft)
		.addOptionItem(&Options::Option::FANCY_SKIES, minecraft)
		.addOptionItem(&Options::Option::ANIMATE_TEXTURES, minecraft)
		.addOptionItem(&Options::Option::OUTLINE_SELECTION, minecraft)
		.addOptionItem(&Options::Option::FOV, minecraft)
		.addOptionItem(&Options::Option::GUI_SCALE, minecraft);
	panes[2]->createOptionsGroup("options.group.graphics.experimental")
		.addOptionItem(&Options::Option::HIDE_GUI, minecraft);
}

void OptionsScreen::setupPositions() {
	back.setMsg(minecraft, "gui.back", width);
	const auto layout = OptionsScreenLayout::calculate(width, height, back.height, (int)categories.size());
	header.x = header.y = 0;
	header.width = width;
	header.height = layout.headerHeight;
	for (int i = 0; i < (int)categories.size(); ++i) {
		categories[i]->x = OptionsScreenLayout::categoryX;
		categories[i]->y = layout.categoryY(i);
	}
	for (auto& pane : panes) {
		pane->x = layout.paneX;
		pane->y = layout.paneY;
		pane->width = layout.paneWidth;
		pane->height = layout.paneHeight;
		pane->setupPositions();
	}
}

void OptionsScreen::selectCategory(int index) {
	selectedIndex = index;
	selectedButton = categories[index].get();
}

void OptionsScreen::render(int xm, int ym, float a) {
	if (!fromPause) renderMenuBackground();
	fill(0, 0, width, height, 0x7f000000);
	fill(0, 0, OptionsScreenLayout::sidebarWidth, height, 0xff958782);
	Screen::render(xm, ym, a);
	currentPane().render(minecraft, xm, ym);
}

void OptionsScreen::tick() {
	currentPane().tick(minecraft);
}

void OptionsScreen::closeScreen() {
	minecraft->screenChooser.setScreen(fromPause ? SCREEN_PAUSE : SCREEN_STARTMENU);
}

bool OptionsScreen::handleBackEvent(bool isDown) {
	if (!isDown && !blurTextBox())
		closeScreen();
	return true;
}

void OptionsScreen::buttonClicked(Button* button) {
	if (button == &back) closeScreen();
	else if (button->id >= ID_FIRST_CATEGORY) selectCategory(button->id - ID_FIRST_CATEGORY);
}

void OptionsScreen::mouseClicked(int x, int y, int button) {
	currentPane().mouseClicked(minecraft, x, y, button);
	Screen::mouseClicked(x, y, button);
}

void OptionsScreen::mouseReleased(int x, int y, int button) {
	currentPane().mouseReleased(minecraft, x, y, button);
	Screen::mouseReleased(x, y, button);
}

void OptionsScreen::mouseScrolled(int x, int y, int delta) {
	if (currentPane().pointInside(x, y))
		currentPane().scrollBy(delta * 26);
}

void OptionsScreen::keyPressed(int key) {
	const int count = (int)categories.size();
	if (key == Keyboard::KEY_ESCAPE)
		handleBackEvent(false);
	else if (currentPane().hasPress())
		return; // a control in use keeps its category
	else if (key == minecraft->options.keyMenuNext.key)
		selectCategory((selectedIndex + 1) % count);
	else if (key == minecraft->options.keyMenuPrevious.key)
		selectCategory((selectedIndex + count - 1) % count);
}
