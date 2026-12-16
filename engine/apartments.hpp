#pragma once
#include "world.hpp"

// Index full footprints, including buildings too small for balconies.
struct Footprints {
    std::map<std::pair<int, int>, vector<const Lot *>> cells;
    void insert(const Lot &lot);
    bool clear(vec2 a, vec2 b, float depth) const;
};

void apartment(World &world, const Footprints &neighbours, const Lot &lot, vec2 center, float signedArea,
               Color wall, Color roof, unsigned seed);
