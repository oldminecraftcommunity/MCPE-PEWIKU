#pragma once

#include "SoundSystem.h"

#include <memory>

class SoundSystemOboe final : public SoundSystem
{
public:
    SoundSystemOboe();
    ~SoundSystemOboe() override;

    void enable(bool status) override;
    void setListenerAngle(float degrees) override;
    void playAt(const SoundDesc& sound, float x, float y, float z, float volume, float pitch) override;

private:
    class Mixer;

    std::unique_ptr<Mixer> mixer;
    float listenerAngle = 0;
};
