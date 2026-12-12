#pragma once

#include <limits>
#include <memory>

namespace comanchecd {
struct SpatialFrame;
namespace host {
struct SpatialImage;
struct CameraView;
class CameraProjection;
namespace spatial_draw { struct Colors; }

// Own the worker lifetime on the presentation side of the session boundary.
class VoxelTerrain {
public:
    VoxelTerrain();
    ~VoxelTerrain();
    void draw(SpatialImage& image, const SpatialFrame& frame, const CameraView& view,
              const CameraProjection& projection, const spatial_draw::Colors& colors,
              double minimum_height = -std::numeric_limits<double>::infinity());
private:
    class Workers;
    std::unique_ptr<Workers> workers_;
};
}
}
