#include "app/grapher3d.hpp"

#include <cmath>
#include <cstdio>

namespace {

int g_failures = 0;

void check_true(bool condition, const char* expr, int line) {
    if (!condition) {
        std::fprintf(stderr, "FAIL (line %d): %s\n", line, expr);
        ++g_failures;
    }
}

#define CHECK(cond) check_true((cond), #cond, __LINE__)

// Static: ~42 KB, keep off the stack.
jnumcalc::SurfaceMesh g_mesh;

void test_camera() {
    jnumcalc::OrbitCamera cam{};
    cam.orbit(0.0f, 10.0f);
    CHECK(cam.pitch <= 1.5f);
    cam.orbit(0.0f, -20.0f);
    CHECK(cam.pitch >= -1.5f);
    cam.zoom_by(100.0f);
    CHECK(cam.distance <= 12.0f);
    cam.zoom_by(0.0001f);
    CHECK(cam.distance >= 2.0f);
    cam.zoom_by(-1.0f);
    CHECK(cam.distance >= 2.0f);
    cam.reset();
    float eye[3];
    cam.eye(eye);
    const float len = std::sqrt(eye[0] * eye[0] + eye[1] * eye[1] + eye[2] * eye[2]);
    CHECK(std::fabs(len - cam.distance) < 1e-4f);
    CHECK(eye[2] > 0.0f);
}

void test_evaluate_and_errors() {
    jnumcalc::Graph3DState st{};
    jnumcalc::init_graph3d_state(st);
    CHECK(st.surfaces[0].visible);
    CHECK(jnumcalc::set_surface_expr(st, 0, "x*y + a"));
    const auto r = jnumcalc::evaluate_surface(st.surfaces[0], st, 2.0, 3.0);
    CHECK(r.ok() && std::fabs(r.value - 7.0) < 1e-12);  // a defaults to 1
    CHECK(!jnumcalc::set_surface_expr(st, 0, "x +* y"));
    CHECK(st.surfaces[0].error != jnumcalc::EvalError::none);
    CHECK(!jnumcalc::set_surface_expr(st, jnumcalc::kMaxSurfaces, "x"));
}

void test_mesh_plane() {
    jnumcalc::Graph3DState st{};
    jnumcalc::init_graph3d_state(st);
    jnumcalc::set_surface_expr(st, 0, "x");
    st.surfaces[0].visible = true;
    CHECK(jnumcalc::build_surface_mesh(st.surfaces[0], st, g_mesh));
    CHECK(g_mesh.grid == jnumcalc::kMeshGridFine);
    const std::size_t n = g_mesh.grid;
    CHECK(g_mesh.vertex_count == n * n);
    CHECK(g_mesh.index_count == (n - 1) * (n - 1) * 6);
    // z = x over [-5,5] with z_range 5 -> normalized z equals normalized x.
    for (std::size_t i = 0; i < n; ++i) {
        CHECK(std::fabs(g_mesh.vertices[i].z - g_mesh.vertices[i].x) < 1e-5f);
    }
    // Interior normal: slope 1 -> (-1,0,1)/sqrt(2).
    const auto& v = g_mesh.vertices[(n / 2) * n + n / 2];
    CHECK(std::fabs(v.nx + 0.70710678f) < 1e-4f && std::fabs(v.nz - 0.70710678f) < 1e-4f);
    for (std::size_t k = 0; k < g_mesh.index_count; ++k) {
        CHECK(g_mesh.indices[k] < g_mesh.vertex_count);
    }
}

void test_mesh_lod_and_clamp() {
    jnumcalc::Graph3DState st{};
    jnumcalc::init_graph3d_state(st);
    jnumcalc::set_surface_expr(st, 0, "100*x");
    st.surfaces[0].visible = true;
    st.coarse = true;
    CHECK(jnumcalc::build_surface_mesh(st.surfaces[0], st, g_mesh));
    CHECK(g_mesh.grid == jnumcalc::kMeshGridCoarse);
    for (std::size_t i = 0; i < g_mesh.vertex_count; ++i) {
        CHECK(g_mesh.vertices[i].z >= -1.0f && g_mesh.vertices[i].z <= 1.0f);
    }
}

void test_mesh_invalid_and_gaps() {
    jnumcalc::Graph3DState st{};
    jnumcalc::init_graph3d_state(st);
    // ln of negatives is a domain error for half the grid: those triangles are dropped.
    jnumcalc::set_surface_expr(st, 0, "ln(x)");
    st.surfaces[0].visible = true;
    CHECK(jnumcalc::build_surface_mesh(st.surfaces[0], st, g_mesh));
    const std::size_t n = g_mesh.grid;
    CHECK(g_mesh.index_count < (n - 1) * (n - 1) * 6);
    CHECK(g_mesh.index_count > 0);
    for (std::size_t i = 0; i < g_mesh.vertex_count; ++i) {
        CHECK(std::isfinite(g_mesh.vertices[i].z) && std::isfinite(g_mesh.vertices[i].nz));
    }
    // 1/x crosses an asymptote: the jump triangles must be culled.
    jnumcalc::set_surface_expr(st, 0, "1/x");
    st.surfaces[0].visible = true;
    CHECK(jnumcalc::build_surface_mesh(st.surfaces[0], st, g_mesh));
    CHECK(g_mesh.index_count < (n - 1) * (n - 1) * 6);
    // Hidden / empty / reversed domain: no mesh.
    st.surfaces[0].visible = false;
    CHECK(!jnumcalc::build_surface_mesh(st.surfaces[0], st, g_mesh) && g_mesh.index_count == 0);
    CHECK(!jnumcalc::build_surface_mesh(st.surfaces[1], st, g_mesh));
    st.surfaces[0].visible = true;
    st.x_max = st.x_min;
    CHECK(!jnumcalc::build_surface_mesh(st.surfaces[0], st, g_mesh));
}

void test_reference_lines() {
    jnumcalc::Graph3DState st{};
    jnumcalc::init_graph3d_state(st);
    jnumcalc::LineSet lines{};
    jnumcalc::build_reference_lines(st, lines);
    CHECK(lines.count == jnumcalc::kMaxLineVertices);
    CHECK(lines.count % 2 == 0);
    for (std::size_t i = 0; i < lines.count; ++i) {
        CHECK(std::fabs(lines.vertices[i].x) <= 1.0f && std::fabs(lines.vertices[i].y) <= 1.0f &&
              std::fabs(lines.vertices[i].z) <= 1.0f);
    }
    // Symmetric domain: axes cross at the box center.
    CHECK(lines.vertices[0].kind == jnumcalc::LineKind::axis_x && lines.vertices[0].y == 0.0f);
    CHECK(lines.vertices[4].kind == jnumcalc::LineKind::axis_z && lines.vertices[4].x == 0.0f);

    // Origin outside the domain gets clamped to the nearest edge.
    st.x_min = 2.0;
    st.x_max = 6.0;
    jnumcalc::build_reference_lines(st, lines);
    CHECK(lines.vertices[4].x == -1.0f);

    st.x_max = st.x_min;
    jnumcalc::build_reference_lines(st, lines);
    CHECK(lines.count == 0);
}

void test_probe() {
    jnumcalc::Graph3DState st{};
    jnumcalc::init_graph3d_state(st);
    jnumcalc::set_surface_expr(st, 0, "x*y");
    st.surfaces[0].visible = true;
    const auto p = jnumcalc::probe_surface(st.surfaces[0], st, 2.0, 3.0);
    CHECK(p.ok());
    CHECK(std::fabs(p.z - 6.0) < 1e-9);
    CHECK(std::fabs(p.dzdx - 3.0) < 1e-6);
    CHECK(std::fabs(p.dzdy - 2.0) < 1e-6);

    jnumcalc::set_surface_expr(st, 0, "ln(x)");
    CHECK(!jnumcalc::probe_surface(st.surfaces[0], st, -1.0, 0.0).ok());
    CHECK(!jnumcalc::probe_surface(st.surfaces[1], st, 0.0, 0.0).ok());
}

} // namespace

int main() {
    test_reference_lines();
    test_probe();
    test_camera();
    test_evaluate_and_errors();
    test_mesh_plane();
    test_mesh_lod_and_clamp();
    test_mesh_invalid_and_gaps();

    if (g_failures > 0) {
        std::fprintf(stderr, "%d check(s) failed.\n", g_failures);
        return 1;
    }
    return 0;
}
