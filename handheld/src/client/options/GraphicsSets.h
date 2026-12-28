#pragma once

#include <optional>

// The graphics options that cost the most time, chosen together
enum class GraphicsSet { Fast, Usual, Fancy };

struct GraphicsValues {
    // As in Options: 0 is 256 blocks, each next one is half as far
    int viewDistance;
    bool fancyGraphics, fancySkies, animateTextures;
    bool groundBlending, softMobShadows, cloudShadows, smoothing;

    bool operator==(const GraphicsValues&) const = default;
};

namespace GraphicsSets {

constexpr GraphicsValues get(GraphicsSet set) {
    switch (set) {
    case GraphicsSet::Fast: return {2, false, false, false, false, false, false, false};
    case GraphicsSet::Usual: return {1, true, true, true, true, true, false, false};
    case GraphicsSet::Fancy: return {0, true, true, true, true, true, false, false};
    }
    return {};
}

/// Empty for any other values
constexpr std::optional<GraphicsSet> find(const GraphicsValues& values) {
    for (const GraphicsSet set : {GraphicsSet::Fast, GraphicsSet::Usual, GraphicsSet::Fancy})
        if (get(set) == values) return set;
    return std::nullopt;
}

} // namespace GraphicsSets
