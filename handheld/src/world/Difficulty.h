#ifndef NET_MINECRAFT_WORLD__Difficulty_H__
#define NET_MINECRAFT_WORLD__Difficulty_H__

//package net.minecraft.world;

class Difficulty
{
public:
    static constexpr int PEACEFUL = 0;
    static constexpr int EASY = 1;
    static constexpr int NORMAL = 2;
    static constexpr int HARD = 3;
    // Pewiku only: mobs hit harder than on hard, more of them have gear, and monsters stay:
    // those of the night by day, and the hurt ones far from players
    static constexpr int NIGHTMARE = 4;

    // How dangerous a difficulty is, from 0 to HARD
    static int getDanger(int difficulty) { return difficulty > HARD ? HARD : difficulty; }

    /// The key of its name in the languages, empty for an unknown one
    static const char* getTextId(int difficulty) {
        switch (difficulty) {
        case PEACEFUL: return "options.difficulty.peaceful";
        case EASY: return "options.difficulty.easy";
        case NORMAL: return "options.difficulty.normal";
        case HARD: return "options.difficulty.hard";
        case NIGHTMARE: return "options.difficulty.nightmare";
        default: return "";
        }
    }
};

#endif /*NET_MINECRAFT_WORLD__Difficulty_H__*/
