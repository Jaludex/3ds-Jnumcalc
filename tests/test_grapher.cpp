#include "app/grapher.hpp"

#include <cmath>
#include <cstdio>
#include <vector>

namespace {

int g_failures = 0;

void check_true(bool condition, const char* expr, int line) {
    if (!condition) {
        std::fprintf(stderr, "FAIL (line %d): %s\n", line, expr);
        ++g_failures;
    }
}

void check_near(double actual, double expected, double eps, const char* expr, int line) {
    if (!std::isfinite(actual) || std::fabs(actual - expected) > eps) {
        std::fprintf(stderr, "FAIL (line %d): %s (got %.12g, expected %.12g)\n", line, expr, actual, expected);
        ++g_failures;
    }
}

#define CHECK(cond) check_true((cond), #cond, __LINE__)
#define CHECK_NEAR(actual, expected, eps) check_near((actual), (expected), (eps), #actual " ~= " #expected, __LINE__)

// ---- Test cases ----

void test_camera_transforms_and_grid() {
    jnumcalc::GraphCamera cam{};
    CHECK_NEAR(cam.screen_to_world_x(200.0), 0.0, 1e-12);
    CHECK_NEAR(cam.screen_to_world_y(120.0), 0.0, 1e-12);
    CHECK_NEAR(cam.world_to_screen_x(1.0), 240.0, 1e-12);
    CHECK_NEAR(cam.world_to_screen_y(1.0), 80.0, 1e-12);

    cam.pan_pixels(40.0, -40.0);
    CHECK_NEAR(cam.center_x, -1.0, 1e-12);
    CHECK_NEAR(cam.center_y, -1.0, 1e-12);

    cam.zoom_by(1000.0);
    CHECK_NEAR(cam.scale_x, 2000.0, 1e-12);
    cam.zoom_by(0.0001);
    CHECK_NEAR(cam.scale_x, 2.0, 1e-12);

    cam.reset();
    CHECK_NEAR(cam.center_x, 0.0, 1e-12);
    CHECK_NEAR(cam.scale_x, 40.0, 1e-12);

    const double step = jnumcalc::GraphCamera::grid_step(40.0);
    CHECK(step == 1.0 || step == 2.0);
}

void test_sliders_and_context() {
    jnumcalc::GraphState state{};
    jnumcalc::init_graph_state(state);

    state.sliders[0].set_from_normalized(0.0);
    CHECK_NEAR(state.sliders[0].value, -5.0, 1e-12);
    state.sliders[0].set_from_normalized(1.0);
    CHECK_NEAR(state.sliders[0].value, 5.0, 1e-12);
    state.sliders[0].set_from_normalized(0.75);
    CHECK_NEAR(state.sliders[0].value, 2.5, 1e-12);
    CHECK_NEAR(state.sliders[0].normalized(), 0.75, 1e-12);

    const auto ctx = jnumcalc::build_graph_context(state, 1.5);
    CHECK_NEAR(ctx.x, 1.5, 1e-12);
    CHECK(ctx.has_param('a'));
    CHECK(ctx.has_param('b'));
    CHECK(ctx.has_param('c'));
    CHECK_NEAR(ctx.params[0], 2.5, 1e-12);
}

void test_sampling_and_discontinuity() {
    jnumcalc::GraphState state{};
    jnumcalc::init_graph_state(state);

    std::vector<jnumcalc::GraphSample> samples(jnumcalc::kGraphWidth);
    const std::size_t n1 = jnumcalc::sample_function(state.functions[0], state, samples.data(), samples.size());
    CHECK(n1 == static_cast<std::size_t>(jnumcalc::kGraphWidth));
    for (std::size_t i = 0; i < n1; ++i) {
        CHECK(samples[i].valid);
        if (i > 0) {
            CHECK(samples[i].connect_prev);
        }
    }

    // Domain gap: sqrt(x) is invalid for x < 0 and valid for x >= 0
    CHECK(jnumcalc::set_function_expr(state, 3, "sqrt(x)"));
    state.functions[3].visible = true;
    const std::size_t n_sqrt = jnumcalc::sample_function(state.functions[3], state, samples.data(), samples.size());
    CHECK(n_sqrt == static_cast<std::size_t>(jnumcalc::kGraphWidth));
    CHECK(!samples[0].valid);
    CHECK(samples[jnumcalc::kGraphWidth - 1].valid);

    // Asymptote discontinuity: 1/x must NOT connect across x = 0
    state.camera.center_x = 0.03; // shift slightly so x=0 is not hit exactly, creating +/- large jump
    state.functions[2].visible = true;
    const std::size_t n_inv = jnumcalc::sample_function(state.functions[2], state, samples.data(), samples.size());
    CHECK(n_inv == static_cast<std::size_t>(jnumcalc::kGraphWidth));
    bool found_break = false;
    for (std::size_t i = 1; i < n_inv; ++i) {
        if (samples[i - 1].wy < 0.0 && samples[i].wy > 0.0 && !samples[i].connect_prev) {
            found_break = true;
            break;
        }
    }
    CHECK(found_break);
}

void test_trace_evaluation() {
    jnumcalc::GraphState state{};
    jnumcalc::init_graph_state(state);
    state.active_fn = 1; // a*x^2 + c (a=1, c=0)
    state.trace_enabled = true;
    state.trace_x = 3.0;

    const auto res = jnumcalc::evaluate_trace(state);
    CHECK(res.ok());
    CHECK_NEAR(res.value, 9.0, 1e-12);
}

} // namespace

int main() {
    test_camera_transforms_and_grid();
    test_sliders_and_context();
    test_sampling_and_discontinuity();
    test_trace_evaluation();

    if (g_failures > 0) {
        std::fprintf(stderr, "%d check(s) failed.\n", g_failures);
        return 1;
    }
    return 0;
}
