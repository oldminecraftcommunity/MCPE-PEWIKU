#ifndef NET_MINECRAFT_CLIENT__Options_H__
#define NET_MINECRAFT_CLIENT__Options_H__

// package net.minecraft.client;

//#include "locale/Language.h"

#include <optional>
#include <string>
#include <cstdio>
#include "KeyMapping.h"
#include "../platform/input/Keyboard.h"
#include "../world/Difficulty.h"
#include "../util/StringUtils.h"
#include "OptionsFile.h"
#include "options/GraphicsSets.h"
#include "renderer/LightColors.h"

class Minecraft;
using StringVector = std::vector<std::string>;

class Options
{
public:
    class Option
    {
        const bool _isProgress;
        const bool _isBoolean;
        const std::string _captionId;
        const int _ordinal;

    public:
        static const Option MUSIC;
        static const Option SOUND;
        static const Option INVERT_MOUSE;
        static const Option SENSITIVITY;
        static const Option RENDER_DISTANCE;
        static const Option VIEW_BOBBING;
        static const Option ANAGLYPH;
        static const Option DIFFICULTY;
        static const Option GRAPHICS;
        static const Option AMBIENT_OCCLUSION;
        static const Option GUI_SIZE;

        static const Option THIRD_PERSON;
        static const Option HIDE_GUI;
        static const Option SERVER_VISIBLE;
        static const Option UPNP;
        static const Option LEFT_HANDED;
        static const Option USE_TOUCHSCREEN;
        static const Option USE_TOUCH_JOYPAD;
        static const Option DESTROY_VIBRATION;

        static const Option FANCY_SKIES;
        static const Option ANIMATE_TEXTURES;
        static const Option PIXELS_PER_MILLIMETER;
        static const Option FOV;
        static const Option NAME;
        static const Option GAMMA;
        static const Option OUTLINE_SELECTION;
        static const Option HOTBAR_LINES;
        static const Option WALK_CONTROL;
        static const Option TOUCH_BUTTON_SIZE;
        static const Option SWAP_JUMP_SNEAK;
        static const Option SUNSET_LIGHT;
        static const Option GROUND_BLENDING;
        static const Option SOFT_MOB_SHADOWS;
        static const Option CLOUD_SHADOWS;
        static const Option HELD_LIGHT;
        static const Option SMOOTHING;
        static const Option WATER_RIPPLES;

        /*
        static Option* getItem(int id) {
            for (Option item : Option.values()) {
                if (item.getId() == id) {
                    return item;
                }
            }
            return nullptr;
        }
        */

        Option(int ordinal, const std::string& captionId, bool hasProgress, bool isBoolean)
            : _isProgress(hasProgress), _isBoolean(isBoolean), _captionId(captionId), _ordinal(ordinal) {}

        bool isProgress() const { return _isProgress; }

        bool isBoolean() const { return _isBoolean; }

        bool isInt() const { return (!_isBoolean && !_isProgress); }

        int getId() { return _ordinal; }

        std::string getCaptionId() const { return _captionId; }
    };

private:
    static constexpr float PIXELS_PER_MILLIMETER_MIN_VALUE = 3.0f;
    static constexpr float PIXELS_PER_MILLIMETER_MAX_VALUE = 24.0f;
    static constexpr int FOV_MIN_VALUE = 30;
    static constexpr int FOV_MAX_VALUE = 110;
    static const char* RENDER_DISTANCE_NAMES[];
    static const char* DIFFICULTY_NAMES[];
    static const char* GUI_SIZE_NAMES[];
    static const char* WALK_CONTROL_NAMES[];

public:
    static bool debugGl;

    float music = 0;
    float sound = 0;
    // note: sensitivity is transformed in Options::update
    float sensitivity = 0;
    bool invertYMouse = false;
    int viewDistance = 0;
    bool bobView = false;
    bool outlineSelection = false; // an outline around the block in reach instead of a highlight
    bool hotbarLines = false;      // between the slots
    bool isSplitControls = false;
    bool anaglyph3d = false;
    bool fancyGraphics = false;
    bool ambientOcclusion = false;
    int fov = 0;
    bool useMouseForDigging = false;
    bool isLeftHanded = false;
    bool destroyVibration = false;
    // std::string skin;

    KeyMapping keyUp;
    KeyMapping keyLeft;
    KeyMapping keyDown;
    KeyMapping keyRight;
    KeyMapping keyJump;
    KeyMapping keyDrop;
    KeyMapping keyChat;
    KeyMapping keyFog;
    KeyMapping keySneak;
    KeyMapping keyCraft;
    KeyMapping keyDestroy;
    KeyMapping keyUse;
    KeyMapping keyInventory;

    KeyMapping keyMenuNext;
    KeyMapping keyMenuPrevious;
    KeyMapping keyMenuLeft;
    KeyMapping keyMenuRight;
    KeyMapping keyMenuOk;
    KeyMapping keyMenuCancel;

    KeyMapping* keyMappings[18];

    /*protected*/ Minecraft* minecraft;
    ///*private*/ File optionsFile;

    int difficulty = Difficulty::NORMAL;
    bool hideGui = false;
    bool thirdPersonView = false;
    int brightness = LightColors::UsualBrightness;

    bool isFlying = false;
    bool fixedCamera = false;
    float flySpeed = 0;
    float cameraSpeed = 0;
    int guiSize = 0; // -1 is smaller than what suits the window, 1 is larger
    std::string username;
    std::string language;

    bool serverVisible = false;
    // Asks the router to open the port of the hosted world to the internet
    bool upnp = false;
    bool isJoyTouchArea = false;
    bool useTouchScreen = false;
    float pixelsPerMillimeter = 0;
    int walkControl = 0;        // WalkControl
    int touchButtonSize = 0;    // -1 is smaller than usual, 1 is larger
    bool isJumpSwapped = false; // the jump and sneaking change places

    bool fancySkies = false;
    bool animateTextures = false;
    bool sunsetLight = false;    // the walls at the side of a low sun get its colour
    bool groundBlending = false; // grass, sand, dirt and gravel go over into each other
    bool softMobShadows = false;
    bool cloudShadows = false;
    bool heldLight = false; // a torch in the hand lights the picture, not the world
    bool smoothing = false;
    bool waterRipples = true;

    bool playScreenTabs = false; // worlds and servers apart; the button on the screen itself changes it

    int major = 0;
    int minor = 0;
    int patch = 0;
    int beta = 0;

    std::vector<const Option*> hiddenOptions;

    static std::vector<int> DIFFICULTY_LEVELS;
    static std::vector<int> RENDER_DISTANCE_LEVELS;
    static std::vector<int> GUI_SIZE_LEVELS;
    static std::vector<int> BRIGHTNESS_LEVELS;
    static std::vector<int> WALK_CONTROLS;
    static std::vector<int> TOUCH_BUTTON_SIZES;

    void init(Minecraft* minecraft, const std::string& workingDirectory);
    Options() : minecraft(nullptr) {}

    void initDefaultValues();
    void validateVersion();

    std::string getKeyDescription(int i);
    // Language language = Language.getInstance();
    // return language.getElement(keyMappings[i].name);
    std::string getKeyMessage(int i);
    void setKey(int i, int key);

    void set(const Option* item, float value);
    void set(const Option* item, int value);
    void set(const Option* item, const std::string& value);

    void toggle(const Option* option, int dir);

    int getIntValue(const Option* item);
    float getProgressValue(const Option* item);
    bool getBooleanValue(const Option* item);
    float getProgrssMin(const Option* item);
    float getProgrssMax(const Option* item);

    bool hideOption(const Option* option);
    bool canModify(const Option* option);
    std::vector<int> getValues(const Option* option);
    std::string getStringValue(const Option* option);
    void setAdditionalHiddenOptions(const std::vector<const Option*>& options);

    std::string getMessage(const Option* item);

    /// Empty when the player has a set of his own
    std::optional<GraphicsSet> getGraphicsSet() const {
        return GraphicsSets::find(
            {viewDistance, fancyGraphics, fancySkies, animateTextures, groundBlending, softMobShadows, cloudShadows,
             smoothing}
        );
    }
    void setGraphicsSet(GraphicsSet set);

    void update();
    void save();

    // The options.txt format: read() takes alternating keys and values, write() returns "key:value" lines
    void read(const StringVector& keysAndValues);
    StringVector write();

    void notifyOptionUpdate(const Option* option, bool value);
    void notifyOptionUpdate(const Option* option, float value);
    void notifyOptionUpdate(const Option* option, int value);

private:
    template <class Visitor> void visitSaved(Visitor& visit);

private:
    OptionsFile optionsFile;
};

#endif /*NET_MINECRAFT_CLIENT__Options_H__*/
