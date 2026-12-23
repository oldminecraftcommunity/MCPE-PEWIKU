#include "AppPlatform_win32.h"
#include "util/Mth.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

// PEWIKU_WINDOW_SIZE=1280x720 opens a window of this size instead of the remembered one
static bool readWindowSize(int size[2]) {
    const char* value = getenv("PEWIKU_WINDOW_SIZE");
    return value && sscanf(value, "%dx%d", &size[0], &size[1]) == 2 && size[0] > 0 && size[1] > 0;
}

int AppPlatform_win32::getScreenWidth() {
    int size[2];
    return readWindowSize(size) ? size[0] : 854;
}

int AppPlatform_win32::getScreenHeight() {
    int size[2];
    return readWindowSize(size) ? size[1] : 480;
}

bool AppPlatform_win32::hasFixedWindowSize() const {
    int size[2];
    return readWindowSize(size);
}

void AppPlatform_win32::saveScreenshot(const std::string& filename, int glWidth, int glHeight) {
    if (glWidth <= 0 || glHeight <= 0) return;

    std::vector<unsigned char> pixels((size_t)glWidth * (size_t)glHeight * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, glWidth, glHeight, GL_RGB, GL_UNSIGNED_BYTE, &pixels[0]);

    png_image image;
    memset(&image, 0, sizeof(image));
    image.version = PNG_IMAGE_VERSION;
    image.width = glWidth;
    image.height = glHeight;
    image.format = PNG_FORMAT_RGB;
    // GL returns the rows bottom-up; a negative stride makes libpng start from the last one
    if (!png_image_write_to_file(&image, filename.c_str(), 0, &pixels[0], -glWidth * 3, nullptr))
        LOGI("Couldn't save the screenshot {}: {}\n", filename, image.message);
}

float AppPlatform_win32::getPixelsPerMillimeter() {
    // assuming 24" @ 1920x1200
    const int w = 1920;
    const int h = 1200;
    const float pixels = Mth::sqrt(w * w + h * h);
    const float mm = 24 * 25.4f;
    return pixels / mm;
}

std::string AppPlatform_win32::getSystemLanguage() {
    const LCID locale = MAKELCID(GetUserDefaultUILanguage(), SORT_DEFAULT);
    char language[9] = "", region[9] = "";
    GetLocaleInfoA(locale, LOCALE_SISO639LANGNAME, language, sizeof(language));
    GetLocaleInfoA(locale, LOCALE_SISO3166CTRYNAME, region, sizeof(region));
    return std::string(language) + '_' + region;
}

bool AppPlatform_win32::supportsTouchscreen() {
    return false;
}
bool AppPlatform_win32::supportsVibration() {
    return false;
}
void AppPlatform_win32::vibrate(int milliSeconds) {}
