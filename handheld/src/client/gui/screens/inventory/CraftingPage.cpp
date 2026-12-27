#include "CraftingPage.h"
#include "RecipeRow.h"
#include "../../style/Frames.h"
#include "../../style/Colors.h"
#include "../../style/SmallText.h"
#include "../../../Minecraft.h"
#include "../../../player/LocalPlayer.h"
#include "../../../renderer/Tesselator.h"
#include "../../../renderer/entity/ItemRenderer.h"
#include "../../../../locale/I18n.h"
#include "../../../../util/Mth.h"
#include "../../../../world/entity/player/Inventory.h"
#include "../../../../world/item/ItemCategory.h"
#include "../../../../world/item/crafting/Recipes.h"
#include <algorithm>

constexpr int CategoryGap = 2;
constexpr int LineHeight = 10;
constexpr int IngredientHeight = 20;
constexpr int IngredientColumns = 2, IngredientRows = 2;
constexpr int CraftButtonHeight = 24;

CraftingPage::CraftingPage(Minecraft* minecraft, CraftingPlace place)
    : InventoryPage(minecraft), chosenCategory(0), chosenItem(nullptr), chosenRow(nullptr) {
    recipes.hasShadedEdges = recipes.isFramed = true;
    for (Recipe* recipe : Recipes::getInstance()->getRecipes())
        if (hasRecipe(place, *recipe)) items.emplace_back(new CraftableItem(recipe));
    createCategories();
    craftButton.onClick = [this] {
        chosenItem->craft(*this->minecraft->player);
        countOwned();
    };
    buttons.push_back(&craftButton);
    chosenItem = categories[chosenCategory].items.front();
    countOwned();
}

CraftingPage::~CraftingPage() = default;

void CraftingPage::createCategories() {
    static const struct {
        int category;
        Icon icon;
    } All[] = {
        {ItemCategory::Structures, NewIcons::Structures},
        {ItemCategory::Tools, NewIcons::Tools},
        {ItemCategory::FoodArmor, NewIcons::FoodArmor},
        {ItemCategory::Decorations, NewIcons::Decorations},
    };
    for (const auto& definition : All) {
        Category category;
        for (const auto& item : items)
            if (item->result.getItem()->category & definition.category) category.items.push_back(item.get());
        if (category.items.empty()) continue;

        const int index = (int)categories.size();
        category.button.reset(new CraftingCategoryButton(definition.icon));
        category.button->onClick = [this, index] { choose(index); };
        buttons.push_back(category.button.get());
        categories.push_back(std::move(category));
    }
}

void CraftingPage::setupPositions(const IntRectangle& area) {
    // One category needs no choice
    const bool hasChoice = categories.size() > 1;
    int listX = area.x;
    for (size_t i = 0; i < categories.size(); ++i) {
        CraftingCategoryButton& button = *categories[i].button;
        button.x = area.x;
        button.y = area.y + (int)i * (button.height + CategoryGap);
        button.active = button.visible = hasChoice;
        if (hasChoice) listX = button.x + button.width;
    }

    const int detailsWidth = Mth::clamp(area.w * 36 / 100, 88, 140);
    details = IntRectangle(area.x + area.w - detailsWidth, area.y, detailsWidth, area.h);
    listWell = IntRectangle(listX, area.y, details.x - Gap - listX, area.h);
    recipes.setArea(listWell.inset(Frames::Border));

    craftButton.width = details.w;
    craftButton.height = CraftButtonHeight;
    craftButton.x = details.x;
    craftButton.y = details.y + details.h - CraftButtonHeight;

    if (chosenRow) {
        recipes.setupPositions();
        layoutDetails();
    } else {
        choose(chosenCategory);
    }
}

void CraftingPage::tick() {
    countOwned();
}

void CraftingPage::choose(int index) {
    categories[chosenCategory].button->chosen = false;
    chosenCategory = index;
    Category& category = categories[index];
    category.button->chosen = true;

    // What can be crafted comes first. The rows do not move while the list is open.
    std::stable_sort(category.items.begin(), category.items.end(), [](const CraftableItem* a, const CraftableItem* b) {
        return a->canCraft() != b->canCraft() ? a->canCraft() : a->order < b->order;
    });
    recipes.clearAll();
    recipes.scrollToStart();
    chosenRow = nullptr;
    for (CraftableItem* item : category.items) {
        Button& row = recipes.addChild(new RecipeRow(*item));
        row.onClick = [this, &row, item] { choose(row, item); };
        if (!chosenRow) choose(row, item);
    }
    recipes.setupPositions();
}

void CraftingPage::choose(Button& row, CraftableItem* item) {
    if (chosenRow) chosenRow->chosen = false;
    chosenRow = &row;
    row.chosen = true;

    chosenItem = item;
    craftButton.setResult(item->result);
    craftButton.active = item->canCraft();
    layoutDetails();
}

void CraftingPage::layoutDetails() {
    Font* font = minecraft->font;
    nameLines = font->wrapWords(chosenItem->name, (float)details.w);
    ingredientsWell = IntRectangle(
        details.x, details.y + (int)nameLines.size() * LineHeight + 1, details.w, IngredientRows * IngredientHeight + 6
    );
    const int descriptionHeight = craftButton.y - ingredientsWell.y - ingredientsWell.h - Gap;
    descriptionLines = font->wrapWords(
        I18n::getDescriptionString(chosenItem->result), (float)details.w, descriptionHeight / LineHeight
    );
}

void CraftingPage::countOwned() {
    ItemPack owned;
    Inventory* inventory = minecraft->player->inventory;
    for (int slot = Inventory::MAX_SELECTION_SIZE; slot < inventory->getContainerSize(); ++slot)
        if (const ItemInstance* item = inventory->getItem(slot))
            owned.add(ItemPack::getIdForItemInstance(item), item->count);
    for (const auto& item : items)
        item->countOwned(owned);
    craftButton.active = chosenItem->canCraft();
}

void CraftingPage::render(int xm, int ym, float a) {
    Frames::draw(minecraft, NewFrames::List, listWell);
    fill(recipes.x, recipes.y, recipes.x + recipes.width, recipes.y + recipes.height, Colors::ListBottom);
    recipes.render(minecraft, xm, ym);

    for (size_t i = 0; i < nameLines.size(); ++i)
        drawString(minecraft->font, nameLines[i], details.x, details.y + (int)i * LineHeight, Colors::White);
    renderIngredients(xm, ym);
    renderDescription();
    for (Button* button : buttons)
        button->render(minecraft, xm, ym);
}

IntRectangle CraftingPage::getIngredientRect(int index) const {
    const int width = ingredientsWell.w / IngredientColumns;
    return IntRectangle(
        ingredientsWell.x + index % IngredientColumns * width,
        ingredientsWell.y + 3 + index / IngredientColumns * IngredientHeight, width, IngredientHeight
    );
}

void CraftingPage::renderIngredients(int xm, int ym) {
    Frames::draw(minecraft, NewFrames::List, ingredientsWell);

    hoveredIngredient = HoveredItem();
    for (size_t i = 0; i < chosenItem->ingredients.size(); ++i) {
        const CraftableItem::Ingredient& ingredient = chosenItem->ingredients[i];
        const IntRectangle rect = getIngredientRect((int)i);
        ItemInstance icon = ingredient.item;
        if (icon.getAuxValue() == Recipe::ANY_AUX_VALUE) icon.setAuxValue(0);
        ItemRenderer::renderGuiItem(minecraft->textures, &icon, rect.x + 3.0f, rect.y + 2.0f, 16, 1);

        const std::string count =
            SmallText::formatCount(ingredient.owned) + '/' + SmallText::formatCount(ingredient.item.count);
        SmallText::draw(
            *minecraft->font, count, rect.x + 21.0f, rect.y + 8.0f, ingredient.isEnough() ? Colors::Text : Colors::Wrong
        );

        if (xm >= rect.x && xm < rect.x + rect.w && ym >= rect.y && ym < rect.y + rect.h)
            hoveredIngredient = HoveredItem(&ingredient.item);
    }
}

void CraftingPage::renderDescription() {
    const int top = ingredientsWell.y + ingredientsWell.h + Gap;
    for (size_t i = 0; i < descriptionLines.size(); ++i)
        drawString(minecraft->font, descriptionLines[i], details.x, top + (int)i * LineHeight, Colors::Soft);
}

HoveredItem CraftingPage::getHoveredItem() {
    return hoveredIngredient;
}
