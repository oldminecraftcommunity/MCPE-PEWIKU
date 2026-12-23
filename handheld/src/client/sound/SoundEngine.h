#ifndef NET_MINECRAFT_CLIENT_SOUND__SoundEngine_H__
#define NET_MINECRAFT_CLIENT_SOUND__SoundEngine_H__

//package net.minecraft.client.sound;

#if defined(ANDROID)
#include "../../platform/audio/SoundSystemOboe.h"
#elif defined(PLATFORM_DESKTOP)
#include "../../platform/audio/SoundSystemAL.h"
#else
#include "../../platform/audio/SoundSystem.h"
#endif
#include "SoundRepository.h"
#include "../../util/Random.h"
#include <vector>
#include <string>

class Minecraft;
class Mob;
class Options;

class SoundEngine
{
public:
#if defined(PLATFORM_DESKTOP)
    static constexpr int SOUND_DISTANCE = 40;
#else
    static constexpr int SOUND_DISTANCE = 32;
#endif
private:
#if defined(ANDROID)
    SoundSystemOboe soundSystem;
#elif defined(PLATFORM_DESKTOP)
    SoundSystemAL soundSystem;
#else
    SoundSystem soundSystem;
#endif

    Options* options;
    int idCounter = 0;
    //static bool loaded;
    Random random;
    //int noMusicDelay = random.nextInt(20 * 60 * 10);
    float _x = 0;
    float _y = 0;
    float _z = 0;
    float _yRot = 0;
    float _invMaxDistance;

public:
    SoundEngine(float maxDistance);

    ~SoundEngine();

    void init(Minecraft* mc, Options* options);
    void destroy();

    void enable(bool status);

    void updateOptions();
    void update(Mob* player, float a);

    void play(const std::string& name, float x, float y, float z, float volume, float pitch);
    void playUI(const std::string& name, float volume, float pitch);

    float _getVolumeMult(float x, float y, float z);

private:
    void loadLibrary() {}
    SoundDesc _pp(const std::string& fn);

#ifdef _WIN32
    void discoverMusicTracks();
    void refreshMusicPlayback();
    void stopMusicPlayback();
    void playNextMusicTrack();
#endif

    SoundRepository sounds;
    Minecraft* mc = nullptr;

#ifdef _WIN32
    std::vector<std::string> _musicTracks;
    std::vector<int> _musicOrder;
    int _musicOrderIndex = 0;
    bool _musicWasEnabled = false;
    bool _musicHasOpenTrack = false;
    bool _loggedOpenALFallback = false;
#endif
};

#endif /* NET_MINECRAFT_CLIENT_SOUND__SoundEngine_H__ */
