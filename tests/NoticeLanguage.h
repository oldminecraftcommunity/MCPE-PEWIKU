#pragma once

#include "LanguageAssets.h"
#include "locale/I18n.h"

// The strings of the notices, short ones
inline void loadNoticeLanguage(const std::string& code = "en_US") {
    LanguageAssets assets;
    assets.files["lang/languages.json"] = "[\"en_US\",\"" + code + "\"]";
    assets.files["lang/en_US.lang"] = assets.files["lang/" + code + ".lang"] =
        "language.name=Name\nlanguage.region=Region\n"
        "players.operator=Operator\nmultiplayer.player.joined=%s joined\nmultiplayer.player.left=%s left\n"
        "death.attack.generic=%1$s died\ndeath.attack.mob=%2$s has slain %1$s\ndeath.attack.fall=%1$s fell\n"
        "entity.Zombie.name=Zombie\n"
        "gamerule.pvp=Combat\ngamerules.yes=yes\ngamerules.no=no\n"
        "options.difficulty=Difficulty\noptions.difficulty.hard=Hard\n"
        "players.value.creative=creative\nplayers.value.survival=survival\n"
        "notice.gameType=World mode\nnotice.rulesReset=Usual rules\n"
        "notice.playerMode=Mode of %1\nworldScreen.ownGameMode=Your mode\n"
        "notice.itemsCleared=Items of %1 cleared\nnotice.you.itemsCleared=Your items cleared\n"
        "notice.killed=%1 killed\nnotice.you.killed=You are killed\n"
        "notice.kicked=%1 kicked\nnotice.banned=%1 banned\nnotice.unbanned=%1 unbanned\n"
        "notice.operatorMade=%1 is an operator\nnotice.you.operatorMade=You are an operator\n"
        "notice.operatorTaken=%1 is no operator\nnotice.you.operatorTaken=You are no operator\n";
    I18n::loadLanguage(&assets, code);
}
