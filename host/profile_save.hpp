#pragma once

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <system_error>

namespace comanchecd::host::detail {
// A private sibling directory keeps both staged files on the destination filesystem.
class PendingSave {
public:
    explicit PendingSave(const std::filesystem::path& parent, const char* name) {
        static std::atomic<unsigned> counter{0};
        constexpr unsigned maximum_attempts = 32;
        for (unsigned attempt = 0; attempt < maximum_attempts; ++attempt) {
            const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
            directory_ = parent / (std::string(name) + ".pending-" + std::to_string(stamp) + "-" + std::to_string(counter++));
            if (std::filesystem::create_directory(directory_)) { return; }
        }
        throw std::runtime_error("Cannot create a unique profile staging directory");
    }
    PendingSave(const PendingSave&) = delete;
    PendingSave& operator=(const PendingSave&) = delete;
    ~PendingSave() {
        std::error_code ignored;
        std::filesystem::remove(file(), ignored);
        std::filesystem::remove(backup(), ignored);
        std::filesystem::remove(directory_, ignored);
    }
    std::filesystem::path file() const { return directory_ / "record"; }
    std::filesystem::path backup() const { return directory_ / "backup"; }
private:
    std::filesystem::path directory_;
};

inline void save_profile(const std::filesystem::path& directory, const char* filename,
                         const char* data, std::size_t size) {
    std::filesystem::create_directories(directory);
    const auto path = directory / filename;
    const PendingSave pending(directory, filename);
    std::ofstream output(pending.file(), std::ios::binary);
    output.write(data, static_cast<std::streamsize>(size));
    output.close();
    if (!output) {
        throw std::runtime_error(std::string("Cannot save ") + filename);
    }
    if (std::filesystem::exists(path)) {
        std::filesystem::copy_file(path, pending.backup());
        std::filesystem::rename(pending.backup(), directory / (std::string(filename) + ".bak"));
    }
    std::filesystem::rename(pending.file(), path);
}
} // namespace comanchecd::host::detail
