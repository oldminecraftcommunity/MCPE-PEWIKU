#include "EntityRenderer.h"

#include "../Tesselator.h"
#include "../Textures.h"
#include "../gles.h"
#include "../../../world/entity/Entity.h"
#include "../../../world/phys/AABB.h"
#include "EntityRenderDispatcher.h"

EntityRenderDispatcher* EntityRenderer::entityRenderDispatcher = NULL;

EntityRenderer::EntityRenderer()
:	shadowScale(1)
{}

float EntityRenderer::getShadowRadius(Entity* entity) {
	return entity->bbWidth * shadowScale;
}

void EntityRenderer::bindTexture(const std::string& resourceName) {
	entityRenderDispatcher->textures->loadAndBindTexture(resourceName);
}

//bool bindTexture(std::string urlTexture, std::string backupTexture) {
//    Textures t = entityRenderDispatcher.textures;

//    int id = t.loadHttpTexture(urlTexture, backupTexture);
//    if (id >= 0) {
//        t.bind(id);
//        return true;
//    } else {
//        return false;
//    }
//}

/*static*/
void EntityRenderer::render(const AABB& bb, float xo, float yo, float zo) {
	glDisable2(GL_TEXTURE_2D);
	Tesselator& t = Tesselator::instance;
	glColor4f2(1, 1, 1, 1);
	t.begin();
	t.offset(xo, yo, zo);
	//t.normal(0, 0, -1);
	t.vertex(bb.x0, bb.y1, bb.z0);
	t.vertex(bb.x1, bb.y1, bb.z0);
	t.vertex(bb.x1, bb.y0, bb.z0);
	t.vertex(bb.x0, bb.y0, bb.z0);

	//t.normal(0, 0, 1);
	t.vertex(bb.x0, bb.y0, bb.z1);
	t.vertex(bb.x1, bb.y0, bb.z1);
	t.vertex(bb.x1, bb.y1, bb.z1);
	t.vertex(bb.x0, bb.y1, bb.z1);

	//t.normal(0, -1, 0);
	t.vertex(bb.x0, bb.y0, bb.z0);
	t.vertex(bb.x1, bb.y0, bb.z0);
	t.vertex(bb.x1, bb.y0, bb.z1);
	t.vertex(bb.x0, bb.y0, bb.z1);

	//t.normal(0, 1, 0);
	t.vertex(bb.x0, bb.y1, bb.z1);
	t.vertex(bb.x1, bb.y1, bb.z1);
	t.vertex(bb.x1, bb.y1, bb.z0);
	t.vertex(bb.x0, bb.y1, bb.z0);

	//t.normal(-1, 0, 0);
	t.vertex(bb.x0, bb.y0, bb.z1);
	t.vertex(bb.x0, bb.y1, bb.z1);
	t.vertex(bb.x0, bb.y1, bb.z0);
	t.vertex(bb.x0, bb.y0, bb.z0);

	//t.normal(1, 0, 0);
	t.vertex(bb.x1, bb.y0, bb.z0);
	t.vertex(bb.x1, bb.y1, bb.z0);
	t.vertex(bb.x1, bb.y1, bb.z1);
	t.vertex(bb.x1, bb.y0, bb.z1);
	t.offset(0, 0, 0);
	t.draw();
	glEnable2(GL_TEXTURE_2D);
	// model.render(0, 1)
}

/*static*/
void EntityRenderer::renderFlat(const AABB& bb) {
	Tesselator& t = Tesselator::instance;
	t.begin();
	t.vertex(bb.x0, bb.y1, bb.z0);
	t.vertex(bb.x1, bb.y1, bb.z0);
	t.vertex(bb.x1, bb.y0, bb.z0);
	t.vertex(bb.x0, bb.y0, bb.z0);
	t.vertex(bb.x0, bb.y0, bb.z1);
	t.vertex(bb.x1, bb.y0, bb.z1);
	t.vertex(bb.x1, bb.y1, bb.z1);
	t.vertex(bb.x0, bb.y1, bb.z1);
	t.vertex(bb.x0, bb.y0, bb.z0);
	t.vertex(bb.x1, bb.y0, bb.z0);
	t.vertex(bb.x1, bb.y0, bb.z1);
	t.vertex(bb.x0, bb.y0, bb.z1);
	t.vertex(bb.x0, bb.y1, bb.z1);
	t.vertex(bb.x1, bb.y1, bb.z1);
	t.vertex(bb.x1, bb.y1, bb.z0);
	t.vertex(bb.x0, bb.y1, bb.z0);
	t.vertex(bb.x0, bb.y0, bb.z1);
	t.vertex(bb.x0, bb.y1, bb.z1);
	t.vertex(bb.x0, bb.y1, bb.z0);
	t.vertex(bb.x0, bb.y0, bb.z0);
	t.vertex(bb.x1, bb.y0, bb.z0);
	t.vertex(bb.x1, bb.y1, bb.z0);
	t.vertex(bb.x1, bb.y1, bb.z1);
	t.vertex(bb.x1, bb.y0, bb.z1);
	t.draw();
}

void EntityRenderer::init(EntityRenderDispatcher* entityRenderDispatcher) {
	this->entityRenderDispatcher = entityRenderDispatcher;
}

Font* EntityRenderer::getFont() {
	return entityRenderDispatcher->getFont();
}

//void renderFlame(Entity e, float x, float y, float z, float a) {
//	glDisable2(GL_LIGHTING);
//	int tex = Tile.fire.tex;

//	int xt = (tex & 0xf) << 4;
//	int yt = tex & 0xf0;

//	float u0 = (xt) / 256.0f;
//	float u1 = (xt + 15.99f) / 256.0f;
//	float v0 = (yt) / 256.0f;
//	float v1 = (yt + 15.99f) / 256.0f;

//	glPushMatrix2();
//	glTranslatef2((float) x, (float) y, (float) z);

//	float s = e.bbWidth * 1.4f;
//	glScalef2(s, s, s);
//	bindTexture("terrain.png");
//	Tesselator t = Tesselator.instance;

//	float r = 1.0f;
//	float xo = 0.5f;
//	float yo = 0.0f;

//	float h = e.bbHeight / e.bbWidth;

//	glRotatef2(-entityRenderDispatcher.playerRotY, 0, 1, 0);
//	glTranslatef2(0, 0, -0.4f + ((int) h) * 0.02f);
//	glColor4f2(1, 1, 1, 1);
//	// glRotatef2(-playerRotX, 1, 0, 0);
//	t.begin();
//	while (h > 0) {
//		t.vertexUV(r - xo, 0 - yo, 0, u1, v1);
//		t.vertexUV(0 - xo, 0 - yo, 0, u0, v1);
//		t.vertexUV(0 - xo, 1.4f - yo, 0, u0, v0);
//		t.vertexUV(r - xo, 1.4f - yo, 0, u1, v0);
//		h -= 1;
//		yo -= 1;
//		r *= 0.9f;
//		glTranslatef2(0, 0, -0.04f);
//	}
//	t.end();
//	glPopMatrix2();
//	glEnable2(GL_LIGHTING);
//}
