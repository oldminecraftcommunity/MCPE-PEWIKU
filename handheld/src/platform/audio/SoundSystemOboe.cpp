#include "SoundSystemOboe.h"
#include "../log.h"
#include "../../client/sound/Sound.h"
#include "../../util/Mth.h"

#include <oboe/Oboe.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstring>

namespace {

// A sound that plays. Its 16-bit samples live as long as the program
struct Voice {
    const char* samples = nullptr;
    int numFrames = 0;
    int channels = 0;
    float frame = 0;
    float framesPerOutput = 0;
    float left = 0;
    float right = 0;

    bool isOver() const { return frame >= numFrames; }

    float getSample(int index, int channel) const {
        int16_t sample;
        std::memcpy(&sample, samples + sizeof(sample) * (index * channels + channel), sizeof(sample));
        return sample / 32768.0f;
    }

    void addTo(float* stereo, int count) {
        for (int i = 0; i < count && !isOver(); ++i, frame += framesPerOutput) {
            const int index = static_cast<int>(frame);
            const int next = std::min(index + 1, numFrames - 1);
            stereo[2 * i] += left * std::lerp(getSample(index, 0), getSample(next, 0), frame - index);
            stereo[2 * i + 1] +=
                right * std::lerp(getSample(index, channels - 1), getSample(next, channels - 1), frame - index);
        }
    }
};

} // namespace

class SoundSystemOboe::Mixer final : public oboe::AudioStreamDataCallback
{
public:
    ~Mixer() override { stop(); }

    void start() {
        if (stream) return;
        oboe::AudioStreamBuilder builder;
        builder.setDirection(oboe::Direction::Output)
            ->setUsage(oboe::Usage::Game)
            ->setPerformanceMode(oboe::PerformanceMode::LowLatency)
            ->setChannelCount(2)
            ->setFormat(oboe::AudioFormat::Float)
            ->setFormatConversionAllowed(true)
            ->setDataCallback(this);
        oboe::Result result = builder.openStream(stream);
        if (result == oboe::Result::OK) result = stream->requestStart();
        if (result != oboe::Result::OK) {
            LOGW("No sound: {}\n", oboe::convertToText(result));
            stop();
        }
    }

    void stop() {
        if (!stream) return;
        stream->close();
        stream.reset();
        voices.fill({});
        first = last = 0;
    }

    void play(Voice voice, float framesPerSecond) {
        if (!stream) return;
        const oboe::StreamState streamState = stream->getState();
        if (streamState == oboe::StreamState::Disconnected || streamState == oboe::StreamState::Closed) {
            stop();
            start();
            if (!stream) return;
        }
        voice.framesPerOutput = framesPerSecond / stream->getSampleRate();

        const unsigned index = last.load(std::memory_order_relaxed);
        const unsigned next = (index + 1) % queue.size();
        if (next == first.load(std::memory_order_acquire)) return;
        queue[index] = voice;
        last.store(next, std::memory_order_release);
    }

private:
    // On the thread of the audio
    oboe::DataCallbackResult onAudioReady(oboe::AudioStream*, void* data, int32_t count) override {
        takeQueue();
        auto* stereo = static_cast<float*>(data);
        std::fill_n(stereo, 2 * count, 0.0f);
        for (Voice& voice : voices)
            voice.addTo(stereo, count);
        for (int i = 0; i < 2 * count; ++i)
            stereo[i] = std::clamp(stereo[i], -1.0f, 1.0f);
        return oboe::DataCallbackResult::Continue;
    }

    void takeQueue() {
        unsigned index = first.load(std::memory_order_relaxed);
        const unsigned end = last.load(std::memory_order_acquire);
        for (; index != end; index = (index + 1) % queue.size()) {
            const auto voice = std::find_if(voices.begin(), voices.end(), [](const Voice& v) { return v.isOver(); });
            if (voice != voices.end()) *voice = queue[index];
        }
        first.store(index, std::memory_order_release);
    }

    std::shared_ptr<oboe::AudioStream> stream;
    std::array<Voice, 24> voices;

    // A ring that the game fills and the audio thread empties, without a lock
    std::array<Voice, 32> queue;
    std::atomic<unsigned> first = 0;
    std::atomic<unsigned> last = 0;
};

SoundSystemOboe::SoundSystemOboe() : mixer(std::make_unique<Mixer>()) {}

SoundSystemOboe::~SoundSystemOboe() = default;

void SoundSystemOboe::enable(bool status) {
    if (status)
        mixer->start();
    else
        mixer->stop();
}

void SoundSystemOboe::setListenerAngle(float degrees) {
    listenerAngle = degrees * Mth::DEGRAD;
}

void SoundSystemOboe::playAt(const SoundDesc& sound, float x, float y, float z, float volume, float pitch) {
    const bool isPlayable = sound.isValid() && sound.byteWidth == 2 && (sound.channels == 1 || sound.channels == 2) &&
                            sound.numFrames > 0 && sound.frameRate > 0;
    if (!isPlayable || volume <= 0 || pitch <= 0) return;

    // From -1 on the left to 1 on the right
    const float distance = std::max(1.0f, std::sqrt(x * x + y * y + z * z));
    const float side = -(x * std::cos(listenerAngle) + z * std::sin(listenerAngle)) / distance;

    Voice voice;
    voice.samples = sound.frames;
    voice.numFrames = sound.numFrames;
    voice.channels = sound.channels;
    voice.left = volume * std::min(1.0f, 1 - side);
    voice.right = volume * std::min(1.0f, 1 + side);
    mixer->play(voice, pitch * sound.frameRate);
}
