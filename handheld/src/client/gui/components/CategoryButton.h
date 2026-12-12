#ifndef NET_MINECRAFT_CLIENT_GUI_COMPONENTS__CategoryButton_H__
#define NET_MINECRAFT_CLIENT_GUI_COMPONENTS__CategoryButton_H__

#include "ImageButton.h"
#include "ButtonBackground.h"

// One of several choices. The chosen one looks pressed.
class CategoryButton : public ImageButton {
    typedef ImageButton super;
public:
    CategoryButton(int id, Button** selectedButtonPtr);

    void init(Minecraft*, const IntRectangle& normal, const IntRectangle& pressed);
    void renderBg(Minecraft* minecraft, int xm, int ym) override;
    bool isSecondImage(bool hovered) override;
    void renderImage(Minecraft* minecraft, int xm, int ym) override;
    void renderLabel(Minecraft* minecraft, bool hovered) override;

private:
    bool isChosen() const { return *selectedButtonPtr == this; }

    Button** selectedButtonPtr;
    ButtonBackground skin;
};

#endif /* NET_MINECRAFT_CLIENT_GUI_COMPONENTS__CategoryButton_H__ */
