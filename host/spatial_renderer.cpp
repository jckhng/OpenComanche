#include "spatial_renderer.hpp"
#include "spatial_draw.hpp"
#include "spatial_units.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace comanchecd::host {
namespace {
constexpr unsigned maximum_dimension = 4096;
constexpr std::size_t maximum_pixels = 4096 * 2160;
constexpr unsigned sky_columns = 512, sky_rows = 150;
constexpr double maximum_scene_distance = 512;

std::uint32_t rgba(const Palette& palette, std::uint8_t index) {
    const auto& c = palette[index];
    return 0xff000000u | ((c[0] * 255u / 63u) << 16) | ((c[1] * 255u / 63u) << 8) | (c[2] * 255u / 63u);
}

}
spatial_draw::Colors spatial_draw::colors(const SpatialFrame& frame, const Palette& palette) {
    spatial_draw::Colors result;
    result.haze = frame.resources->scenery.haze;
    const auto& models = frame.resources->assets.models;
    if (!models.empty() && frame.resources->scenery.clouds == CloudMode::panoramic) {
        const auto& bytes = models.back().bytes;
        std::size_t source = 0;
        if (bytes.size() >= 16) {
            for (unsigned i = 0; i < 4; ++i) { source |= std::size_t(bytes[12 + i]) << (8 * i); }
            if (source <= bytes.size() && bytes.size() - source == sky_columns * sky_rows) {
                result.panorama = &bytes;
                result.panorama_offset = source;
            }
        }
    }
    const auto fog = rgba(palette, 255);
    const auto blend = [&](std::uint32_t color, unsigned weight) {
        std::uint32_t output = 0xff000000u;
        for (unsigned shift : {0u, 8u, 16u}) {
            const auto source = (color >> shift) & 255, target = (fog >> shift) & 255;
            output |= ((source * (4 - weight) + target * weight + 2) / 4) << shift;
        }
        return output;
    };
    for (unsigned index = 0; index < result.base.size(); ++index) {
        result.base[index] = rgba(palette, index);
        result.quarter[index] = blend(result.base[index], 1);
        result.half[index] = blend(result.base[index], 2);
    }
    const auto& tables = frame.resources->tables;
    const auto distance = [&](unsigned fraction) {
        return tables.levels > 0 && tables.levels <= terrain_distance_capacity ?
            tables.distance[4][std::min(tables.levels - 1, tables.levels - (tables.levels >> fraction))] / spatial_units::distance_table_units_per_cell : maximum_scene_distance;
    };
    result.quarter_distance = distance(2);
    result.half_distance = distance(3);
    return result;
}

namespace {
void sky(SpatialImage& image, const CameraProjection& projection, const spatial_draw::Colors& palette) {
    if (!palette.panorama) { std::fill(image.pixels.begin(), image.pixels.end(), palette.base[255]); return; }
    const auto block = std::max(1u, std::min(image.width / unsigned(cockpit_width), image.height / unsigned(cockpit_height)));
    for (unsigned y = 0; y < image.height; y += block) {
        for (unsigned x = 0; x < image.width; x += block) {
            const auto ray = projection.ray(x + block * 0.5, y + block * 0.5);
            const auto color = palette.base[palette.sky_index(ray)];
            for (unsigned dy = y; dy < std::min(y + block, image.height); ++dy) {
                std::fill_n(image.pixels.begin() + std::size_t(dy) * image.width + x, std::min(block, image.width - x), color);
            }
        }
    }
}
}

SpatialRenderer::SpatialRenderer(TerrainMode mode, VoxelWater water) {
    if (mode == TerrainMode::voxel) { voxel_ = std::make_unique<VoxelTerrain>(water); }
}

SpatialImage& SpatialRenderer::render_desktop(const SpatialFrame& frame, const CameraView& view,
    const EntityPoses& poses, const Palette& palette, unsigned width, unsigned height, unsigned voxel_scale) {
    if (!voxel_ || voxel_scale == full_voxel_scale) {
        return render_world(frame, view, poses, palette, width, height);
    }
    validate_voxel_scale(voxel_scale);
    if (!width || !height || width > maximum_dimension || height > maximum_dimension ||
            std::size_t(width) * height > maximum_pixels) {
        throw std::invalid_argument("Invalid desktop dimensions");
    }
    const auto scaled = [voxel_scale](unsigned size) {
        return std::max(1u, (size * voxel_scale + full_voxel_scale / 2) / full_voxel_scale);
    };
    // Keep the output frustum even for odd-sized windows. Sample at pixel
    // centers so the cockpit and scene share the same optical axis.
    const auto& source = render_world(frame, view, poses, palette, scaled(width), scaled(height));
    source_columns_.resize(width);
    for (unsigned x = 0; x < width; ++x) {
        source_columns_[x] = (2 * x + 1) * source.width / (2 * width);
    }
    expanded_.width = width;
    expanded_.height = height;
    expanded_.pixels.resize(std::size_t(width) * height);
    for (unsigned y = 0; y < height; ++y) {
        const auto row = (2 * y + 1) * source.height / (2 * height);
        const auto* input = source.pixels.data() + row * source.width;
        auto* output = expanded_.pixels.data() + y * width;
        for (unsigned x = 0; x < width; ++x) {
            output[x] = input[source_columns_[x]];
        }
    }
    return expanded_;
}

SpatialImage& SpatialRenderer::render_world(const SpatialFrame& frame, const CameraView& supplied, const EntityPoses& poses,
    const Palette& palette, unsigned width, unsigned height) {
    if (!frame.resources || !width || !height || width > maximum_dimension || height > maximum_dimension ||
            std::size_t(width) * height > maximum_pixels) { throw std::invalid_argument("Invalid spatial presentation dimensions or scene"); }
    const auto& terrain = frame.resources->assets.terrain;
    if (terrain.height.size() != terrain_side * terrain_side || terrain.color.size() != terrain.height.size()) {
        throw std::invalid_argument("Spatial renderer requires complete terrain maps");
    }
    auto view = supplied;
    if (!std::isfinite(view.pose.position.x) || !std::isfinite(view.pose.position.z) ||
            !std::isfinite(view.pose.position.y) || std::abs(view.pose.position.y) > std::numeric_limits<int>::max() / 4) {
        throw std::invalid_argument("Invalid spatial camera position");
    }
    view.pose.position.x = std::remainder(view.pose.position.x, double(terrain_side));
    view.pose.position.z = std::remainder(view.pose.position.z, double(terrain_side));
    const CameraProjection projection(view, width, height);
    for (std::size_t index = 0; index < poses.size(); ++index) {
        if (!frame.scene.entities[index].active) { continue; }
        const auto& pose = poses[index];
        for (const auto value : {pose.x, pose.y, pose.height, pose.heading, pose.rotor_phase}) {
            if (!std::isfinite(value) || std::abs(value) > std::numeric_limits<int>::max() / 4) {
                throw std::invalid_argument("Invalid spatial entity pose");
            }
        }
    }
    image_.width = width; image_.height = height;
    image_.pixels.resize(std::size_t(width) * height);
    image_.depth.resize(image_.pixels.size());
    const auto palette_tables = spatial_draw::colors(frame, palette);
    const auto cell = std::size_t(int(std::floor(view.pose.position.z)) & (terrain_side - 1)) * terrain_side +
        (int(std::floor(view.pose.position.x)) & (terrain_side - 1));
    const auto surface = voxel_ ? terrain.height[cell] * spatial_units::terrain_height :
        spatial_draw::surface_height(terrain, view.pose.position.x, view.pose.position.z);
    if (view.pose.position.y < surface) {
        std::fill(image_.pixels.begin(), image_.pixels.end(), palette_tables.base[terrain.color[cell]]);
        std::fill(image_.depth.begin(), image_.depth.end(), static_cast<float>(view.frustum.near_clip));
        return image_;
    }
    const auto& tables = frame.resources->tables;
    const auto scene_distance = tables.levels > 0 && tables.levels <= terrain_distance_capacity ?
        std::clamp(tables.distance[4][tables.levels - 1] / spatial_units::distance_table_units_per_cell, 16.0, maximum_scene_distance) : maximum_scene_distance;
    view.frustum.far_clip = std::min(view.frustum.far_clip, scene_distance);
    if (voxel_) {
        voxel_->draw(image_, frame, view, projection, palette_tables);
    } else {
        std::fill(image_.depth.begin(), image_.depth.end(), std::numeric_limits<float>::infinity());
        sky(image_, projection, palette_tables);
        spatial_draw::terrain(image_, frame, view, projection, palette_tables);
    }
    spatial_draw::reflections(image_, reflected_, frame, view, projection, poses, palette_tables, voxel_.get());
    spatial_draw::weather(image_, frame, view, projection, palette_tables, spatial_draw::WeatherLayer::background);
    spatial_draw::models(image_, frame, view, projection, poses, palette_tables);
    spatial_draw::weather(image_, frame, view, projection, palette_tables, spatial_draw::WeatherLayer::foreground);
    return image_;
}

const SpatialImage& SpatialRenderer::render(const SpatialFrame& frame, const CameraView& view, const EntityPoses& poses,
    const CockpitImage& overlay, unsigned width, unsigned height, CockpitScaling scaling) {
    if (frame.scene_mask.size() != overlay.pixels.size()) { throw std::invalid_argument("Invalid cockpit scene mask"); }
    render_world(frame, view, poses, overlay.palette, width, height);
    composite_cockpit(image_, overlay, frame.scene_mask, scaling);
    return image_;
}

const SpatialImage& SpatialRenderer::render(const SpatialFrame& frame, const SpatialCamera& camera,
    const CockpitImage& overlay, unsigned width, unsigned height) {
    return render(frame, camera_view(camera, width, height), entity_poses(frame), overlay, width, height, CockpitScaling::nearest);
}
}
