#include "sdl_host.hpp"
#include "host_preferences.hpp"
#include "launch_options.hpp"
#include "session_app.hpp"
#include "presentation_loop.hpp"
#include <iostream>

int main(int argc, char** argv) {
    try {
        constexpr const char* usage =
            "comanche_enhanced INSTALLATION PAYLOAD_DIRECTORY PROFILE_DIRECTORY"
            " [--controller-mappings FILE] [--bind menu.CONTROL=ACTION|flight.CONTROL=ACTION]"
            " [--steer-x none|leftx|lefty|rightx|righty] [--steer-y none|leftx|lefty|rightx|righty]"
            " [--stick-deadzone 0..32766] [--stick-sensitivity 1..400] [--invert-y on|off]"
            " [--scale nearest|linear|integer] [--renderer auto|gpu|cpu] [--aspect original|widescreen]"
            " [--scene-renderer native|spatial|voxel] [--voxel-scale 50|75|100] [--voxel-water original|ripples] [--interpolation on|off]"
            " [--cockpit-scale nearest|sharp] [--cockpit flat|spatial]"
            " [--fps auto|unlimited|15..1000] [--vsync on|off]"
            " [--window-size WIDTHxHEIGHT] [--window-position X,Y]"
            " [--window-mode windowed|maximized|fullscreen]"
            " [--axis-calibration AXIS=MINIMUM,CENTER,MAXIMUM] [--button-prompts auto|on|off]"
            " [--volume-master 0..100] [--volume-music 0..100] [--volume-effects 0..100]";
        if (argc == 2 && std::string(argv[1]) == "--help") {
            std::cout << usage << "\nEnhanced SDL2 desktop controls and rendering.\nCtrl+F3 controller settings | Ctrl+F4 audio settings | Ctrl+F5 graphics.\n";
            return 0;
        }
        if (argc < 4) { throw std::invalid_argument(usage); }
        using namespace comanchecd::host;
        const HostPreferences preferences(std::filesystem::absolute(argv[3]).lexically_normal());
        const auto options = preferences.resolve(launch_arguments(Application::enhanced, {argv + 4, argv + argc}));
        run_session_app(argv[1], argv[2], argv[3], [&] {
            return std::make_unique<SdlFlightHost>(options, [&](const SdlHostOptions& updated) {
                preferences.write(updated);
            });
        }, [](comanchecd::GameSession& session, FlightHost& host) {
            run_presentation(host, [&](FlightHost& simulation) { run_session(session, simulation); });
        });
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
