#pragma once
#include "ImageButton.h"
#include "../../style/ButtonSkin.h"

class IconButton : public Button {
public:
	explicit IconButton(int id);
	void init(Minecraft*, const std::string& texture, const IntRectangle& icon, float iconWidth, float iconHeight);
protected:
	void renderBg(Minecraft*, int, int) override;
	void renderFace(Minecraft*, int, int) override;
private:
	ButtonSkin skin;
	ImageDef image;
	float scale = 1.f;
};
