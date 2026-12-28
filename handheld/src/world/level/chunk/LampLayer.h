#pragma once

#include <memory>

#include "../LampRay.h"

// The light of the lamps in the cells of a chunk. Only the parts of the chunk where light has been take memory
class LampLayer
{
public:
    LampRay get(int index) const {
        const auto& section = sections[index >> 4 & (Sections - 1)];
        return section ? section[getPlace(index)] : LampRay();
    }

    void set(int index, LampRay ray) {
        auto& section = sections[index >> 4 & (Sections - 1)];
        if (!section) {
            if (ray.isDark()) return;
            section = std::make_unique<LampRay[]>(SectionSize);
        }
        section[getPlace(index)] = ray;
    }

    void clear() {
        for (auto& section : sections)
            section.reset();
    }

private:
    // Cubes of 16 blocks, one above the other
    static constexpr int Sections = 8;
    static constexpr int SectionSize = 16 * 16 * 16;

    static int getPlace(int index) { return (index >> 7) << 4 | (index & 15); }

    std::unique_ptr<LampRay[]> sections[Sections];
};
