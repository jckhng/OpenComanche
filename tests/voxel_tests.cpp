#include "voxel_columns.hpp"
#include "spatial_renderer.hpp"
#include "desktop_view.hpp"
#include "spatial_cockpit.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace comanchecd;
using namespace comanchecd::host;
namespace {
void require(bool condition, const char* message) {
    if (!condition) { throw std::runtime_error(message); }
}

// Use the original camera, distance increments and quantization as inputs.
// This checks native sampling independently of the continuous HD projection.
void compare(const SpatialResources& resources, const SceneView& view, PixelSize pixels) {
    auto policy = resources.scenery;
    policy.pixels = pixels;
    constexpr unsigned scale = 0x03000000;
    const auto& tables = resources.tables;
    const TerrainRenderer original(tables, scale, policy);
    const auto reference = original.render(resources.assets, view);
    const auto& camera = reference.camera;
    const unsigned step = pixels == PixelSize::large ? 2 : 1;
    const auto high = [](std::uint32_t a, std::int32_t b) {
        return std::uint32_t((std::int64_t(std::int32_t(a)) * b) >> 32);
    };
    struct NativeSlice {
        std::uint32_t x, z, dx, dz;
        double origin, scale;
    };
    std::vector<NativeSlice> slices;
    auto x = view.x, z = view.y;
    for (unsigned i = 0; i < tables.levels; ++i) {
        x += high(tables.distance[1][i], camera.sine);
        z -= high(tables.distance[1][i], camera.cosine);
        const auto dx = high(tables.distance[0][i] * step, camera.cosine);
        const auto dz = high(tables.distance[0][i] * step, camera.sine);
        const auto center = (scene_columns / 2 - 1) / step;
        const double slope = double((std::uint64_t(tables.distance[2][i]) * scale) >> 32) / 65536;
        slices.push_back({std::uint32_t(x - center * dx), std::uint32_t(z - center * dz),
            dx, dz, tables.distance[3][i] / 256.0 - 128 * slope, slope});
    }
    const auto eye = std::uint8_t(~view.height) >> 1;
    for (unsigned c = 0; c < scene_columns; c += step) {
        std::array<int, scene_buffer_side> colors;
        colors.fill(-1);
        unsigned covered = 0;
        for (unsigned level = 0; level < slices.size(); ++level) {
            const auto& slice = slices[level];
            constexpr unsigned cell_shift = 22;
            const auto cell = voxel::cell((slice.x + slice.dx * (c / step)) >> cell_shift,
                                          (slice.z + slice.dz * (c / step)) >> cell_shift);
            const auto sample = std::uint8_t(eye + resources.assets.terrain.height[cell]);
            const auto top = unsigned(std::clamp(slice.origin + slice.scale * sample, 0.0, double(scene_buffer_side - 1)));
            while (covered < top) { colors[covered++] = resources.assets.terrain.color[cell]; }
            constexpr unsigned depth_origin = (scene_buffer_side - scene_columns) / 2;
            for (unsigned pixel = c; pixel < c + step; ++pixel) {
                require(reference.depth[level * scene_buffer_side + depth_origin + pixel] == covered,
                        "Voxel occlusion differs from faithful at a distance slice");
            }
        }
        const auto horizon = camera.horizon[c + (step == 2 && c < scene_columns / 2 ? 1 : 0)];
        for (unsigned row = 0; row < scene_buffer_side; ++row) {
            for (unsigned pixel = c; pixel < c + step; ++pixel) {
                const auto column = 16 + (pixel >> 1) + ((pixel & 1) << 7);
                const auto address = std::uint8_t(horizon + row) * scene_buffer_side + column;
                const auto expected = (reference.write_mask[address] & 2) ? int(reference.pixels[address]) : -1;
                require(expected == colors[row], "Voxel span color or coverage differs from faithful");
            }
        }
    }
}

void compare_views(const SpatialResources& resources) {
    SceneView view;
    view.x = 0xfffffff0;
    view.y = 0x00004000;
    view.height = 85;
    view.pitch = -40;
    view.roll = 9;
    for (auto heading : {0u, 0x40000000u, 0x738fa011u, 0xe1270903u}) {
        view.heading = heading;
        for (auto size : {PixelSize::small, PixelSize::large}) {
            compare(resources, view, size);
        }
    }
}

void check_cockpit(const std::shared_ptr<SpatialResources>& resources) {
    SpatialFrame frame;
    frame.resources = resources;
    CockpitImage overlay;
    frame.scene_mask.resize(overlay.pixels.size());
    SpatialCockpit cockpit;
    for (const unsigned width : {320u, 511u, 640u}) {
        const unsigned height = 241;
        auto eye = cockpit_view({}, desktop_camera({}, width, height).frustum);
        if (width == 511) { eye.pose.orientation = camera_orientation(0.6, -0.1, 0); }
        for (unsigned pass = 0; pass < 4; ++pass) {
            for (unsigned i = 0; i < overlay.palette.size(); ++i) {
                overlay.palette[i] = {std::uint8_t(i % 64), std::uint8_t(pass * 9), 32};
                resources->hud_colors[i] = (i + pass) % 3 != 0;
            }
            for (unsigned i = 0; i < overlay.pixels.size(); ++i) {
                overlay.pixels[i] = std::uint8_t(i + pass);
                frame.scene_mask[i] = (i + pass) % 5 == 0;
            }
            SpatialImage image;
            image.width = width;
            image.height = height;
            image.pixels.assign(width * height, 42);
            auto reference = image;
            cockpit.draw(reference, eye, overlay, frame);
            cockpit.composite(image, eye, overlay, frame);
            require(image.pixels == reference.pixels, "Cached cockpit differs from live HUD or instruments");
        }
    }
}

void check_motion(const std::shared_ptr<SpatialResources>& resources) {
    auto& map = resources->assets.terrain;
    std::fill(map.height.begin(), map.height.end(), 0);
    std::fill(map.color.begin(), map.color.end(), 1);
    resources->scenery.clouds = CloudMode::flat;
    constexpr unsigned ridge_row = (terrain_side - 22) * terrain_side;
    std::fill_n(map.height.begin() + ridge_row, terrain_side, 44);
    std::fill_n(map.color.begin() + ridge_row, terrain_side, 2);
    SpatialFrame frame;
    frame.resources = resources;
    SpatialRenderer renderer(TerrainMode::voxel);
    Palette palette{};
    palette[2] = {63, 0, 0};

    // The ridge starts at z = -21 and rises 4.5 cells above the camera.
    // With a 200 pixel focal length its silhouette should move continuously.
    for (int step = 0; step <= 32; ++step) {
        const double travel = step / 16.0;
        const auto view = desktop_camera({0.5, -travel, 12}, 320, 240);
        const auto& image = renderer.render_world(frame, view, {}, palette, 320, 240);
        const auto expected = 76 - 200 * 4.5 / (21 - travel);
        for (unsigned x : {0u, 159u, 160u, 319u}) {
            unsigned y = 0;
            while (y < image.height && !std::isfinite(image.depth[y * 320 + x])) { ++y; }
            require(std::abs(y - expected) <= 0.5, "Sub-cell camera motion moved the ridge off its world position");
            require(image.pixels[y * 320 + x] == 0xffff0000, "Ridge sampled the wrong cell");
            require(std::abs(image.depth[y * 320 + x] - (21 - travel)) < 1e-4, "Ridge depth snapped to a slice");
        }
    }
}

void check_water(const std::shared_ptr<SpatialResources>& resources) {
    auto& map = resources->assets.terrain;
    std::fill(map.height.begin(), map.height.end(), 0);
    std::fill(map.color.begin(), map.color.end(), 1);
    resources->scenery.clouds = CloudMode::flat;
    resources->scenery.haze = false;
    map.palette[1] = {10, 32, 35};
    map.palette[2] = {32, 28, 18};
    map.palette[255] = {20, 34, 46};
    // A raised teal bank to the west and a dry strip at water level to the east.
    for (unsigned z = 0; z < terrain_side; ++z) {
        for (int x = -64; x < 0; ++x) { map.height[voxel::cell(x, z)] = 2; }
        for (int x = 8; x < 64; ++x) { map.color[voxel::cell(x, z)] = 2; }
    }
    SpatialFrame frame;
    frame.resources = resources;
    SpatialRenderer baseline(TerrainMode::voxel);
    SpatialRenderer animated(TerrainMode::voxel, VoxelWater::ripples);
    SpatialCamera camera{4, 4, 4};
    const auto render = [&](SpatialRenderer& renderer) {
        return renderer.render_world(frame, desktop_camera(camera, 320, 240), {}, map.palette, 320, 240);
    };
    const auto original = render(baseline);
    require(render(animated).pixels == original.pixels, "Unknown terrain acquired painted water");
    resources->terrain_color_map = "C1.DTA";
    const auto still = render(animated);
    require(still.depth == original.depth, "Water changed terrain geometry");
    require(still.pixels == render(animated).pixels, "Paused water advanced");
    frame.serial += 7;
    const auto moving = render(animated);
    unsigned changed = 0;
    for (std::size_t i = 0; i < still.pixels.size(); ++i) {
        if (original.pixels[i] == still.pixels[i] && original.pixels[i] == moving.pixels[i]) { continue; }
        const double x = camera.x + (double(i % 320) + 0.5 - 160) * original.depth[i] / 200;
        const double plane = camera.height * 200 / (double(i / 320) + 0.5 - 76);
        // Reconstructing the bank coordinate from float depth can move it a fraction of a cell.
        constexpr double tolerance = 1e-5;
        require(x >= -tolerance && x <= 8 + tolerance && std::abs(original.depth[i] - plane) < tolerance &&
                original.pixels[i] == 0xff28818du, "Ripple escaped onto a dry or elevated cell");
        changed += still.pixels[i] != moving.pixels[i];
    }
    require(changed > 100, "The river did not animate");
    camera.x += terrain_side;
    camera.y -= terrain_side;
    require(render(animated).pixels == moving.pixels, "Water jumped at the wrapped map boundary");
    require(render(baseline).pixels == original.pixels, "Original water setting changed");

    // With the east bank removed, the same water pixels lose their shoreline shadow.
    std::fill(map.color.begin(), map.color.end(), 1);
    const auto open = render(animated);
    unsigned shadowed = 0;
    for (unsigned i = 0; i < open.pixels.size(); ++i) {
        const double x = 4 + (double(i % 320) + 0.5 - 160) * moving.depth[i] / 200;
        if (x > 7 && x < 7.99) { shadowed += moving.pixels[i] < open.pixels[i]; }
    }
    require(shadowed > 100, "Riverbank did not shade the adjacent water");
}

void check_viewport(const std::shared_ptr<SpatialResources>& resources) {
    auto& map = resources->assets.terrain;
    std::fill(map.height.begin(), map.height.end(), 0);
    for (unsigned i = 0; i < map.color.size(); ++i) { map.color[i] = 1 + i % 63; }
    resources->scenery.clouds = CloudMode::flat;
    resources->scenery.haze = false;
    SpatialFrame frame;
    frame.resources = resources;
    Palette palette{};
    for (unsigned i = 1; i <= 63; ++i) { palette[i] = {std::uint8_t(i), 0, 0}; }
    SpatialRenderer renderer(TerrainMode::voxel);
    constexpr unsigned width = 321, height = 181;
    for (int step = 0; step < 9; ++step) {
        SpatialCamera camera{step / 8.0, -step / 8.0, 12};
        camera.heading = step * std::atan(1.0);
        camera.pitch = step * 0.03;
        camera.bank = step * 0.02;
        const auto view = desktop_camera(camera, width, height);
        const CameraProjection projection(view, width, height);
        const auto& image = renderer.render_world(frame, view, {}, palette, width, height);
        for (unsigned y = 0; y < height; ++y) {
            for (unsigned x = 0; x < width; ++x) {
                const auto ray = projection.ray(x + 0.5, y + 0.5);
                const auto pixel = y * width + x;
                if (ray.y >= 0 || -camera.height / ray.y > 64) {
                    require(std::isinf(image.depth[pixel]), "Flat terrain extended beyond the far clip");
                    continue;
                }
                const auto depth = -camera.height / ray.y;
                require(std::abs(image.depth[pixel] - depth) < 1e-4, "Plane depth drifted during a banked turn");
                const double u = camera.x + ray.x * depth, v = camera.y + ray.z * depth;
                if (std::abs(u - std::round(u)) < 1e-8 || std::abs(v - std::round(v)) < 1e-8) { continue; }
                const auto cell = (int(std::floor(v)) & (terrain_side - 1)) * terrain_side +
                    (int(std::floor(u)) & (terrain_side - 1));
                const auto red = map.color[cell] * 255u / 63u;
                require(image.pixels[pixel] == (0xff000000u | (red << 16)), "Ground color slipped off the map cell");
            }
        }
    }

    palette[255] = {0, 0, 63};
    SpatialCamera camera{0, 0, 12};
    const auto render = [&](unsigned w, unsigned h) {
        return renderer.render_world(frame, desktop_camera(camera, w, h), entity_poses(frame), palette, w, h);
    };
    const auto center = render(320, 240);
    require(std::isinf(center.depth[160]) && center.pixels[160] == 0xff0000ff, "Missing sky");
    // Plane depth is focal length times altitude divided by the row offset.
    require(std::abs(center.depth[200 * 320 + 160] - 12 * 200 / 124.5) < 1e-5, "Wrong projected plane depth");
    const auto wide = render(512, 240);
    for (unsigned y = 0; y < center.height; ++y) {
        for (unsigned x = 0; x < center.width; ++x) {
            const auto a = y * center.width + x, b = y * wide.width + 96 + x;
            require(center.depth[a] == wide.depth[b] && center.pixels[a] == wide.pixels[b],
                    "Widescreen changed the center projection");
        }
    }
    require(wide.pixels[200 * 512] != wide.pixels[200 * 512 + 96], "Missing peripheral terrain");
    const auto hd = render(1920, 1080);
    require(std::abs(hd.depth[900 * 1920 + 960] - 12 * 900 / 558.5) < 1e-5,
            "HD plane projection lost its vertical scale");
    // Adjacent HD rows inside a single original row must have distinct depths.
    require(hd.depth[909 * 1920 + 960] != hd.depth[910 * 1920 + 960], "Missing HD sub-row detail");
    for (const unsigned scale : {50u, 75u, 100u, 50u}) {
        const auto view = desktop_camera(camera, 641, 361);
        const auto w = (641 * scale + 50) / 100, h = (361 * scale + 50) / 100;
        const auto reference = renderer.render_world(frame, view, {}, palette, w, h);
        const auto& output = renderer.render_desktop(frame, view, {}, palette, 641, 361, scale);
        require(output.width == 641 && output.height == 361, "World scaling resized the cockpit canvas");
        for (unsigned y = 0; y < output.height; ++y) {
            for (unsigned x = 0; x < output.width; ++x) {
                const auto sample = unsigned((y + 0.5) * h / 361) * w + unsigned((x + 0.5) * w / 641);
                require(output.pixels[y * 641 + x] == reference.pixels[sample], "World scaling lost pixel alignment");
            }
        }
    }
    require(renderer.render_desktop(frame, desktop_camera(camera, 1, 1), {}, palette, 1, 1, 50).pixels.size() == 1,
            "Scaled minimum viewport must retain one pixel");
    camera.x += terrain_side;
    camera.y -= terrain_side;
    require(render(512, 240).pixels == wide.pixels, "Map seam changed the scene");
    map.height[(terrain_side - 10) * terrain_side] = 40;
    require(render(320, 240).depth[76 * 320 + 160] == 9, "Ridge did not occlude the horizon");
    for (double pitch : {0.24, -1.7, 1.7}) {
        camera.pitch = pitch;
        camera.bank = 0.15;
        const auto odd = render(641, 361);
        require(odd.pixels == render(641, 361).pixels && odd.depth == render(641, 361).depth,
                "Nondeterministic tilted camera or partial strip");
        require(render(1, 1).pixels[0] != 0, "Empty minimum viewport");
    }
}
}

int main(int argc, char** argv) try {
    if (argc != 1 && argc != 3) { throw std::invalid_argument("Usage: voxel_tests [INSTALLATION PAYLOAD_DIRECTORY]"); }
    auto resources = std::make_shared<SpatialResources>();
    auto& terrain = resources->assets.terrain;
    for (unsigned i = 0; i < terrain_side * terrain_side; ++i) {
        terrain.height.push_back(std::uint8_t((i * 13 + (i >> 10) * 17) % 105));
        terrain.color.push_back(std::uint8_t(i * 7 + (i >> 10)));
    }
    resources->assets.models.resize(1);
    auto& sky = resources->assets.models.back().bytes;
    sky.resize(16 + 512 * 150);
    sky[12] = 16;
    auto& tables = resources->tables;
    tables.levels = 64;
    for (unsigned i = 0; i < tables.sine.size(); ++i) {
        tables.sine[i] = std::int32_t(2147483647 * std::sin(i * 6.283185307179586 / 512));
    }
    for (unsigned i = 0; i < tables.levels; ++i) {
        tables.distance[0][i] = (i + 1) * 83886;
        tables.distance[1][i] = 8388608;
        tables.distance[2][i] = 420000000 / (i + 1);
        tables.distance[3][i] = 35072;
        tables.distance[4][i] = (i + 1) * 8388608;
    }
    compare_views(*resources);
    std::cout << "Eight synthetic terrain views match faithful colors, coverage and depth\n";
    check_cockpit(resources);
    check_motion(resources);
    check_viewport(resources);
    check_water(resources);
    std::cout << "Voxel motion, viewport and live cockpit checks passed\n";
    if (argc == 3) {
        TrainingFlight flight(Installation(argv[1], argv[2]));
        flight.set_presentation_detail(PresentationDetail::spatial);
        flight.advance({});
        const auto first = flight.spatial_frame();
        require(bool(first), "No training snapshot");
        require(first->resources->terrain_color_map == "c1.dta" || first->resources->terrain_color_map == "C1.DTA",
                "Missing training color map identity");
        compare_views(*first->resources);
        compare(*first->resources, first->camera, PixelSize::small);
        std::cout << "Nine training terrain views match faithful colors, coverage and depth\n";
    }
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
