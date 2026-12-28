#include "I18n.h"
#include <sstream>
#include <memory>
#include <utility>
#include "../AppPlatform.h"
#include "../util/StringUtils.h"
#include "../world/item/Item.h"
#include "../world/item/ItemInstance.h"

namespace {
const char* const ENGLISH = "en_US";

struct LanguageCatalog {
    std::vector<Localization> languages{Localization(ENGLISH, "")}; // English is always first
    size_t selected = 0;
};

LanguageCatalog& catalog() {
    static LanguageCatalog instance;
    return instance;
}

std::string readText(AppPlatform* platform, const std::string& path) {
    const BinaryBlob blob = platform->readAssetFile(path);
    std::unique_ptr<unsigned char[]> owner(blob.data);
    if (!blob.data || blob.size <= 0) return {};
    return std::string(reinterpret_cast<const char*>(blob.data), blob.size);
}

Localization readLanguage(AppPlatform* platform, const std::string& code) {
    return Localization(code, readText(platform, "lang/" + code + ".lang"));
}

// Regions that are nearer to this translation than to the first one of their language
const std::pair<const char*, const char*> NearTranslations[] = {
    {"es_", "es_419"}, {"pt_", "pt_PT"}, {"zh_HK", "zh_TW"}, {"zh_MO", "zh_TW"}
};

// The index of the language, English when there is no translation
size_t findNearest(const std::vector<Localization>& languages, const std::string& code) {
    std::vector<std::string> beginnings = {code};
    for (const auto& [regions, translation] : NearTranslations)
        if (Util::startsWith(code, regions)) beginnings.push_back(translation);
    beginnings.push_back(code.substr(0, code.find('_')) + '_');

    for (const std::string& beginning : beginnings)
        for (size_t i = 0; i < languages.size(); ++i)
            if (Util::startsWith(languages[i].code, beginning)) return i;
    return 0;
}
} // namespace

void I18n::loadLanguage(AppPlatform* platform, const std::string& languageCode) {
    LanguageCatalog next;
    next.languages.front() = readLanguage(platform, ENGLISH);

    // A flat JSON array: every second piece between quotes is a code.
    std::istringstream manifest(readText(platform, "lang/languages.json"));
    for (std::string skipped, code; std::getline(manifest, skipped, '"') && std::getline(manifest, code, '"');) {
        if (code == ENGLISH) continue;
        Localization language = readLanguage(platform, code);
        if (!language.name.empty() && !language.region.empty()) next.languages.push_back(std::move(language));
    }

    next.selected = findNearest(next.languages, languageCode);
    catalog() = std::move(next);
}

const std::vector<Localization>& I18n::getLanguages() {
    return catalog().languages;
}

const Localization& I18n::getCurrentLanguage() {
    return catalog().languages[catalog().selected];
}

bool I18n::chooseLanguage(const std::string& code) {
    auto& data = catalog();
    for (size_t i = 0; i < data.languages.size(); ++i) {
        if (data.languages[i].code == code) {
            data.selected = i;
            return true;
        }
    }
    return false;
}

bool I18n::get(const std::string& id, std::string& out) {
    return getCurrentLanguage().get(id, out) || catalog().languages.front().get(id, out);
}

std::string I18n::get(const std::string& id) {
    std::string text;
    return get(id, text) ? text : id;
}

std::string I18n::format(const std::string& id, const std::vector<std::string>& args) {
    return Util::format(get(id), args);
}

std::string I18n::lowerFirstLetter(const std::string& text) {
    // German nouns and the Mob of Japanese keep the capital one
    const std::string& code = getCurrentLanguage().code;
    if (text.empty() || code.starts_with("de") || code.starts_with("ja")) return text;
    size_t end = 0;
    Util::utf8Next(text, end);
    return Util::foldCase(text.substr(0, end)) + text.substr(end);
}

std::string I18n::getDescriptionString(const ItemInstance& item) {
    std::string text;
    // A variant without its own text, such as a wood kind, shares the one of the item
    if (!get(item.getDescriptionId() + ".desc", text) && item.id)
        get(Item::items[item.id]->getDescriptionId() + ".desc", text);
    return text;
}
