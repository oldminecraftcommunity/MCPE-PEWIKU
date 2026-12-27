#include "InventoryScreen.h"
#include "InventoryScreenLayout.h"
#include "ArmorPage.h"
#include "CraftingPage.h"
#include "InventoryTab.h"
#include "ItemsPage.h"
#include "../../style/Colors.h"
#include "../../style/Frames.h"
#include "../../../Minecraft.h"
#include "../../../player/LocalPlayer.h"
#include "../../../../platform/input/Keyboard.h"
#include "../../../../platform/input/Mouse.h"
#include "../../../../world/entity/player/Inventory.h"
#include "../../../../world/item/CreativeItems.h"

InventoryScreen::InventoryScreen() : InventoryScreen(CraftingPlace::Hands, false) {}

InventoryScreen::InventoryScreen(CraftingPlace place) : InventoryScreen(place, true) {}

InventoryScreen::InventoryScreen(CraftingPlace place, bool startsWithCrafting)
    : craftingPlace(place), startsWithCrafting(startsWithCrafting), chosenTab(0), closeButton(NewIcons::Close) {
    closeButton.onClick = [this] { minecraft->setScreen(nullptr); };
}

InventoryScreen::~InventoryScreen() = default;

void InventoryScreen::init() {
    if (minecraft->isCreativeMode())
        addCreativeTabs();
    else
        addSurvivalTabs();
    choose(startsWithCrafting ? 1 : 0);
}

void InventoryScreen::addTab(const ItemInstance& icon, InventoryPage* page) {
    Tab tab;
    const int index = (int)tabs.size();
    tab.button.reset(new InventoryTab(icon, minecraft->options.isLeftHanded));
    tab.button->onClick = [this, index] { choose(index); };
    tab.page.reset(page);
    tabs.push_back(std::move(tab));
}

void InventoryScreen::addSurvivalTabs() {
    std::vector<int> slots;
    for (int slot = Inventory::MAX_SELECTION_SIZE; slot < minecraft->player->inventory->getContainerSize(); ++slot)
        slots.push_back(slot);

    const Tile* craftingTile = craftingPlace == CraftingPlace::Stonecutter ? Tile::stonecutterBench : Tile::workBench;
    addTab(ItemInstance(Tile::chest), new ItemsPage(minecraft, slots));
    addTab(ItemInstance(craftingTile), new CraftingPage(minecraft, craftingPlace));
    addTab(ItemInstance(Item::chestplate_iron), new ArmorPage(minecraft));
}

void InventoryScreen::addCreativeTabs() {
    const struct {
        CreativeTab items;
        ItemInstance icon;
    } all[] = {
        {CreativeTab::Blocks, ItemInstance(Tile::redBrick)},
        {CreativeTab::Decorations, ItemInstance(Tile::bookshelf)},
        {CreativeTab::Tools, ItemInstance(Item::sword_iron)},
        {CreativeTab::Items, ItemInstance(Item::seeds_wheat)},
    };
    Inventory* inventory = minecraft->player->inventory;
    for (const auto& tab : all) {
        std::vector<int> slots;
        for (const ItemInstance& item : getCreativeItems(tab.items))
            slots.push_back(inventory->getSlot(item.id, item.getAuxValue()));
        addTab(tab.icon, new ItemsPage(minecraft, slots));
    }
}

void InventoryScreen::choose(int tab) {
    chosenTab = tab;
    buttons.clear();
    buttons.push_back(&closeButton);
    for (int i = 0; i < (int)tabs.size(); ++i) {
        tabs[i].button->chosen = i == tab;
        buttons.push_back(tabs[i].button.get());
    }
    const std::vector<Button*>& pageButtons = page().getButtons();
    buttons.insert(buttons.end(), pageButtons.begin(), pageButtons.end());
    list = page().getList();
    page().tick();
}

void InventoryScreen::setupPositions() {
    // The hotbar stands on the last window pixel: with a pixel cut by the edge the panel would cover it
    const int wholeHeight = Gui::scale.wholeLengthOf(minecraft->height);
    const auto layout = InventoryScreenLayout::calculate(width, wholeHeight, minecraft->options.isLeftHanded);
    panel = layout.panel;
    closeButton.setArea(layout.close);
    for (int i = 0; i < (int)tabs.size(); ++i) {
        tabs[i].button->setArea(layout.tab(i));
        tabs[i].page->setupPositions(layout.page);
    }
}

void InventoryScreen::tick() {
    super::tick();
    page().tick();
}

void InventoryScreen::render(int xm, int ym, float a) {
    fill(0, 0, width, height, Colors::MenuShade);
    glDisable2(GL_DEPTH_TEST);
    glEnable2(GL_BLEND);

    // The panel covers the edges of all tabs but the chosen one
    for (Tab& tab : tabs)
        if (!tab.button->chosen) tab.button->render(minecraft, xm, ym);
    Frames::draw(minecraft, NewFrames::Panel, panel);
    tabs[chosenTab].button->render(minecraft, xm, ym);
    closeButton.render(minecraft, xm, ym);

    page().render(xm, ym, a);

    glEnable2(GL_BLEND);
    minecraft->gui.hotbar.render(a, 1);
    minecraft->gui.hotbar.renderItemName();

    const HoveredItem hovered = page().getHoveredItem();
    if (hovered.item && !hovered.item->isNull()) nameTag.render(minecraft, hovered.item->getName());
    glEnable2(GL_DEPTH_TEST);
}

void InventoryScreen::mouseClicked(const MouseAction& event) {
    const float x = Gui::scale.toGui(event.x), y = Gui::scale.toGui(event.y);
    Hotbar& hotbar = minecraft->gui.hotbar;
    const bool isLeft = event.action == MouseAction::ACTION_LEFT;
    if (hotbar.isInside(event.x, event.y)) {
        if (isLeft) hotbar.click(event.x, event.y);
        return;
    }
    super::mouseClicked(event);
    InventoryPane* grid = page().getGrid();
    if (grid && isLeft) grid->press(x, y);
}

void InventoryScreen::mouseReleased(const MouseAction& event) {
    const float x = Gui::scale.toGui(event.x), y = Gui::scale.toGui(event.y);
    InventoryPane* grid = page().getGrid();
    if (grid && event.action == MouseAction::ACTION_LEFT) grid->release(x, y);
    // A tab can open another page
    super::mouseReleased(event);
}

void InventoryScreen::mouseScrolled(int x, int y, int scrollDelta) {
    if (InventoryPane* grid = page().getGrid()) grid->scrollBy((float)(GridLayout::CellSize * scrollDelta));
    super::mouseScrolled(x, y, scrollDelta);
}

void InventoryScreen::keyPressed(int key) {
    const int hotbarSlot = key - '1';
    const int slot = page().getHoveredItem().slot;
    if (key == Keyboard::KEY_ESCAPE || key == Keyboard::KEY_E)
        minecraft->setScreen(nullptr);
    else if (slot >= 0 && minecraft->gui.hotbar.isItemSlot(hotbarSlot)) {
        minecraft->player->inventory->moveToHotbar(hotbarSlot, slot);
        minecraft->gui.hotbar.flash(hotbarSlot);
    } else
        super::keyPressed(key);
}
