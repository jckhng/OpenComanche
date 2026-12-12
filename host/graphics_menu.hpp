#pragma once

#include "host_ui.hpp"
#include "sdl_host.hpp"

namespace comanchecd::host {
class GraphicsMenu {
public:
    explicit GraphicsMenu(const SdlHostOptions& current) : staged_(current) {}
    void command(ControllerMenuCommand command);
    bool close_requested() const { return close_; }
    bool take_apply_request();
    void apply_to(SdlHostOptions& options) const;
    void save_result(const std::string& error);
    CockpitImage image() const;

private:
    enum class Row { renderer, aspect, scale, water, fps, vsync, apply, close, count };
    SdlHostOptions staged_;
    Row row_ = Row::renderer;
    bool close_ = false, apply_ = false;
    std::string message_;
};
} // namespace comanchecd::host
