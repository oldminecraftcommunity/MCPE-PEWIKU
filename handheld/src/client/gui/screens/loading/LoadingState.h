#pragma once

#include <string>

// What the loading screen shows, apart from the game
namespace Loading {

// What the screen is shown for
enum class Purpose { NewWorld, SavedWorld, Server };

// In the order they come
enum class Stage { Connecting, LoggingIn, CheckingPassword, Terrain, Saving, Preparing, ReceivingWorld, Done };

struct State {
    Stage stage = Stage::Connecting;
    int done = 0, total = 0; // no total while the progress is not known

    float fraction() const { return total > 0 ? float(done) / total : -1; }
    bool operator==(const State& other) const {
        return stage == other.stage && done == other.done && total == other.total;
    }
    bool operator!=(const State& other) const { return !(*this == other); }
};

// Without a world from the server by then, joining has failed
constexpr double ConnectTimeout = 20;
// Without a new chunk for so long the player goes in, the rest of the chunks come in the world
constexpr double ChunkStallTimeout = 10;
// The time shows once the loading takes this long
constexpr int ShowTimeAfter = 3;

// The parts of the bar. A world is built, saved and prepared. For a server, the game connects and logs in, builds
// its own world from the seed in one step, then takes the chunks of the server around the player.
inline int stepCount(Purpose purpose) {
    return purpose == Purpose::Server ? 4 : 3;
}

inline int stepOf(Stage stage, Purpose purpose) {
    if (stage == Stage::Done) return stepCount(purpose);
    if (purpose != Purpose::Server) return stage <= Stage::Terrain ? 0 : stage == Stage::Saving ? 1 : 2;
    switch (stage) {
    case Stage::Connecting: return 0;
    case Stage::LoggingIn:
    case Stage::CheckingPassword: return 1;
    case Stage::ReceivingWorld: return 3;
    default: return 2;
    }
}

// The game reports a passed stage for a moment more, and nothing after it has left: the screen does not go back
inline State advance(const State& shown, const State& read) {
    return read.stage < shown.stage ? shown : read;
}

// "0:07", "12:30", "1:02:03"
inline std::string formatTime(int seconds) {
    const int hours = seconds / 3600, minutes = seconds / 60 % 60, rest = seconds % 60;
    auto twoDigits = [](int value) { return std::string(value < 10 ? "0" : "") + std::to_string(value); };
    if (hours > 0) return std::to_string(hours) + ":" + twoDigits(minutes) + ":" + twoDigits(rest);
    return std::to_string(minutes) + ":" + twoDigits(rest);
}

} // namespace Loading
