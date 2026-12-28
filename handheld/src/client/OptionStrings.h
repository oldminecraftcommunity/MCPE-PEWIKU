#ifndef NET_MINECRAFT_CLIENT__OptionStrings_H__
#define NET_MINECRAFT_CLIENT__OptionStrings_H__

class OptionStrings
{
public:
    static constexpr const char* Audio_Music = "audio_music";
    static constexpr const char* Audio_Sound = "audio_sound";

    static constexpr const char* Multiplayer_Username = "mp_username";
    static constexpr const char* Multiplayer_ServerVisible = "mp_server_visible_default";
    static constexpr const char* Multiplayer_Upnp = "mp_upnp";

    static constexpr const char* Graphics_LowQuality = "gfx_lowquality";
    static constexpr const char* Graphics_Fov = "gfx_fov";
    static constexpr const char* Graphics_GuiSize = "gfx_guisize";
    static constexpr const char* Graphics_RenderDistance = "gfx_renderdistance";
    static constexpr const char* Graphics_PixelsPerMilimeter = "gfx_pixelspermm";
    static constexpr const char* Graphics_FancyGraphics = "gfx_fancygraphics";
    static constexpr const char* Graphics_FancySkies = "gfx_fancyskies";
    static constexpr const char* Graphics_AnimateTextures = "gfx_animatetextures";
    static constexpr const char* Graphics_SunsetLight = "gfx_sunsetlight";
    static constexpr const char* Graphics_GroundBlending = "gfx_groundblending";
    static constexpr const char* Graphics_SoftMobShadows = "gfx_softmobshadows";
    static constexpr const char* Graphics_CloudShadows = "gfx_cloudshadows";
    static constexpr const char* Graphics_HeldLight = "gfx_heldlight";
    static constexpr const char* Graphics_Smoothing = "gfx_smoothing";
    static constexpr const char* Graphics_WaterRipples = "gfx_waterripples";
    static constexpr const char* Graphics_HideGUI = "gfx_hidegui";
    static constexpr const char* Graphics_Brightness = "gfx_brightness";
    static constexpr const char* Graphics_ViewBobbing = "gfx_viewbobbing";
    static constexpr const char* Graphics_OutlineSelection = "gfx_outlineselection";
    static constexpr const char* Graphics_HotbarLines = "gfx_hotbarlines";

    static constexpr const char* Controls_Sensitivity = "ctrl_sensitivity";
    static constexpr const char* Controls_InvertMouse = "ctrl_invertmouse";
    static constexpr const char* Controls_UseTouchScreen = "ctrl_usetouchscreen";
    static constexpr const char* Controls_UseTouchJoypad = "ctrl_usetouchjoypad";
    static constexpr const char* Controls_IsLefthanded = "ctrl_islefthanded";
    static constexpr const char* Controls_FeedbackVibration = "feedback_vibration";
    static constexpr const char* Controls_WalkControl = "ctrl_walk";
    static constexpr const char* Controls_TouchButtonSize = "ctrl_buttonsize";
    static constexpr const char* Controls_SwapJumpSneak = "ctrl_swapjumpsneak";

    static constexpr const char* Game_DifficultyLevel = "game_difficulty";
    static constexpr const char* Game_Language = "game_language";
    static constexpr const char* Game_PlayScreenTabs = "game_playscreentabs";
    static constexpr const char* Game_ThirdPerson = "game_thirdperson";

    static constexpr const char* Last_Game_Version_Major = "game_lastversionmajor";
    static constexpr const char* Last_Game_Version_Minor = "game_lastversionminor";
    static constexpr const char* Last_Game_Version_Patch = "game_lastversionpatch";
    static constexpr const char* Last_Game_Version_Beta = "game_lastversionbeta";
};

#endif /*NET_MINECRAFT_CLIENT__OptionsStrings_H__*/
