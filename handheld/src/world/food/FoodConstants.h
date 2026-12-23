#ifndef NET_MINECRAFT_WORLD_FOOD__FoodConstants_H__
#define NET_MINECRAFT_WORLD_FOOD__FoodConstants_H__

//package net.minecraft.world.food;

class FoodConstants
{
public:
    static constexpr int MAX_FOOD = 20;
    // number of game ticks to change health because of food
    static constexpr int HEALTH_TICK_COUNT = 80;
    static constexpr int HEALTH_TICK_COUNT_SIMPLE = 5;
    static constexpr int HEAL_LEVEL = 18;
};

#endif /*NET_MINECRAFT_WORLD_FOOD__FoodConstants_H__*/
