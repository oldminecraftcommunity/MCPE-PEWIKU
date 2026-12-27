#include "WorldRow.h"
#include "EditWorldScreen.h"
#include "PlayListText.h"
#include "../../style/GuiColors.h"
#include "../../../Minecraft.h"
#include "../../../renderer/entity/ItemRenderer.h"
#include "../../../../platform/time.h"
#include "../../../../world/level/LevelSettings.h"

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
      icon(SavedWorlds::getIcon(world)),
      description(describe(world)),
      size(PlayListText::size(world.sizeOnDisk)),
      snapshot(*minecraft->textures, SavedWorlds::getSnapshotPath(*minecraft, world)) {
    onClick = [this, minecraft] { SavedWorlds::play(*minecraft, this->world); };
    addDetail(Icons::Edit, [this, minecraft] { minecraft->setScreen(new EditWorldScreen(this->world)); });
}

void WorldRow::renderFace(Minecraft* minecraft, ControlState state) {
    const IntRectangle area = getPictureArea();
    if (snapshot.isLoaded()) {
        snapshot.draw(area);
    } else {
        ItemRenderer::renderGuiItem(minecraft->textures, &icon, area.x + 1.0f, area.y + 1.0f, area.w - 2.0f, 1);
    }
    const bool isHighlighted = state == ControlState::Hovered;
    drawLine(minecraft->font, 0, world.name, isHighlighted ? GuiColors::HoveredText : GuiColors::White);
    drawLine(minecraft->font, 1, description, GuiColors::Hint, size);
}
