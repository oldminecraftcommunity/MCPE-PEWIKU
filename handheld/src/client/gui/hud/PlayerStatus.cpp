#include "PlayerStatus.h"
#include "../style/Sheet.h"
#include "../../Minecraft.h"
#include "../../player/LocalPlayer.h"
#include "../../renderer/Tesselator.h"
#include "../../renderer/Textures.h"
#include "../../../world/level/material/Material.h"
#include <cmath>

constexpr int IconSize = 9, IconStep = 8;
constexpr int IconCount = Player::MAX_HEALTH / 2; // each stands for two points
constexpr int Left = 2, Top = 2;
constexpr int ArmorLeft = Left + IconCount * IconStep + 4, AirTop = Top + 10;

namespace {

// The place in the picture, in icons
struct StatusIcon {
    int column, row;
};

const StatusIcon HeartSocket = {0, 0}, BrightHeartSocket = {1, 0};
const StatusIcon Heart = {4, 0}, HalfHeart = {5, 0};
const StatusIcon LostHeart = {6, 0}, HalfLostHeart = {7, 0};
const StatusIcon NoArmor = {0, 1}, HalfArmor = {1, 1}, Armor = {2, 1};
const StatusIcon Bubble = {0, 2}, PoppedBubble = {1, 2};

} // namespace

static void draw(GuiComponent& gui, const StatusIcon& icon, int x, int y) {
    gui.blit(x, y, 16 + icon.column * IconSize, icon.row * IconSize, IconSize, IconSize);
}

void PlayerStatus::render() {
    minecraft->textures->loadAndBindTexture(Sheets::Status.name);
    Tesselator& t = Tesselator::instance;
    t.beginOverride();
    t.colorABGR(0xffffffff);
    renderHearts();
    if (minecraft->player->getArmorValue() > 0) renderArmor();
    if (minecraft->player->isUnderLiquid(Material::water)) renderAir();
    t.endOverrideAndDraw();
}

void PlayerStatus::renderHearts() {
    const Player& player = *minecraft->player;
    const int health = player.health, lastHealth = player.lastHealth;
    const bool isBlinking = player.invulnerableTime >= 10 && player.invulnerableTime / 3 % 2 == 1;
    const bool isShaking = health <= 4;
    random.setSeed((int)(ticks * 312871u));

    for (int i = 0; i < IconCount; ++i) {
        const int half = 2 * i + 1, x = Left + IconStep * i;
        const int y = isShaking ? Top - random.nextInt(2) : Top;
        draw(*this, isBlinking ? BrightHeartSocket : HeartSocket, x, y);
        if (isBlinking && lastHealth >= half) draw(*this, lastHealth > half ? LostHeart : HalfLostHeart, x, y);
        if (health >= half) draw(*this, health > half ? Heart : HalfHeart, x, y);
    }
}

void PlayerStatus::renderArmor() {
    const int armor = minecraft->player->getArmorValue();
    for (int i = 0; i < IconCount; ++i) {
        const int half = 2 * i + 1;
        draw(*this, armor > half ? Armor : armor == half ? HalfArmor : NoArmor, ArmorLeft + IconStep * i, Top);
    }
}

void PlayerStatus::renderAir() {
    const auto countBubbles = [](int air) { return (int)std::ceil(air * IconCount / (float)Player::TOTAL_AIR_SUPPLY); };
    // The last bubble pops shortly before it disappears
    const int air = minecraft->player->airSupply, whole = countBubbles(air - 2), shown = countBubbles(air);
    for (int i = 0; i < shown; ++i)
        draw(*this, i < whole ? Bubble : PoppedBubble, Left + IconStep * i, AirTop);
}
