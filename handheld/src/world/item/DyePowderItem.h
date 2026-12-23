#ifndef NET_MINECRAFT_WORLD_ITEM__DyePowderItem_H__
#define NET_MINECRAFT_WORLD_ITEM__DyePowderItem_H__

//package net.minecraft.world.item;

#include "Item.h"
#include <string>

class ItemInstance;
class Level;
class Mob;
class Player;

class DyePowderItem : public Item
{
    using super = Item;

public:
    static const std::string COLOR_DESCS[];
    static const int COLOR_RGB[];

    static constexpr int BLACK = 0;
    static constexpr int RED = 1;
    static constexpr int GREEN = 2;
    static constexpr int BROWN = 3;
    static constexpr int BLUE = 4;
    static constexpr int PURPLE = 5;
    static constexpr int CYAN = 6;
    static constexpr int SILVER = 7;
    static constexpr int GRAY = 8;
    static constexpr int PINK = 9;
    static constexpr int LIME = 10;
    static constexpr int YELLOW = 11;
    static constexpr int LIGHT_BLUE = 12;
    static constexpr int MAGENTA = 13;
    static constexpr int ORANGE = 14;
    static constexpr int WHITE = 15;

    DyePowderItem(int id);

    ///*@Override*/
    int getIcon(int itemAuxValue) override;

    ///*@Override*/
    std::string getDescriptionId(const ItemInstance* itemInstance) const override;

    ///*@Override*/
    bool useOn(
        ItemInstance* itemInstance, Player* player, Level* level, int x, int y, int z, int face, float clickX,
        float clickY, float clickZ
    ) override;

    ///*@Override*/
    void interactEnemy(ItemInstance* itemInstance, Mob* mob, Mob* attacker) override;
};

#endif /*NET_MINECRAFT_WORLD_ITEM__DyePowderItem_H__*/
