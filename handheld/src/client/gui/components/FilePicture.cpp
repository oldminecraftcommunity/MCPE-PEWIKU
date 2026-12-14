#include "FilePicture.h"
#include "../IntRectangle.h"
#include "../../renderer/Textures.h"
#include "../../../platform/PngFile.h"
#include <algorithm>

FilePicture::FilePicture(Textures& textures, const std::string& path)
:	textures(textures),
	path(path),
	loaded(false)
{
	PngFile::Picture picture;
	if (!PngFile::read(path, picture)) return;

	TextureData data;
	data.w = picture.width;
	data.h = picture.height;
	data.transparent = false;
	data.data = new unsigned char[picture.pixels.size()];
	std::copy(picture.pixels.begin(), picture.pixels.end(), data.data);
	// The textures delete the pixels
	textures.assignTexture(path, data);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	loaded = true;
}

FilePicture::~FilePicture() {
	if (loaded) textures.release(path);
}

void FilePicture::draw(const IntRectangle& area) {
	textures.loadAndBindTexture(path);
	glColor4f2(1, 1, 1, 1);
	// 256 is the whole picture for blit
	blit(area.x, area.y, 0, 0, area.w, area.h, 256, 256);
}
