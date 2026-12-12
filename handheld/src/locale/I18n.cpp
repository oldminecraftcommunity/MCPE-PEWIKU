#include "I18n.h"
#include <sstream>
#include <memory>
#include <utility>
#include "../AppPlatform.h"
#include "../util/StringUtils.h"
#include "../world/level/tile/Tile.h"
#include "../world/item/ItemInstance.h"
#include <ctype.h>

namespace {
struct LanguageCatalog {
	std::vector<Localization> languages{Localization("en_US")};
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

void loadBundle(AppPlatform* platform, Localization& language) {
	// Pewiku's own keys, then the PC strings, then the pocket ones; the last one wins
	language.appendTranslations(readText(platform, "lang/" + language.code + ".lang"));
	language.appendTranslations(readText(platform, "lang/pc-base/" + language.code + ".lang"));
	language.appendTranslations(readText(platform, "lang/" + language.code + "-pocket.lang"));
}
}

void I18n::loadLanguage(AppPlatform* platform, const std::string& languageCode) {
	LanguageCatalog next;
	loadBundle(platform, next.languages.front());

	// A flat JSON array: every second piece between quotes is a code.
	std::istringstream manifest(readText(platform, "lang/languages.json"));
	for (std::string skipped, code; std::getline(manifest, skipped, '"') && std::getline(manifest, code, '"'); ) {
		if (code == "en_US") continue;
		Localization language(code);
		loadBundle(platform, language);
		if (!language.name.empty() && !language.region.empty())
			next.languages.push_back(std::move(language));
	}

	for (size_t i = 0; i < next.languages.size(); ++i)
		if (next.languages[i].code == languageCode) next.selected = i;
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
	if (getCurrentLanguage().get(id, out)) return true;
	return catalog().selected != 0 && catalog().languages.front().get(id, out);
}

std::string I18n::get(const std::string& id) {
	std::string value;
	if (get(id, value)) return value;
	return getCurrentLanguage().get(id);
}

std::string I18n::getDescriptionString( const ItemInstance& item )
{
	// Convert to lower. Normally std::transform would be used, but tolower might be
	// implemented with a macro in certain C-implementations -> messing stuff up
	const std::string desc = item.getDescriptionId();

	std::string s = desc;
	std::string trans;

	// Handle special cases
	if (item.id == Tile::cloth->id)
		return get(item.getAuxValue()? "desc.wool" : "desc.woolstring");
	else if (item.id == Tile::fenceGate->id)
		return I18n::get("desc.fence");
	else if (item.id == Tile::stoneSlabHalf->id)
		return I18n::get("desc.slab");

	for (unsigned int i = 0; i < s.length(); ++i)
		s[i] = ::tolower(s[i]);

	// Replace item./tile. with desc., hopefully it's enough
	if (s[0] == 't') s = Util::stringReplace(s, "tile.", "desc.");
	if (s[0] == 'i') s = Util::stringReplace(s, "item.", "desc.");
	if (I18n::get(s, trans))
		return trans;

	// Remove all materials from the identifier, since swordWood should
	// be read as just sword
	const char* materials[] = {
		"wood",
		"iron",
		"stone",
		"diamond",
		"gold",
		"brick",
		"emerald",
		"lapis",
		"cloth"
	};

	Util::removeAll(s, materials, sizeof(materials) / sizeof(const char*));
	if (I18n::get(s, trans))
		return trans;

	std::string mapping[] = {
		"tile.workbench",	"craftingtable",
	};
	const char numMappings = sizeof(mapping) / sizeof(std::string);
	for (int i = 0; i < numMappings; i += 2) {
		if (desc == mapping[i]) {
			if (I18n::get("desc." + mapping[i+1], trans))
				return trans;
		}
	}

	return desc + " : couldn't find desc";
}
