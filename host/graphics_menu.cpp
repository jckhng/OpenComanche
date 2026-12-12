#include "graphics_menu.hpp"
#include <algorithm>
#include <utility>

namespace comanchecd::host {
namespace {
template<class T, std::size_t N>
T cycle(const std::array<T, N>& values, T current, int step) {
    const auto index = std::find(values.begin(), values.end(), current) - values.begin();
    return values[(index + step + N) % N];
}
} // namespace

void GraphicsMenu::command(ControllerMenuCommand command) {
    using Command = ControllerMenuCommand;
    constexpr auto count = unsigned(Row::count);
    if (command == Command::back || command == Command::close) {
        close_ = true;
        return;
    }
    if (command == Command::up || command == Command::down) {
        row_ = Row((unsigned(row_) + (command == Command::up ? count - 1 : 1)) % count);
        return;
    }
    if (command != Command::left && command != Command::right && command != Command::accept) {
        return;
    }
    const int step = command == Command::left ? -1 : 1;
    constexpr std::array scenes{SceneRendering::voxel, SceneRendering::spatial, SceneRendering::native};
    message_.clear();
    switch (row_) {
    case Row::renderer:
        staged_.scene_rendering = cycle(scenes, staged_.scene_rendering, step);
        staged_.renderer = DesktopRenderer::automatic;
        break;
    case Row::aspect:
        staged_.aspect = staged_.aspect == ViewAspect::original ? ViewAspect::widescreen : ViewAspect::original;
        break;
    case Row::scale:
    case Row::water:
        if (staged_.scene_rendering != SceneRendering::voxel) {
            message_ = "SELECT VOXEL HD TO EDIT THIS SETTING";
            return;
        }
        if (row_ == Row::scale) {
            staged_.voxel_scale = cycle(voxel_scales, staged_.voxel_scale, step);
        } else {
            staged_.voxel_water = staged_.voxel_water == VoxelWater::original ? VoxelWater::ripples : VoxelWater::original;
        }
        break;
    case Row::fps:
        staged_.frame_limit = step_frame_limit(staged_.frame_limit, step);
        break;
    case Row::vsync:
        staged_.pacing = staged_.pacing == DisplayPacing::vertical_sync ?
            DisplayPacing::immediate : DisplayPacing::vertical_sync;
        break;
    case Row::apply:
        if (command == Command::accept) { apply_ = true; }
        break;
    case Row::close:
        if (command == Command::accept) { close_ = true; }
        break;
    case Row::count:
        break;
    }
}

bool GraphicsMenu::take_apply_request() {
    return std::exchange(apply_, false);
}

void GraphicsMenu::apply_to(SdlHostOptions& options) const {
    options.scene_rendering = staged_.scene_rendering;
    options.renderer = staged_.renderer;
    options.aspect = staged_.aspect;
    options.voxel_scale = staged_.voxel_scale;
    options.voxel_water = staged_.voxel_water;
    options.frame_limit = staged_.frame_limit;
    options.pacing = staged_.pacing;
}

void GraphicsMenu::save_result(const std::string& error) {
    message_ = error.empty() ? "SAVED. RESTART FOR RENDERER OR ASPECT CHANGES" : "SAVE FAILED. RETRY APPLY";
}

CockpitImage GraphicsMenu::image() const {
    auto image = ui_image();
    ui_rectangle(image, 8, 8, 304, 28, UiColor::panel);
    ui_text(image, 16, 12, "ENHANCED GRAPHICS", UiColor::accent);
    ui_text(image, 16, 24, "PAUSED - RENDERER AND ASPECT REQUIRE RESTART");
    const bool voxel = staged_.scene_rendering == SceneRendering::voxel;
    const std::array<const char*, unsigned(Row::count)> labels{
        "RENDERER", "ASPECT", "VOXEL WORLD SCALE", "RIVER WATER", "FPS LIMIT", "VSYNC", "APPLY AND SAVE", "CLOSE"};
    const std::array<std::string, unsigned(Row::apply)> values{
        voxel ? "VOXEL HD" : staged_.scene_rendering == SceneRendering::native ? "INDEXED" : "MESH",
        staged_.aspect == ViewAspect::original ? "ORIGINAL 4:3" : "WIDESCREEN",
        voxel ? std::to_string(staged_.voxel_scale) + "%" : "-",
        !voxel ? "-" : staged_.voxel_water == VoxelWater::original ? "ORIGINAL" : "RIPPLES",
        frame_limit_name(staged_.frame_limit),
        staged_.pacing == DisplayPacing::vertical_sync ? "ON" : "OFF"};
    for (unsigned i = 0; i < labels.size(); ++i) {
        const int y = 47 + i * 20;
        const bool selected = i == unsigned(row_);
        if (selected) {
            ui_rectangle(image, 10, y - 5, 300, 17, UiColor::panel);
        }
        ui_text(image, 16, y, labels[i], selected ? UiColor::accent : UiColor::text);
        if (i < values.size()) {
            ui_text(image, 191, y, values[i]);
        }
    }
    ui_text(image, 16, 210, message_.empty() ? "LEFT / RIGHT TO CHANGE   ESC CANCELS UNSAVED" : message_, UiColor::warning);
    ui_text(image, 16, 226, "ARROWS / D-PAD   ENTER / A   ESC / B");
    return image;
}
} // namespace comanchecd::host
