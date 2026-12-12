#pragma once

#include <map>
#include <string>

class Localization {
public:
	explicit Localization(const std::string& languageCode);
	void appendTranslations(const std::string& data);
	bool get(const std::string& key, std::string& out) const;
	std::string get(const std::string& key) const;

	std::string code, name, region;

private:
	std::map<std::string, std::string> strings;
};
