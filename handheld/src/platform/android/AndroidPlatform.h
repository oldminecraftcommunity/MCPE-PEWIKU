#pragma once

#include "../../AppPlatform.h"

struct android_app;

class AndroidPlatform final : public AppPlatform
{
public:
    explicit AndroidPlatform(android_app& app);

    BinaryBlob readAssetFile(const std::string& path) override;
    TextureData loadTexture(const std::string& path, bool textureFolder) override;

    int getScreenWidth() override;
    int getScreenHeight() override;
    float getPixelsPerMillimeter() override;
    std::string getSystemLanguage() override;

    void showKeyboard(const std::string& text) override;
    void hideKeyboard() override;
    // Passes what was typed since the last call to the game
    void readKeyboard();

private:
    android_app& app;
    // As the game has it
    std::string typedText;
};
