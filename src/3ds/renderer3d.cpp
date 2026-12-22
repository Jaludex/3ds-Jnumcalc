#include "3ds/renderer3d.hpp"

#include "surface3d_shbin.h"

#include <citro2d.h>

#include <cmath>
#include <cstring>

namespace jnumcalc::ui {

namespace {

constexpr u32 kClearColor3D = 0x1E2634FFu; // Dark slate (30, 38, 52, 255) to reduce LCD barrier crosstalk
constexpr float kMaxTriangleJump = 1.2f;

struct Rgb {
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
};

Rgb lerp_rgb(Rgb a, Rgb b, float t) noexcept {
    const float u = (t < 0.0f) ? 0.0f : ((t > 1.0f) ? 1.0f : t);
    return Rgb{
        static_cast<std::uint8_t>(static_cast<float>(a.r) + (static_cast<float>(b.r) - static_cast<float>(a.r)) * u),
        static_cast<std::uint8_t>(static_cast<float>(a.g) + (static_cast<float>(b.g) - static_cast<float>(a.g)) * u),
        static_cast<std::uint8_t>(static_cast<float>(a.b) + (static_cast<float>(b.b) - static_cast<float>(a.b)) * u),
    };
}

Rgb height_color(std::size_t surf_idx, float t) noexcept {
    static constexpr std::array<Rgb, 5> kPal0 = {{
        {52, 114, 232},
        {56, 198, 232},
        {86, 214, 140},
        {248, 198, 78},
        {242, 92, 92},
    }};
    static constexpr std::array<Rgb, 5> kPal1 = {{
        {78, 86, 204},
        {148, 92, 224},
        {214, 96, 196},
        {244, 128, 152},
        {252, 196, 142},
    }};
    const auto& pal = (surf_idx == 0) ? kPal0 : kPal1;
    const float clamped = (t < 0.0f) ? 0.0f : ((t > 1.0f) ? 1.0f : t);
    const float scaled = clamped * 4.0f;
    const std::size_t idx = (scaled >= 4.0f) ? 3 : static_cast<std::size_t>(scaled);
    return lerp_rgb(pal[idx], pal[idx + 1], scaled - static_cast<float>(idx));
}

Rgb line_color(LineKind kind) noexcept {
    switch (kind) {
    case LineKind::axis_x:
        return Rgb{235, 88, 88};
    case LineKind::axis_y:
        return Rgb{86, 214, 140};
    case LineKind::axis_z:
        return Rgb{96, 184, 255};
    case LineKind::box:
        return Rgb{64, 78, 104};
    case LineKind::grid:
        return Rgb{44, 56, 78};
    }
    return Rgb{80, 96, 120};
}

void push_quad(
    Vertex3D* vbo,
    std::uint16_t* ibo,
    std::size_t& v_count,
    std::size_t& i_count,
    const float p0[3],
    const float p1[3],
    const float off[3],
    std::uint8_t r,
    std::uint8_t g,
    std::uint8_t b,
    std::uint8_t a
) noexcept {
    const std::uint16_t base = static_cast<std::uint16_t>(v_count);
    vbo[v_count++] = Vertex3D{p0[0] - off[0], p0[1] - off[1], p0[2] - off[2], 0.0f, 0.0f, 1.0f, r, g, b, a};
    vbo[v_count++] = Vertex3D{p0[0] + off[0], p0[1] + off[1], p0[2] + off[2], 0.0f, 0.0f, 1.0f, r, g, b, a};
    vbo[v_count++] = Vertex3D{p1[0] + off[0], p1[1] + off[1], p1[2] + off[2], 0.0f, 0.0f, 1.0f, r, g, b, a};
    vbo[v_count++] = Vertex3D{p1[0] - off[0], p1[1] - off[1], p1[2] - off[2], 0.0f, 0.0f, 1.0f, r, g, b, a};
    ibo[i_count++] = base;
    ibo[i_count++] = static_cast<std::uint16_t>(base + 1);
    ibo[i_count++] = static_cast<std::uint16_t>(base + 2);
    ibo[i_count++] = base;
    ibo[i_count++] = static_cast<std::uint16_t>(base + 2);
    ibo[i_count++] = static_cast<std::uint16_t>(base + 3);
}

void push_cross_segment(
    Vertex3D* vbo,
    std::uint16_t* ibo,
    std::size_t& v_count,
    std::size_t& i_count,
    const float p0[3],
    const float p1[3],
    float half_w,
    std::uint8_t r,
    std::uint8_t g,
    std::uint8_t b,
    std::uint8_t a
) noexcept {
    const float dx = p1[0] - p0[0];
    const float dy = p1[1] - p0[1];
    const float dz = p1[2] - p0[2];
    const float len = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (len < 1e-6f) {
        return;
    }
    const float dir[3] = {dx / len, dy / len, dz / len};
    // Pick a reference vector not parallel to dir.
    const float rx = (std::fabs(dir[2]) < 0.9f) ? 0.0f : 1.0f;
    const float ry = 0.0f;
    const float rz = (std::fabs(dir[2]) < 0.9f) ? 1.0f : 0.0f;

    float u[3] = {
        dir[1] * rz - dir[2] * ry,
        dir[2] * rx - dir[0] * rz,
        dir[0] * ry - dir[1] * rx,
    };
    const float ulen = std::sqrt(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]);
    if (ulen < 1e-6f) {
        return;
    }
    u[0] = (u[0] / ulen) * half_w;
    u[1] = (u[1] / ulen) * half_w;
    u[2] = (u[2] / ulen) * half_w;

    const float v[3] = {
        (dir[1] * u[2] - dir[2] * u[1]),
        (dir[2] * u[0] - dir[0] * u[2]),
        (dir[0] * u[1] - dir[1] * u[0]),
    };

    push_quad(vbo, ibo, v_count, i_count, p0, p1, u, r, g, b, a);
    push_quad(vbo, ibo, v_count, i_count, p0, p1, v, r, g, b, a);
}

void push_wire_segment(
    Vertex3D* vbo,
    std::uint16_t* ibo,
    std::size_t& v_count,
    std::size_t& i_count,
    const MeshVertex& a,
    const MeshVertex& b,
    float half_w,
    std::uint8_t r,
    std::uint8_t g,
    std::uint8_t bl,
    std::uint8_t al
) noexcept {
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float dz = b.z - a.z;
    const float nx = 0.5f * (a.nx + b.nx);
    const float ny = 0.5f * (a.ny + b.ny);
    const float nz = 0.5f * (a.nz + b.nz);
    // Tangent cross normal keeps the ribbon flush against the surface.
    float sx = dy * nz - dz * ny;
    float sy = dz * nx - dx * nz;
    float sz = dx * ny - dy * nx;
    const float slen = std::sqrt(sx * sx + sy * sy + sz * sz);
    if (slen < 1e-6f) {
        return;
    }
    sx = (sx / slen) * half_w;
    sy = (sy / slen) * half_w;
    sz = (sz / slen) * half_w;

    const float p0[3] = {a.x, a.y, a.z};
    const float p1[3] = {b.x, b.y, b.z};
    const float off[3] = {sx, sy, sz};
    push_quad(vbo, ibo, v_count, i_count, p0, p1, off, r, g, bl, al);
}

} // namespace

// ---- Lifecycle ----

bool Renderer3D::init() noexcept {
    dvlb_ = DVLB_ParseFile(const_cast<u32*>(reinterpret_cast<const u32*>(surface3d_shbin)), surface3d_shbin_size);
    if (dvlb_ == nullptr) {
        return false;
    }
    shaderProgramInit(&program_);
    shaderProgramSetVsh(&program_, &dvlb_->DVLE[0]);

    uloc_projection_ = shaderInstanceGetUniformLocation(program_.vertexShader, "projection");
    uloc_model_view_ = shaderInstanceGetUniformLocation(program_.vertexShader, "modelView");
    uloc_light_dir_ = shaderInstanceGetUniformLocation(program_.vertexShader, "lightDir");
    uloc_shade_params_ = shaderInstanceGetUniformLocation(program_.vertexShader, "shadeParams");

    AttrInfo_Init(&attr_info_);
    AttrInfo_AddLoader(&attr_info_, 0, GPU_FLOAT, 3);
    AttrInfo_AddLoader(&attr_info_, 1, GPU_FLOAT, 3);
    AttrInfo_AddLoader(&attr_info_, 2, GPU_UNSIGNED_BYTE, 4);

    auto alloc_mesh = [](GpuMesh& m, std::size_t max_verts, std::size_t max_indices) -> bool {
        m.vbo_bytes = max_verts * sizeof(Vertex3D);
        m.ibo_bytes = max_indices * sizeof(std::uint16_t);
        m.vbo = static_cast<Vertex3D*>(linearAlloc(m.vbo_bytes));
        m.ibo = static_cast<std::uint16_t*>(linearAlloc(m.ibo_bytes));
        m.index_count = 0;
        return m.vbo != nullptr && m.ibo != nullptr;
    };

    for (std::size_t s = 0; s < kMaxSurfaces; ++s) {
        if (!alloc_mesh(surf_[s], kMaxMeshVertices, kMaxMeshIndices) ||
            !alloc_mesh(wire_[s], kMaxWireSegments * 4, kMaxWireSegments * 6)) {
            shutdown();
            return false;
        }
    }
    if (!alloc_mesh(ref_, kMaxRefQuads * 4, kMaxRefQuads * 6) ||
        !alloc_mesh(probe_, kMaxProbeQuads * 4, kMaxProbeQuads * 6)) {
        shutdown();
        return false;
    }

    ready_ = true;
    return true;
}

void Renderer3D::shutdown() noexcept {
    ready_ = false;
    auto free_mesh = [](GpuMesh& m) {
        if (m.vbo != nullptr) {
            linearFree(m.vbo);
            m.vbo = nullptr;
        }
        if (m.ibo != nullptr) {
            linearFree(m.ibo);
            m.ibo = nullptr;
        }
        m.index_count = 0;
    };
    for (std::size_t s = 0; s < kMaxSurfaces; ++s) {
        free_mesh(surf_[s]);
        free_mesh(wire_[s]);
    }
    free_mesh(ref_);
    free_mesh(probe_);

    if (dvlb_ != nullptr) {
        shaderProgramFree(&program_);
        DVLB_Free(dvlb_);
        dvlb_ = nullptr;
    }
}

// ---- Geometry upload ----

void Renderer3D::rebuild_geometry(const Graph3DState& state, bool show_axes) noexcept {
    if (!ready_) {
        return;
    }

    for (std::size_t s = 0; s < kMaxSurfaces; ++s) {
        surf_[s].index_count = 0;
        wire_[s].index_count = 0;
        if (!build_surface_mesh(state.surfaces[s], state, mesh_scratch_)) {
            continue;
        }

        const std::size_t v_count = mesh_scratch_.vertex_count;
        const std::size_t i_count = mesh_scratch_.index_count;
        for (std::size_t i = 0; i < v_count; ++i) {
            const MeshVertex& mv = mesh_scratch_.vertices[i];
            const Rgb c = height_color(s, mv.t);
            surf_[s].vbo[i] = Vertex3D{mv.x, mv.y, mv.z, mv.nx, mv.ny, mv.nz, c.r, c.g, c.b, 255};
        }
        std::memcpy(surf_[s].ibo, mesh_scratch_.indices.data(), i_count * sizeof(std::uint16_t));
        surf_[s].index_count = static_cast<int>(i_count);
        GSPGPU_FlushDataCache(surf_[s].vbo, v_count * sizeof(Vertex3D));
        GSPGPU_FlushDataCache(surf_[s].ibo, i_count * sizeof(std::uint16_t));

        // Build 9x9 wireframe iso-lines (stride 4 for 33x33, stride 2 for 17x17).
        const std::size_t n = mesh_scratch_.grid;
        const std::size_t stride = (n > 17) ? 4 : 2;
        std::size_t wv = 0;
        std::size_t wi = 0;
        auto emit_seg = [&](std::size_t a, std::size_t b) {
            if (!mesh_scratch_.valid[a] || !mesh_scratch_.valid[b]) {
                return;
            }
            const MeshVertex& va = mesh_scratch_.vertices[a];
            const MeshVertex& vb = mesh_scratch_.vertices[b];
            if (std::fabs(va.z - vb.z) > kMaxTriangleJump) {
                return;
            }
            if (wv + 4 > kMaxWireSegments * 4 || wi + 6 > kMaxWireSegments * 6) {
                return;
            }
            const Rgb c = height_color(s, 0.5f * (va.t + vb.t));
            push_wire_segment(wire_[s].vbo, wire_[s].ibo, wv, wi, va, vb, 0.008f, c.r, c.g, c.b, 255);
        };
        for (std::size_t j = 0; j < n; j += stride) {
            for (std::size_t i = 0; i + 1 < n; ++i) {
                emit_seg(j * n + i, j * n + i + 1);
            }
        }
        for (std::size_t i = 0; i < n; i += stride) {
            for (std::size_t j = 0; j + 1 < n; ++j) {
                emit_seg(j * n + i, (j + 1) * n + i);
            }
        }
        wire_[s].index_count = static_cast<int>(wi);
        if (wi > 0) {
            GSPGPU_FlushDataCache(wire_[s].vbo, wv * sizeof(Vertex3D));
            GSPGPU_FlushDataCache(wire_[s].ibo, wi * sizeof(std::uint16_t));
        }
    }

    ref_.index_count = 0;
    if (show_axes) {
        build_reference_lines(state, line_scratch_);
        std::size_t rv = 0;
        std::size_t ri = 0;
        for (std::size_t k = 0; k + 1 < line_scratch_.count; k += 2) {
            const LineVertex& a = line_scratch_.vertices[k];
            const LineVertex& b = line_scratch_.vertices[k + 1];
            const Rgb c = line_color(a.kind);
            const float half_w = (a.kind == LineKind::axis_x || a.kind == LineKind::axis_y || a.kind == LineKind::axis_z)
                                     ? 0.011f
                                     : 0.0055f;
            const float p0[3] = {a.x, a.y, a.z};
            const float p1[3] = {b.x, b.y, b.z};
            push_cross_segment(ref_.vbo, ref_.ibo, rv, ri, p0, p1, half_w, c.r, c.g, c.b, 255);
        }
        ref_.index_count = static_cast<int>(ri);
        if (ri > 0) {
            GSPGPU_FlushDataCache(ref_.vbo, rv * sizeof(Vertex3D));
            GSPGPU_FlushDataCache(ref_.ibo, ri * sizeof(std::uint16_t));
        }
    }
}

void Renderer3D::update_probe(
    const Graph3DState& state,
    std::size_t active_surface,
    double probe_x,
    double probe_y,
    bool enabled,
    Probe3D& out_probe
) noexcept {
    probe_.index_count = 0;
    if (!ready_ || !enabled || active_surface >= kMaxSurfaces) {
        out_probe = Probe3D{};
        return;
    }
    out_probe = probe_surface(state.surfaces[active_surface], state, probe_x, probe_y);
    if (!out_probe.ok() || !(state.x_max > state.x_min) || !(state.y_max > state.y_min) || !(state.z_range > 0.0)) {
        return;
    }

    const float nx = static_cast<float>(2.0 * (probe_x - state.x_min) / (state.x_max - state.x_min) - 1.0);
    const float ny = static_cast<float>(2.0 * (probe_y - state.y_min) / (state.y_max - state.y_min) - 1.0);
    const double zc = (out_probe.z < -state.z_range) ? -state.z_range
                      : ((out_probe.z > state.z_range) ? state.z_range : out_probe.z);
    const float nz = static_cast<float>(zc / state.z_range);

    std::size_t pv = 0;
    std::size_t pi = 0;
    constexpr float kArm = 0.08f;
    const float px0[3] = {nx - kArm, ny, nz};
    const float px1[3] = {nx + kArm, ny, nz};
    const float py0[3] = {nx, ny - kArm, nz};
    const float py1[3] = {nx, ny + kArm, nz};
    const float pz0[3] = {nx, ny, nz - kArm};
    const float pz1[3] = {nx, ny, nz + kArm};
    const float drop0[3] = {nx, ny, 0.0f};
    const float drop1[3] = {nx, ny, nz};
    push_cross_segment(probe_.vbo, probe_.ibo, pv, pi, px0, px1, 0.014f, 255, 232, 96, 255);
    push_cross_segment(probe_.vbo, probe_.ibo, pv, pi, py0, py1, 0.014f, 255, 232, 96, 255);
    push_cross_segment(probe_.vbo, probe_.ibo, pv, pi, pz0, pz1, 0.014f, 255, 232, 96, 255);
    push_cross_segment(probe_.vbo, probe_.ibo, pv, pi, drop0, drop1, 0.007f, 255, 196, 84, 255);

    probe_.index_count = static_cast<int>(pi);
    if (pi > 0) {
        GSPGPU_FlushDataCache(probe_.vbo, pv * sizeof(Vertex3D));
        GSPGPU_FlushDataCache(probe_.ibo, pi * sizeof(std::uint16_t));
    }
}

// ---- Render pass ----

void Renderer3D::render_eye(
    C3D_RenderTarget* target,
    const Graph3DState& state,
    RenderMode3D render_mode,
    bool show_axes,
    bool show_probe,
    float iod
) noexcept {
    if (!ready_) {
        return;
    }

    C2D_Flush();
    C3D_RenderTargetClear(target, C3D_CLEAR_ALL, kClearColor3D, 0);
    C3D_FrameDrawOn(target);

    C3D_BindProgram(&program_);
    C3D_SetAttrInfo(&attr_info_);
    C3D_LightEnvBind(nullptr);
    C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_ALL);
    C3D_CullFace(GPU_CULL_NONE);
    C3D_AlphaBlend(
        GPU_BLEND_ADD,
        GPU_BLEND_ADD,
        GPU_SRC_ALPHA,
        GPU_ONE_MINUS_SRC_ALPHA,
        GPU_SRC_ALPHA,
        GPU_ONE_MINUS_SRC_ALPHA
    );

    C3D_TexEnv* env0 = C3D_GetTexEnv(0);
    C3D_TexEnvInit(env0);
    C3D_TexEnvSrc(env0, C3D_Both, GPU_PRIMARY_COLOR, static_cast<GPU_TEVSRC>(0), static_cast<GPU_TEVSRC>(0));
    C3D_TexEnvFunc(env0, C3D_Both, GPU_REPLACE);
    for (int stage = 1; stage <= 5; ++stage) {
        C3D_TexEnvInit(C3D_GetTexEnv(stage));
    }

    // libcitro3d Mtx_PerspStereoTilt converges at z = -screen * tan(fovy/2) * aspect.
    const float fovy = C3D_AngleFromDegrees(40.0f);
    const float focal_screen = state.camera.distance / (std::tan(fovy * 0.5f) * C3D_AspectRatioTop);
    C3D_Mtx projection{};
    Mtx_PerspStereoTilt(
        &projection,
        fovy,
        C3D_AspectRatioTop,
        0.2f,
        40.0f,
        iod,
        focal_screen,
        false
    );

    float eye[3]{};
    state.camera.eye(eye);
    C3D_Mtx model_view{};
    Mtx_LookAt(
        &model_view,
        FVec3_New(eye[0], eye[1], eye[2]),
        FVec3_New(0.0f, 0.0f, 0.0f),
        FVec3_New(0.0f, 0.0f, 1.0f),
        false
    );

    // Key light slightly above and to the right of the camera.
    float lx = eye[0] + 1.5f;
    float ly = eye[1] + 1.0f;
    float lz = eye[2] + 3.0f;
    const float llen = std::sqrt(lx * lx + ly * ly + lz * lz);
    if (llen > 1e-5f) {
        lx /= llen;
        ly /= llen;
        lz /= llen;
    }

    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uloc_projection_, &projection);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uloc_model_view_, &model_view);
    C3D_FVUnifSet(GPU_VERTEX_SHADER, uloc_light_dir_, lx, ly, lz, 0.0f);

    if (show_axes && ref_.index_count > 0) {
        C3D_FVUnifSet(GPU_VERTEX_SHADER, uloc_shade_params_, 1.0f, 0.0f, 0.0f, -0.0005f);
        draw_mesh(ref_);
    }

    if (render_mode != RenderMode3D::wire) {
        C3D_FVUnifSet(GPU_VERTEX_SHADER, uloc_shade_params_, 0.35f, 0.65f, 0.0f, 0.0f);
        for (std::size_t s = 0; s < kMaxSurfaces; ++s) {
            if (surf_[s].index_count > 0) {
                draw_mesh(surf_[s]);
            }
        }
    }

    if (render_mode != RenderMode3D::solid) {
        // In "both" mode, darken the wireframe slightly via ambient=0.22 so iso-lines read clearly.
        const float wire_ambient = (render_mode == RenderMode3D::both) ? 0.22f : 1.0f;
        C3D_FVUnifSet(GPU_VERTEX_SHADER, uloc_shade_params_, wire_ambient, 0.0f, 0.0f, -0.0015f);
        for (std::size_t s = 0; s < kMaxSurfaces; ++s) {
            if (wire_[s].index_count > 0) {
                draw_mesh(wire_[s]);
            }
        }
    }

    if (show_probe && probe_.index_count > 0) {
        C3D_FVUnifSet(GPU_VERTEX_SHADER, uloc_shade_params_, 1.0f, 0.0f, 0.0f, -0.0020f);
        draw_mesh(probe_);
    }
}

void Renderer3D::draw_mesh(const GpuMesh& mesh) noexcept {
    if (mesh.index_count <= 0) {
        return;
    }
    C3D_BufInfo buf_info{};
    BufInfo_Init(&buf_info);
    BufInfo_Add(&buf_info, mesh.vbo, sizeof(Vertex3D), 3, 0x210);
    C3D_SetBufInfo(&buf_info);
    C3D_DrawElements(GPU_TRIANGLES, mesh.index_count, C3D_UNSIGNED_SHORT, mesh.ibo);
}

} // namespace jnumcalc::ui
