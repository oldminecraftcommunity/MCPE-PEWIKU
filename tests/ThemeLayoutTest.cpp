#include <doctest/doctest.h>

#include "client/gui/GuiScale.h"
#include "client/gui/components/CategoryColumnLayout.h"
#include "client/gui/components/ChoiceLayout.h"
#include "client/gui/components/PageLayout.h"
#include "client/gui/components/QuestionWindowLayout.h"
#include "client/gui/components/ScrollListLayout.h"
#include "client/gui/components/rows/SliderRowLayout.h"
#include "client/gui/screens/StartMenuLayout.h"
#include "client/gui/screens/chat/ChatLayout.h"
#include "client/gui/screens/inventory/ArmorPageLayout.h"
#include "client/gui/screens/inventory/ContainerLayouts.h"
#include "client/gui/screens/inventory/InventoryScreenLayout.h"
#include "client/gui/screens/options/PlayerCardLayout.h"
#include "client/gui/screens/pause/PauseScreenLayout.h"

#include <string>
#include <vector>

// The places of the mock-ups are for a window of 320x180
namespace {

std::string name(const IntRectangle& r) {
    return std::to_string(r.x) + "," + std::to_string(r.y) + " " + std::to_string(r.w) + "x" + std::to_string(r.h);
}

bool holds(const IntRectangle& outer, const IntRectangle& inner) {
    return inner.w > 0 && inner.h > 0 && inner.x >= outer.x && inner.y >= outer.y && inner.right() <= outer.right() &&
           inner.bottom() <= outer.bottom();
}

// Each part lies inside the area and none covers another one
void checkParts(const IntRectangle& area, const std::vector<IntRectangle>& parts) {
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (!holds(area, parts[i])) FAIL("part " << i << " " << name(parts[i]) << " is outside " << name(area));
        for (std::size_t j = 0; j < i; ++j) {
            const IntRectangle &a = parts[i], &b = parts[j];
            if (a.x < b.right() && b.x < a.right() && a.y < b.bottom() && b.y < a.bottom())
                FAIL("parts " << j << " and " << i << " overlap in " << name(area));
        }
    }
}

// All sizes of the interface that GuiScale can choose
template <class Check> void forEachSize(const Check& check) {
    for (int width = GuiScale::MinWidth; width <= 960; width += 7)
        for (int height = GuiScale::MinHeight; height <= 540; height += 5)
            check(width, height);
}

} // namespace

TEST_CASE("A page puts its rows where the mock-ups have them") {
    const auto settings = PageLayout::calculate(320, 180, true, PageLayout::BesideColumn);
    CHECK(name(settings.header) == "0,0 320x27");
    CHECK(name(settings.column) == "0,27 39x153");
    CHECK(name(settings.list) == "39,27 281x153");
    CHECK(settings.rowsX == 44);
    CHECK(settings.rowsX + settings.rowsWidth == 309);

    const auto form = PageLayout::calculate(320, 180, false, PageLayout::Form);
    CHECK(name(form.list) == "0,27 320x153");
    CHECK(form.rowsX == 10);
    CHECK(form.rowsWidth == 300);

    const auto worlds = PageLayout::calculate(320, 180, false, PageLayout::Worlds);
    CHECK(worlds.rowsX == 8);
    CHECK(worlds.rowsWidth == 304);

    // In a wide window the column does not grow and stands in the middle of its space
    const auto wide = PageLayout::calculate(801, 400, true, PageLayout::BesideColumn);
    CHECK(wide.rowsWidth == 340);
    CHECK(wide.rowsX - 44 == 790 - wide.rowsX - wide.rowsWidth);
}

TEST_CASE("The categories come closer on a low screen, then they are scrolled") {
    using namespace CategoryColumnLayout;
    CHECK(chooseStep(153, 4) == Step);
    CHECK(chooseStep(153, 5) == MinStep);
    CHECK(chooseStep(GuiScale::MinHeight - PageLayout::HeaderHeight, 5) == MinStep);
    // Five of them fit a window of the usual size, with the space at both ends
    CHECK(5 * MinStep + 2 * EndSpace <= 180 - PageLayout::HeaderHeight);

    const IntRectangle first(0, PageLayout::HeaderHeight + EndSpace, PageLayout::ColumnWidth, MinStep);
    CHECK(name(cell(first)) == "8,34 22x22");
    CHECK(name(tab(first)) == "4,31 35x28");
    CHECK(tab(first).y - PageLayout::HeaderHeight == tab(first).x);
    checkParts(first, {tab(first)});
    checkParts(tab(first), {cell(first)});
}

TEST_CASE("One of several shares the strip equally until a text needs more") {
    const auto equal = ChoiceLayout::split(52, 249, {40, 40, 40});
    CHECK(equal[1].x == 52 + 83);
    CHECK(equal[2].width == 83);
    CHECK(ChoiceLayout::split(52, 249, {60, 50})[0].width == 124);

    // «Убить», «Выгнать» and «Забанить» of the card of a player
    const auto buttons = ChoiceLayout::split(148, 153, {30, 43, 48}, 4);
    CHECK(buttons[0].width == 38);
    CHECK(buttons[1].x == 148 + 38 + 4);
    CHECK(buttons[2].x + buttons[2].width == 148 + 153);

    for (int width = 60; width < 400; width += 7) {
        for (int longest = 5; longest < 80; longest += 5) {
            const std::vector<int> texts = {10, longest, 14};
            const auto parts = ChoiceLayout::split(3, width, texts);
            int x = 3;
            for (std::size_t i = 0; i < parts.size(); ++i) {
                CHECK(parts[i].x == x);
                if (10 + 14 + longest <= width) CHECK(parts[i].width >= texts[i]);
                x += parts[i].width;
            }
            CHECK(x == 3 + width);
        }
    }
}

TEST_CASE("Choices that are too long for one line go to the next one") {
    using ChoiceLayout::wrap;
    // The Spanish sets of graphics in windows of 1280x720 and 1024x768
    const std::vector<int> sets = {38, 45, 52, 42};
    CHECK(name(wrap(44, 28, 265, 22, sets).whole) == "44,28 265x22");
    const auto narrow = wrap(44, 28, 201, 22, sets);
    CHECK(name(narrow.whole) == "44,28 201x44");
    CHECK(name(narrow.parts[1]) == "144,28 101x22");
    CHECK(name(narrow.parts[2]) == "44,50 100x22");

    const auto three = wrap(10, 0, 100, 22, {40, 40, 40});
    CHECK(name(three.parts[1]) == "60,0 50x22");
    CHECK(name(three.parts[2]) == "10,22 100x22");
    // A text that is too long for a whole line stands there alone
    CHECK(name(wrap(10, 0, 100, 22, {120, 20}).whole) == "10,0 100x44");
}

TEST_CASE("The sizes of a world stand in two lines") {
    // Three sizes, then one more and the infinite world, which takes two places
    const auto sizes = ChoiceLayout::place(10, 50, 300, 22, 3, {1, 1, 1, 1, 2});
    CHECK(name(sizes.parts[2]) == "210,50 100x22");
    CHECK(name(sizes.parts[3]) == "10,72 100x22");
    CHECK(name(sizes.parts[4]) == "110,72 200x22");
    CHECK(name(sizes.whole) == "10,50 300x44");

    // The only generator does not take the whole line
    CHECK(name(ChoiceLayout::place(10, 50, 300, 22, 3, {1}).whole) == "10,50 100x22");
}

TEST_CASE("The thumb of a slider comes under the pointer") {
    using namespace SliderRowLayout;
    CHECK(thumb(249, 0) == 0);
    CHECK(thumb(249, 0.5f) == 121);
    CHECK(thumb(249, 1) + ThumbWidth == 249);
    for (int pointer = 40; pointer <= 320; ++pointer) {
        const float share = shareAt(52, 249, pointer);
        CHECK(share >= 0);
        CHECK(share <= 1);
        const int middle = 52 + thumb(249, share) + ThumbWidth / 2;
        if (pointer >= 52 + ThumbWidth / 2 && pointer <= 301 - ThumbWidth / 2 - 1) CHECK(middle == pointer);
    }
    for (int steps = 2; steps <= 5; ++steps)
        for (int step = 0; step < steps; ++step) {
            CHECK(nearestStep(shareOf(step, steps), steps) == step);
            const int x = mark(249, step, steps);
            CHECK(x >= 0);
            CHECK(x + MarkWidth <= 249);
            CHECK_FALSE(showsMark(x, thumb(249, shareOf(step, steps))));
        }
}

TEST_CASE("A question has the size of the mock-ups") {
    using namespace QuestionWindowLayout;
    const auto remove = calculate(320, 180, Width, {1, false, false});
    CHECK(remove.window.h == 75);
    CHECK(remove.titleY - remove.window.y == 11);
    CHECK(remove.linesY - remove.window.y == 28);
    CHECK(remove.window.bottom() - remove.buttons.bottom() == 8);
    CHECK(calculate(320, 180, Width, {2, false, false}).window.h == 86);

    const auto password = calculate(320, 180, WidthWithField, {1, true, false});
    CHECK(name(password.window) == "38,38 244x104");
    CHECK(name(password.field) == "46,80 228x22");
    CHECK(name(password.buttons) == "46,110 228x24");

    // The keyboard of a phone leaves the upper half
    const auto phone = calculate(320, 90, WidthWithField, {1, true, false});
    CHECK(name(phone.window) == "38,2 244x85");
    CHECK(phone.hasTitle);
    CHECK(phone.hasLines);
    CHECK(phone.buttons.h == 22);
}

TEST_CASE("A question stays above the keyboard and shows a mistake") {
    using namespace QuestionWindowLayout;
    forEachSize([](int width, int height) {
        for (int lines = 1; lines <= 3; ++lines) {
            const int wide = widest(width, WidthWithField);
            const IntRectangle visible(0, 0, width, height / 2);
            const auto question = calculate(width, visible.h, wide, {lines, true, false});
            checkParts(visible, {question.window});
            checkParts(question.window, {question.field, question.buttons});
            CHECK(question.hasTitle);
            CHECK(calculate(width, visible.h, wide, {1, true, true}).hasLines);
        }
    });
}

TEST_CASE("The card of a player has the height of the mock-ups") {
    using namespace PlayerCardLayout;
    // The title of the group is 22 points more
    CHECK(calculate(44, 52, 265, 3, 2, Bottom::Nothing).height == 98 - 22);
    const auto card = calculate(44, 52, 265, 3, 2, Bottom::OperatorAndButton);
    CHECK(card.height == 124 - 22);
    CHECK(name(card.mode(0)) == "52,72 88x16");
    CHECK(name(card.actionRow(0)) == "148,72 153x22");
    CHECK(name(card.actionRow(1)) == "148,98 153x22");
    CHECK(name(card.operatorSwitch) == "52,124 88x22");
    CHECK(name(card.operatorButton) == "148,124 153x22");
    CHECK(calculate(44, 52, 265, 3, 2, Bottom::Operator).height == card.height);
    CHECK(calculate(44, 52, 265, 3, 2, Bottom::Note).height == 116 - 22);
}

TEST_CASE("The parts of the card of a player do not touch each other") {
    using namespace PlayerCardLayout;
    for (int width = 180; width <= 340; ++width)
        for (int actions = 0; actions <= 2; ++actions)
            for (const Bottom bottom : {Bottom::Nothing, Bottom::Operator, Bottom::OperatorAndButton, Bottom::Note}) {
                const auto card = calculate(10, 20, width, 3, actions, bottom);
                std::vector<IntRectangle> parts = {card.mode(0), card.mode(1), card.mode(2)};
                for (int i = 0; i < actions; ++i)
                    parts.push_back(card.actionRow(i));
                if (bottom == Bottom::Operator || bottom == Bottom::OperatorAndButton)
                    parts.push_back(card.operatorSwitch);
                if (bottom == Bottom::OperatorAndButton) parts.push_back(card.operatorButton);
                if (bottom == Bottom::Note) parts.push_back(card.note);
                checkParts(IntRectangle(10, 20, width, card.height).inset(Padding), parts);
            }
}

TEST_CASE("The main menu has the places of the mock-up and fits into every window") {
    const auto menu = StartMenuLayout::calculate(320, 180);
    CHECK(name(menu.logo) == "73,15 174x43");
    CHECK(name(menu.large) == "73,77 174x34");
    CHECK(name(menu.picture) == "77,81 26x26");
    CHECK(name(menu.play) == "73,114 86x26");
    CHECK(name(menu.settings) == "161,114 86x26");
    CHECK(name(menu.language) == "290,150 26x26");
    CHECK(menu.textX == 110);
    CHECK(menu.splashX == 262);
    CHECK(menu.splashY == 50);

    forEachSize([](int width, int height) {
        const auto layout = StartMenuLayout::calculate(width, height);
        // The longest phrase at the largest size, turned by SplashAngle
        const float half = layout.splashWidth * (StartMenuLayout::SplashScale + 0.06f) / 2;
        CHECK(layout.splashX + half * 0.96f <= width);
        CHECK(layout.splashY - half * 0.28f >= 0);
        checkParts(
            IntRectangle(0, 0, width, height), {layout.logo, layout.large, layout.play, layout.settings,
                                                layout.language, IntRectangle(4, layout.versionY, 60, 18)}
        );
    });
}

TEST_CASE("The ground of an option under the mouse does not touch its text") {
    using namespace PageLayout;
    const IntRectangle row(10, 20, 300, 22);
    CHECK(name(hoverGround(row, 0, 0)) == "7,20 306x22");
    CHECK(name(hoverGround(row, OptionInset, OptionInset)) == "12,20 296x22");
    CHECK(name(hoverGround(row, NestedInset, OptionInset)) == "12,20 296x22");
    // Next to the marks of a player's card
    CHECK(name(hoverGround(row, HoverSpace, HoverSpace)) == name(row));
}

TEST_CASE("The players of the pause are level with the buttons") {
    using namespace PauseScreenLayout;
    const auto pause = calculate(320, 180, 3, 1, 3, 0);
    CHECK(name(pause.column) == "16,56 128x86");
    CHECK(name(pause.settings(1)) == "16,86 100x26");
    CHECK(name(pause.thirdPerson) == "118,86 26x26");
    CHECK(name(pause.players) == "176,56 128x86");
    CHECK(pause.titleY == 42);

    // The columns stay together in the middle of a large window
    for (const int width : {384, 480, 640, 960}) {
        CAPTURE(width);
        const auto large = calculate(width, 331, 3, 1, 3, 0);
        CHECK(large.players.w == large.column.w);
        CHECK(large.players.x - large.column.right() == 32);
        CHECK(std::abs(large.column.x - (width - large.players.right())) <= 1);
    }

    // Two players beside each other in a small interface, if they fit
    CHECK(calculate(640, 331, 3, 1, 3, 0).playerColumns == 1);
    const auto pairs = calculate(640, 331, 3, 1, 13, 0, true);
    CHECK(pairs.playerColumns == 2);
    CHECK(name(pairs.column) == "96,129 160x90");
    CHECK(name(pairs.players) == "288,129 256x118");
    for (const int width : {240, 320, 427, 480, 640}) {
        CAPTURE(width);
        const auto two = calculate(width, 240, 3, 1, 5, 0, true);
        CHECK(two.players.w / two.playerColumns >= NarrowestPlayer);
        CHECK(two.column.x >= 8);
        CHECK(two.players.right() <= width - 8);
    }

    const auto narrow = calculate(256, 192, 3, 1, 3, 0);
    CHECK(name(narrow.column) == "8,62 116x86");
    CHECK(name(narrow.players) == "132,62 116x86");
    // Five players fit, the sixth one makes the list higher
    CHECK(calculate(320, 180, 3, 1, 5, 0).players.h == 86);
    CHECK(calculate(320, 180, 3, 1, 6, 0).players.h == 102);

    forEachSize([](int width, int height) {
        for (int rows = 3; rows <= 4; ++rows)
            for (int players : {1, 5, 20})
                for (int notes : {0, 30}) {
                    const auto layout = calculate(width, height, rows, 1, players, notes);
                    std::vector<IntRectangle> parts = {layout.column, layout.players};
                    if (notes > 0) parts.push_back(layout.notes);
                    checkParts(IntRectangle(0, 0, width, height), parts);
                    CHECK(layout.players.h >= PlayerHeight + 2 * ListPadding);
                }
    });
}

TEST_CASE("The armor has slots of 28 points next to a list of four cells") {
    const auto page = InventoryScreenLayout::calculate(320, 180, false).page;
    const auto armor = ArmorPageLayout::calculate(page);
    CHECK(armor.list.w == 120);
    CHECK(armor.firstSlot.w == 28);
    CHECK(armor.slot(1).y - armor.slot(0).bottom() == 5);
    CHECK(armor.player.w == 116);
    CHECK(armor.player.right() == page.right());

    forEachSize([](int width, int height) {
        for (bool isRight : {false, true}) {
            const auto area = InventoryScreenLayout::calculate(width, height, isRight).page;
            const auto layout = ArmorPageLayout::calculate(area);
            checkParts(
                area, {layout.list, layout.slot(0), layout.slot(1), layout.slot(2), layout.slot(3), layout.player}
            );
            // Two cells of a list and a figure that can be seen
            CHECK(layout.list.w >= GridLayout::fitWidth(2 * GridLayout::CellSize + 16));
            CHECK(layout.player.w >= 68);
        }
    });
}

TEST_CASE("The chest and the furnace fit under the new header") {
    CHECK(name(ChestScreenLayout::placeFrame(0, 160, 180, PageLayout::HeaderHeight)) == "7,31 146x145");
    forEachSize([](int width, int height) {
        const auto furnace = FurnaceScreenLayout::calculate(width, height, PageLayout::HeaderHeight, 40);
        const IntRectangle area(0, PageLayout::HeaderHeight, width, height - PageLayout::HeaderHeight);
        checkParts(area, {furnace.items, furnace.ingredient, furnace.fuel, furnace.result});
        CHECK(furnace.inputLabelY >= area.y);
        CHECK(furnace.fuelLabelY + 8 <= height);
    });
}

TEST_CASE("The open chat has the places of the mock-ups") {
    const auto chat = ChatLayout::calculate(320, 180, 0, 80);
    CHECK(name(chat.eye) == "294,4 22x22");
    CHECK(name(chat.hiddenNote) == "226,29 90x12");
    CHECK(name(chat.close) == "4,154 22x22");
    CHECK(name(chat.field) == "29,154 262x22");
    CHECK(name(chat.send) == "294,154 22x22");
    CHECK(name(chat.newButton(41)) == "226,135 65x16");
    CHECK(chat.messages.bottom() == 151);
    CHECK(name(chat.barTrack) == "316,29 2x120");
    CHECK(ChatLayout::textWidth(320) == 272);

    // The field of a long message grows upwards
    const auto tall = ChatLayout::calculate(320, 180, 0, 0, 22 + 2 * 10);
    CHECK(name(tall.field) == "29,134 262x42");
    CHECK(tall.send.y == 154);
    CHECK(tall.messages.bottom() == 131);
    for (int bottom = GuiScale::MinHeight / 2; bottom <= 540; ++bottom)
        CHECK(ChatLayout::calculate(320, bottom, 0, 0, 12 + 10 * ChatLayout::maxFieldLines(bottom)).messages.h > 0);

    const auto host = ChatLayout::calculate(320, 90, 45, 0);
    CHECK(name(host.server) == "29,64 57x22");
    CHECK(host.field.x == 89);
}

TEST_CASE("The row that is typed into fits above the keyboard of a phone") {
    // A caption, a field and the space under them
    constexpr int RowHeight = 11 + 22 + 7;
    for (int height = GuiScale::MinHeight; height <= 540; ++height) {
        const int top = PageLayout::HeaderHeight, space = height / 2 - top;
        for (int rowY = -200; rowY <= 400; rowY += 7) {
            const int shown = rowY + ScrollListLayout::reveal(top, space, rowY, RowHeight);
            CHECK(shown >= top);
            CHECK(shown + RowHeight <= height / 2);
        }
    }
}

TEST_CASE("The newest lines of the chat fit into the height") {
    using namespace ChatLayout;
    // A line of the game, two messages of one player, one of another
    const std::vector<bool> starts = {true, true, false, true};
    CHECK(fitNewest(starts, 1000, InGame).first == 0);
    CHECK(fitNewest(starts, 1000, InGame).height == 4 * 11 + 2 * 3);
    CHECK(fitNewest(starts, 11, InGame).first == 3);
    CHECK(fitNewest(starts, 24, InGame).first == 3);
    CHECK(fitNewest(starts, 25, InGame).first == 2);
    CHECK(fitNewest(starts, 5, InGame).height == 0);
    CHECK(fitNewest(std::vector<bool>(), 100, Open).height == 0);
}
