#include "PngFile.h"
#include "log.h"

#include <cstring>
#include <png.h>

static png_image startImage() {
    png_image image;
    std::memset(&image, 0, sizeof(image));
    image.version = PNG_IMAGE_VERSION;
    return image;
}

bool PngFile::read(const std::string& path, Picture& picture) {
    png_image image = startImage();
    if (!png_image_begin_read_from_file(&image, path.c_str())) return false;

    image.format = PNG_FORMAT_RGB;
    picture.width = image.width;
    picture.height = image.height;
    picture.pixels.resize(PNG_IMAGE_SIZE(image));
    const bool isRead = png_image_finish_read(&image, nullptr, picture.pixels.data(), 0, nullptr) != 0;
    png_image_free(&image);
    return isRead;
}

bool PngFile::write(const std::string& path, const Picture& picture) {
    png_image image = startImage();
    image.width = picture.width;
    image.height = picture.height;
    image.format = PNG_FORMAT_RGB;
    if (png_image_write_to_file(&image, path.c_str(), 0, picture.pixels.data(), 0, nullptr)) return true;
    LOGI("Couldn't write the picture {}: {}\n", path, image.message);
    return false;
}
