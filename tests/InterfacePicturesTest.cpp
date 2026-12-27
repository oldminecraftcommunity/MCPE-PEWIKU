#include <doctest/doctest.h>

#include "client/gui/style/Colors.h"
#include "client/gui/style/Frames.h"
#include "client/gui/style/Icons.h"
#include "client/gui/style/Sheet.h"

#include <png.h>

#include <cstring>
#include <string>
#include <vector>

// A wrong place in a picture would show only as a part of the interface that is not there
namespace {

struct Picture {
    int width = 0, height = 0;
    std::vector<unsigned char> pixels; // RGBA

    int alphaAt(int x, int y) const { return pixels[4 * (y * width + x) + 3]; }

    bool isEmpty(const IntRectangle& part) const {
        for (int y = part.y; y < part.bottom(); ++y)
            for (int x = part.x; x < part.right(); ++x)
                if (alphaAt(x, y) > 0) return false;
        return true;
    }
};

Picture read(const std::string& name) {
    const std::string path = PEWIKU_IMAGES "/" + name;
    png_image image;
    std::memset(&image, 0, sizeof(image));
    image.version = PNG_IMAGE_VERSION;
    Picture picture;
    if (!png_image_begin_read_from_file(&image, path.c_str())) FAIL(path << ": " << image.message);
    image.format = PNG_FORMAT_RGBA;
    picture.width = (int)image.width;
    picture.height = (int)image.height;
    picture.pixels.resize(PNG_IMAGE_SIZE(image));
    if (!png_image_finish_read(&image, nullptr, picture.pixels.data(), 0, nullptr)) FAIL(path << ": " << image.message);
    return picture;
}

void checkColors(const std::string& name, const std::vector<ColorSquare>& squares) {
    const Picture picture = read("pewiku/gui/colors/" + name);
    REQUIRE(picture.width == 64);
    REQUIRE(picture.height == 64);
    for (const ColorSquare& square : squares) {
        CAPTURE(name);
        CAPTURE(square.column);
        CAPTURE(square.row);
        const int middle = ColorSquare::Size / 2;
        CHECK(picture.alphaAt(square.column * ColorSquare::Size + middle, square.row * ColorSquare::Size + middle) > 0);
    }
}

// A drawing is in the place and does not go on over its edge, unless the place is as large as the cell
void checkPlaces(const Sheet& sheet, int cell, const std::vector<IntRectangle>& places) {
    const std::string name = sheet.name;
    const Picture picture = read(name);
    CAPTURE(name);
    CHECK(picture.width == sheet.width);
    CHECK(picture.height == sheet.height);
    for (const IntRectangle& place : places) {
        CAPTURE(place.x);
        CAPTURE(place.y);
        REQUIRE(place.right() <= picture.width);
        REQUIRE(place.bottom() <= picture.height);
        CHECK_FALSE(picture.isEmpty(place));
        if (place.right() % cell > 0) CHECK(picture.isEmpty({place.right(), place.y, 1, place.h}));
        if (place.bottom() % cell > 0) CHECK(picture.isEmpty({place.x, place.bottom(), place.w, 1}));
    }
}

template <class Sprite> std::vector<IntRectangle> placesOn(const Sheet& sheet, const std::vector<Sprite>& sprites) {
    std::vector<IntRectangle> places;
    for (const Sprite& sprite : sprites) {
        CHECK(std::string(sprite.sheet.name) == sheet.name);
        places.push_back(sprite.rect);
    }
    return places;
}

} // namespace

TEST_CASE("Every colour of the interface has its square") {
    using namespace Colors;
    checkColors("common.png", {Text,       Soft,          Dim,          Off,         Missing,       Wrong,
                               OnGreen,    Hint,          Version,      Count,       ItemName,      Splash,
                               Header,     HeaderTop,     HeaderBottom, Ground,      ListBottom,    CellInside,
                               RowHover,   Line,          Section,      GroupDark,   GroupLight,    GroupSide,
                               TabTop,     TabLeft,       TabBottom,    MenuShade,   ListShade,     QuestionShade,
                               ListShadow, MainMenuShade, DeathTop,     DeathBottom, Colors::Sleep, SignTop,
                               SignBottom});
    {
        using namespace ControlColors;
        checkColors(
            "controls.png", {On,
                             OnTrack,
                             ControlColors::Off,
                             OffTrack,
                             Border,
                             ChosenBorder,
                             Thumb,
                             Track,
                             ContainerThumb,
                             ContainerTrack,
                             ChatThumb,
                             Done,
                             DoneTrack,
                             MoveTrack,
                             Drop,
                             DropSlot,
                             Badge,
                             Unread,
                             UnreadEdge,
                             Whole,
                             Broken,
                             WholeTrack,
                             BrokenTrack}
        );
    }
    std::vector<ColorSquare> chat(std::begin(ChatColors::Names), std::end(ChatColors::Names));
    chat.insert(chat.end(), {ChatColors::Server, ChatColors::Game, ChatColors::InGame, ChatColors::Open});
    checkColors("chat.png", chat);
    checkColors("touch.png", {TouchColors::Plate, TouchColors::Shade, TouchColors::Knob, TouchColors::KnobMiddle});
}

TEST_CASE("Every frame and icon of the interface has its drawing") {
    {
        using namespace NewFrames;
        checkPlaces(
            NewSheets::Controls, 16,
            placesOn<FrameSprite>(
                NewSheets::Controls, {Button, ButtonDown, Green, GreenDown, Red, RedDown, Row, RowChosen, Field, List,
                                      Cell, Slot, Panel, PanelTab, PanelTabRight, Chosen}
            )
        );
    }
    using namespace NewIcons;
    checkPlaces(
        NewSheets::WhiteIcons, 16,
        placesOn<Icon>(NewSheets::WhiteIcons, {Close,       Reset,   NewIcons::List, Tabs,    Controls, Sound,
                                               Network,     Players, Rules,          Message, Key,      Pause,
                                               Chat,        Send,    Camera,         Next,    Down,     Lock,
                                               PasswordDot, Eye,     EyeClosed,      EyeLine})
    );
    checkPlaces(
        NewSheets::ColorIcons, 20,
        placesOn<Icon>(NewSheets::ColorIcons, {World, Graphics, Structures, Tools, FoodArmor, Decorations})
    );
    std::vector<Icon> containers(std::begin(EmptyArmor), std::end(EmptyArmor));
    containers.insert(containers.end(), {Flames, FlamesOut, Arrow, ArrowEmpty});
    checkPlaces(NewSheets::Containers, 24, placesOn(NewSheets::Containers, containers));
}

TEST_CASE("The other pictures of the interface have their sizes") {
    using namespace NewIcons;
    checkPlaces(
        NewSheets::Status, 16,
        placesOn<Icon>(
            NewSheets::Status, {Heart, HeartHalf, HeartEmpty, HeartEmptyBright, HeartLost, HeartLostHalf, Armor,
                                ArmorHalf, ArmorEmpty, Air, AirBurst}
        )
    );
    checkPlaces(NewSheets::Hotbar, 32, {{0, 0, 22, 22}});
    checkPlaces(NewSheets::Logo, 256, {{0, 0, 174, 43}});
}

TEST_CASE("Every key on the screen has its pictures") {
    const Picture touch = read(NewSheets::Touch.name);
    CHECK(touch.width == NewSheets::Touch.width);
    CHECK(touch.height == NewSheets::Touch.height);
    // The six ways, the other keys, the pressed ones under both, and the sneaking that is turned on
    constexpr int KeysInRow[] = {6, 6, 5, 5, 1};
    for (int row = 0; row < 5; ++row) {
        for (int column = 0; column < KeysInRow[row]; ++column) {
            CAPTURE(row);
            CAPTURE(column);
            CHECK_FALSE(touch.isEmpty({24 * column, 24 * row, 24, 24}));
        }
    }
}
