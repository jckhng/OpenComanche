#pragma once

#include "voxel_columns.hpp"
#include "comanchecd/spatial_presentation.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace comanchecd::host::voxel {
// C1 paints its river directly into the terrain. It has no native water mask.
class River {
public:
    explicit River(const SpatialFrame& frame) {
        const auto& name = frame.resources->terrain_color_map;
        if (frame.effects.reflections || (name != "c1.dta" && name != "C1.DTA")) { return; }
        constexpr int teal_contrast = 8;
        const auto& palette = frame.resources->assets.terrain.palette;
        for (unsigned i = 0; i < palette.size(); ++i) {
            const auto& c = palette[i];
            water_[i] = std::min(c[1], c[2]) >= c[0] + teal_contrast;
        }
        // Use flight ticks so paused and replayed frames keep the same surface.
        drift_ = unsigned(frame.serial % (2 * tile_side));
        noise_ = noise_tile().data();
    }

    bool contains(const Terrain& map, int x, int z) const {
        const auto index = cell(x, z);
        return map.height[index] == 0 && water_[map.color[index]];
    }

    enum Bank : unsigned { west = 1, east = 2, north = 4, south = 8 };

    unsigned banks(const Terrain& map, int x, int z) const {
        return (contains(map, x - 1, z) ? 0u : west) | (contains(map, x + 1, z) ? 0u : east) |
               (contains(map, x, z - 1) ? 0u : north) | (contains(map, x, z + 1) ? 0u : south);
    }

    struct Sample {
        unsigned texel = ~0u;
        std::uint32_t source = 0, shaded = 0;
    };

    std::uint32_t shade(std::uint32_t color, unsigned bank, int x, int z,
                        double u, double v, double footprint, Sample& sample) const {
        // Different wavelengths and velocities break up the crests. Each
        // layer repeats over a whole number of tiles at the map seam.
        constexpr double swell_length = 9, chop_length = 2.5, fine_length = 0.75;
        if (footprint >= swell_length / 2) { return color; }
        const auto local = [](double t) { return std::min(texels - 1, unsigned(std::max(0.0, t) * texels)); };
        const auto i = local(u), j = local(v);
        // Nearby pixels in this column often share a texel. Reuse its
        // color only when distance filtering and bank shading are constant.
        constexpr double unfiltered = fine_length / 6;
        const unsigned key = i + j * texels;
        if (sample.texel == key && sample.source == color && footprint <= unfiltered) {
            return sample.shaded;
        }

        const unsigned a = unsigned(x) * texels + i;
        const unsigned b = unsigned(z) * texels + j;
        const auto noise = [&](unsigned i, unsigned j) {
            constexpr unsigned mask = tile_side - 1;
            return noise_[(j & mask) * tile_side + (i & mask)];
        };
        const auto fade = [footprint](double wavelength) {
            return std::clamp(1.5 - 3 * footprint / wavelength, 0.0, 1.0);
        };
        const float swell = noise(((2 * a + b) >> 3) - (drift_ >> 1), b >> 3);
        const float chop = noise(a - (b >> 1) + 2 * drift_, (a + 2 * b) >> 2);
        const float fine = noise(3 * a - b - 3 * drift_, (a >> 1) + b + drift_);
        const double ripple = footprint <= unfiltered ?
            1.3 * swell + 1.5 * chop + 2 * fine :
            1.3 * swell * fade(swell_length) + 1.5 * chop * fade(chop_length) + 2 * fine * fade(fine_length);

        double edge = 1;
        if (bank & west) { edge = std::min(edge, u); }
        if (bank & east) { edge = std::min(edge, 1 - u); }
        if (bank & north) { edge = std::min(edge, v); }
        if (bank & south) { edge = std::min(edge, 1 - v); }
        // Step the live palette color, keeping fades and distance haze intact.
        const double shadow = 3.0 * (1 - edge) * (1 - edge) * fade(5);
        const double glint = 1.6 * std::max(0.0, ripple - 1.4);
        const auto level = unsigned(neutral + 0.5 + ripple + glint - shadow);
        const auto result = level == neutral ? color : tint(color, level);
        if (bank == 0 && footprint <= unfiltered) { sample = {key, color, result}; }
        return result;
    }
private:
    static constexpr unsigned neutral = 16;
    static std::uint32_t tint(std::uint32_t color, unsigned level) {
        std::uint32_t result = 0xff000000u;
        for (unsigned shift : {0u, 8u, 16u}) {
            const auto channel = (color >> shift) & 255;
            result |= std::min(255u, (channel * level + neutral / 2) / neutral) << shift;
        }
        return result;
    }

    static constexpr unsigned noise_side = 32, texels = 16, tile_side = noise_side * texels;
    static_assert(terrain_side % (8 * noise_side) == 0);

    // Pre-filter once. A fixed xorshift tile is independent of the simulation RNG.
    static const std::vector<float>& noise_tile() {
        static const auto tile = [] {
            std::array<float, noise_side * noise_side> values{};
            std::uint32_t seed = 0x743c1085u;
            for (auto& value : values) {
                seed ^= seed << 13;
                seed ^= seed >> 17;
                seed ^= seed << 5;
                value = float(seed >> 8) / float(1u << 23) - 1;
            }
            const auto at = [&](unsigned x, unsigned z) {
                return values[(z % noise_side) * noise_side + x % noise_side];
            };
            std::vector<float> result(tile_side * tile_side);
            for (unsigned z = 0; z < tile_side; ++z) {
                const auto j = z / texels;
                const auto v = float(z % texels) / texels;
                for (unsigned x = 0; x < tile_side; ++x) {
                    const auto i = x / texels;
                    const auto u = float(x % texels) / texels;
                    const auto row = [&](unsigned y) { return (1 - u) * at(i, y) + u * at(i + 1, y); };
                    result[z * tile_side + x] = (1 - v) * row(j) + v * row(j + 1);
                }
            }
            return result;
        }();
        return tile;
    }

    std::array<bool, 256> water_{};
    const float* noise_ = nullptr;
    unsigned drift_ = 0;
};
}
