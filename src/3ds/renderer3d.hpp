#pragma once

#include "app/grapher3d.hpp"

#include <citro3d.h>
#include <3ds.h>

#include <array>
#include <cstddef>
#include <cstdint>

namespace jnumcalc::ui {

enum class RenderMode3D : std::uint8_t {
    both,
    solid,
    wire,
};

struct Vertex3D {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float nx = 0.0f;
    float ny = 0.0f;
    float nz = 1.0f;
    std::uint8_t r = 255;
    std::uint8_t g = 255;
    std::uint8_t b = 255;
    std::uint8_t a = 255;
};

static_assert(sizeof(Vertex3D) == 28, "Vertex3D must remain 4-byte aligned");

// 9 iso-lines per axis * 32 segments * 2 directions = 576 segments max.
inline constexpr std::size_t kMaxWireSegments = 9 * (kMeshGridFine - 1) * 2;
// 25 reference segments * 2 crossed quads = 50 quads.
inline constexpr std::size_t kMaxRefQuads = kMaxLineVertices;
// 4 probe segments * 2 crossed quads = 8 quads.
inline constexpr std::size_t kMaxProbeQuads = 8;

class Renderer3D {
public:
    bool init() noexcept;
    void shutdown() noexcept;

    void rebuild_geometry(const Graph3DState& state, bool show_axes) noexcept;
    void update_probe(
        const Graph3DState& state,
        std::size_t active_surface,
        double probe_x,
        double probe_y,
        bool enabled,
        Probe3D& out_probe
    ) noexcept;

    void render_eye(
        C3D_RenderTarget* target,
        const Graph3DState& state,
        RenderMode3D render_mode,
        bool show_axes,
        bool show_probe,
        float iod
    ) noexcept;

private:
    struct GpuMesh {
        Vertex3D* vbo = nullptr;
        std::uint16_t* ibo = nullptr;
        std::size_t vbo_bytes = 0;
        std::size_t ibo_bytes = 0;
        int index_count = 0;
    };

    static void draw_mesh(const GpuMesh& mesh) noexcept;

    DVLB_s* dvlb_ = nullptr;
    shaderProgram_s program_{};
    C3D_AttrInfo attr_info_{};

    int uloc_projection_ = -1;
    int uloc_model_view_ = -1;
    int uloc_light_dir_ = -1;
    int uloc_shade_params_ = -1;

    std::array<GpuMesh, kMaxSurfaces> surf_{};
    std::array<GpuMesh, kMaxSurfaces> wire_{};
    GpuMesh ref_{};
    GpuMesh probe_{};

    SurfaceMesh mesh_scratch_{};
    LineSet line_scratch_{};
    bool ready_ = false;
};

} // namespace jnumcalc::ui
