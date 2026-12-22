#pragma once

#include "app/calculator.hpp"
#include "app/grapher.hpp"
#include "app/grapher3d.hpp"
#include "3ds/renderer3d.hpp"
#include "core/calculus.hpp"
#include "core/interp.hpp"
#include "core/linalg.hpp"
#include "core/ode.hpp"
#include "core/roots.hpp"

#include <citro2d.h>
#include <3ds.h>

#include <array>
#include <cstddef>
#include <string_view>

namespace jnumcalc::ui {

// ---- App mode ----

enum class AppMode {
    calculator,
    grapher,
    graph_edit,
    grapher3d,
    graph3d_edit,
    numerics,
    root_edit,
    calc_edit,
    ode_edit,
    help,
};

enum class NumSubMode {
    roots,
    interp,
    calculus,
    linalg,
    ode,
};

// ---- Palette ----

inline constexpr u32 kColorBgTop = C2D_Color32(16, 20, 28, 255);
inline constexpr u32 kColorBgBottom = C2D_Color32(18, 22, 31, 255);
inline constexpr u32 kColorHeader = C2D_Color32(26, 33, 46, 255);
inline constexpr u32 kColorPanel = C2D_Color32(30, 38, 52, 255);
inline constexpr u32 kColorEditor = C2D_Color32(22, 28, 40, 255);
inline constexpr u32 kColorBorder = C2D_Color32(54, 67, 92, 255);
inline constexpr u32 kColorGrid = C2D_Color32(34, 42, 58, 255);
inline constexpr u32 kColorAxis = C2D_Color32(96, 112, 140, 255);

inline constexpr u32 kColorKeyNumber = C2D_Color32(48, 58, 78, 255);
inline constexpr u32 kColorKeyOp = C2D_Color32(58, 74, 104, 255);
inline constexpr u32 kColorKeyFunc = C2D_Color32(36, 46, 66, 255);
inline constexpr u32 kColorKeyAction = C2D_Color32(82, 48, 58, 255);
inline constexpr u32 kColorKeyAccent = C2D_Color32(44, 126, 214, 255);
inline constexpr u32 kColorKeyToggle = C2D_Color32(42, 62, 82, 255);
inline constexpr u32 kColorKeyToggleOn = C2D_Color32(66, 138, 208, 255);
inline constexpr u32 kColorKeyPressed = C2D_Color32(104, 168, 240, 255);

inline constexpr u32 kColorText = C2D_Color32(240, 244, 250, 255);
inline constexpr u32 kColorMuted = C2D_Color32(150, 166, 190, 255);
inline constexpr u32 kColorAccent = C2D_Color32(96, 184, 255, 255);
inline constexpr u32 kColorError = C2D_Color32(245, 108, 108, 255);

inline constexpr std::array<u32, kMaxGraphFunctions> kFnColors = {{
    C2D_Color32(72, 178, 255, 255),
    C2D_Color32(255, 112, 112, 255),
    C2D_Color32(86, 214, 140, 255),
    C2D_Color32(250, 196, 84, 255),
}};

// ---- Application state ----

struct AppState {
    AppMode mode = AppMode::calculator;
    AppMode return_mode = AppMode::calculator;
    std::size_t help_page = 0;

    CalculatorState calc{};
    CalculatorState edit_calc{};
    GraphState graph{};
    std::size_t edit_fn_idx = 0;

    Graph3DState graph3d{};
    RenderMode3D render_mode_3d = RenderMode3D::both;
    bool show_axes_3d = true;
    bool trace_3d = false;
    double trace_3d_x = 0.0;
    double trace_3d_y = 0.0;
    std::size_t active_surface_3d = 0;
    std::size_t preset_3d_idx = 0;
    Probe3D probe_3d{};
    bool probe_3d_dirty = true;
    bool orbiting_touch_3d = false;
    bool drag_pan_3d = false;
    int active_slider_3d = -1;

    int active_key = -1;
    int active_slider = -1;
    bool panning_touch = false;
    touchPosition prev_touch{};

    NumSubMode num_sub = NumSubMode::roots;

    RootConfig root_cfg{};
    GraphFunction root_fn{};
    RootResult root_res{};
    bool root_show_graph = false;
    std::size_t root_scroll = 0;

    std::array<DataPoint, kMaxDataPoints> interp_pts{};
    std::size_t interp_count = 5;
    std::size_t interp_sel = 0;
    InterpMethod interp_method = InterpMethod::lagrange;
    std::size_t interp_ls_deg = 1;
    double interp_eval_x = 0.5;
    bool interp_show_graph = true;
    InterpModel interp_model{};

    GraphFunction calc_fn{};
    IntConfig int_cfg{};
    IntResult int_res{};
    DiffResult diff_res{};
    double calc_x0 = 1.0;
    bool calc_show_graph = false;

    LinearSystem lin_sys{};
    LinearConfig lin_cfg{};
    LinearResult lin_res{};
    std::size_t lin_row = 0;
    std::size_t lin_col = 0;

    GraphFunction ode_fn{};
    OdeConfig ode_cfg{};
    OdeResult ode_res{};
    bool ode_show_graph = true;
    std::size_t ode_scroll = 0;

    // Shared draw scratch buffers (one screen drawn per frame).
    std::array<GraphSample, kGraphWidth> sample_scratch{};
    GraphState plot_scratch{};
};

// ---- State & numerics helpers ----

void init_app_state(AppState& app) noexcept;
void compile_fn_into(GraphFunction& fn, std::string_view expr) noexcept;
void run_root_solve(AppState& app) noexcept;
void reset_interp_pts(AppState& app) noexcept;
void refit_interp(AppState& app) noexcept;
void run_calculus(AppState& app) noexcept;
void reset_linalg(AppState& app) noexcept;
void run_linalg(AppState& app) noexcept;
void run_ode(AppState& app) noexcept;
void commit_active_edit(AppState& app) noexcept;

// ---- Shared drawing & tab helpers ----

void draw_text(C2D_TextBuf buf, const char* str, float x, float y, float scale, u32 color, u32 flags = 0);
void draw_button(C2D_TextBuf buf, const Rect& r, const char* label, u32 fill, u32 text_color = kColorText);
void draw_tab_bar(C2D_TextBuf buf, AppMode active_tab);
bool handle_tab_touch(AppState& app, int px, int py) noexcept;
void draw_2d_axes_grid(const GraphCamera& cam, float y_top, bool draw_grid = true);

} // namespace jnumcalc::ui
