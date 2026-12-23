#include "WorldRow.h"
#include "EditWorldScreen.h"
#include "PlayListText.h"
#include "../ProgressScreen.h"
#include "../../style/GuiColors.h"
#include "../../../Minecraft.h"
#include "../../../renderer/WorldSnapshot.h"
#include "../../../renderer/entity/ItemRenderer.h"
#include "../../../../platform/time.h"
#include "../../../../world/item/Item.h"
#include "../../../../world/level/LevelSettings.h"
#include "../../../../world/level/tile/Tile.h"

static std::string describe(const LevelSummary& world) {
    const std::string gameType = I18n::get(
        world.gameType == GameType::Creative ? "createWorldScreen.gameMode.creative"
                                             : "createWorldScreen.gameMode.survival"
    );
    const std::string lastPlayed = PlayListText::lastPlayed(getEpochTimeS(), world.lastPlayed);
    return lastPlayed.empty() ? gameType : gameType + "  " + lastPlayed;
}

WorldRow::WorldRow(Minecraft* minecraft, const LevelSummary& world)
    : world(world),
      isCreative(world.gameType == GameType::Creative),
      description(describe(world)),
      size(PlayListText::size(world.sizeOnDisk)),
      snapshot(
          *minecraft->textures, minecraft->getLevelSource()->getLevelFolder(world.id) + "/" + WorldSnapshot::FileName
      ) {
    onClick = [this, minecraft] { play(minecraft); };
    addDetail(Icons::Edit, [this, minecraft] { minecraft->setScreen(new EditWorldScreen(this->world)); });
}

void WorldRow::renderFace(Minecraft* minecraft, ControlState state) {
    const IntRectangle area = getPictureArea();
    if (snapshot.isLoaded()) {
        snapshot.draw(area);
    } else {
        const ItemInstance icon = isCreative ? ItemInstance(Tile::redBrick) : ItemInstance(Item::sword_iron);
        ItemRenderer::renderGuiItem(minecraft->textures, &icon, area.x + 1.0f, area.y + 1.0f, area.w - 2.0f, 1);
    }
    const bool isHighlighted = state == ControlState::Hovered;
    drawLine(minecraft->font, 0, world.name, isHighlighted ? GuiColors::HoveredText : GuiColors::White);
    drawLine(minecraft->font, 1, description, GuiColors::Hint, size);
}

void WorldRow::play(Minecraft* minecraft) {
    minecraft->cancelLocateMultiplayer();
    minecraft->selectLevel(world.id, world.name, LevelSettings::None());
    minecraft->hostMultiplayer();
    minecraft->setScreen(new ProgressScreen(Loading::Purpose::SavedWorld, world.name));
}
