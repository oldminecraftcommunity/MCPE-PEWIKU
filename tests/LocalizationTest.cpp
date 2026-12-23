#include <doctest/doctest.h>
#include "LanguageAssets.h"
#include "TestWorld.h"
#include "locale/I18n.h"
#include "world/item/Item.h"
#include "world/item/ItemInstance.h"
#include "world/level/tile/Tile.h"

TEST_CASE("Localization reads the text of a .lang file") {
    Localization language(
        "es_419", "\xef\xbb\xbf"
                  "language.name=Espa\xc3\xb1ol\r\n"
                  "language.region=M\xc3\xa9xico\r\n# menu.play=ignored\r\nno separator\n"
                  "menu.play=old\nmenu.play = a=b\nempty=\n"
    );
    CHECK(language.code == "es_419");
    CHECK(language.name == "Espa\xc3\xb1ol");
    CHECK(language.region == "M\xc3\xa9xico");
    std::string text;
    CHECK(language.get("menu.play", text));
    CHECK(text == "a=b");
    CHECK(language.get("empty", text));
    CHECK(text.empty());
    CHECK_FALSE(language.get("no separator", text));
}

TEST_CASE("I18n reads one file for each language and falls back to English") {
    LanguageAssets assets;
    assets.files["lang/languages.json"] = "[\n\"en_US\",\n\"es_419\",\n\"missing\"\n]";
    assets.files["lang/en_US.lang"] = "menu.play=Play\nmenu.quit=Quit\n";
    assets.files["lang/es_419.lang"] = "language.name=Spanish\nlanguage.region=Mexico\nmenu.play=Jugar\n";
    assets.files["lang/es_419-pocket.lang"] = "menu.play=old\n";
    assets.files["lang/pc-base/es_419.lang"] = "menu.quit=old\n";
    I18n::loadLanguage(&assets, "es_419");
    REQUIRE(I18n::getLanguages().size() == 2);
    CHECK(I18n::getCurrentLanguage().code == "es_419");
    CHECK(I18n::get("menu.play") == "Jugar");
    CHECK(I18n::get("menu.quit") == "Quit");
    CHECK(I18n::get("menu.unknown") == "menu.unknown");
    std::string out;
    CHECK_FALSE(I18n::get("menu.unknown", out));

    CHECK_FALSE(I18n::chooseLanguage("missing"));
    CHECK(I18n::getCurrentLanguage().code == "es_419");
    CHECK(I18n::chooseLanguage("en_US"));
    CHECK(I18n::get("menu.play") == "Play");

    assets.files.clear();
    I18n::loadLanguage(&assets, "es_419");
    CHECK(I18n::getLanguages().size() == 1);
    CHECK(I18n::getCurrentLanguage().code == "en_US");
    CHECK_FALSE(I18n::get("menu.play", out));
}

TEST_CASE("The language of the system takes the nearest translation") {
    LanguageAssets assets;
    std::string manifest;
    for (const std::string code :
         {"en_US", "es_ES", "es_419", "fr_FR", "fr_CA", "pt_BR", "pt_PT", "ru_CIS", "uk_UA", "zh_CN", "zh_TW"}) {
        manifest += '"' + code + "\",\n";
        assets.files["lang/" + code + ".lang"] = "language.name=Name\nlanguage.region=Region\n";
    }
    assets.files["lang/languages.json"] = "[" + manifest + "]";
    const auto choose = [&](const std::string& code) {
        I18n::loadLanguage(&assets, code);
        return I18n::getCurrentLanguage().code;
    };
    CHECK(choose("ru_RU") == "ru_CIS");
    CHECK(choose("ru_KZ") == "ru_CIS");
    CHECK(choose("uk_UA") == "uk_UA");
    CHECK(choose("fr_CA") == "fr_CA");
    CHECK(choose("fr_BE") == "fr_FR");
    CHECK(choose("es_ES") == "es_ES");
    CHECK(choose("es_MX") == "es_419");
    CHECK(choose("pt_AO") == "pt_PT");
    CHECK(choose("zh_SG") == "zh_CN");
    CHECK(choose("zh_HK") == "zh_TW");
    // Without a region
    CHECK(choose("es") == "es_ES");
    CHECK(choose("ru_") == "ru_CIS");
    for (const char* unknown : {"", "_", "C", "POSIX", "fil_PH"}) {
        CAPTURE(unknown);
        CHECK(choose(unknown) == "en_US");
    }
}

TEST_CASE("I18n puts arguments into a translation") {
    LanguageAssets assets;
    assets.files["lang/en_US.lang"] = "joined=%s joined the game\ndeath=%2$s was hit by %1$s\n";
    I18n::loadLanguage(&assets, "en_US");
    CHECK(I18n::format("joined", {"Steve"}) == "Steve joined the game");
    CHECK(I18n::format("death", {"Alex", "Steve"}) == "Steve was hit by Alex");
    CHECK(I18n::format("unknown", {"Steve"}) == "unknown");
}

TEST_CASE("Items name their variants and share descriptions between them") {
    initWorldStatics();
    const ItemInstance oak(Tile::treeTrunk->id, 1, 0), birch(Tile::treeTrunk->id, 1, 2),
        unknown(Tile::treeTrunk->id, 1, 9);
    CHECK(oak.getDescriptionId() == "tile.log.oak");
    CHECK(birch.getDescriptionId() == "tile.log.birch");
    CHECK(unknown.getDescriptionId() == "tile.log.oak");
    CHECK(ItemInstance(Item::coal->id, 1, 1).getDescriptionId() == "item.charcoal");

    LanguageAssets assets;
    assets.files["lang/en_US.lang"] = "tile.log.desc=Chopped using an axe.\ntile.log.birch.desc=White.\n";
    I18n::loadLanguage(&assets, "en_US");
    CHECK(I18n::getDescriptionString(oak) == "Chopped using an axe.");
    CHECK(I18n::getDescriptionString(birch) == "White.");
    CHECK(I18n::getDescriptionString(ItemInstance(Item::coal->id, 1, 0)).empty());
    CHECK(I18n::getDescriptionString(ItemInstance()).empty());
}
