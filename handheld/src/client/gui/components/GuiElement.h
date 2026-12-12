#ifndef NET_MINECRAFT_CLIENT_GUI__GuiElement_H__
#define NET_MINECRAFT_CLIENT_GUI__GuiElement_H__
#include "../GuiComponent.h"
#include <memory>
#include <string>

class Tesselator;
class Minecraft;
struct IntRectangle;
class NinePatchLayer;

class GuiElement : public GuiComponent {
public:
	GuiElement(bool active=false, bool visible=true, int x = 0, int y = 0, int width=24, int height=24);
    virtual ~GuiElement();

	void clearBackground();
	void setActiveAndVisibility(bool b);
	void setActiveAndVisibility(bool act, bool vis);
	// A nine-patch from the rectangle of a texture, cut at the given distances from its edges
	void setBackground(Minecraft* minecraft, const std::string& texture, const IntRectangle& src, int xCut, int yCut);
	void setBackground(unsigned int color);
	void setVisible(bool visible);

    virtual void tick(Minecraft* minecraft) {}
	// Draws the background
    virtual void render(Minecraft* minecraft, int xm, int ym);
	virtual void topRender(Minecraft* minecraft, int xm, int ym) {}
	virtual void setupPositions() {}
	virtual void mouseClicked(Minecraft* minecraft, int x, int y, int buttonNum) {}
	virtual void mouseReleased(Minecraft* minecraft, int x, int y, int buttonNum) {}
	virtual void focusuedMouseClicked(Minecraft* minecraft, int x, int y, int buttonNum) {}
	virtual void focusuedMouseReleased(Minecraft* minecraft, int x, int y, int buttonNum) {}
	virtual void keyPressed(Minecraft* minecraft, int key) {}
	virtual void keyboardNewChar(Minecraft* minecraft, std::string text, bool b) {}
	virtual bool backPressed(Minecraft* minecraft, bool b) { return false; }
	virtual bool pointInside(int x, int y);
	virtual bool suppressOtherGUI() { return false; }
	virtual void setTextboxText(const std::string& text) {}

	bool active;
	bool visible;
	bool held = false; // a press that started here has not ended yet
	int x;
	int y;
	int width;
	int height;
	unsigned int color;
private:
	std::unique_ptr<NinePatchLayer> backgroundNinePatch;
};

#endif /*NET_MINECRAFT_CLIENT_GUI__GuiElement_H__*/
