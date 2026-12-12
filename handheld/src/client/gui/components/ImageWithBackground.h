#pragma once
#include "ImageButton.h"
#include "ButtonBackground.h"

class ImageWithBackground : public Button {
public:
	explicit ImageWithBackground(int id);
	void init(Minecraft*, const std::string& texture, const IntRectangle& icon, float iconWidth, float iconHeight);
protected:
	void renderBg(Minecraft*, int, int) override;
	void renderFace(Minecraft*, int, int) override;
private:
	ButtonBackground skin;
	ImageDef image;
	float scale = 1.f;
};
