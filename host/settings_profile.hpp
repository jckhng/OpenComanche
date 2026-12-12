#pragma once

#include "profile_save.hpp"

#include "comanchecd/options.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace comanchecd::host {
class SettingsProfile {
public:
    explicit SettingsProfile(std::filesystem::path directory) : directory_(std::move(directory)) {}
    std::vector<std::uint8_t> read() const {
        const auto path = directory_ / filename;
        if (!std::filesystem::exists(path)) {
            return {};
        }
        std::ifstream input(path, std::ios::binary);
        if (!input) {
            throw std::runtime_error("Cannot read native menu settings");
        }
        return MenuSettings({std::istreambuf_iterator<char>(input), {}}).record();
    }
    void write(const std::vector<std::uint8_t>& record) const {
        const MenuSettings checked(record);
        if (std::filesystem::exists(directory_ / filename)) {
            read(); // Validate the previous record before rotating the backup.
        }
        detail::save_profile(directory_, filename, reinterpret_cast<const char*>(checked.record().data()),
                             checked.record().size());
    }

private:
    static constexpr const char* filename = "COMANCHE.MNU";
    std::filesystem::path directory_;
};
} // namespace comanchecd::host
