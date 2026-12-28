#pragma once

#include <string>

#include "ChatText.h"

// What the host or an operator has done, for the chat of one reader
struct WorldNotice {
    // The numbers go over the network
    enum class Kind : unsigned char {
        GameType,
        Difficulty,
        Rule,
        RulesReset,
        OperatorMade,
        OperatorTaken,
        PlayerGameType,
        ItemsCleared,
        Killed,
        Kicked,
        Banned,
        Unbanned,
        // As the server
        Said,
    };

    /// In the language of this game. The text is empty when this version does not know the notice
    ChatLine toChatLine() const;

    Kind kind = Kind::Said;
    // Whom it is about
    std::string player = {};
    // The rule
    int id = 0;
    // What it is now: the mode, the difficulty, whether the rule is on
    int value = 0;
    std::string text = {};

    // The rest is of the reader. The author is empty when this one may not know it
    std::string author = {};
    bool isAboutReader = false;
    bool isOwn = false;
};
