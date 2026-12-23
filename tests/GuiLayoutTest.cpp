#include <doctest/doctest.h>

#include "client/gui/GuiScale.h"
#include "client/gui/components/HeaderBarLayout.h"
#include "client/gui/components/ScrollListLayout.h"
#include "client/gui/components/form/FormLayout.h"
#include "client/gui/screens/MessageScreenLayout.h"
#include "client/gui/screens/SidebarLayout.h"
#include "client/gui/screens/inventory/ArmorPageLayout.h"
#include "client/gui/screens/inventory/ContainerLayouts.h"
#include "client/gui/screens/inventory/InventoryScreenLayout.h"
#include "client/gui/screens/options/LanguageScreenLayout.h"
#include "client/gui/screens/pause/PauseScreenLayout.h"

#include <string>
#include <vector>

namespace {

const int HeaderHeight = 26;

bool holds(const IntRectangle& outer, const IntRectangle& inner) {
    return inner.w > 0 && inner.h > 0 && inner.x >= outer.x && inner.y >= outer.y && inner.right() <= outer.right() &&
           inner.bottom() <= outer.bottom();
}

bool overlap(const IntRectangle& a, const IntRectangle& b) {
    return a.x < b.right() && b.x < a.right() && a.y < b.bottom() && b.y < a.bottom();
}

std::string name(const IntRectangle& r) {
    return std::to_string(r.x) + "," + std::to_string(r.y) + " " + std::to_string(r.w) + "x" + std::to_string(r.h);
}

// Each part lies inside the area and none covers another one
void checkParts(const IntRectangle& area, const std::vector<IntRectangle>& parts) {
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (!holds(area, parts[i])) FAIL("part " << i << " " << name(parts[i]) << " is outside " << name(area));
        for (std::size_t j = 0; j < i; ++j)
            if (overlap(parts[i], parts[j])) FAIL("parts " << j << " and " << i << " overlap in " << name(area));
    }
}

// All sizes of the interface that GuiScale can choose
template <class Check> void forEachSize(const Check& check) {
    for (int width = GuiScale::MinWidth; width <= 960; width += 7)
        for (int height = GuiScale::MinHeight; height <= 540; height += 5)
            check(width, height);
}

IntRectangle screen(int width, int height) {
    return IntRectangle(0, 0, width, height);
}

} // namespace

TEST_CASE("The hotbar ends at the last window pixel") {
    for (int s = 1; s <= 10; ++s) {
        const GuiScale scale(s);
        for (int h = 200 * s; h < 201 * s; ++h) {
            const auto bar = HotbarLayout::place(320 * s, h, scale, 9);
            CHECK(bar.y == h - 22 * s);
            CHECK(bar.bottom() == h);
            CHECK(HotbarLayout::slotAt(bar, scale, bar.x + s, bar.y - 1) == -1);
            CHECK(HotbarLayout::slotAt(bar, scale, bar.x + s, bar.y) == 0);
            CHECK(HotbarLayout::slotAt(bar, scale, bar.x + s, h - 1) == 0);
            CHECK(HotbarLayout::slotAt(bar, scale, bar.x + s, h) == -1);
        }
    }
}

TEST_CASE("The whole hotbar is centered, including both edges") {
    for (int s = 1; s <= 10; ++s) {
        const GuiScale scale(s);
        for (int slots = 6; slots <= 9; ++slots) {
            for (int w = 320 * s; w <= 322 * s; ++w) {
                const auto bar = HotbarLayout::place(w, 200 * s, scale, slots);
                CHECK(bar.w == (20 * slots + 2) * s);
                CHECK(w - bar.right() - bar.x == w % 2);
                CHECK(HotbarLayout::slotAt(bar, scale, bar.x + s - 1, bar.y) == -1);
                CHECK(HotbarLayout::slotAt(bar, scale, bar.right() - s, bar.y) == -1);
                for (int i = 0; i < slots; ++i) {
                    const int x = bar.x + (1 + 20 * i) * s;
                    CHECK(HotbarLayout::slotAt(bar, scale, x, bar.y) == i);
                    CHECK(HotbarLayout::slotAt(bar, scale, x + 20 * s - 1, bar.y) == i);
                }
            }
        }
    }
}

TEST_CASE("The parts of the inventory fit every window") {
    forEachSize([](int width, int height) {
        for (bool isOnTheRight : {false, true}) {
            const auto layout = InventoryScreenLayout::calculate(width, height, isOnTheRight);
            // Creative has four tabs. They touch the panel, so only the column of them is checked.
            checkParts(
                screen(width, height - 22), {layout.close, layout.tab(3), layout.tab(2), layout.tab(1), layout.tab(0)}
            );
            checkParts(screen(width, height - 22), {layout.panel});
            checkParts(layout.panel, {layout.page});
            CHECK(layout.tab(0).w == 24);
            CHECK(layout.close.h == 23);
        }
    });
}

TEST_CASE("The armor page keeps the player in the frame") {
    forEachSize([](int width, int height) {
        const IntRectangle page = InventoryScreenLayout::calculate(width, height, false).page;
        const auto layout = ArmorPageLayout::calculate(page, 6);
        checkParts(page, {layout.list, layout.slot(0), layout.slot(1), layout.slot(2), layout.slot(3), layout.player});
        const int modelHeight = (int)(2.05f * layout.modelScale), modelWidth = (int)(1.3f * layout.modelScale);
        const int middle = layout.player.x + layout.player.w / 2;
        checkParts(
            layout.player,
            {IntRectangle(middle - modelWidth / 2, layout.modelFeetY - modelHeight, modelWidth, modelHeight)}
        );
    });
}

TEST_CASE("Cell hits follow the drawn row down to one window pixel") {
    const IntRectangle area(10, 20, 52, 78);
    for (int s = 1; s <= 10; ++s) {
        const GuiScale scale(s);
        for (int pixels = -s * 2; pixels <= s * 2; ++pixels) {
            const float offset = scale.toGui((float)pixels);
            const auto hit = [&](int x, int y) {
                return GridLayout::indexAt(area, 2, 5, offset, scale, scale.toGui((float)x), scale.toGui((float)y));
            };
            const int second = (area.y + 26) * s - pixels;
            CHECK(hit(10 * s, second - 1) == 0);
            CHECK(hit(10 * s, second) == 2);
            CHECK(hit(36 * s - 1, second) == 2);
            CHECK(hit(36 * s, second) == 3);
            CHECK(hit(36 * s, second + 26 * s) == -1);
            if (pixels < 0) {
                CHECK(hit(10 * s, area.y * s - pixels - 1) == -1);
                CHECK(hit(10 * s, area.y * s - pixels) == 0);
            }
        }
        CHECK(GridLayout::indexAt(area, 2, 5, 0.51f, scale, 10.f, scale.align(46.f - 0.51f)) == 2);
    }
}

TEST_CASE("Cells fill their frame with equal margins") {
    const IntRectangle frame(10, 20, GridLayout::fitWidth(300), 200);
    const IntRectangle cells = GridLayout::placeCells(frame);
    CHECK(frame.w <= 300);
    CHECK(cells.w % GridLayout::CellSize == 0);
    CHECK(cells.x - frame.x == frame.right() - cells.right());
    CHECK(cells.y - frame.y == cells.x - frame.x);
}

TEST_CASE("The sides of a chest fit every window") {
    forEachSize([](int width, int height) {
        const int half = width / 2;
        const IntRectangle body(0, HeaderHeight, width, height - HeaderHeight);
        checkParts(
            body, {ChestScreenLayout::placeFrame(0, half, height, HeaderHeight),
                   ChestScreenLayout::placeFrame(half, width - half, height, HeaderHeight)}
        );
    });
}

TEST_CASE("The furnace fits every window") {
    forEachSize([](int width, int height) {
        // The widths of the labels in all languages
        for (int labelWidth : {20, 42, 66}) {
            const auto layout = FurnaceScreenLayout::calculate(width, height, HeaderHeight, labelWidth);
            const IntRectangle body(0, HeaderHeight, width, height - HeaderHeight);
            const auto placeLabel = [=](const IntRectangle& slot, int y) {
                return IntRectangle(slot.x + slot.w / 2 - labelWidth / 2, y, labelWidth, 8);
            };
            checkParts(
                body, {layout.items, layout.ingredient, layout.fuel, layout.result, layout.description,
                       placeLabel(layout.ingredient, layout.inputLabelY), placeLabel(layout.fuel, layout.fuelLabelY)}
            );
            // The text under the result has the same middle
            CHECK(layout.description.x + layout.description.w / 2 == layout.result.x + layout.result.w / 2);
        }
    });
}

TEST_CASE("The pause menu fits every window") {
    forEachSize([](int width, int height) {
        for (int rows : {3, 4}) {
            const auto layout = PauseScreenLayout::calculate(width, height, rows, 1);
            std::vector<IntRectangle> parts = {
                IntRectangle(layout.column.x, layout.titleY, layout.column.w, 12), layout.options(1),
                layout.thirdPerson, layout.players
            };
            for (int row = 0; row < rows; ++row)
                if (row != 1) parts.push_back(layout.button(row));
            checkParts(screen(width, height), parts);
        }
    });
}

TEST_CASE("The categories at the side fit every window") {
    forEachSize([](int width, int height) {
        const auto layout = SidebarLayout::calculate(width, height, HeaderHeight, 3);
        const IntRectangle body(0, HeaderHeight, width, height - HeaderHeight);
        checkParts(body, {layout.button(0), layout.button(1), layout.button(2), layout.list});
    });
    // 1280x720 at scale 4, as in 0.11
    const auto layout = SidebarLayout::calculate(320, 180, HeaderHeight, 3);
    CHECK(name(layout.button(0)) == "5,60 28x28");
    CHECK(name(layout.list) == "48,29 272x151");
}

TEST_CASE("Forms are centred columns that are not too wide") {
    forEachSize([](int width, int height) {
        for (int left : {0, SidebarLayout::Width}) {
            const auto list = FormLayout::placeList(left, width - left, HeaderHeight, height, 300, 10);
            checkParts(IntRectangle(left, HeaderHeight, width - left, height - HeaderHeight), {list});
            const int column = list.w - ScrollListLayout::BarSpace;
            CHECK(column <= 300);
            CHECK(column >= 180);
            CHECK(list.x - left == (width - left - column) / 2);
        }
    });
}

TEST_CASE("The list of languages is as wide as its longest name") {
    const auto list = LanguageScreenLayout::placeList(320, 180, HeaderHeight, 144);
    CHECK(name(list) == "83,26 160x154");
}

TEST_CASE("A title avoids the buttons of its bar") {
    using HeaderBarLayout::placeTitle;
    // Between the buttons there is enough space in the middle
    auto title = placeTitle(44, 270, 0, 320, 60);
    CHECK(title.x == 130);
    CHECK(title.width == 60);
    // The right button is in the way
    title = placeTitle(44, 180, 0, 320, 80);
    CHECK(title.x == 72);
    CHECK(title.width == 80);
    // Too long for the free space
    title = placeTitle(44, 180, 0, 320, 200);
    CHECK(title.x == 44);
    CHECK(title.width == 136);
    CHECK(placeTitle(100, 90, 0, 120, 50).width == 0);
}

TEST_CASE("A list shows the chosen row and where it is") {
    using ScrollListLayout::reveal;
    CHECK(reveal(26, 154, 52, 26) == 0);
    CHECK(reveal(26, 154, 30, 26) == 1);
    CHECK(reveal(26, 154, 149, 26) == 0);
    CHECK(reveal(26, 154, 150, 26) == -1);
    CHECK(reveal(26, 154, 260, 26) == -111);

    using ScrollListLayout::placeBar;
    const auto top = placeBar(104, 208, 0);
    CHECK(top.y == 2);
    CHECK(top.height == 50);
    const auto end = placeBar(104, 208, 104);
    CHECK(end.y + end.height == 102);
    // Pulled over an end
    CHECK(placeBar(104, 208, -20).y == top.y);
    CHECK(placeBar(104, 208, -20).height == 30);
    const auto pulled = placeBar(104, 208, 124);
    CHECK(pulled.height == 30);
    CHECK(pulled.y + pulled.height == 102);
    CHECK(placeBar(104, 208, 500).height == 2);
    CHECK(placeBar(104, 100000, 0).height == 12);
}

TEST_CASE("List controls move and receive clicks on the same pixel") {
    for (int s = 1; s <= 10; ++s) {
        const GuiScale scale(s);
        for (int i = -10 * s; i <= 10 * s; ++i) {
            const auto rows = ScrollListLayout::rows(scale.toGui((float)i), scale);
            const int top = 50 - rows.whole;
            CHECK((top + rows.shift) * s == doctest::Approx(float(50 * s - i)));
            CHECK(rows.localY(scale.toGui(float(50 * s - i)), scale) == top);
            CHECK(rows.localY(scale.toGui(float(50 * s - i - 1)), scale) == top - 1);
        }
    }
}

TEST_CASE("A message, what is under it and its answers fit every window") {
    forEachSize([](int width, int height) {
        for (int answers = 0; answers <= 3; ++answers) {
            for (int body : {0, 36}) {
                const int text = 50;
                const auto layout = MessageScreenLayout::calculate(width, height, text, body, answers, 26);
                std::vector<IntRectangle> parts = {layout.text};
                if (body > 0) parts.push_back(layout.body);
                for (int i = 0; i < answers; ++i)
                    parts.push_back(layout.answer(i));
                checkParts(screen(width, height), parts);
                CHECK(layout.text.w == MessageScreenLayout::column(width));
                CHECK(layout.text.x - (width - layout.text.right()) <= 1);
                if (answers > 0) {
                    CHECK(layout.answer(0).x - (width - layout.answer(answers - 1).right()) <= 1);
                    CHECK(layout.answer(0).y >= layout.body.bottom() + MessageScreenLayout::AnswerGap);
                }
            }
        }
    });
    // A question at 1280x720, scale 4
    const auto layout = MessageScreenLayout::calculate(320, 180, 26, 0, 2, 26);
    CHECK(name(layout.text) == "30,56 260x26");
    CHECK(name(layout.answer(0)) == "30,98 126x26");
    CHECK(name(layout.answer(1)) == "164,98 126x26");
}
