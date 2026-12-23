#include "AndroidPlatform.h"
#include "AndroidInput.h"
#include "../input/Keyboard.h"
#include "../log.h"
#include "../../util/StringUtils.h"

#include <android/asset_manager.h>
#include <android/configuration.h>
#include <game-activity/native_app_glue/android_native_app_glue.h>
#include <png.h>

#include <climits>
#include <memory>

namespace {

bool isUtf8Continuation(char c) {
    return (c & 0xC0) == 0x80;
}

} // namespace

AndroidPlatform::AndroidPlatform(android_app& app) : app(app) {}

BinaryBlob AndroidPlatform::readAssetFile(const std::string& path) {
    const std::unique_ptr<AAsset, decltype(&AAsset_close)> asset(
        AAssetManager_open(app.activity->assetManager, path.c_str(), AASSET_MODE_STREAMING), AAsset_close
    );
    if (!asset) {
        LOGW("No asset {}\n", path);
        return {};
    }
    const off64_t size = AAsset_getLength64(asset.get());
    if (size <= 0 || size > INT_MAX) return {};

    auto bytes = std::make_unique<unsigned char[]>(size);
    for (off64_t offset = 0; offset < size;) {
        const int count = AAsset_read(asset.get(), bytes.get() + offset, size - offset);
        if (count <= 0) return {};
        offset += count;
    }
    return {bytes.release(), static_cast<unsigned int>(size)};
}

TextureData AndroidPlatform::loadTexture(const std::string& path, bool textureFolder) {
    png_image image = {};
    image.version = PNG_IMAGE_VERSION;
    std::unique_ptr<unsigned char[]> file;
    if (textureFolder) {
        const BinaryBlob blob = readAssetFile("images/" + path);
        file.reset(blob.data);
        if (!file || !png_image_begin_read_from_memory(&image, file.get(), blob.size)) return {};
    } else if (!png_image_begin_read_from_file(&image, path.c_str())) {
        return {};
    }

    image.format = PNG_FORMAT_RGBA;
    auto pixels = std::make_unique<unsigned char[]>(PNG_IMAGE_SIZE(image));
    if (!png_image_finish_read(&image, nullptr, pixels.get(), 0, nullptr)) {
        LOGW("PNG {}: {}\n", path, image.message);
        return {};
    }
    TextureData texture;
    texture.w = image.width;
    texture.h = image.height;
    texture.data = pixels.release();
    return texture;
}

int AndroidPlatform::getScreenWidth() {
    return app.window ? ANativeWindow_getWidth(app.window) : 0;
}

int AndroidPlatform::getScreenHeight() {
    return app.window ? ANativeWindow_getHeight(app.window) : 0;
}

float AndroidPlatform::getPixelsPerMillimeter() {
    const int dpi = GameActivity_getDensityDpi(app.activity);
    // 160 is the medium density of Android
    return (dpi > 0 && dpi < 1000 ? dpi : 160) / 25.4f;
}

std::string AndroidPlatform::getSystemLanguage() {
    char language[3] = "", region[3] = "";
    AConfiguration_getLanguage(app.config, language);
    AConfiguration_getCountry(app.config, region);
    return std::string(language) + '_' + region;
}

void AndroidPlatform::showKeyboard(const std::string& text) {
    typedText = text;
    const int cursor = Util::utf8Length(typedText);
    const GameTextInputState state = {
        typedText.c_str(), static_cast<int>(typedText.size()), {cursor, cursor}, {-1, -1}
    };
    GameActivity_setImeEditorInfo(
        app.activity, static_cast<GameTextInputType>(TYPE_CLASS_TEXT | TYPE_TEXT_FLAG_NO_SUGGESTIONS), IME_ACTION_DONE,
        static_cast<GameTextInputImeOptions>(int(IME_FLAG_NO_FULLSCREEN) | int(IME_ACTION_DONE))
    );
    GameActivity_setTextInputState(app.activity, &state);
    GameActivity_showSoftInput(app.activity, 0);
    keyboardVisible = true;
}

void AndroidPlatform::hideKeyboard() {
    keyboardVisible = false;
    GameActivity_hideSoftInput(app.activity, 0);
}

void AndroidPlatform::readKeyboard() {
    if (!app.textInputState) return;
    app.textInputState = 0;
    if (!keyboardVisible) return;

    std::string text;
    GameActivity_getTextInputState(
        app.activity,
        [](void* context, const GameTextInputState* state) {
            if (state->text_length > 0)
                static_cast<std::string*>(context)->assign(state->text_UTF8, state->text_length);
        },
        &text
    );

    // The keyboard can replace a whole word, a field of the game changes only at its end
    size_t common = 0;
    while (common < text.size() && common < typedText.size() && text[common] == typedText[common])
        ++common;
    while (common > 0 && common < typedText.size() && isUtf8Continuation(typedText[common]))
        --common;
    for (size_t i = common; i < typedText.size(); ++i)
        if (!isUtf8Continuation(typedText[i])) AndroidInput::pressKey(Keyboard::KEY_BACKSPACE);
    for (size_t i = common; i < text.size(); ++i)
        Keyboard::feedText(text[i]);
    typedText = std::move(text);
}
