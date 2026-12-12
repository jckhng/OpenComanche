#pragma once

#include "profile_save.hpp"

#include "comanchecd/pilot.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>

namespace comanchecd::host {
class PilotProfile {
public:
    explicit PilotProfile(std::filesystem::path directory) : directory_(std::move(directory)) {}

    std::vector<std::uint8_t> read() const {
        const auto path = directory_ / filename;
        if (!std::filesystem::exists(path)) {
            return {};
        }
        if (std::filesystem::file_size(path) != pilot_record_bytes) {
            throw std::runtime_error("Invalid native pilot profile size");
        }
        std::ifstream input(path, std::ios::binary);
        if (!input) {
            throw std::runtime_error("Cannot open native pilot profile");
        }
        return {std::istreambuf_iterator<char>(input), {}};
    }

    void write(const std::vector<std::uint8_t>& record) const {
        if (record.size() != pilot_record_bytes) {
            throw std::invalid_argument("Invalid native pilot record");
        }
        if (std::filesystem::exists(directory_ / filename)) {
            read(); // Validate the previous record before rotating the backup.
        }
        detail::save_profile(directory_, filename, reinterpret_cast<const char*>(record.data()), record.size());
    }

private:
    static constexpr const char* filename = "COMANCHE.NAM";
    std::filesystem::path directory_;
};
} // namespace comanchecd::host
