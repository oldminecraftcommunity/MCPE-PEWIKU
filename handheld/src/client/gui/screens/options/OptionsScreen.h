#pragma once

#include "../PageScreen.h"
#include "../../components/CategoryColumn.h"
#include <functional>
#include <memory>
#include <optional>
#include <vector>

// Opened from the main menu or from the pause, over the game. There the first category is the world that is played.
class OptionsScreen : public PageScreen
{
public:
    /// @param playerId From the pause: the page of the players with this one opened
    explicit OptionsScreen(bool fromPause = false, std::optional<int> playerId = std::nullopt);

    void init() override;
    bool isInGameScreen() override { return fromPause; }

protected:
    void close() override;
    void renderBackdrop() override;
    void keyPressed(int key) override;
    bool isSelectedAtOnce() const override { return false; }
    GuiElement* getColumn() override { return &column; }

private:
    using MakePage = std::function<std::shared_ptr<Page>()>;

    void addCategory(const Icon& icon, const MakePage& makePage);
    void choose(int category);

    const bool fromPause;
    const std::optional<int> playerId;
    CategoryColumn column;
    std::vector<MakePage> categories;
};
