#ifndef NET_MINECRAFT_CLIENT_GUI_SCREENS__OptionsScreen_H__
#define NET_MINECRAFT_CLIENT_GUI_SCREENS__OptionsScreen_H__

#include "../Screen.h"
#include "../components/touch/HeaderButton.h"
#include "../components/touch/THeader.h"
#include <memory>

class CategoryButton;
class OptionsPane;

class OptionsScreen : public Screen {
public:
	explicit OptionsScreen(bool fromPause = false);
	~OptionsScreen() override;

	void init() override;
	void setupPositions() override;
	void render(int xm, int ym, float a) override;
	void tick() override;
	bool handleBackEvent(bool isDown) override;
	bool isInGameScreen() override { return fromPause; }
	void selectCategory(int index);

protected:
	void buttonClicked(Button* button) override;
	void mouseClicked(int x, int y, int button) override;
	void mouseReleased(int x, int y, int button) override;
	void mouseScrolled(int x, int y, int delta) override;
	void keyPressed(int key) override;

private:
	void createCategoryButtons();
	void generateOptionScreens();
	void closeScreen();
	OptionsPane& currentPane() { return *panes[selectedIndex]; }

	bool fromPause;
	int selectedIndex = 0;
	Touch::THeader header;
	Touch::HeaderButton back;
	Button* selectedButton = nullptr;
	std::vector<std::unique_ptr<CategoryButton>> categories;
	std::vector<std::unique_ptr<OptionsPane>> panes; // one per category
};

#endif /*NET_MINECRAFT_CLIENT_GUI_SCREENS__OptionsScreen_H__*/
