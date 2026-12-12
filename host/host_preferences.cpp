#include "host_preferences.hpp"
#include "profile_save.hpp"

#include <fstream>
#include <iterator>
#include <sstream>

namespace comanchecd::host {
namespace {
constexpr const char* legacy_file = "host-preferences.cfg";
constexpr const char* preferences_file = "host-preferences-v2.cfg";
constexpr const char* preferences_version = "2";

std::string trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r");
    if (first == std::string::npos) { return {}; }
    return value.substr(first, value.find_last_not_of(" \t\r") - first + 1);
}

std::string read_text(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) { throw std::runtime_error("Cannot read host preferences (" + path.string() + ")"); }
    const std::string result{std::istreambuf_iterator<char>(input), {}};
    if (input.bad()) { throw std::runtime_error("Cannot finish reading host preferences"); }
    return result;
}

std::string mapping_value(const std::string& value) {
    if (value.empty() || value.front() != '"') { return value; }
    std::string result;
    for (std::size_t index = 1; index < value.size(); ++index) {
        auto code = value[index];
        if (code == '"') {
            if (index + 1 != value.size()) { throw std::invalid_argument("Unexpected text after quoted mapping path"); }
            return result;
        }
        if (code == '\\') {
            if (++index == value.size()) { break; }
            code = value[index];
            switch (code) {
            case 'n': code = '\n'; break;
            case 'r': code = '\r'; break;
            case 't': code = '\t'; break;
            case '\\': case '"': break;
            default: throw std::invalid_argument("Invalid mapping path escape");
            }
        }
        result.push_back(code);
    }
    throw std::invalid_argument("Unterminated quoted mapping path");
}

std::string quote_mapping(const std::string& path) {
    std::string result = "\"";
    for (const auto code : path) {
        switch (code) {
        case '\\': result += "\\\\"; break;
        case '"': result += "\\\""; break;
        case '\n': result += "\\n"; break;
        case '\r': result += "\\r"; break;
        case '\t': result += "\\t"; break;
        default: result.push_back(code); break;
        }
    }
    return result + '"';
}

SdlHostOptions parse_preferences(const std::string& text, const std::filesystem::path& directory, const std::string& version) {
    SdlHostOptions options;
    options.input = InputProfile::enhanced;
    std::istringstream input(text);
    std::string line;
    bool version_seen = false;
    unsigned number = 0;
    while (std::getline(input, line)) {
        ++number;
        line = trim(line);
        if (line.empty() || line.front() == '#') { continue; }
        const auto equal = line.find('=');
        if (equal == std::string::npos) { throw std::invalid_argument("Missing '=' in host preferences at line " + std::to_string(number)); }
        const auto key = trim(line.substr(0, equal));
        auto value = trim(line.substr(equal + 1));
        if (key == "version") {
            if (version_seen || value != version) { throw std::invalid_argument("Unsupported or duplicate host preferences version"); }
            version_seen = true;
            continue;
        }
        if (key == "mode") { throw std::invalid_argument("Select the input mode on the command line"); }
        try {
            if (key == "controller-mappings") { value = mapping_value(value); }
            if (key.compare(0, 12, "calibration.") == 0) {
                options = parse_sdl_options({"--axis-calibration", key.substr(12) + "=" + value}, options);
                continue;
            }
            options = key.compare(0, 5, "bind.") == 0 ?
                parse_sdl_options({"--bind", key.substr(5) + "=" + value}, options) :
                parse_sdl_options({"--" + key, value}, options);
        } catch (const std::invalid_argument& error) {
            throw std::invalid_argument("Host preferences line " + std::to_string(number) + ": " + error.what());
        }
    }
    if (!version_seen) { throw std::invalid_argument("Host preferences require version=" + version); }
    if (!options.controller_mappings.empty()) {
        auto path = std::filesystem::path(options.controller_mappings);
        if (path.is_relative()) { path = directory / path; }
        options.controller_mappings = std::filesystem::absolute(path).lexically_normal().string();
    }
    return options;
}

SdlHostOptions load(const std::filesystem::path& directory, SceneRendering initial) {
    const auto path = directory / preferences_file;
    if (std::filesystem::exists(path)) {
        return parse_preferences(read_text(path), directory, preferences_version);
    }
    const auto legacy = directory / legacy_file;
    if (std::filesystem::exists(legacy)) {
        return parse_preferences(read_text(legacy), directory, "1");
    }
    SdlHostOptions options;
    options.input = InputProfile::enhanced;
    options.scene_rendering = initial;
    return options;
}

std::string serialize(const SdlHostOptions& options) {
    if (options.input != InputProfile::enhanced) { throw std::invalid_argument("Host preferences require enhanced mode"); }
    validate_volume(options.volume);
    validate_frame_limit(options.frame_limit);
    validate_window_placement(options.window);
    if (options.pacing != DisplayPacing::vertical_sync && options.pacing != DisplayPacing::immediate) {
        throw std::invalid_argument("Invalid display pacing preference");
    }
    validate_controller_calibration(options.calibration);
    if (options.prompts != ButtonPrompts::automatic && options.prompts != ButtonPrompts::enabled &&
            options.prompts != ButtonPrompts::disabled) {
        throw std::invalid_argument("Invalid button prompt preference");
    }
    validate_controller_tuning(options.controller);
    validate_controller_bindings(options.bindings);
    std::ostringstream output;
    output << "version=" << preferences_version << '\n'
        << "stick-deadzone=" << options.controller.deadzone << '\n'
        << "stick-sensitivity=" << options.controller.sensitivity << '\n'
        << "invert-y=" << (options.controller.pitch == PitchDirection::inverted ? "on" : "off") << '\n';
    if (!options.controller_mappings.empty()) {
        const auto path = std::filesystem::absolute(options.controller_mappings).lexically_normal().string();
        output << "controller-mappings=" << quote_mapping(path) << '\n';
    }
    output << "fps=" << frame_limit_name(options.frame_limit) << '\n'
        << "vsync=" << (options.pacing == DisplayPacing::vertical_sync ? "on" : "off") << '\n'
        << "window-mode=" << window_mode_name(options.window.mode) << '\n';
    if (options.window.width != 0) {
        output << "window-size=" << options.window.width << 'x' << options.window.height << '\n';
    }
    if (options.window.position) {
        output << "window-position=" << options.window.position->x << ',' << options.window.position->y << '\n';
    }
    output << "button-prompts=" << (options.prompts == ButtonPrompts::automatic ? "auto" :
        options.prompts == ButtonPrompts::enabled ? "on" : "off") << '\n';
    for (std::size_t axis = 0; axis < options.calibration.axes.size(); ++axis) {
        output << "calibration." << axis_name(static_cast<ControllerAxis>(axis + 1)) << '='
            << axis_calibration_name(options.calibration.axes[axis]) << '\n';
    }
    output << "volume-master=" << options.volume.master << '\n'
        << "volume-music=" << options.volume.music << '\n'
        << "volume-effects=" << options.volume.effects << '\n';
    switch (options.renderer) {
    case DesktopRenderer::automatic: output << "renderer=auto\n"; break;
    case DesktopRenderer::gpu: output << "renderer=gpu\n"; break;
    case DesktopRenderer::cpu: output << "renderer=cpu\n"; break;
    default: throw std::invalid_argument("Invalid desktop renderer preference");
    }
    switch (options.aspect) {
    case ViewAspect::profile_default: case ViewAspect::widescreen: output << "aspect=widescreen\n"; break;
    case ViewAspect::original: output << "aspect=original\n"; break;
    default: throw std::invalid_argument("Invalid desktop aspect preference");
    }
    switch (options.scaling) {
    case ImageScaling::profile_default: case ImageScaling::integer: output << "scale=integer\n"; break;
    case ImageScaling::nearest: output << "scale=nearest\n"; break;
    case ImageScaling::linear: output << "scale=linear\n"; break;
    default: throw std::invalid_argument("Invalid host scaling preference");
    }
    switch (options.scene_rendering) {
    case SceneRendering::native: output << "scene-renderer=native\n"; break;
    case SceneRendering::spatial: output << "scene-renderer=spatial\n"; break;
    case SceneRendering::voxel: output << "scene-renderer=voxel\n"; break;
    default: throw std::invalid_argument("Invalid host scene renderer preference");
    }
    validate_voxel_scale(options.voxel_scale);
    output << "voxel-scale=" << options.voxel_scale << '\n';
    if (options.voxel_water == VoxelWater::ripples) {
        output << "voxel-water=ripples\n";
    } else if (options.voxel_water != VoxelWater::original) {
        throw std::invalid_argument("Invalid voxel water preference");
    }
    if (options.interpolation != CameraInterpolation::enabled && options.interpolation != CameraInterpolation::disabled) {
        throw std::invalid_argument("Invalid host interpolation preference");
    }
    if (options.cockpit_scaling != CockpitScaling::nearest && options.cockpit_scaling != CockpitScaling::sharp) {
        throw std::invalid_argument("Invalid cockpit scaling preference");
    }
    if (options.cockpit != CockpitPresentation::flat && options.cockpit != CockpitPresentation::spatial) {
        throw std::invalid_argument("Invalid cockpit presentation preference");
    }
    output << "interpolation=" << (options.interpolation == CameraInterpolation::enabled ? "on" : "off") << '\n'
        << "cockpit-scale=" << (options.cockpit_scaling == CockpitScaling::sharp ? "sharp" : "nearest") << '\n'
        << "cockpit=" << (options.cockpit == CockpitPresentation::spatial ? "spatial" : "flat") << '\n'
        << "steer-x=" << axis_name(options.bindings.horizontal) << '\n'
        << "steer-y=" << axis_name(options.bindings.vertical) << '\n';
    for (std::size_t button = 0; button < controller_button_count; ++button) {
        output << "bind.menu." << button_name(button) << '=' << action_name(options.bindings.menu[button]) << '\n'
            << "bind.flight." << button_name(button) << '=' << action_name(options.bindings.flight[button]) << '\n';
    }
    output << "bind.flight.lefttrigger=" << action_name(options.bindings.triggers[0]) << '\n'
        << "bind.flight.righttrigger=" << action_name(options.bindings.triggers[1]) << '\n';
    return output.str();
}
}

HostPreferences::HostPreferences(std::filesystem::path directory) : directory_(std::move(directory)) {}

SdlHostOptions HostPreferences::read() const {
    return load(directory_, SceneRendering::voxel);
}

SdlHostOptions HostPreferences::resolve(const std::vector<std::string>& arguments) const {
    auto options = parse_sdl_options(arguments);
    if (options.input == InputProfile::enhanced) {
        const auto initial = options.renderer == DesktopRenderer::gpu ? SceneRendering::spatial : SceneRendering::voxel;
        options = parse_sdl_options(arguments, load(directory_, initial));
    }
    return options;
}

void HostPreferences::write(const SdlHostOptions& options) const {
    const auto text = serialize(options);
    const auto path = directory_ / preferences_file;
    if (std::filesystem::exists(path) && serialize(read()) == text) { return; }
    detail::save_profile(directory_, preferences_file, text.data(), text.size());
}
}
