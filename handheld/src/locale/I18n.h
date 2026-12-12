#ifndef NET_MINECRAFT_LOCALE__I18n_H__
#define NET_MINECRAFT_LOCALE__I18n_H__

//package net.minecraft.locale;

#include "Localization.h"
#include <vector>
#include <string>

class AppPlatform;
class ItemInstance;

class I18n
{
public:
	static void loadLanguage(AppPlatform* platform, const std::string& languageCode);
	static const std::vector<Localization>& getLanguages();
	static const Localization& getCurrentLanguage();
	static bool chooseLanguage(const std::string& code);

	static bool get(const std::string& id, std::string& out);
    static std::string get(const std::string& id);

    //static std::string get(const std::string& id, Object... args) {
    //    return lang.getElement(id, args);
    //}
	static std::string getDescriptionString( const ItemInstance& item );

};

#endif /*NET_MINECRAFT_LOCALE__I18n_H__*/
