#ifndef NET_MINECRAFT_WORLD_ITEM__ItemCategory_H__
#define NET_MINECRAFT_WORLD_ITEM__ItemCategory_H__

class ItemCategory
{
public:
    static constexpr int Structures = 1;
    static constexpr int Tools = 2;
    static constexpr int FoodArmor = 4;
    static constexpr int Decorations = 8;
    static constexpr int Mechanisms = 16;

    static constexpr int NUM_CATEGORIES = 5;

    static const char* categoryToString(int id) {
        switch (id) {
        case Structures: return "Structures";
        case Tools: return "Tools";
        case FoodArmor: return "Food and\nArmor";
        case Decorations: return "Decorations";
        case Mechanisms: return "Mechanisms";

        default: return "<Unknown category>";
        }
    }
};

#endif /*NET_MINECRAFT_WORLD_ITEM__ItemCategory_H__*/
