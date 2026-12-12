#pragma once

#include "comanchecd/scene.hpp"

#include <cmath>
#include <limits>

namespace comanchecd::host::voxel {
constexpr unsigned cell(int x, int z) {
    constexpr unsigned mask = terrain_side - 1;
    static_assert((terrain_side & mask) == 0);
    return (unsigned(z) & mask) * terrain_side + (unsigned(x) & mask);
}

// A grid crossing is measured in camera depth. Keep the cell coordinate
// unwrapped for intersection math and wrap only when reading the map.
struct Axis {
    int coordinate;
    int step;
    double next;
    double stride;

    Axis(double origin, double direction, double depth)
        : coordinate(int(std::floor(origin + direction * depth))), step(direction < 0 ? -1 : 1) {
        if (direction == 0) {
            next = stride = std::numeric_limits<double>::infinity();
        } else {
            const double inverse = 1.0 / direction;
            next = (coordinate + (step > 0) - origin) * inverse;
            stride = std::abs(inverse);
        }
    }

    void advance() {
        coordinate += step;
        next += stride;
    }
};
}
