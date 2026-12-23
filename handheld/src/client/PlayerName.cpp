#include "PlayerName.h"
#include "../util/Random.h"

namespace {

constexpr std::string_view Adjectives[] = {
    "Agile",  "Alpine", "Bold",    "Brave",   "Breezy", "Bright",  "Calm",    "Cheery", "Chipper", "Clever",
    "Cosmic", "Cozy",   "Curious", "Daring",  "Deft",   "Eager",   "Earnest", "Fair",   "Fuzzy",   "Gallant",
    "Genial", "Gentle", "Glad",    "Gleeful", "Grand",  "Happy",   "Hearty",  "Honest", "Humble",  "Jaunty",
    "Jolly",  "Jovial", "Joyful",  "Keen",    "Kind",   "Leafy",   "Lively",  "Loyal",  "Lucky",   "Lunar",
    "Mellow", "Merry",  "Misty",   "Neat",    "Nimble", "Noble",   "Patient", "Peppy",  "Proud",   "Quick",
    "Quiet",  "Serene", "Sharp",   "Sincere", "Smart",  "Snowy",   "Solar",   "Speedy", "Starry",  "Steady",
    "Sturdy", "Sunny",  "Swift",   "Tidy",    "Upbeat", "Valiant", "Warm",    "Windy",  "Wise",    "Witty",
};

constexpr std::string_view Nouns[] = {
    "Alpaca",  "Badger",  "Birch",   "Bison",   "Boulder", "Breeze", "Canyon", "Cedar",  "Comet",   "Condor",
    "Crane",   "Cricket", "Dolphin", "Eagle",   "Elk",     "Falcon", "Ferret", "Finch",  "Firefly", "Fox",
    "Gazelle", "Harbor",  "Hare",    "Hawk",    "Heron",   "Ibex",   "Ibis",   "Koala",  "Lark",    "Lemur",
    "Leopard", "Lion",    "Llama",   "Lynx",    "Magpie",  "Manta",  "Maple",  "Marlin", "Marten",  "Meadow",
    "Meerkat", "Meteor",  "Moose",   "Nebula",  "Newt",    "Ocelot", "Okapi",  "Osprey", "Otter",   "Owl",
    "Panda",   "Parrot",  "Pelican", "Penguin", "Plover",  "Puffin", "Quail",  "Quokka", "Raven",   "River",
    "Robin",   "Salmon",  "Sparrow", "Stork",   "Summit",  "Swan",   "Tapir",  "Tiger",  "Toucan",  "Trout",
    "Turtle",  "Walrus",  "Whale",   "Willow",  "Wolf",    "Wombat", "Wren",   "Yak",
};

std::string_view pick(Random& random, std::span<const std::string_view> words) {
    return words[random.nextInt((int)words.size())];
}

} // namespace

std::span<const std::string_view> PlayerName::adjectives() {
    return Adjectives;
}

std::span<const std::string_view> PlayerName::nouns() {
    return Nouns;
}

std::string PlayerName::random(Random& random) {
    std::string name(pick(random, Adjectives));
    name += pick(random, Nouns);
    // From 20 to 59: 14, 18, 69 and 88 have a second meaning
    name += std::to_string(20 + random.nextInt(40));
    return name;
}

std::string PlayerName::random() {
    Random generator;
    return random(generator);
}
