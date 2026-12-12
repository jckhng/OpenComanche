#include "voxel_terrain.hpp"
#include "voxel_columns.hpp"
#include "voxel_water.hpp"
#include "spatial_draw.hpp"
#include "spatial_units.hpp"

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <thread>

namespace comanchecd::host {
namespace {
constexpr unsigned strip_width = 32;
constexpr unsigned max_workers = 8;
constexpr double max_distance = terrain_side / 2;

struct Raster {
    SpatialImage& image;
    const Terrain& map;
    const CameraProjection& projection;
    const spatial_draw::Colors& colors;
    double minimum_height;
    CameraVector eye{}, bottom{}, right{}, up{};
    double near_clip = 0, far_clip = 0;
    bool inverted = false;
    std::optional<voxel::River> river{};
    double pixel_angle = 0;

    void prepare(const CameraView& view, const TerrainTables& tables) {
        if (tables.levels > terrain_distance_capacity) {
            throw std::invalid_argument("Voxel distance table exceeds capacity");
        }
        eye = view.pose.position;
        near_clip = view.frustum.near_clip;
        far_clip = std::min(view.frustum.far_clip, max_distance);
        pixel_angle = (view.frustum.up - view.frustum.down) / image.height;
        const double center = image.width * 0.5;
        inverted = projection.ray(center, 0).y < projection.ray(center, image.height).y;
        const auto first = inverted ? 0.5 : image.height - 0.5;
        right = (projection.ray(image.width, first) - projection.ray(0, first)) * (1.0 / image.width);
        bottom = projection.ray(center, first) + right * (image.width % 2 ? 0.0 : 0.5);
        up = (projection.ray(center, 0) - projection.ray(center, image.height)) *
            ((inverted ? -1.0 : 1.0) / image.height);
    }

    struct Hit {
        int x, z;
        double depth;
        double plane;
    };

    Hit cast(const CameraVector& ray, double previous) const {
        // Adjacent rows usually see the same voxel or one farther away.
        // Back up one cell along the dominant axis for banked views.
        const double horizontal = std::max(std::abs(ray.x), std::abs(ray.z));
        const double start = horizontal > 0 ? std::max(near_clip, previous - 1.0 / horizontal) : near_clip;
        double entry = start;
        voxel::Axis u(eye.x, ray.x, start), v(eye.z, ray.z, start);
        while (entry < far_clip) {
            const auto cell = voxel::cell(u.coordinate, v.coordinate);
            const double surface = map.height[cell] * spatial_units::terrain_height;
            const double delta = surface - eye.y;
            const double exit = std::min({u.next, v.next, far_clip});
            const double lowest = ray.y * (ray.y < 0 ? exit : entry);
            if (entry < exit && surface > minimum_height && delta >= lowest) {
                if (delta < entry * ray.y) {
                    return {u.coordinate, v.coordinate, delta / ray.y, delta};
                }
                if (entry == start && start > near_clip) {
                    // Starting inside a taller voxel can hide its near face.
                    // Retry this ray from the eye instead of reporting a false depth.
                    return cast(ray, near_clip);
                }
                return {u.coordinate, v.coordinate, entry, 0};
            }
            entry = std::max(entry, exit);
            if (u.next <= v.next) {
                u.advance();
            } else {
                v.advance();
            }
        }
        return {};
    }

    unsigned trace(unsigned x) const {
        const auto first = bottom + right * (double(x) - image.width / 2);
        unsigned covered = 0;
        double depth = near_clip;
        while (covered < image.height) {
            const auto hit = cast(first + up * covered, depth);
            if (hit.depth == 0) { break; }
            const auto color = map.color[voxel::cell(hit.x, hit.z)];
            const bool water = river && hit.plane < 0 && river->contains(map, hit.x, hit.z);
            const auto banks = water ? river->banks(map, hit.x, hit.z) : 0u;
            voxel::River::Sample sample;
            depth = hit.depth;
            const auto initial = first + up * covered;
            double u = eye.x + initial.x * depth - hit.x;
            double v = eye.z + initial.z * depth - hit.z;
            for (;;) {
                const auto y = inverted ? covered : image.height - 1 - covered;
                const auto offset = std::size_t(y) * image.width + x;
                auto pixel = colors.terrain(color, depth);
                if (water) {
                    const double footprint = depth * pixel_angle * std::max(1.0, depth / -hit.plane);
                    pixel = river->shade(pixel, banks, hit.x, hit.z, u, v, footprint, sample);
                }
                image.pixels[offset] = pixel;
                image.depth[offset] = float(depth);
                ++covered;

                // Keep projecting a horizontal top while the next pixel
                // center still lands inside the same world-space square.
                if (hit.plane == 0 || covered == image.height) { break; }
                const auto ray = first + up * covered;
                if (ray.y >= 0) { break; }
                const double next = hit.plane / ray.y;
                u = eye.x + ray.x * next - hit.x;
                v = eye.z + ray.z * next - hit.z;
                if (next > far_clip || u < 0 || u >= 1 || v < 0 || v >= 1) { break; }
                depth = next;
            }
        }
        return covered;
    }

    void draw(unsigned begin, unsigned end) const {
        const unsigned width = image.width, height = image.height;
        const auto sky_step = std::max(1u, std::min(width / unsigned(cockpit_width), height / unsigned(cockpit_height)));
        std::array<unsigned, strip_width> skyline{};
        for (unsigned x = begin; x < end; ++x) {
            skyline[x - begin] = height - trace(x);
        }
        // Sample the indexed panorama once per native-sized block, clipping
        // the fill to each column so the silhouette retains full resolution.
        for (unsigned x = begin; x < end;) {
            const unsigned block = (x + sky_step - (width / 2) % sky_step) % sky_step;
            const auto next = std::min(end, x + sky_step - block);
            const auto limit = *std::max_element(skyline.begin() + (x - begin), skyline.begin() + (next - begin));
            for (unsigned y = 0; y < limit; y += sky_step) {
                const double center = y + sky_step * 0.5;
                const auto ray = projection.ray(double(x) - block + sky_step * 0.5, inverted ? height - center : center);
                const auto color = colors.base[colors.sky_index(ray)];
                for (unsigned i = x; i < next; ++i) {
                    const auto last = std::min(y + sky_step, skyline[i - begin]);
                    for (unsigned row = y; row < last; ++row) {
                        const auto offset = std::size_t(inverted ? height - 1 - row : row) * width + i;
                        image.pixels[offset] = color;
                        image.depth[offset] = std::numeric_limits<float>::infinity();
                    }
                }
            }
            x = next;
        }
    }
};
}

class VoxelTerrain::Workers {
public:
    Workers() {
        const auto count = std::min(max_workers, std::thread::hardware_concurrency());
        try {
            for (unsigned i = 1; i < count; ++i) {
                threads_.emplace_back([this] { worker(); });
            }
        } catch (...) {
            stop();
            throw;
        }
    }
    ~Workers() { stop(); }

    void render(const Raster& raster) {
        if (threads_.empty() || raster.image.width <= strip_width) {
            next_ = 0;
            strips(raster);
            return;
        }
        {
            std::lock_guard<std::mutex> lock(mutex_);
            raster_ = &raster;
            next_ = 0;
            ++generation_;
        }
        ready_.notify_all();
        strips(raster);
        std::unique_lock<std::mutex> lock(mutex_);
        done_.wait(lock, [&] { return active_ == 0; });
        raster_ = nullptr;
    }
private:
    void strips(const Raster& raster) {
        const auto width = raster.image.width;
        for (;;) {
            const auto x = next_.fetch_add(strip_width, std::memory_order_relaxed);
            if (x >= width) { return; }
            raster.draw(x, std::min(width, x + strip_width));
        }
    }
    void worker() {
        std::unique_lock<std::mutex> lock(mutex_);
        std::uint64_t last = 0;
        for (;;) {
            ready_.wait(lock, [&] { return stopping_ || generation_ != last; });
            if (stopping_) { return; }
            last = generation_;
            // A delayed worker can wake after the caller finished every strip.
            // Only workers holding a live raster must join this frame's barrier.
            if (!raster_) { continue; }
            ++active_;
            const auto* raster = raster_;
            lock.unlock();
            strips(*raster);
            lock.lock();
            if (--active_ == 0) { done_.notify_one(); }
        }
    }
    void stop() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stopping_ = true;
        }
        ready_.notify_all();
        for (auto& thread : threads_) { thread.join(); }
    }
    std::vector<std::thread> threads_;
    std::mutex mutex_;
    std::condition_variable ready_, done_;
    std::atomic<unsigned> next_{0};
    const Raster* raster_ = nullptr;
    std::size_t active_ = 0;
    std::uint64_t generation_ = 0;
    bool stopping_ = false;
};

void validate_voxel_scale(unsigned percent) {
    if (std::find(voxel_scales.begin(), voxel_scales.end(), percent) == voxel_scales.end()) {
        throw std::invalid_argument("Voxel scale must be 50, 75 or 100 percent");
    }
}

VoxelTerrain::VoxelTerrain(VoxelWater water) : workers_(std::make_unique<Workers>()), water_(water) {}
VoxelTerrain::~VoxelTerrain() = default;

void VoxelTerrain::draw(SpatialImage& image, const SpatialFrame& frame, const CameraView& view,
                        const CameraProjection& projection, const spatial_draw::Colors& colors, double minimum_height) {
    Raster raster{image, frame.resources->assets.terrain, projection, colors, minimum_height};
    raster.prepare(view, frame.resources->tables);
    if (water_ == VoxelWater::ripples && !std::isfinite(minimum_height)) {
        raster.river.emplace(frame);
    }
    workers_->render(raster);
}
}
