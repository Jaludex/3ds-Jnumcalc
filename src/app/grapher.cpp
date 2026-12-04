#include "app/grapher.hpp"

#include <cmath>

namespace jnumcalc {

namespace {

constexpr double kMinScale = 2.0;
constexpr double kMaxScale = 2000.0;
constexpr double kTargetGridPx = 56.0;

constexpr double clamp_double(double v, double lo, double hi) noexcept {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

} // namespace

// ---- GraphCamera ----

double GraphCamera::screen_to_world_x(double sx) const noexcept {
    return center_x + (sx - static_cast<double>(kGraphWidth) * 0.5) / scale_x;
}

double GraphCamera::screen_to_world_y(double sy) const noexcept {
    return center_y - (sy - static_cast<double>(kGraphHeight) * 0.5) / scale_y;
}

double GraphCamera::world_to_screen_x(double wx) const noexcept {
    return static_cast<double>(kGraphWidth) * 0.5 + (wx - center_x) * scale_x;
}

double GraphCamera::world_to_screen_y(double wy) const noexcept {
    return static_cast<double>(kGraphHeight) * 0.5 - (wy - center_y) * scale_y;
}

void GraphCamera::pan_pixels(double dx, double dy) noexcept {
    center_x -= dx / scale_x;
    center_y += dy / scale_y;
}

void GraphCamera::zoom_by(double factor) noexcept {
    if (!std::isfinite(factor) || factor <= 0.0) {
        return;
    }
    scale_x = clamp_double(scale_x * factor, kMinScale, kMaxScale);
    scale_y = clamp_double(scale_y * factor, kMinScale, kMaxScale);
}

void GraphCamera::reset() noexcept {
    center_x = 0.0;
    center_y = 0.0;
    scale_x = 40.0;
    scale_y = 40.0;
}

double GraphCamera::grid_step(double pixels_per_unit) noexcept {
    if (!std::isfinite(pixels_per_unit) || pixels_per_unit <= 0.0) {
        return 1.0;
    }
    const double raw = kTargetGridPx / pixels_per_unit;
    const double exp10 = std::pow(10.0, std::floor(std::log10(raw)));
    const double norm = raw / exp10;

    double nice = 1.0;
    if (norm >= 5.0) {
        nice = 5.0;
    } else if (norm >= 2.0) {
        nice = 2.0;
    }
    return nice * exp10;
}

// ---- ParamSlider ----

void ParamSlider::set_from_normalized(double t) noexcept {
    const double clamped_t = clamp_double(t, 0.0, 1.0);
    double raw = min_val + clamped_t * (max_val - min_val);
    if (step > 0.0) {
        raw = std::round(raw / step) * step;
    }
    value = clamp_double(raw, min_val, max_val);
    if (std::fabs(value) < 1e-12) {
        value = 0.0;
    }
}

double ParamSlider::normalized() const noexcept {
    const double span = max_val - min_val;
    if (span <= 0.0) {
        return 0.0;
    }
    return clamp_double((value - min_val) / span, 0.0, 1.0);
}

// ---- Grapher API ----

void init_graph_state(GraphState& state) noexcept {
    state.camera.reset();
    state.sliders[0] = ParamSlider{'a', 1.0, -5.0, 5.0, 0.1};
    state.sliders[1] = ParamSlider{'b', 1.0, -5.0, 5.0, 0.1};
    state.sliders[2] = ParamSlider{'c', 0.0, -5.0, 5.0, 0.1};
    state.degrees = false;
    state.trace_enabled = false;
    state.trace_x = 0.0;
    state.active_fn = 0;

    set_function_expr(state, 0, "a*sin(b*x) + c");
    state.functions[0].visible = true;

    set_function_expr(state, 1, "a*x^2 + c");
    state.functions[1].visible = true;

    set_function_expr(state, 2, "1/x");
    state.functions[2].visible = false;

    set_function_expr(state, 3, "");
    state.functions[3].visible = false;
}

bool set_function_expr(GraphState& state, std::size_t index, std::string_view expr) noexcept {
    if (index >= kMaxGraphFunctions) {
        return false;
    }
    GraphFunction& fn = state.functions[index];
    const std::size_t len = (expr.size() < kMaxInputLen) ? expr.size() : kMaxInputLen;
    for (std::size_t i = 0; i < len; ++i) {
        fn.expr[i] = expr[i];
    }
    fn.expr[len] = '\0';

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

EvalContext build_graph_context(const GraphState& state, double x) noexcept {
    EvalContext ctx{};
    ctx.x = x;
    ctx.degrees = state.degrees;
    for (const auto& slider : state.sliders) {
        ctx.set_param(slider.name, slider.value);
    }
    return ctx;
}

std::size_t sample_function(const GraphFunction& fn, const GraphState& state, GraphSample* out, std::size_t count) noexcept {
    if (out == nullptr || count == 0 || !fn.visible || fn.error != EvalError::none || fn.compiled.empty()) {
        return 0;
    }

    const float discontinuity_px = static_cast<float>(kGraphHeight) * 1.5f;
    const float hard_jump_px = static_cast<float>(kGraphHeight) * 2.5f;

    for (std::size_t i = 0; i < count; ++i) {
        const double sx = (count > 1)
            ? (static_cast<double>(i) * static_cast<double>(kGraphWidth - 1) / static_cast<double>(count - 1))
            : 0.0;
        const double wx = state.camera.screen_to_world_x(sx);
        const EvalContext ctx = build_graph_context(state, wx);
        const EvalResult res = evaluate(fn.compiled, ctx);

        GraphSample sample{};
        sample.sx = static_cast<float>(sx);
        sample.wx = wx;

        if (!res.ok()) {
            sample.valid = false;
            sample.connect_prev = false;
            out[i] = sample;
            continue;
        }

        const double sy = state.camera.world_to_screen_y(res.value);
        if (!std::isfinite(sy) || std::fabs(sy) > 100000.0) {
            sample.valid = false;
            sample.connect_prev = false;
            out[i] = sample;
            continue;
        }

        sample.wy = res.value;
        sample.sy = static_cast<float>(sy);
        sample.valid = true;

        if (i > 0 && out[i - 1].valid) {
            const float dy_px = std::fabs(sample.sy - out[i - 1].sy);
            if (dy_px <= discontinuity_px) {
                sample.connect_prev = true;
            } else if (dy_px <= hard_jump_px) {
                const double xm = 0.5 * (out[i - 1].wx + wx);
                const EvalResult mid = evaluate(fn.compiled, build_graph_context(state, xm));
                if (mid.ok()) {
                    const double lo = (out[i - 1].wy < sample.wy) ? out[i - 1].wy : sample.wy;
                    const double hi = (out[i - 1].wy > sample.wy) ? out[i - 1].wy : sample.wy;
                    sample.connect_prev = (mid.value >= lo && mid.value <= hi);
                } else {
                    sample.connect_prev = false;
                }
            } else {
                sample.connect_prev = false;
            }
        }
        out[i] = sample;
    }

    return count;
}

EvalResult evaluate_trace(const GraphState& state) noexcept {
    if (state.active_fn >= kMaxGraphFunctions) {
        return {0.0, EvalError::empty_expression};
    }
    const GraphFunction& fn = state.functions[state.active_fn];
    if (!fn.visible || fn.error != EvalError::none || fn.compiled.empty()) {
        return {0.0, (fn.error != EvalError::none) ? fn.error : EvalError::empty_expression};
    }
    return evaluate(fn.compiled, build_graph_context(state, state.trace_x));
}

} // namespace jnumcalc
