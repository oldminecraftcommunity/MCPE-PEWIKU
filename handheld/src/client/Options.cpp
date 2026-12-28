#include "Options.h"
#include "OptionStrings.h"
#include "PlayerName.h"
#include "Sensitivity.h"
#include "Minecraft.h"
#include "User.h"
#include "../locale/I18n.h"
#include "../platform/log.h"
#include "../util/Mth.h"
#include "../world/Difficulty.h"
#include "../world/level/Level.h"
#include <cmath>
#include <sstream>

/*static*/
bool Options::debugGl = false;

void Options::init(Minecraft* mc, const std::string& workingDirectory) {
    minecraft = mc;
    optionsFile.setSettingsFolderPath(workingDirectory);
    initDefaultValues();
}

void Options::initDefaultValues() {
    beta = 0;
    patch = 0;
    minor = 0;
    major = 0;
    hideGui = false;
    thirdPersonView = false;

    isFlying = false;    // by F in debug
    fixedCamera = false; // render
    flySpeed = 1;
    cameraSpeed = 1;
    useMouseForDigging = false;

    destroyVibration = true;
    guiSize = 0;
    playScreenTabs = false;

    isLeftHanded = false;

    isJoyTouchArea = false;
    walkControl = 0;
    touchButtonSize = 0;
    isJumpSwapped = false;

    const GraphicsValues graphics = GraphicsSets::get(GraphicsSet::Usual);
    viewDistance = graphics.viewDistance;
    fancyGraphics = graphics.fancyGraphics;
    fancySkies = graphics.fancySkies;
    animateTextures = graphics.animateTextures;
    groundBlending = graphics.groundBlending;
    softMobShadows = graphics.softMobShadows;
    cloudShadows = graphics.cloudShadows;
    smoothing = graphics.smoothing;
    sunsetLight = true;
    heldLight = true;
    waterRipples = true;

    music = 1.0f;
    sound = 1.0f;
    invertYMouse = false;
    bobView = true;
    anaglyph3d = false;
    brightness = LightColors::UsualBrightness;
    hotbarLines = true;
    ambientOcclusion = true;
    fov = 70;
    isSplitControls = 0;
    useTouchScreen = !minecraft->supportNonTouchScreen();
    outlineSelection = !useTouchScreen;

    float pmm = minecraft->platform()->getPixelsPerMillimeter();
    pixelsPerMillimeter =
        Mth::clamp(pmm, (float)PIXELS_PER_MILLIMETER_MIN_VALUE, (float)PIXELS_PER_MILLIMETER_MAX_VALUE);
    sensitivity = useTouchScreen ? Sensitivity::defaultForTouch(pmm) : Sensitivity::DefaultForMouse;

    //skin     = "Default";
    username = PlayerName::random();
    language = minecraft->platform()->getSystemLanguage();
    serverVisible = true;

    // comment = in 0.8.1
    keyUp = KeyMapping("key.forward", Keyboard::KEY_W);          // 87
    keyLeft = KeyMapping("key.left", Keyboard::KEY_A);           // 65
    keyDown = KeyMapping("key.back", Keyboard::KEY_S);           // 83
    keyRight = KeyMapping("key.right", Keyboard::KEY_D);         // 67
    keyJump = KeyMapping("key.jump", Keyboard::KEY_SPACE);       // 32
    keyInventory = KeyMapping("key.inventory", Keyboard::KEY_E); // 69
    keySneak = KeyMapping("key.sneak", Keyboard::KEY_LSHIFT);    // 10
    keyCraft = KeyMapping("key.crafting", Keyboard::KEY_P);      // 81
    keyDrop = KeyMapping("key.drop", Keyboard::KEY_Q);           // 81
    keyChat = KeyMapping("key.chat", Keyboard::KEY_T);           // 84
    keyFog = KeyMapping("key.fog", Keyboard::KEY_F);             // 70
    keyDestroy = KeyMapping("key.destroy", 88);                  // @todo @fix
    keyUse = KeyMapping("key.use", Keyboard::KEY_U);             // 85

    //const int Unused = 99999;
    keyMenuNext = KeyMapping("key.menu.next", 40);
    keyMenuPrevious = KeyMapping("key.menu.previous", 38);
    keyMenuLeft = KeyMapping("key.menu.left", 37);
    keyMenuRight = KeyMapping("key.menu.right", 39);
    keyMenuOk = KeyMapping("key.menu.ok", 13);
    keyMenuCancel = KeyMapping("key.menu.cancel", 8);

    int k = 0;
    keyMappings[k++] = &keyUp;
    keyMappings[k++] = &keyLeft;
    keyMappings[k++] = &keyDown;
    keyMappings[k++] = &keyRight;
    keyMappings[k++] = &keyJump;
    keyMappings[k++] = &keySneak;
    keyMappings[k++] = &keyDrop;
    keyMappings[k++] = &keyInventory;
    keyMappings[k++] = &keyChat;
    keyMappings[k++] = &keyFog;
    keyMappings[k++] = &keyDestroy;
    keyMappings[k++] = &keyUse;

    keyMappings[k++] = &keyMenuNext;
    keyMappings[k++] = &keyMenuPrevious;
    keyMappings[k++] = &keyMenuLeft;
    keyMappings[k++] = &keyMenuRight;
    keyMappings[k++] = &keyMenuOk;
    keyMappings[k++] = &keyMenuCancel;

    setAdditionalHiddenOptions({});
}

std::vector<int> Options::DIFFICULTY_LEVELS = {
    Difficulty::PEACEFUL, Difficulty::EASY, Difficulty::NORMAL, Difficulty::HARD, Difficulty::NIGHTMARE
};
std::vector<int> Options::RENDER_DISTANCE_LEVELS = {3, 2, 1, 0};
std::vector<int> Options::GUI_SIZE_LEVELS = {-1, 0, 1};
std::vector<int> Options::BRIGHTNESS_LEVELS = {0, 1, 2, 3, 4};
std::vector<int> Options::WALK_CONTROLS = {0, 1};
std::vector<int> Options::TOUCH_BUTTON_SIZES = {-1, 0, 1};

// (ID, Option Name /i18n key/, IsFloat, IsBoolean)
// clang-format off
const Options::Option
    Options::Option::MUSIC                (0,  "options.music",              true,  false),
    Options::Option::SOUND                (1,  "options.sound",              true,  false),
    Options::Option::INVERT_MOUSE         (2,  "options.invertYAxis",        false, true),
    Options::Option::SENSITIVITY          (3,  "options.sensitivity",        true,  false),
    Options::Option::RENDER_DISTANCE      (4,  "options.renderDistance",     false, false),
    Options::Option::VIEW_BOBBING         (5,  "options.viewBobbing",        false, true),
    Options::Option::ANAGLYPH             (6,  "options.anaglyph",           false, true),
    Options::Option::DIFFICULTY           (8,  "options.difficulty",         false, false),
    Options::Option::GRAPHICS             (9,  "options.graphics",           false, true),
    Options::Option::AMBIENT_OCCLUSION    (10, "options.ao",                 false, true),
    Options::Option::GUI_SIZE             (11, "options.guiScale",           false, false),
    Options::Option::THIRD_PERSON         (12, "options.thirdperson",        false, true),
    Options::Option::HIDE_GUI             (13, "options.hidegui",            false, true),
    Options::Option::SERVER_VISIBLE       (14, "options.servervisible",      false, true),
    Options::Option::LEFT_HANDED          (15, "options.lefthanded",         false, true),
    Options::Option::USE_TOUCHSCREEN      (16, "options.usetouchscreen",     false, true),
    Options::Option::USE_TOUCH_JOYPAD     (17, "options.usetouchpad",        false, true),
    Options::Option::DESTROY_VIBRATION    (18, "options.destroyvibration",   false, true),
    Options::Option::FANCY_SKIES          (19, "options.fancyskies",         false, true),
    Options::Option::ANIMATE_TEXTURES     (20, "options.animatetextures",    false, true),
    Options::Option::PIXELS_PER_MILLIMETER(21, "options.pixelspermilimeter", true,  false),
    Options::Option::NAME                 (22, "options.name",               false, false),
    Options::Option::FOV                  (23, "options.fov",                true,  false),
    Options::Option::GAMMA                (24, "options.gamma",              false, false),
    Options::Option::OUTLINE_SELECTION    (26, "options.outlineselection",   false, true),
    Options::Option::UPNP                 (27, "options.upnp",               false, true),
    Options::Option::HOTBAR_LINES         (28, "options.hotbarLines",        false, true),
    Options::Option::WALK_CONTROL         (29, "options.walkControl",        false, false),
    Options::Option::TOUCH_BUTTON_SIZE    (30, "options.touchButtonSize",    false, false),
    Options::Option::SWAP_JUMP_SNEAK      (31, "options.swapJumpAndSneak",   false, true),
    Options::Option::SUNSET_LIGHT         (32, "options.sunsetLight",        false, true),
    Options::Option::GROUND_BLENDING      (33, "options.groundBlending",     false, true),
    Options::Option::SOFT_MOB_SHADOWS     (34, "options.softMobShadows",     false, true),
    Options::Option::CLOUD_SHADOWS        (35, "options.cloudShadows",       false, true),
    Options::Option::HELD_LIGHT           (36, "options.heldLight",          false, true),
    Options::Option::SMOOTHING            (37, "options.smoothing",          false, true),
    Options::Option::WATER_RIPPLES        (38, "options.waterRipples",       false, true);
// clang-format on

/*private*/
const char* Options::RENDER_DISTANCE_NAMES[] = {
    "options.renderDistance.far", "options.renderDistance.normal", "options.renderDistance.short",
    "options.renderDistance.tiny"
};

/*private*/
const char* Options::DIFFICULTY_NAMES[] = {
    "options.difficulty.peaceful", "options.difficulty.easy", "options.difficulty.normal", "options.difficulty.hard",
    "options.difficulty.nightmare"
};

/*private*/
const char* Options::GUI_SIZE_NAMES[] = {"options.guiScale.small", "options.guiScale.normal", "options.guiScale.large"};

/*private*/
const char* Options::WALK_CONTROL_NAMES[] = {"options.walkControl.cross", "options.walkControl.stick"};

void Options::update() {
    read(optionsFile.getOptionStrings());
}

void Options::validateVersion() {
    if (major != 0 || minor != 8 || patch != 1 || beta != 0) {
        minecraft->onUpdatedClient(major, minor, patch, beta);
        major = 0;
        minor = 8;
        patch = 1;
        beta = 0;
        save();
    }
}

void Options::save() {
    optionsFile.save(write());
}

void Options::toggle(const Option* option, int dir) {
    if (option == &Option::INVERT_MOUSE) {
        invertYMouse = !invertYMouse;
    } else if (option == &Option::RENDER_DISTANCE) {
        viewDistance = (viewDistance + dir) & 3;
    } else if (option == &Option::VIEW_BOBBING) {
        bobView = !bobView;
    } else if (option == &Option::THIRD_PERSON) {
        thirdPersonView = !thirdPersonView;
    } else if (option == &Option::HIDE_GUI) {
        hideGui = !hideGui;
    } else if (option == &Option::SERVER_VISIBLE) {
        serverVisible = !serverVisible;
    } else if (option == &Option::UPNP) {
        upnp = !upnp;
    } else if (option == &Option::LEFT_HANDED) {
        isLeftHanded = !isLeftHanded;
    } else if (option == &Option::USE_TOUCHSCREEN) {
        useTouchScreen = !useTouchScreen;
    } else if (option == &Option::USE_TOUCH_JOYPAD) {
        isJoyTouchArea = !isJoyTouchArea;
    } else if (option == &Option::DESTROY_VIBRATION) {
        destroyVibration = !destroyVibration;
    } else if (option == &Option::GRAPHICS) {
        fancyGraphics = !fancyGraphics;
    } else if (option == &Option::FANCY_SKIES) {
        fancySkies = !fancySkies;
    } else if (option == &Option::ANIMATE_TEXTURES) {
        animateTextures = !animateTextures;
    } else if (option == &Option::SUNSET_LIGHT) {
        sunsetLight = !sunsetLight;
    } else if (option == &Option::GROUND_BLENDING) {
        groundBlending = !groundBlending;
    } else if (option == &Option::SOFT_MOB_SHADOWS) {
        softMobShadows = !softMobShadows;
    } else if (option == &Option::CLOUD_SHADOWS) {
        cloudShadows = !cloudShadows;
    } else if (option == &Option::HELD_LIGHT) {
        heldLight = !heldLight;
    } else if (option == &Option::SMOOTHING) {
        smoothing = !smoothing;
    } else if (option == &Option::WATER_RIPPLES) {
        waterRipples = !waterRipples;
    } else if (option == &Option::OUTLINE_SELECTION) {
        outlineSelection = !outlineSelection;
    } else if (option == &Option::HOTBAR_LINES) {
        hotbarLines = !hotbarLines;
    } else if (option == &Option::SWAP_JUMP_SNEAK) {
        isJumpSwapped = !isJumpSwapped;
    } else if (option == &Option::DIFFICULTY) {
        difficulty = (difficulty + dir + Difficulty::NIGHTMARE + 1) % (Difficulty::NIGHTMARE + 1);
    }

    notifyOptionUpdate(option, getBooleanValue(option));
    save();
}

void Options::set(const Option* item, float value) {
    if (!std::isfinite(value)) return;
    value = Mth::clamp(value, getProgrssMin(item), getProgrssMax(item));

    if (item == &Option::MUSIC) {
        music = value;
    } else if (item == &Option::SOUND) {
        sound = value;
    } else if (item == &Option::SENSITIVITY) {
        sensitivity = value;
    } else if (item == &Option::FOV) {
        fov = Mth::floor(value + 0.5f);
    } else if (item == &Option::PIXELS_PER_MILLIMETER) {
        pixelsPerMillimeter = value;
    }
    notifyOptionUpdate(item, value);
    save();
}

void Options::set(const Option* item, int value) {
    if (item == &Option::DIFFICULTY) {
        difficulty = value;
    } else if (item == &Option::RENDER_DISTANCE) {
        viewDistance = value;
    } else if (item == &Option::GUI_SIZE) {
        guiSize = value;
    } else if (item == &Option::WALK_CONTROL) {
        walkControl = value;
    } else if (item == &Option::TOUCH_BUTTON_SIZE) {
        touchButtonSize = value;
    } else if (item == &Option::GAMMA) {
        brightness = value;
    }
    notifyOptionUpdate(item, value);
    save();
}

void Options::setGraphicsSet(GraphicsSet set) {
    const GraphicsValues graphics = GraphicsSets::get(set);
    if (viewDistance != graphics.viewDistance) this->set(&Option::RENDER_DISTANCE, graphics.viewDistance);
    if (fancyGraphics != graphics.fancyGraphics) toggle(&Option::GRAPHICS, 1);
    if (fancySkies != graphics.fancySkies) toggle(&Option::FANCY_SKIES, 1);
    if (animateTextures != graphics.animateTextures) toggle(&Option::ANIMATE_TEXTURES, 1);
    if (groundBlending != graphics.groundBlending) toggle(&Option::GROUND_BLENDING, 1);
    if (softMobShadows != graphics.softMobShadows) toggle(&Option::SOFT_MOB_SHADOWS, 1);
    if (cloudShadows != graphics.cloudShadows) toggle(&Option::CLOUD_SHADOWS, 1);
    if (smoothing != graphics.smoothing) toggle(&Option::SMOOTHING, 1);
}

void Options::set(const Option* item, const std::string& value) {
    if (item == &Option::NAME) {
        username = value.empty() ? PlayerName::random() : value;
        if (minecraft->user) minecraft->user->name = username;
    }
    save();
}

int Options::getIntValue(const Option* item) {
    // A world has its own, this one is for the worlds that never got any
    if (item == &Option::DIFFICULTY) return minecraft->level ? minecraft->level->difficulty : difficulty;
    if (item == &Option::RENDER_DISTANCE) return viewDistance;
    if (item == &Option::GUI_SIZE) return guiSize;
    if (item == &Option::WALK_CONTROL) return walkControl;
    if (item == &Option::TOUCH_BUTTON_SIZE) return touchButtonSize;
    if (item == &Option::GAMMA) return brightness;
    return 0;
}

float Options::getProgressValue(const Option* item) {
    if (item == &Option::MUSIC) return music;
    if (item == &Option::SOUND) return sound;
    if (item == &Option::SENSITIVITY) return sensitivity;
    if (item == &Option::FOV) return float(fov);
    if (item == &Option::PIXELS_PER_MILLIMETER) return pixelsPerMillimeter;
    return 0.0f;
}

bool Options::getBooleanValue(const Option* item) {
    if (item == &Option::INVERT_MOUSE) return invertYMouse;
    if (item == &Option::VIEW_BOBBING) return bobView;
    if (item == &Option::THIRD_PERSON) return thirdPersonView;
    if (item == &Option::HIDE_GUI) return hideGui;
    if (item == &Option::SERVER_VISIBLE) return serverVisible;
    if (item == &Option::UPNP) return upnp;
    if (item == &Option::LEFT_HANDED) return isLeftHanded;
    if (item == &Option::USE_TOUCHSCREEN) return useTouchScreen;
    if (item == &Option::USE_TOUCH_JOYPAD) return isJoyTouchArea;
    if (item == &Option::DESTROY_VIBRATION) return destroyVibration;
    if (item == &Option::FANCY_SKIES) return fancySkies;
    if (item == &Option::ANIMATE_TEXTURES) return animateTextures;
    if (item == &Option::SUNSET_LIGHT) return sunsetLight;
    if (item == &Option::GROUND_BLENDING) return groundBlending;
    if (item == &Option::SOFT_MOB_SHADOWS) return softMobShadows;
    if (item == &Option::CLOUD_SHADOWS) return cloudShadows;
    if (item == &Option::HELD_LIGHT) return heldLight;
    if (item == &Option::SMOOTHING) return smoothing;
    if (item == &Option::WATER_RIPPLES) return waterRipples;
    if (item == &Option::OUTLINE_SELECTION) return outlineSelection;
    if (item == &Option::HOTBAR_LINES) return hotbarLines;
    if (item == &Option::SWAP_JUMP_SNEAK) return isJumpSwapped;
    if (item == &Option::GRAPHICS) return fancyGraphics;
    return false;
}

float Options::getProgrssMin(const Option* item) {
    if (item == &Option::FOV) return (float)FOV_MIN_VALUE;
    if (item == &Option::PIXELS_PER_MILLIMETER) return PIXELS_PER_MILLIMETER_MIN_VALUE;
    return 0.0f;
}

float Options::getProgrssMax(const Option* item) {
    if (item == &Option::FOV) return (float)FOV_MAX_VALUE;
    if (item == &Option::PIXELS_PER_MILLIMETER) return PIXELS_PER_MILLIMETER_MAX_VALUE;
    return 1.0f;
}

std::string Options::getKeyDescription(int i) {
    return "Options::getKeyDescription not implemented";
}

std::string Options::getKeyMessage(int i) {
    return "Options::getKeyMessage not implemented";
}

void Options::setKey(int i, int key) {
    keyMappings[i]->key = key;
    save();
}
std::string Options::getMessage(const Option* item) {
    const std::string caption = I18n::get(item->getCaptionId());
    if (item == &Option::FOV) return caption + ": " + std::to_string(fov);
    if (item == &Option::DIFFICULTY) return caption + ": " + I18n::get(DIFFICULTY_NAMES[getIntValue(item)]);
    if (item == &Option::GUI_SIZE) return caption + ": " + I18n::get(GUI_SIZE_NAMES[guiSize + 1]);
    if (item == &Option::WALK_CONTROL) return caption + ": " + I18n::get(WALK_CONTROL_NAMES[walkControl]);
    if (item == &Option::TOUCH_BUTTON_SIZE) return caption + ": " + I18n::get(GUI_SIZE_NAMES[touchButtonSize + 1]);
    return caption;
}

void Options::notifyOptionUpdate(const Option* option, bool value) {
    minecraft->optionUpdated(option, value);
}

void Options::notifyOptionUpdate(const Option* option, float value) {
    minecraft->optionUpdated(option, value);
}

void Options::notifyOptionUpdate(const Option* option, int value) {
    minecraft->optionUpdated(option, value);
}

void Options::setAdditionalHiddenOptions(const std::vector<const Option*>& options) {
    hiddenOptions = options;
}

bool Options::hideOption(const Option* option) {
    if (option == &Option::USE_TOUCHSCREEN && !minecraft->supportNonTouchScreen()) {
        return true;
    }
    if (option == &Option::DESTROY_VIBRATION && !minecraft->platform()->supportsVibration()) return true;
    for (auto hidden : hiddenOptions) {
        if (hidden == option) return true;
    }
    return false;
}

bool Options::canModify(const Option* option) {
    // The other players already know the name
    if (option == &Option::NAME) return !minecraft->level;
    // The host decides for its guests
    if (option == &Option::SERVER_VISIBLE || option == &Option::DIFFICULTY) return !minecraft->isOnlineClient();
    if (option == &Option::LEFT_HANDED || option == &Option::USE_TOUCH_JOYPAD ||
        option == &Option::PIXELS_PER_MILLIMETER || option == &Option::WALK_CONTROL ||
        option == &Option::TOUCH_BUTTON_SIZE || option == &Option::SWAP_JUMP_SNEAK)
        return minecraft->useTouchscreen();
    return true;
}

std::vector<int> Options::getValues(const Option* option) {
    if (option == &Option::DIFFICULTY) return DIFFICULTY_LEVELS;
    if (option == &Option::RENDER_DISTANCE) return RENDER_DISTANCE_LEVELS;
    if (option == &Option::GUI_SIZE) return GUI_SIZE_LEVELS;
    if (option == &Option::WALK_CONTROL) return WALK_CONTROLS;
    if (option == &Option::TOUCH_BUTTON_SIZE) return TOUCH_BUTTON_SIZES;
    if (option == &Option::GAMMA) return BRIGHTNESS_LEVELS;
    return {};
}

std::string Options::getStringValue(const Option* option) {
    if (option == &Option::NAME) return username;
    return "";
}
