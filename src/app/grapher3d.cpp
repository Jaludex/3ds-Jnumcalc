#include "app/grapher3d.hpp"

#include <cmath>

namespace jnumcalc {

namespace {

constexpr float kMinPitch = -1.5f;
constexpr float kMaxPitch = 1.5f;
constexpr float kMinDistance = 2.0f;
constexpr float kMaxDistance = 12.0f;
// Triangles whose normalized height jump exceeds this are treated as asymptote/domain gaps.
constexpr float kMaxTriangleJump = 1.2f;

constexpr float clamp_float(float v, float lo, float hi) noexcept {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

} // namespace

// ---- OrbitCamera ----

void OrbitCamera::orbit(float dyaw, float dpitch) noexcept {
    yaw += dyaw;
    pitch = clamp_float(pitch + dpitch, kMinPitch, kMaxPitch);
}

void OrbitCamera::zoom_by(float factor) noexcept {
    if (!std::isfinite(factor) || factor <= 0.0f) {
        return;
    }
    distance = clamp_float(distance * factor, kMinDistance, kMaxDistance);
}

void OrbitCamera::reset() noexcept {
    yaw = 0.8f;
    pitch = 0.6f;
    distance = 4.0f;
}

void OrbitCamera::eye(float out[3]) const noexcept {
    const float cp = std::cos(pitch);
    out[0] = distance * cp * std::cos(yaw);
    out[1] = distance * cp * std::sin(yaw);
    out[2] = distance * std::sin(pitch);
}

// ---- State ----

void init_graph3d_state(Graph3DState& state) noexcept {
    state.camera.reset();
    state.x_min = -5.0;
    state.x_max = 5.0;
    state.y_min = -5.0;
    state.y_max = 5.0;
    state.z_range = 5.0;
    state.sliders[0] = ParamSlider{'a', 1.0, -5.0, 5.0, 0.1};
    state.sliders[1] = ParamSlider{'b', 1.0, -5.0, 5.0, 0.1};
    state.sliders[2] = ParamSlider{'c', 0.0, -5.0, 5.0, 0.1};
    state.degrees = false;
    state.dirty = true;
    state.coarse = false;

    set_surface_expr(state, 0, "a*sin(x)*cos(y) + c");
    state.surfaces[0].visible = true;
    set_surface_expr(state, 1, "");
}

bool set_surface_expr(Graph3DState& state, std::size_t index, std::string_view expr) noexcept {
    if (index >= kMaxSurfaces) {
        return false;
    }
    GraphFunction& fn = state.surfaces[index];
    const std::size_t len = (expr.size() < kMaxInputLen) ? expr.size() : kMaxInputLen;
    for (std::size_t i = 0; i < len; ++i) {
        fn.expr[i] = expr[i];
    }
    fn.expr[len] = '\0';
    state.dirty = true;

    if (len == 0) {
        fn.compiled = CompiledExpr{};
        fn.error = EvalError::none;
        fn.visible = false;
        return true;
    }
    const CompileResult compiled = compile_expr(std::string_view{fn.expr.data(), len});
    fn.compiled = compiled.expr;
    fn.error = compiled.error;
    return compiled.ok();
}

EvalResult evaluate_surface(const GraphFunction& fn, const Graph3DState& state, double x, double y) noexcept {
    EvalContext ctx{};
    ctx.x = x;
    ctx.degrees = state.degrees;
    for (const auto& slider : state.sliders) {
        ctx.set_param(slider.name, slider.value);
    }
    ctx.set_param('y', y);
    return evaluate(fn.compiled, ctx);
}

// ---- Mesh generation ----

bool build_surface_mesh(const GraphFunction& fn, const Graph3DState& state, SurfaceMesh& out) noexcept {
    out.vertex_count = 0;
    out.index_count = 0;
    out.grid = 0;
    if (!fn.visible || fn.error != EvalError::none || fn.compiled.empty() ||
        !(state.x_max > state.x_min) || !(state.y_max > state.y_min) || !(state.z_range > 0.0)) {
        return false;
    }

    const std::size_t n = state.coarse ? kMeshGridCoarse : kMeshGridFine;
    out.grid = n;
    out.vertex_count = n * n;

    std::array<bool, kMaxMeshVertices> valid{};
    const float step_n = 2.0f / static_cast<float>(n - 1);

    // Pass 1: positions + validity (invalid evals never leave NaN in the buffer).
    for (std::size_t j = 0; j < n; ++j) {
        const double ty = static_cast<double>(j) / static_cast<double>(n - 1);
        const double wy = state.y_min + ty * (state.y_max - state.y_min);
        for (std::size_t i = 0; i < n; ++i) {
            const double tx = static_cast<double>(i) / static_cast<double>(n - 1);
            const double wx = state.x_min + tx * (state.x_max - state.x_min);
            MeshVertex& v = out.vertices[j * n + i];
            v = MeshVertex{};
            v.x = -1.0f + static_cast<float>(i) * step_n;
            v.y = -1.0f + static_cast<float>(j) * step_n;

            const EvalResult res = evaluate_surface(fn, state, wx, wy);
            const bool ok = res.ok() && std::isfinite(res.value);
            valid[j * n + i] = ok;
            if (ok) {
                const double zc = (res.value < -state.z_range) ? -state.z_range
                                  : ((res.value > state.z_range) ? state.z_range : res.value);
                v.z = static_cast<float>(zc / state.z_range);
                v.t = 0.5f * (v.z + 1.0f);
            }
        }
    }

    // Pass 2: finite-difference normals from neighbouring grid heights (no extra evals).
    for (std::size_t j = 0; j < n; ++j) {
        for (std::size_t i = 0; i < n; ++i) {
            const std::size_t i0 = (i > 0) ? i - 1 : i;
            const std::size_t i1 = (i + 1 < n) ? i + 1 : i;
            const std::size_t j0 = (j > 0) ? j - 1 : j;
            const std::size_t j1 = (j + 1 < n) ? j + 1 : j;
            const float dzdx = (out.vertices[j * n + i1].z - out.vertices[j * n + i0].z) /
                               (static_cast<float>(i1 - i0) * step_n);
            const float dzdy = (out.vertices[j1 * n + i].z - out.vertices[j0 * n + i].z) /
                               (static_cast<float>(j1 - j0) * step_n);
            const float len = std::sqrt(dzdx * dzdx + dzdy * dzdy + 1.0f);
            MeshVertex& v = out.vertices[j * n + i];
            v.nx = -dzdx / len;
            v.ny = -dzdy / len;
            v.nz = 1.0f / len;
        }
    }

    // Pass 3: triangles, culling invalid vertices and big jumps (asymptotes / gaps).
    auto jump_ok = [&](std::size_t a, std::size_t b, std::size_t c) {
        const float za = out.vertices[a].z;
        const float zb = out.vertices[b].z;
        const float zc = out.vertices[c].z;
        const float lo = std::fmin(za, std::fmin(zb, zc));
        const float hi = std::fmax(za, std::fmax(zb, zc));
        return (hi - lo) <= kMaxTriangleJump;
    };
    auto emit = [&](std::size_t a, std::size_t b, std::size_t c) {
        if (valid[a] && valid[b] && valid[c] && jump_ok(a, b, c)) {
            out.indices[out.index_count++] = static_cast<std::uint16_t>(a);
            out.indices[out.index_count++] = static_cast<std::uint16_t>(b);
            out.indices[out.index_count++] = static_cast<std::uint16_t>(c);
        }
    };
    for (std::size_t j = 0; j + 1 < n; ++j) {
        for (std::size_t i = 0; i + 1 < n; ++i) {
            const std::size_t p00 = j * n + i;
            const std::size_t p10 = p00 + 1;
            const std::size_t p01 = p00 + n;
            const std::size_t p11 = p01 + 1;
            emit(p00, p10, p11);
            emit(p00, p11, p01);
        }
    }
    return out.index_count > 0;
}

} // namespace jnumcalc
