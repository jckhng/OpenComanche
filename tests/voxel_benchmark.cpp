#include "sdl_common.hpp"
#include "display_settings.hpp"
#include "spatial_units.hpp"
#include "sdl_presenter.hpp"
#include "spatial_cockpit.hpp"
#include "training_route.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>

using namespace comanchecd;
using namespace comanchecd::host;
namespace {
using Clock = std::chrono::steady_clock;
constexpr unsigned width = 1920, height = 1080, captures = 120, passes = 3, warmup = 12;
constexpr unsigned refresh = 60, frames_per_tick = refresh / training_ticks_per_second;
static_assert(frames_per_tick * training_ticks_per_second == refresh);
constexpr double budget = 1000.0 / refresh;
struct Sample {
    std::shared_ptr<const SpatialFrame> frame;
    CockpitImage instruments;
};

double ms(Clock::time_point begin, Clock::time_point end) {
    return std::chrono::duration<double, std::milli>(end - begin).count();
}

void report(const char* stage, std::vector<double> values) {
    std::sort(values.begin(), values.end());
    const auto count = values.size();
    const auto mean = std::accumulate(values.begin(), values.end(), 0.0) / count;
    const auto within = std::upper_bound(values.begin(), values.end(), budget) - values.begin();
    std::cout << stage << " mean_ms=" << mean << " p50_ms=" << values[count / 2]
              << " p95_ms=" << values[count * 95 / 100] << " fps=" << 1000 / mean
              << " within_60Hz=" << within << "/" << count << '\n';
}
}

int main(int argc, char** argv) try {
    int next = 4;
    const auto consume = [&](const std::string& value) {
        if (next >= argc || argv[next] != value) { return false; }
        ++next;
        return true;
    };
    const bool river = consume("river");
    const bool paced = consume("paced");
    const bool ripples = consume("ripples");
    unsigned scale = full_voxel_scale;
    for (const auto preset : voxel_scales) {
        if (consume(std::to_string(preset))) {
            scale = preset;
            break;
        }
    }
    if (next != argc || (std::string(argv[3]) != "spatial" && std::string(argv[3]) != "flat")) {
        throw std::invalid_argument("Usage: voxel_benchmark INSTALLATION PAYLOAD_DIRECTORY spatial|flat [river] [paced] [ripples] [50|75|100]");
    }
    const bool spatial = std::string(argv[3]) == "spatial";
    Installation installation(argv[1], argv[2]);
    TrainingFlight flight(installation);
    flight.set_presentation_detail(PresentationDetail::spatial);
    const training_test::Route route(installation);
    std::vector<Sample> samples;
    samples.reserve(captures);
    for (unsigned tick = 0; tick < captures; ++tick) {
        flight.advance(route.controls(flight.state(), tick));
        flight.render_audio(training_samples_per_tick);
        if (!flight.spatial_frame() || flight.state().ended) { throw std::runtime_error("Training capture ended early"); }
        samples.push_back({flight.spatial_frame(), flight.cockpit_image()});
    }
    SdlSubsystem sdl(SDL_INIT_VIDEO);
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Voxel benchmark",
        SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, width, height, SDL_WINDOW_HIDDEN), SDL_DestroyWindow);
    if (!window) { throw sdl_error("Cannot create hidden benchmark window"); }
    SdlPresenter display(window.get(), ImageScaling::integer, DisplayPacing::immediate, ViewAspect::widescreen);
    SDL_RendererInfo info{};
    if (SDL_GetRendererInfo(SDL_GetRenderer(window.get()), &info) != 0) { throw sdl_error("Cannot query renderer"); }
    if (display.spatial_size() != std::make_pair(width, height)) { throw std::runtime_error("Unexpected SDL output size"); }
    std::cout << "1920x1080 voxel CPU, " << scale << "% world, " << argv[3] << " cockpit, "
              << (ripples ? "ripples, " : "") << "hidden SDL2 " << SDL_GetCurrentVideoDriver()
              << "/" << info.name << (paced ? ", 60 Hz, " : ", uncapped, ")
              << (river ? "synthetic low river flyover" : "training replay") << '\n' << std::flush;
    SpatialRenderer renderer(TerrainMode::voxel, ripples ? VoxelWater::ripples : VoxelWater::original);
    SpatialCockpit cockpit;
    std::vector<double> world, panel, present, cpu, total;
    constexpr unsigned river_snapshot = 110;
    static_assert(river_snapshot < captures);
    auto river_frame = *samples[river_snapshot].frame;
    CameraHistory history;
    FrameDeadline deadline;
    const auto steps = paced ? frames_per_tick : 1u;
    const auto frames = captures * (paced ? steps : passes);
    Clock::time_point begin;
    unsigned on_time = 0;
    std::vector<double> lateness;
    double wall_ms = 0;
    for (unsigned i = 0; i < warmup + frames; ++i) {
        SDL_PumpEvents();
        const unsigned tick = (i + captures * steps - warmup) / steps % captures;
        const auto& sample = samples[river ? river_snapshot : tick];
        river_frame.serial = river_snapshot + 1 + tick;
        const auto& frame = river ? river_frame : *sample.frame;
        if (i == warmup) { deadline.reset(); }
        const auto due = deadline.schedule(Clock::now(), paced ? refresh : 0);
        while (Clock::now() < due) { SDL_Delay(1); }
        const auto start = Clock::now();
        if (i == warmup) { begin = start; }
        const double arrival = double(tick) / training_ticks_per_second;
        const double time = arrival + double(i % steps) / refresh;
        if (paced && !river) {
            history.observe(sample.frame, std::uint64_t(arrival * spatial_units::cycles_per_second), arrival);
        }
        auto camera = paced && !river ? history.sample(time) : spatial_camera(frame.camera);
        if (river) {
            // Traverse the C1 river at a fixed low altitude to stress water shading.
            camera.x = 651.312 + time * 2.4;
            camera.y = 72.49 + time * 1.2;
            camera.height = 7;
            camera.heading = 2.04;
            camera.bank = 0;
            camera.pitch = 0.08;
        }
        const auto poses = paced && !river ? history.sample_entities(time) : entity_poses(frame);
        const auto view = desktop_camera(camera, width, height);
        auto& image = renderer.render_desktop(frame, view, poses, sample.instruments.palette, width, height, scale);
        const auto rendered = Clock::now();
        if (spatial) {
            cockpit.composite(image, cockpit_view({}, view.frustum), sample.instruments, frame);
        } else {
            composite_cockpit(image, sample.instruments, frame.scene_mask, CockpitScaling::sharp, OverlayLayout::centered);
        }
        const auto composed = Clock::now();
        display.present_spatial(image.pixels, width, height);
        const auto submitted = Clock::now();
        if (i < warmup) { continue; }
        if (i == warmup + frames - 1) { wall_ms = ms(begin, start); }
        if (paced) { lateness.push_back(ms(due, start)); }
        if (ms(due, submitted) <= budget) { ++on_time; }
        world.push_back(ms(start, rendered));
        panel.push_back(ms(rendered, composed));
        present.push_back(ms(composed, submitted));
        cpu.push_back(ms(start, composed));
        total.push_back(ms(start, submitted));
    }
    std::cout << std::fixed << std::setprecision(3);
    report("world", world);
    report("cockpit", panel);
    report("SDL", present);
    report("CPU", cpu);
    report("total", total);
    if (paced) {
        std::sort(lateness.begin(), lateness.end());
        std::cout << "start_delay_p95_ms=" << lateness[lateness.size() * 95 / 100]
                  << " wall_fps=" << (frames - 1) * 1000 / wall_ms
                  << " on_time=" << on_time << "/" << frames << '\n';
    }
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
