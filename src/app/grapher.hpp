#pragma once

#include "app/calculator.hpp"
#include "core/eval.hpp"

#include <array>
#include <cstddef>
#include <string_view>

namespace jnumcalc {

// ---- Grapher constants ----

inline constexpr int kGraphWidth = 400;
inline constexpr int kGraphHeight = 240;
inline constexpr std::size_t kMaxGraphFunctions = 4;
inline constexpr std::size_t kMaxSliders = 3;

// ---- Bottom-screen touch layout (320x240) ----

inline constexpr Rect kTabCalcRect{4, 2, 40, 20};
inline constexpr Rect kTabGraphRect{47, 2, 28, 20};
inline constexpr Rect kTabGraph3DRect{78, 2, 28, 20};
inline constexpr Rect kTabNumRect{109, 2, 41, 20};
inline constexpr Rect kCalcHelpRect{212, 2, 20, 20};

inline constexpr Rect kGraphTraceRect{154, 2, 42, 20};
inline constexpr Rect kGraphResetRect{199, 2, 34, 20};
inline constexpr Rect kGraphZoomOutRect{236, 2, 24, 20};
inline constexpr Rect kGraphZoomInRect{263, 2, 24, 20};
inline constexpr Rect kGraphHelpRect{290, 2, 26, 20};

inline constexpr Rect kGraphPanRect{6, 178, 308, 56};

[[nodiscard]] constexpr Rect graph_fn_toggle_rect(std::size_t index) noexcept {
    const int y = 28 + static_cast<int>(index) * 20;
    return Rect{6, y, 18, 18};
}

[[nodiscard]] constexpr Rect graph_fn_edit_rect(std::size_t index) noexcept {
    const int y = 28 + static_cast<int>(index) * 20;
    return Rect{268, y, 46, 18};
}

[[nodiscard]] constexpr Rect graph_slider_rect(std::size_t index) noexcept {
    const int y = 114 + static_cast<int>(index) * 20;
    return Rect{34, y, 224, 18};
}

// ---- Camera ----

struct GraphCamera {
    double center_x = 0.0;
    double center_y = 0.0;
    double scale_x = 40.0;
    double scale_y = 40.0;

    [[nodiscard]] double screen_to_world_x(double sx) const noexcept;
    [[nodiscard]] double screen_to_world_y(double sy) const noexcept;
    [[nodiscard]] double world_to_screen_x(double wx) const noexcept;
    [[nodiscard]] double world_to_screen_y(double wy) const noexcept;

    void pan_pixels(double dx, double dy) noexcept;
    void zoom_by(double factor) noexcept;
    void reset() noexcept;

    [[nodiscard]] static double grid_step(double pixels_per_unit) noexcept;
};

// ---- Parameter sliders ----

struct ParamSlider {
    char name = 'a';
    double value = 1.0;
    double min_val = -5.0;
    double max_val = 5.0;
    double step = 0.1;

    void set_from_normalized(double t) noexcept;
    [[nodiscard]] double normalized() const noexcept;
};

// ---- Functions & sampling ----

struct GraphFunction {
    std::array<char, kMaxInputLen + 1> expr{};
    CompiledExpr compiled{};
    EvalError error = EvalError::none;
    bool visible = false;
};

struct GraphSample {
    float sx = 0.0f;
    float sy = 0.0f;
    double wx = 0.0;
    double wy = 0.0;
    bool valid = false;
    bool connect_prev = false;
};

struct GraphState {
    GraphCamera camera{};
    std::array<ParamSlider, kMaxSliders> sliders{};
    std::array<GraphFunction, kMaxGraphFunctions> functions{};
    bool degrees = false;
    bool trace_enabled = false;
    double trace_x = 0.0;
    std::size_t active_fn = 0;
};

// ---- Grapher API ----

void init_graph_state(GraphState& state) noexcept;
bool set_function_expr(GraphState& state, std::size_t index, std::string_view expr) noexcept;
[[nodiscard]] EvalContext build_graph_context(const GraphState& state, double x) noexcept;
std::size_t sample_function(const GraphFunction& fn, const GraphState& state, GraphSample* out, std::size_t count) noexcept;
[[nodiscard]] EvalResult evaluate_trace(const GraphState& state) noexcept;

} // namespace jnumcalc
