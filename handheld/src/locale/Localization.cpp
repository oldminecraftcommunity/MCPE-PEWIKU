#include "Localization.h"
#include <sstream>

namespace {
std::string trimField(const std::string& text) {
	const auto first = text.find_first_not_of(" \t\r");
	if (first == std::string::npos) return {};
	return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}
}

Localization::Localization(const std::string& languageCode) : code(languageCode) {}

void Localization::appendTranslations(const std::string& data) {
	std::istringstream input(data);
	if (data.compare(0, 3, "\xef\xbb\xbf") == 0) input.ignore(3);
	for (std::string line; std::getline(input, line); ) {
		const auto split = line.find('=');
		if (split == std::string::npos) continue;
		const auto key = trimField(line.substr(0, split));
		if (key.empty() || key[0] == '#') continue;
		strings[key] = trimField(line.substr(split + 1));
	}
	get("language.name", name);
	get("language.region", region);
}

bool Localization::get(const std::string& key, std::string& out) const {
	const auto it = strings.find(key);
	if (it == strings.end()) return false;
	out = it->second;
	return true;
}

std::string Localization::get(const std::string& key) const {
	std::string value;
	if (get(key, value)) return value;
	// LanguageScreen uses the original "%language.name (%language.region)" template.
	if (key.find('%') == std::string::npos) return key;
	std::string result;
	for (size_t i = 0; i < key.size(); ) {
		if (key[i] == '%') {
			const size_t end = key.find_first_not_of(
				"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-", i + 1);
			const auto token = key.substr(i + 1, end - i - 1);
			if (get(token, value)) {
				result += value;
				i += token.size() + 1;
				continue;
			}
		}
		result += key[i++];
	}
	return result;
}
