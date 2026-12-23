#ifndef APPPLATFORM_H__
#define APPPLATFORM_H__

#include <cstdint>
#include <string>
#include <cstring>
#include "client/renderer/TextureData.h"

class BinaryBlob
{
public:
    BinaryBlob() : data(nullptr), size(-1) {}

    BinaryBlob(unsigned char* data, unsigned int size) : data(data), size(size) {}

    unsigned char* data;
    int size;
};

class AppPlatform
{
public:
    AppPlatform() : keyboardVisible(false) {}
    virtual ~AppPlatform() = default;

    virtual void saveScreenshot(const std::string& filename, int glWidth, int glHeight) {}
    virtual TextureData loadTexture(const std::string& filename_, bool textureFolder) { return TextureData(); }

    virtual BinaryBlob readAssetFile(const std::string& filename) { return BinaryBlob(); }

    virtual int getScreenWidth() { return 854; }
    virtual int getScreenHeight() { return 480; }
    virtual float getPixelsPerMillimeter() { return 10; }
    // Such as ru_RU, may be a language that the game does not have
    virtual std::string getSystemLanguage() { return "en_US"; }

    virtual void finish() {}

    virtual bool supportsTouchscreen() { return true; }

    virtual bool supportsVibration() { return false; }
    virtual void vibrate(int milliSeconds) {}

    // text: what is already in the field
    virtual void showKeyboard(const std::string& text) { keyboardVisible = true; }
    virtual void hideKeyboard() { keyboardVisible = false; }
    virtual bool isKeyboardVisible() { return keyboardVisible; }

protected:
    bool keyboardVisible;
};

#endif /*APPPLATFORM_H__*/
