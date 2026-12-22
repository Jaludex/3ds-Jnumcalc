#include "3ds/ui_common.hpp"

#include <algorithm>
#include <cmath>

namespace jnumcalc::ui {

// ---- State & numerics helpers ----

void compile_fn_into(GraphFunction& fn, std::string_view expr) noexcept {
    const std::size_t len = std::min(expr.size(), kMaxInputLen);
    for (std::size_t i = 0; i < len; ++i) {
        fn.expr[i] = expr[i];
    }
    fn.expr[len] = '\0';
    const auto compiled = compile_expr(std::string_view{fn.expr.data(), len});
    fn.compiled = compiled.expr;
    fn.error = compiled.error;
    fn.visible = compiled.ok();
}

void run_root_solve(AppState& app) noexcept {
    app.root_scroll = 0;
    if (app.root_fn.error != EvalError::none || app.root_fn.compiled.empty()) {
        app.root_res = RootResult{};
        app.root_res.status = RootStatus::eval_error;
        return;
    }
    const EvalContext ctx{};
    app.root_res = solve_root(app.root_fn.compiled, ctx, app.root_cfg);
}

void reset_interp_pts(AppState& app) noexcept {
    app.interp_pts[0] = {-2.0, 1.0};
    app.interp_pts[1] = {-1.0, 0.0};
    app.interp_pts[2] = {0.0, 1.0};
    app.interp_pts[3] = {1.0, 2.0};
    app.interp_pts[4] = {2.0, 0.0};
    app.interp_count = 5;
    app.interp_sel = 0;
    app.interp_eval_x = 0.5;
}

void refit_interp(AppState& app) noexcept {
    app.interp_model = fit_interpolation(
        app.interp_pts.data(),
        app.interp_count,
        app.interp_method,
        app.interp_ls_deg
    );
}

void run_calculus(AppState& app) noexcept {
    if (app.calc_fn.error != EvalError::none || app.calc_fn.compiled.empty()) {
        app.int_res = IntResult{};
        app.diff_res = DiffResult{};
        return;
    }
    const EvalContext ctx{};
    app.int_res = integrate(app.calc_fn.compiled, ctx, app.int_cfg);
    app.diff_res = differentiate(app.calc_fn.compiled, ctx, app.calc_x0);
}

void reset_linalg(AppState& app) noexcept {
    app.lin_sys = LinearSystem{};
    app.lin_sys.n = 3;
    app.lin_sys.a[0][0] = 4.0;  app.lin_sys.a[0][1] = -1.0; app.lin_sys.a[0][2] = 0.0;  app.lin_sys.b[0] = 3.0;
    app.lin_sys.a[1][0] = -1.0; app.lin_sys.a[1][1] = 4.0;  app.lin_sys.a[1][2] = -1.0; app.lin_sys.b[1] = 2.0;
    app.lin_sys.a[2][0] = 0.0;  app.lin_sys.a[2][1] = -1.0; app.lin_sys.a[2][2] = 4.0;  app.lin_sys.b[2] = 3.0;
    app.lin_row = 0;
    app.lin_col = 0;
}

void run_linalg(AppState& app) noexcept {
    app.lin_res = solve_linear(app.lin_sys, app.lin_cfg);
}

void run_ode(AppState& app) noexcept {
    app.ode_scroll = 0;
    if (app.ode_fn.error != EvalError::none || app.ode_fn.compiled.empty()) {
        app.ode_res = OdeResult{};
        app.ode_res.status = OdeStatus::eval_error;
        return;
    }
    app.ode_res = solve_ode(app.ode_fn.compiled, EvalContext{}, app.ode_cfg);
}

void init_app_state(AppState& app) noexcept {
    init_graph_state(app.graph);
    init_graph3d_state(app.graph3d);

    reset_interp_pts(app);
    refit_interp(app);

    compile_fn_into(app.calc_fn, "x^2");
    run_calculus(app);

    reset_linalg(app);
    run_linalg(app);

    compile_fn_into(app.ode_fn, "y");
    run_ode(app);

    compile_fn_into(app.root_fn, "x^3 - x - 2");
    run_root_solve(app);
}

void commit_active_edit(AppState& app) noexcept {
    const std::string_view expr{app.edit_calc.input.data(), app.edit_calc.input_len};
    switch (app.mode) {
    case AppMode::graph_edit: {
        const bool ok = set_function_expr(app.graph, app.edit_fn_idx, expr);
        if (ok && app.edit_calc.input_len > 0) {
            app.graph.functions[app.edit_fn_idx].visible = true;
            app.graph.active_fn = app.edit_fn_idx;
        }
        app.mode = AppMode::grapher;
        break;
    }
    case AppMode::graph3d_edit: {
        const bool ok = set_surface_expr(app.graph3d, app.edit_fn_idx, expr);
        if (ok && app.edit_calc.input_len > 0) {
            app.graph3d.surfaces[app.edit_fn_idx].visible = true;
            app.active_surface_3d = app.edit_fn_idx;
        }
        app.graph3d.dirty = true;
        app.probe_3d_dirty = true;
        app.mode = AppMode::grapher3d;
        break;
    }
    case AppMode::root_edit:
        compile_fn_into(app.root_fn, expr);
        run_root_solve(app);
        app.mode = AppMode::numerics;
        break;
    case AppMode::calc_edit:
        compile_fn_into(app.calc_fn, expr);
        run_calculus(app);
        app.mode = AppMode::numerics;
        break;
    case AppMode::ode_edit:
        compile_fn_into(app.ode_fn, expr);
        run_ode(app);
        app.mode = AppMode::numerics;
        break;
    default:
        break;
    }
}

// ---- Shared drawing & tab helpers ----

void draw_text(C2D_TextBuf buf, const char* str, float x, float y, float scale, u32 color, u32 flags) {
    C2D_Text text{};
    C2D_TextParse(&text, buf, str);
    C2D_TextOptimize(&text);
    C2D_DrawText(&text, C2D_WithColor | flags, x, y, 0.5f, scale, scale, color);
}

void draw_button(C2D_TextBuf buf, const Rect& r, const char* label, u32 fill, u32 text_color) {
    C2D_DrawRectSolid(
        static_cast<float>(r.x),
        static_cast<float>(r.y),
        0.0f,
        static_cast<float>(r.w),
        static_cast<float>(r.h),
        fill
    );
    draw_text(
        buf,
        label,
        static_cast<float>(r.x) + static_cast<float>(r.w) * 0.5f,
        static_cast<float>(r.y) + 3.0f,
        0.42f,
        text_color,
        C2D_AlignCenter
    );
}

void draw_tab_bar(C2D_TextBuf buf, AppMode active_tab) {
    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 320.0f, 24.0f, kColorHeader);
    draw_button(buf, kTabCalcRect, "CALC", (active_tab == AppMode::calculator) ? kColorKeyToggleOn : kColorKeyToggle);
    draw_button(buf, kTabGraphRect, "2D", (active_tab == AppMode::grapher) ? kColorKeyToggleOn : kColorKeyToggle);
    draw_button(buf, kTabGraph3DRect, "3D", (active_tab == AppMode::grapher3d) ? kColorKeyToggleOn : kColorKeyToggle);
    draw_button(buf, kTabNumRect, "NUM", (active_tab == AppMode::numerics) ? kColorKeyToggleOn : kColorKeyToggle);
}

bool handle_tab_touch(AppState& app, int px, int py) noexcept {
    if (kTabCalcRect.contains(px, py)) {
        if (app.mode == AppMode::grapher) {
            app.calc.degrees = app.graph.degrees;
        } else if (app.mode == AppMode::grapher3d) {
            app.calc.degrees = app.graph3d.degrees;
        }
        app.mode = AppMode::calculator;
        app.active_key = -1;
        return true;
    }
    if (kTabGraphRect.contains(px, py)) {
        if (app.mode == AppMode::calculator) {
            app.graph.degrees = app.calc.degrees;
        } else if (app.mode == AppMode::grapher3d) {
            app.graph.degrees = app.graph3d.degrees;
        }
        app.mode = AppMode::grapher;
        app.active_key = -1;
        return true;
    }
    if (kTabGraph3DRect.contains(px, py)) {
        bool deg = app.graph3d.degrees;
        if (app.mode == AppMode::calculator) {
            deg = app.calc.degrees;
        } else if (app.mode == AppMode::grapher) {
            deg = app.graph.degrees;
        }
        if (deg != app.graph3d.degrees) {
            app.graph3d.degrees = deg;
            app.graph3d.dirty = true;
            app.probe_3d_dirty = true;
        }
        app.mode = AppMode::grapher3d;
        app.active_key = -1;
        return true;
    }
    if (kTabNumRect.contains(px, py)) {
        app.mode = AppMode::numerics;
        app.active_key = -1;
        return true;
    }
    return false;
}

void draw_2d_axes_grid(const GraphCamera& cam, float y_top, bool draw_grid) {
    const float w = static_cast<float>(kGraphWidth);
    const float h = static_cast<float>(kGraphHeight);

    if (draw_grid) {
        const double step_x = GraphCamera::grid_step(cam.scale_x);
        const double step_y = GraphCamera::grid_step(cam.scale_y);
        const double wx_min = cam.screen_to_world_x(0.0);
        const double wx_max = cam.screen_to_world_x(static_cast<double>(kGraphWidth));
        const double wy_min = cam.screen_to_world_y(static_cast<double>(kGraphHeight));
        const double wy_max = cam.screen_to_world_y(static_cast<double>(y_top));

        for (double wx = std::floor(wx_min / step_x) * step_x; wx <= wx_max + step_x * 0.5; wx += step_x) {
            const float sx = static_cast<float>(cam.world_to_screen_x(wx));
            if (sx >= 0.0f && sx <= w) {
                C2D_DrawLine(sx, y_top, kColorGrid, sx, h, kColorGrid, 1.0f, 0.0f);
            }
        }
        for (double wy = std::floor(wy_min / step_y) * step_y; wy <= wy_max + step_y * 0.5; wy += step_y) {
            const float sy = static_cast<float>(cam.world_to_screen_y(wy));
            if (sy >= y_top && sy <= h) {
                C2D_DrawLine(0.0f, sy, kColorGrid, w, sy, kColorGrid, 1.0f, 0.0f);
            }
        }
    }

    const float ax = static_cast<float>(cam.world_to_screen_x(0.0));
    const float ay = static_cast<float>(cam.world_to_screen_y(0.0));
    if (ax >= 0.0f && ax <= w) {
        C2D_DrawLine(ax, y_top, kColorAxis, ax, h, kColorAxis, 1.5f, 0.1f);
    }
    if (ay >= y_top && ay <= h) {
        C2D_DrawLine(0.0f, ay, kColorAxis, w, ay, kColorAxis, 1.5f, 0.1f);
    }
}

} // namespace jnumcalc::ui
