#ifndef NET_MINECRAFT_LOCALE__I18n_H__
#define NET_MINECRAFT_LOCALE__I18n_H__

//package net.minecraft.locale;

#include "Localization.h"
#include <vector>
#include <string>

class AppPlatform;
class ItemInstance;

// English stands in for strings that the chosen language lacks
class I18n
{
public:
    /// Chooses the language, or the nearest one if there is no translation for its region
    static void loadLanguage(AppPlatform* platform, const std::string& languageCode);
    static const std::vector<Localization>& getLanguages();
    static const Localization& getCurrentLanguage();
    static bool chooseLanguage(const std::string& code);

    static bool get(const std::string& id, std::string& out);
    /// @return The string, or the id itself when there is none
    static std::string get(const std::string& id);
    /// @return The string with the arguments put in, see Util::format
    static std::string format(const std::string& id, const std::vector<std::string>& args);

    /// @return The text as it goes on after a colon: with a small letter in the languages that do so
    static std::string lowerFirstLetter(const std::string& text);

    /// @return What the item is for, empty when there is no text
    static std::string getDescriptionString(const ItemInstance& item);
};

#endif /*NET_MINECRAFT_LOCALE__I18n_H__*/
