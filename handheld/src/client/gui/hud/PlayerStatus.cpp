#include "PlayerStatus.h"
#include "../style/Icons.h"
#include "../../Minecraft.h"
#include "../../player/LocalPlayer.h"
#include "../../renderer/Tesselator.h"
#include "../../renderer/Textures.h"
#include "../../../world/level/material/Material.h"
#include <cmath>

constexpr int IconStep = 8;
constexpr int IconCount = Player::MAX_HEALTH / 2; // each stands for two points
constexpr int Left = 4, Top = 4;
constexpr int ArmorLeft = Left + IconCount * IconStep + 4, AirTop = Top + 10;

static void draw(const Icon& icon, int x, int y) {
    constexpr float Texel = 1.0f / NewSheets::Status.width;
    const IntRectangle& rect = icon.rect;
    const float left = (float)x, top = (float)y, right = left + rect.w, bottom = top + rect.h;
    Tesselator& t = Tesselator::instance;
    t.vertexUV(left, bottom, 0, rect.x * Texel, rect.bottom() * Texel);
    t.vertexUV(right, bottom, 0, rect.right() * Texel, rect.bottom() * Texel);
    t.vertexUV(right, top, 0, rect.right() * Texel, rect.y * Texel);
    t.vertexUV(left, top, 0, rect.x * Texel, rect.y * Texel);
}

void PlayerStatus::render() {
    minecraft->textures->loadAndBindTexture(NewSheets::Status.name);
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
        draw(isBlinking ? NewIcons::HeartEmptyBright : NewIcons::HeartEmpty, x, y);
        if (isBlinking && lastHealth >= half)
            draw(lastHealth > half ? NewIcons::HeartLost : NewIcons::HeartLostHalf, x, y);
        if (health >= half) draw(health > half ? NewIcons::Heart : NewIcons::HeartHalf, x, y);
    }
}

void PlayerStatus::renderArmor() {
    const int armor = minecraft->player->getArmorValue();
    for (int i = 0; i < IconCount; ++i) {
        const int half = 2 * i + 1;
        draw(
            armor > half    ? NewIcons::Armor
            : armor == half ? NewIcons::ArmorHalf
                            : NewIcons::ArmorEmpty,
            ArmorLeft + IconStep * i, Top
        );
    }
}

void PlayerStatus::renderAir() {
    const auto countBubbles = [](int air) { return (int)std::ceil(air * IconCount / (float)Player::TOTAL_AIR_SUPPLY); };
    // The last bubble pops shortly before it disappears
    const int air = minecraft->player->airSupply, whole = countBubbles(air - 2), shown = countBubbles(air);
    for (int i = 0; i < shown; ++i)
        draw(i < whole ? NewIcons::Air : NewIcons::AirBurst, Left + IconStep * i, AirTop);
}
