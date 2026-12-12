#include "host_preferences.hpp"

#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace {
void require(bool value, const char* message) {
    if (!value) { throw std::runtime_error(message); }
}

class TemporaryProfile {
public:
    TemporaryProfile() : path(std::filesystem::temp_directory_path() /
        ("opencomanche-preferences-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))) {
        require(std::filesystem::create_directory(path), "Preference fixture must own a fresh directory");
    }
    ~TemporaryProfile() { std::error_code ignored; std::filesystem::remove_all(path, ignored); }
    const std::filesystem::path path;
};

std::string text(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    require(bool(input), "Preference fixture must open");
    return {std::istreambuf_iterator<char>(input), {}};
}

void write(const std::filesystem::path& path, const std::string& value) {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    output << value;
    output.close();
    require(bool(output), "Preference fixture must save");
}
}

int main() {
    try {
        using namespace comanchecd::host;
        const TemporaryProfile fixture;
        const auto directory = fixture.path / "profile";
        const HostPreferences preferences(directory);
        require(preferences.resolve({}).input == InputProfile::faithful && !std::filesystem::exists(directory),
                "Faithful option resolution must preserve its read-only default entry");
        const auto defaults = preferences.resolve({"--mode", "enhanced"});
        require(defaults.input == InputProfile::enhanced && !std::filesystem::exists(directory),
                "An absent preference file must supply the enhanced defaults");
        require(defaults.scene_rendering == SceneRendering::voxel, "A new desktop profile must use Voxel HD");
        require(preferences.resolve({"--mode", "enhanced", "--renderer", "gpu"}).scene_rendering == SceneRendering::spatial,
                "A fresh GPU launch must still select mesh terrain");
        std::filesystem::create_directory(directory);
        const auto legacy = directory / "host-preferences.cfg";
        const std::string v1 = "version=1\nscene-renderer=native\nvolume-music=35\n";
        write(legacy, v1);
        require(preferences.read().scene_rendering == SceneRendering::native, "Legacy renderer choice lost");
        const auto voxel = preferences.resolve({"--mode", "enhanced", "--scene-renderer", "voxel",
                                                "--voxel-water", "ripples", "--voxel-scale", "75"});
        preferences.write(voxel);
        require(text(legacy) == v1 && preferences.read().volume.music == 35 && preferences.read().voxel_scale == 75,
                "Migration must preserve the legacy player file and import audio settings");
        require(preferences.read().scene_rendering == voxel.scene_rendering &&
                voxel.scene_rendering == SceneRendering::voxel,
                "Voxel terrain must survive a profile restart without selecting another renderer");
        require(defaults.voxel_water == VoxelWater::original && preferences.read().voxel_water == VoxelWater::ripples,
                "Water should be opt-in and persist in enhanced profiles");
        const auto original_water = preferences.resolve({"--mode", "enhanced", "--voxel-water", "original"});
        preferences.write(original_water);
        require(preferences.read().voxel_water == VoxelWater::original, "Original water override did not persist");
        bool gpu_rejected = false;
        try { preferences.resolve({"--mode", "enhanced", "--renderer", "gpu"}); }
        catch (const std::invalid_argument&) { gpu_rejected = true; }
        require(gpu_rejected, "Voxel terrain must not silently ignore a GPU requirement");
        const auto configured = preferences.resolve({"--mode", "enhanced", "--bind", "flight.a=target",
            "--bind", "flight.x=fire", "--bind", "flight.lefttrigger=settings", "--bind", "menu.b=accept",
            "--steer-x", "rightx", "--steer-y", "righty", "--stick-deadzone", "4000",
            "--stick-sensitivity", "150", "--invert-y", "on", "--scale", "linear",
            "--scene-renderer", "native", "--interpolation", "off", "--cockpit-scale", "nearest", "--cockpit", "flat", "--renderer", "cpu", "--aspect", "original", "--axis-calibration", "leftx=-28000,1700,30000",
            "--button-prompts", "on", "--volume-master", "75", "--volume-music", "40", "--volume-effects", "90"});
        preferences.write(configured);
        const auto path = directory / "host-preferences-v2.cfg";
        const auto original = text(path);
        for (const char* name : {"COMANCHE.NAM", "COMANCHE.MNU", "COMANCHE.CFG"}) { write(directory / name, name); }
        const HostPreferences restarted(directory);
        const auto loaded = restarted.resolve({"--mode", "enhanced"});
        require(loaded.bindings.menu == configured.bindings.menu && loaded.bindings.flight == configured.bindings.flight &&
                loaded.bindings.triggers == configured.bindings.triggers && loaded.bindings.horizontal == ControllerAxis::rightx &&
                loaded.bindings.vertical == ControllerAxis::righty && loaded.controller.deadzone == 4000 &&
                loaded.controller.sensitivity == 150 && loaded.controller.pitch == PitchDirection::inverted &&
                loaded.renderer == DesktopRenderer::cpu && loaded.aspect == ViewAspect::original &&
                loaded.scaling == ImageScaling::linear && loaded.scene_rendering == SceneRendering::native &&
                loaded.interpolation == CameraInterpolation::disabled && loaded.cockpit_scaling == CockpitScaling::nearest && loaded.cockpit == CockpitPresentation::flat,
                "Restart must restore bindings, axes, tuning and presentation preferences");
        require(loaded.volume.master == 75 && loaded.volume.music == 40 && loaded.volume.effects == 90 &&
                    restarted.resolve({"--mode", "enhanced", "--volume-music", "0"}).volume.master == 75 &&
                    restarted.resolve({"--mode", "enhanced", "--volume-music", "0"}).volume.music == 0,
                "Independent audio gains must survive restart and merge explicit CLI overrides");
        require(loaded.calibration.axes[0].minimum == -28000 && loaded.calibration.axes[0].center == 1700 &&
                loaded.calibration.axes[0].maximum == 30000 && loaded.prompts == ButtonPrompts::enabled,
                "Calibration and button prompt preferences must survive restart");
        require(restarted.resolve({}).input == InputProfile::faithful &&
                restarted.resolve({}).controller.deadzone == ControllerTuning{}.deadzone,
                "Enhanced preferences must retain the explicit enhanced launch boundary");
        auto overridden = restarted.resolve({"--mode", "enhanced", "--stick-sensitivity", "120", "--bind", "flight.a=none"});
        require(overridden.controller.sensitivity == 120 && overridden.controller.deadzone == 4000 &&
                overridden.bindings.flight[static_cast<std::size_t>(ControllerButton::a)] == HostAction::none &&
                overridden.bindings.flight[static_cast<std::size_t>(ControllerButton::x)] == HostAction::fire,
                "CLI overrides must merge with saved bindings and support unbinding");
        preferences.write(overridden);
        require(text(directory / "host-preferences-v2.cfg.bak") == original, "Replacing preferences must retain the prior complete file");
        const auto replacement = text(path);
        preferences.write(preferences.read());
        require(text(path) == replacement && text(directory / "host-preferences-v2.cfg.bak") == original,
                "An unchanged preference launch must preserve its existing backup");

        for (const auto& arguments : std::vector<std::vector<std::string>>{
                {"--mode", "enhanced", "--voxel-scale", "74"}, {"--volume-master", "50"}, {"--mode", "enhanced", "--volume-music", "101"},
                {"--mode", "enhanced", "--volume-effects", "-1"}, {"--mode", "enhanced", "--volume-master", "1.5"},
                {"--bind", "flight.a=fire"}, {"--mode", "enhanced", "--bind", "a=fire"},
                {"--mode", "enhanced", "--bind", "flight.a=accept"}, {"--mode", "enhanced", "--bind", "menu.a=fire"},
                {"--mode", "enhanced", "--bind", "menu.lefttrigger=accept"}, {"--mode", "enhanced", "--bind", "flight.missing=fire"},
                {"--mode", "enhanced", "--bind", "flight.a=missing"}, {"--mode", "enhanced", "--steer-x", "triggerleft"},
                {"--cockpit-scale", "sharp"}, {"--mode", "enhanced", "--cockpit-scale", "smooth"}}) {
            bool rejected = false;
            try { preferences.resolve(arguments); } catch (const std::invalid_argument&) { rejected = true; }
            require(rejected && text(path) == replacement, "Invalid bindings must preserve the saved preferences");
        }
        for (const std::string invalid : {"version=3\n", "stick-deadzone=4\n", "version=2\nunknown=1\n",
                "version=2\nmode=enhanced\n", "version=2\nstick-deadzone=-1\n", "version=2\nbind.flight.a=up\n",
                "version=2\ncontroller-mappings=\"open\n", "version=2\ncontroller-mappings=\"file\" extra\n"}) {
            write(path, invalid);
            bool rejected = false;
            try { preferences.resolve({"--mode", "enhanced"}); } catch (const std::invalid_argument&) { rejected = true; }
            require(rejected && text(path) == invalid && preferences.resolve({}).input == InputProfile::faithful,
                    "Malformed enhanced preferences must remain intact and preserve faithful startup");
        }
        write(path, "version=2\nscale=integer\n");
        const auto upgraded = preferences.read();
        require(upgraded.volume.master == maximum_volume && upgraded.volume.music == maximum_volume &&
                upgraded.volume.effects == maximum_volume && upgraded.renderer == DesktopRenderer::automatic && upgraded.aspect == ViewAspect::profile_default,
                "Older preference files must acquire desktop defaults without losing existing controls");
        require(preferences.resolve({"--mode", "enhanced", "--renderer", "gpu", "--aspect", "widescreen"}).renderer == DesktopRenderer::gpu,
                "Explicit renderer and aspect must override older preferences");
        const std::string manual = "# Personal controls\r\nversion = 2\r\ncontroller-mappings = maps/gamepad.txt\r\nbind.flight.a = fire\r\n";
        write(path, manual);
        const auto relative = preferences.read();
        require(relative.controller_mappings == std::filesystem::absolute(directory / "maps/gamepad.txt").lexically_normal().string(),
                "Mapping paths in preferences must resolve relative to the native profile");
        preferences.write(relative);
        require(text(path) == manual, "Equivalent manual preferences must preserve comments and line endings");
        auto quoted = relative;
        quoted.controller_mappings = std::filesystem::absolute(directory / "maps folder/gamepad .txt").lexically_normal().string();
        preferences.write(quoted);
        require(preferences.read().controller_mappings == quoted.controller_mappings,
                "Quoted mapping paths must preserve spaces and native path separators");
#ifndef _WIN32
        quoted.controller_mappings = std::filesystem::absolute(directory / "mapping \"quoted\"\nfile ").string();
        preferences.write(quoted);
        require(preferences.read().controller_mappings == quoted.controller_mappings,
                "Quoted POSIX mapping paths must preserve quotes, line breaks and trailing spaces");
#endif
        const auto cleared = preferences.resolve({"--mode", "enhanced", "--controller-mappings", ""});
        require(cleared.controller_mappings.empty(), "An empty mapping override must restore the built-in SDL2 mappings");
        preferences.write(cleared);

        const auto retained = text(path);
        const auto backup = directory / "host-preferences-v2.cfg.bak";
        std::filesystem::remove(backup);
        std::filesystem::create_directory(backup);
        bool failed = false;
        try { preferences.write(configured); } catch (const std::filesystem::filesystem_error&) { failed = true; }
        require(failed && text(path) == retained && preferences.read().input == InputProfile::enhanced,
                "A failed staged save must retain a complete readable preference file");
        std::filesystem::remove(backup);
        preferences.write(configured);
        for (const auto& entry : std::filesystem::directory_iterator(directory)) {
            require(entry.path().filename().string().find(".pending-") == std::string::npos,
                    "Completed and failed saves must release their private staging files");
        }
        for (const char* name : {"COMANCHE.NAM", "COMANCHE.MNU", "COMANCHE.CFG"}) {
            require(text(directory / name) == name, "Host preferences must preserve the original-format profile records");
        }
        std::cout << "Controller bindings, preference restart, overrides and staged saves passed\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
