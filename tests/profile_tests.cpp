#include "profile.hpp"
#include "settings_profile.hpp"

#include <chrono>
#include <iostream>

namespace {
namespace fs = std::filesystem;
using Bytes = std::vector<std::uint8_t>;

void require(bool condition, const char* message) {
    if (!condition) { throw std::runtime_error(message); }
}

class Directory {
public:
    const fs::path path = fs::temp_directory_path() /
        ("opencomanche-profile-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    Directory() {
        require(fs::create_directory(path), "Profile tests need a fresh directory");
    }
    ~Directory() {
        std::error_code ignored;
        fs::remove_all(path, ignored);
    }
};

Bytes read_bytes(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);
    require(bool(input), "Cannot read saved profile fixture");
    return {std::istreambuf_iterator<char>(input), {}};
}

template<class Profile>
void exercise(const char* filename, std::size_t size) {
    const Directory fixture;
    const Profile profile(fixture.path);
    const auto path = fixture.path / filename;
    const auto backup = fixture.path / (std::string(filename) + ".bak");
    const Bytes first(size, 1), second(size, 2), third(size, 3);
    require(profile.read().empty(), "Fresh profile should have no record");
    profile.write(first);
    require(profile.read() == first && !fs::exists(backup), "Initial save must create only the live record");

    // A link observes the old file even after the live name is replaced.
    const auto snapshot = fixture.path / "snapshot";
    std::error_code link_error;
    fs::create_hard_link(path, snapshot, link_error);
    profile.write(second);
    require(Profile(fixture.path).read() == second && read_bytes(backup) == first,
            "Restart must load the new record and preserve the exact previous record");
    if (!link_error) {
        require(read_bytes(snapshot) == first, "Saving must replace the live file without truncating it in place");
    }

    fs::remove(backup);
    fs::create_directory(backup);
    bool failed = false;
    try { profile.write(third); } catch (const std::runtime_error&) { failed = true; }
    require(failed && profile.read() == second, "Backup failure must leave the live record readable");
    fs::remove(backup);
    profile.write(third);
    require(profile.read() == third && read_bytes(backup) == second, "Retry must back up the last successful save");
    fs::resize_file(path, size - 1);
    failed = false;
    try { profile.write(first); } catch (const std::exception&) { failed = true; }
    require(failed && fs::file_size(path) == size - 1 && read_bytes(backup) == second,
            "A truncated live record must never displace the last valid backup");
    for (const auto& entry : fs::directory_iterator(fixture.path)) {
        require(!entry.is_directory(), "A completed or failed save left staging files");
    }
}
}

int main() {
    try {
        exercise<comanchecd::host::PilotProfile>("COMANCHE.NAM", comanchecd::pilot_record_bytes);
        exercise<comanchecd::host::SettingsProfile>("COMANCHE.MNU", comanchecd::MenuSettings::record_bytes);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
