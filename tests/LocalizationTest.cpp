#include <doctest/doctest.h>
#include "AppPlatform.h"
#include "locale/I18n.h"

namespace {
class LanguageAssets : public AppPlatform {
public:
    std::map<std::string, std::string> files;
    BinaryBlob readAssetFile(const std::string& path) override {
        const auto it = files.find(path);
        if (it == files.end()) return {};
        const auto& text = it->second;
        auto* bytes = new unsigned char[text.size()];
        std::memcpy(bytes, text.data(), text.size());
        return BinaryBlob(bytes, static_cast<unsigned int>(text.size()));
    }
#ifdef __APPLE__
    bool isSuperFast() override { return true; }
#endif
};
}

TEST_CASE("Localization applies Pocket overrides and formats language labels") {
    Localization language("es_419");
    language.appendTranslations("\xef\xbb\xbf" "language.name=Espa\xc3\xb1ol\r\n"
        "language.region=M\xc3\xa9xico\r\nlanguage.code=es_UY\nmenu.play=base\n");
    language.appendTranslations("# menu.play=ignored\nmenu.play = a=b\nempty=\n");
    CHECK(language.code == "es_419");
    CHECK(language.get("%language.name (%language.region)") == "Espa\xc3\xb1ol (M\xc3\xa9xico)");
    CHECK(language.get("menu.play") == "a=b");
    CHECK(language.get("empty").empty());
}

TEST_CASE("I18n restores the selected language and falls back without stale translations") {
    LanguageAssets assets;
    assets.files["lang/en_US.lang"] = "legacy=old\nmenu.play=legacy\n";
    assets.files["lang/languages.json"] = "[\n\"en_US\",\n\"es_419\",\n\"missing\"\n]";
    assets.files["lang/pc-base/en_US.lang"] = "menu.play=base\n";
    assets.files["lang/en_US-pocket.lang"] = "menu.play=Play\n";
    assets.files["lang/pc-base/es_419.lang"] = "language.name=Spanish\nlanguage.region=Mexico\n";
    assets.files["lang/es_419-pocket.lang"] = "menu.play=Jugar\n";
    I18n::loadLanguage(&assets, "es_419");
    REQUIRE(I18n::getLanguages().size() == 2);
    CHECK(I18n::getCurrentLanguage().code == "es_419");
    CHECK(I18n::get("menu.play") == "Jugar");
    CHECK(I18n::get("legacy") == "old");
    CHECK_FALSE(I18n::chooseLanguage("missing"));
    CHECK(I18n::getCurrentLanguage().code == "es_419");
    CHECK(I18n::chooseLanguage("en_US"));
    CHECK(I18n::get("menu.play") == "Play");
    assets.files.clear();
    I18n::loadLanguage(&assets, "es_419");
    CHECK(I18n::getLanguages().size() == 1);
    CHECK(I18n::getCurrentLanguage().code == "en_US");
    std::string out;
    CHECK_FALSE(I18n::get("menu.play", out));
}
