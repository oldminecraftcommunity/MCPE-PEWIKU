#include "SheepRenderer.h"
#include "../../../world/entity/animal/Sheep.h"
#include "../LightTexture.h"
#include "../gles.h"

SheepRenderer::SheepRenderer( Model* model, Model* armor, float shadow )
:   super(model, shadow)
{
	setArmor(armor);
}

SheepRenderer::~SheepRenderer() {
	delete getArmor();
}

int SheepRenderer::prepareArmor(Mob* mob, int layer, float a) {
	Sheep* sheep = (Sheep*) mob;

	if (layer == 0 && !sheep->isSheared()) {
		bindTexture("mob/sheep_fur.png");

		const LightTexture::Color& light = LightTexture::getColor(sheep->getLight());
		int color = sheep->getColor();
		glColor4f2(	light.r * Sheep::COLOR[color][0],
					light.g * Sheep::COLOR[color][1],
					light.b * Sheep::COLOR[color][2], 1);
		return 1;
	}
	return -1;
}
