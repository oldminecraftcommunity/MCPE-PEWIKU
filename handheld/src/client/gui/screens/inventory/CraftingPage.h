#pragma once
#include "CraftableItem.h"
#include "CraftButton.h"
#include "CraftingCategoryButton.h"
#include "CraftingPlace.h"
#include "InventoryPage.h"
#include "../../components/ScrollList.h"

// Categories, the list of things to craft, and what the chosen one needs
class CraftingPage : public InventoryPage
{
public:
    CraftingPage(Minecraft* minecraft, CraftingPlace place);
    ~CraftingPage() override;

    void setupPositions(const IntRectangle& area) override;
    void tick() override;
    void render(int xm, int ym, float a) override;
    ScrollList* getList() override { return &recipes; }
    HoveredItem getHoveredItem() override;

private:
    struct Category {
        std::unique_ptr<CraftingCategoryButton> button;
        std::vector<CraftableItem*> items;
    };

    void createItems(CraftingPlace place);
    void createCategories();
    void choose(int category);
    void choose(Button& row, CraftableItem* item);
    void layoutDetails();
    void countOwned();
    IntRectangle getIngredientRect(int index) const;
    void renderIngredients(int xm, int ym);
    void renderDescription();

    std::vector<std::unique_ptr<CraftableItem>> items;
    std::vector<Category> categories;
    int chosenCategory;
    IntRectangle listWell;
    ScrollList recipes;

    CraftableItem* chosenItem;
    Button* chosenRow; // owned by the list
    std::vector<std::string> nameLines, descriptionLines;
    IntRectangle details, ingredientsWell;
    HoveredItem hoveredIngredient;
    CraftButton craftButton;
};
