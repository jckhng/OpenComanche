#pragma once

#include <array>
#include <limits>
#include <memory>

namespace comanchecd {
struct SpatialFrame;
namespace host {
inline constexpr std::array<unsigned, 3> voxel_scales{50, 75, 100};
inline constexpr unsigned full_voxel_scale = voxel_scales.back();
void validate_voxel_scale(unsigned percent);
enum class VoxelWater { original, ripples };
struct SpatialImage;
struct CameraView;
class CameraProjection;
namespace spatial_draw { struct Colors; }

// Own the worker lifetime on the presentation side of the session boundary.
class VoxelTerrain {
public:
    explicit VoxelTerrain(VoxelWater water);
    ~VoxelTerrain();
    void draw(SpatialImage& image, const SpatialFrame& frame, const CameraView& view,
              const CameraProjection& projection, const spatial_draw::Colors& colors,
              double minimum_height = -std::numeric_limits<double>::infinity());
private:
    class Workers;
    std::unique_ptr<Workers> workers_;
    VoxelWater water_;
};
}
}
