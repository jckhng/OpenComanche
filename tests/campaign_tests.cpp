#include "comanchecd/session.hpp"
#include "profile.hpp"

#include <iostream>
#include <stdexcept>

namespace {
using namespace comanchecd;
constexpr PilotKey enter{0x1c}, escape{0x01}, down{0x50}, edit{0x53};
constexpr std::uint8_t campaign_count = 10;
constexpr std::uint8_t last = missions_per_campaign - 1;

void require(bool condition, const char* message) {
    if (!condition) { throw std::runtime_error(message); }
}

MissionResult victory() {
    MissionResult result;
    result.completed = result.survived = true;
    result.message = DebriefMessage::success;
    result.score = 1000;
    return result;
}

void setbacks() {
    CampaignMissions campaign;
    campaign.missions.resize(missions_per_campaign);
    campaign.missions[last - 1].restricted = true;
    campaign.missions[last].restricted = true;
    campaign.missions[last].alternate_campaign = 1;
    PilotStorage pilots{std::vector<std::uint8_t>(pilot_record_bytes)};
    pilots.select(pilot_count - 1);
    auto finish = [&](std::uint8_t operation, std::uint8_t row, MissionResult result) {
        pilots.choose_campaign(pilots.selected(), operation);
        pilots.choose_mission(pilots.selected(), operation, row);
        pilots.record_result(result, campaign);
        return result.message;
    };
    finish(0, last - 1, victory());
    require(pilots.selected() == 0 && pilots.completed(0, 0, last - 1), "Rank change lost pilot progress");
    MissionResult abort;
    abort.survived = true;
    finish(0, last, abort);
    require(!pilots.completed(0, 0, last) && pilots.completed(0, 0, last - 1), "Abort changed progress");
    require(finish(0, last, {}) == DebriefMessage::setback && !pilots.completed(0, 0, last - 1),
            "A fatal loss before campaign completion must revoke restricted progress");
    finish(0, last - 1, victory());
    finish(0, last, victory());
    pilots = PilotStorage(pilots.record());
    finish(0, last, {});
    require(pilots.completed(0, 0, last) && pilots.completed(0, 0, last - 1),
            "Completed campaign must retain restricted progress after restart and loss");
    finish(1, last - 1, victory());
    require(finish(1, last, {}) == DebriefMessage::setback && !pilots.completed(0, 1, last - 1) &&
            pilots.completed(0, 0, last), "Campaign protection leaked across operations");
}

template<class Menu, class State>
void select(Menu& menu, State state, std::uint8_t row) {
    for (unsigned step = 0; step < missions_per_campaign && state().selection != row; ++step) {
        menu.consume(down);
    }
    require(state().selection == row, "Cannot reach menu selection");
    menu.consume(enter);
}

// Drive real campaign menus and saves with controlled results at the flight-return boundary.
void progress(const Installation& files, const std::filesystem::path& directory) {
    require(std::filesystem::create_directory(directory), "Use a fresh profile directory");
    const host::PilotProfile profile(directory);
    auto assets = files.load_frontend();
    require(assets.campaign_count == campaign_count, "Expected the complete CD campaign set");
    AudioEntry entry;
    entry.execution = AudioExecution::scheduled;
    MissionAudio audio(files.load_audio(), files.load_menu_music(), entry, AudioTracePolicy::discard);
    unsigned writes = 0;
    std::unique_ptr<Frontend> menu;
    const auto restart = [&] {
        const auto saved = profile.read();
        if (!saved.empty()) { assets.pilot_record = saved; }
        menu = std::make_unique<Frontend>(assets, [&](FrontendScene scene) {
            if (scene == FrontendScene::debrief_success) {
                return files.load_debrief(menu->mission_presentation().resources, scene, audio);
            }
            return files.load_picture(scene);
        }, [&](const auto& record) {
            profile.write(record);
            require(profile.read() == record, "Save changed pilot bytes");
            ++writes;
        }, FrontendObserver{}, [&](std::uint8_t campaign) { return files.load_missions(campaign); });
        menu->start();
        if (saved.empty()) {
            menu->consume(edit);
            menu->consume({0x1e});
            menu->consume(enter);
        } else {
            const PilotStorage pilots(saved);
            require(menu->state().selected_pilot == pilots.selected() &&
                    menu->state().campaign == pilots.campaign(pilots.selected()), "Restart lost pilot or campaign");
        }
        menu->consume(enter);
        require(menu->state().mode == FrontendMode::main, "Pilot must reach operations");
    };
    const auto state = [&] { return menu->state(); };
    restart();
    const PilotStorage initial(profile.read());
    const auto name = initial.name(initial.selected());
    for (std::uint8_t campaign = 0; campaign < campaign_count; ++campaign) {
        const auto catalog = files.load_missions(campaign);
        require(catalog.missions.size() == missions_per_campaign &&
                catalog.missions.back().alternate_campaign == campaign + 1, "Invalid final campaign marker");
        for (std::uint8_t row = 0; row <= last; ++row) {
            const auto before = writes;
            menu->consume(enter);
            select(*menu, state, campaign);
            require(menu->state().mode == FrontendMode::mission && menu->state().campaign == campaign &&
                    menu->state().selection == (row ? row - 1 : 0), "Mission cursor was not retained");
            for (std::uint8_t i = 0; i <= last; ++i) {
                const auto color = i < row ? 'b' : i > row && catalog.missions[i].restricted ? 'o' : 'g';
                require(menu->mission_presentation().colors[i] == color, "Unexpected mission lock or completion");
            }
            if (row == 0) {
                select(*menu, state, last);
                require(menu->state().request == FrontendRequest::mission_locked, "Final mission opened early");
                menu->open_requested_page();
                menu->consume(enter);
            }
            select(*menu, state, row);
            require(menu->state().mode == FrontendMode::briefing && menu->state().committed_mission == row,
                    "Available mission did not open the correct briefing");
            require(menu->consume(enter) == FrontendRequest::launch_mission && writes == before,
                    "Briefing must request launch without saving");
            menu->finish_mission(victory());
            require(writes == before + 1 && menu->state().mode == FrontendMode::debrief,
                    "Success debrief must save exactly once");
            audio.take_pending_audio();
            const PilotStorage saved(profile.read());
            const auto slot = saved.selected();
            require(saved.name(slot) == name && saved.campaign(slot) == campaign &&
                    saved.remembered_mission(slot, campaign) == row, "Saved pilot or mission changed");
            for (std::uint8_t c = 0; c < campaign_count; ++c) {
                for (std::uint8_t i = 0; i <= last; ++i) {
                    require(saved.completed(slot, c, i) == (c < campaign || (c == campaign && i <= row)),
                            "Unexpected pilot completion flag");
                }
            }
            menu->consume(escape);
            require(menu->state().mode == FrontendMode::main, "Debrief did not return to operations");
            if (row == last - 1 || row == last) {
                restart();
                require(profile.read() == saved.record(), "Restart mutated pilot bytes");
            }
        }
        std::cout << "Controlled campaign " << unsigned(campaign) << " passed" << std::endl;
    }
}

void aborts(const Installation& files, const std::filesystem::path& directory) {
    const host::PilotProfile profile(directory);
    const PilotStorage completed(profile.read());
    const auto name = completed.name(completed.selected());
    unsigned writes = 0;
    GameSession session(files, [&](const auto& record) {
        profile.write(record);
        ++writes;
    }, completed.record());
    const auto state = [&] { return session.menu_state(); };
    session.consume(enter);
    for (std::uint8_t campaign = 0; campaign < campaign_count; ++campaign) {
        for (std::uint8_t row = 0; row <= last; ++row) {
            const auto before = writes;
            session.consume(enter);
            select(session, state, campaign);
            select(session, state, row);
            require(state().mode == FrontendMode::briefing && state().campaign == campaign &&
                    state().committed_mission == row, "Completed mission failed to reopen");
            session.consume(enter);
            require(session.flying(), "Accepted briefing failed to launch");
            session.advance({}, {});
            session.render_audio(training_samples_per_tick);
            session.abort_mission();
            require(state().mode == FrontendMode::debrief && writes == before + 1,
                    "Abort must reach debrief and save once");
            const PilotStorage saved(profile.read());
            require(saved.name(saved.selected()) == name && saved.completed(saved.selected(), campaign, row),
                    "Abort lost the pilot or a completed mission");
            session.consume(escape);
            session.take_pending_audio();
            require(state().mode == FrontendMode::main, "Abort failed to return to operations");
        }
        std::cout << "Abort campaign " << unsigned(campaign) << " passed" << std::endl;
    }
}
}

int main(int argc, char** argv) {
    try {
        setbacks();
        if (argc != 1) {
            require(argc == 4, "Optional arguments: INSTALLATION PAYLOAD_DIRECTORY FRESH_PROFILE_DIRECTORY");
            const comanchecd::Installation files(argv[1], argv[2]);
            progress(files, argv[3]);
            aborts(files, argv[3]);
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
