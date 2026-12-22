#pragma once

#include "app/grapher.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace jnumcalc {

// ---- Constants ----

inline constexpr std::size_t kMaxSurfaces = 2;
inline constexpr std::size_t kMeshGridFine = 33;
inline constexpr std::size_t kMeshGridCoarse = 17;
inline constexpr std::size_t kMaxMeshVertices = kMeshGridFine * kMeshGridFine;
inline constexpr std::size_t kMaxMeshIndices = (kMeshGridFine - 1) * (kMeshGridFine - 1) * 6;

// ---- Orbit camera ----

struct OrbitCamera {
    float yaw = 0.8f;
    float pitch = 0.6f;
    float distance = 4.0f;

    void orbit(float dyaw, float dpitch) noexcept;
    void zoom_by(float factor) noexcept;
    void reset() noexcept;
    // Eye position looking at the origin (Z up).
    void eye(float out[3]) const noexcept;
};

// ---- Mesh ----

// Positions are normalized to the [-1, 1]^3 box; t in [0, 1] is height for color mapping.
struct MeshVertex {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float nx = 0.0f;
    float ny = 0.0f;
    float nz = 1.0f;
    float t = 0.0f;
};

struct SurfaceMesh {
    std::array<MeshVertex, kMaxMeshVertices> vertices{};
    std::array<std::uint16_t, kMaxMeshIndices> indices{};
    std::size_t vertex_count = 0;
    std::size_t index_count = 0;
    std::size_t grid = 0;
};

// ---- State ----

struct Graph3DState {
    OrbitCamera camera{};
    double x_min = -5.0;
    double x_max = 5.0;
    double y_min = -5.0;
    double y_max = 5.0;
    double z_range = 5.0;  // z is clamped to [-z_range, z_range]
    std::array<ParamSlider, kMaxSliders> sliders{};
    std::array<GraphFunction, kMaxSurfaces> surfaces{};
    bool degrees = false;
    bool dirty = true;     // mesh must be rebuilt
    bool coarse = false;   // LOD: coarse grid while dragging sliders
};

// ---- API ----

void init_graph3d_state(Graph3DState& state) noexcept;
bool set_surface_expr(Graph3DState& state, std::size_t index, std::string_view expr) noexcept;
[[nodiscard]] EvalResult evaluate_surface(const GraphFunction& fn, const Graph3DState& state, double x, double y) noexcept;
// Returns false (mesh cleared) when the surface is hidden, empty or invalid.
bool build_surface_mesh(const GraphFunction& fn, const Graph3DState& state, SurfaceMesh& out) noexcept;

} // namespace jnumcalc
