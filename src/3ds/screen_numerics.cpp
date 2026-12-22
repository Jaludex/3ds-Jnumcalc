#include "3ds/screen_numerics.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

namespace jnumcalc::ui {

namespace {

// ---- Numerics rects ----

constexpr Rect kNumSubModeRect{154, 2, 74, 20};
constexpr Rect kNumViewToggleRect{232, 2, 54, 20};
constexpr Rect kNumHelpRect{290, 2, 26, 20};
constexpr Rect kNumEditRect{264, 56, 50, 22};

constexpr Rect kNumAMinusRect{186, 86, 40, 22};
constexpr Rect kNumAPlusRect{230, 86, 40, 22};
constexpr Rect kNumBMinusRect{186, 114, 40, 22};
constexpr Rect kNumBPlusRect{230, 114, 40, 22};
constexpr Rect kNumTolRect{6, 144, 150, 24};
constexpr Rect kNumMaxIterRect{164, 144, 150, 24};
constexpr Rect kNumSolveRect{6, 184, 150, 40};
constexpr Rect kNumModeViewRect{164, 184, 150, 40};

constexpr Rect kInterpPrevPtRect{6, 56, 28, 22};
constexpr Rect kInterpNextPtRect{194, 56, 28, 22};
constexpr Rect kInterpAddPtRect{226, 56, 42, 22};
constexpr Rect kInterpDelPtRect{272, 56, 42, 22};
constexpr Rect kInterpXMinusRect{186, 86, 40, 22};
constexpr Rect kInterpXPlusRect{230, 86, 40, 22};
constexpr Rect kInterpYMinusRect{186, 114, 40, 22};
constexpr Rect kInterpYPlusRect{230, 114, 40, 22};
constexpr Rect kInterpEvalMinusRect{124, 144, 34, 24};
constexpr Rect kInterpEvalPlusRect{162, 144, 34, 24};
constexpr Rect kInterpDegRect{202, 144, 112, 24};

constexpr Rect calc_method_rect(std::size_t idx) noexcept {
    return Rect{4 + static_cast<int>(idx) * 63, 28, 60, 22};
}

constexpr Rect kCalcX0MinusRect{186, 142, 40, 22};
constexpr Rect kCalcX0PlusRect{230, 142, 40, 22};
constexpr Rect kCalcNRect{274, 86, 40, 50};

constexpr Rect kLinCellLeftRect{6, 56, 32, 22};
constexpr Rect kLinCellRightRect{42, 56, 32, 22};
constexpr Rect kLinCellUpRect{78, 56, 32, 22};
constexpr Rect kLinCellDownRect{114, 56, 32, 22};
constexpr Rect kLinSizeRect{248, 56, 66, 22};
constexpr Rect kLinValMinusRect{186, 92, 46, 28};
constexpr Rect kLinValPlusRect{238, 92, 46, 28};

constexpr Rect ode_method_rect(std::size_t idx) noexcept {
    return Rect{6 + static_cast<int>(idx) * 104, 28, 100, 22};
}

constexpr Rect kOdeXEndMinusRect{124, 142, 34, 22};
constexpr Rect kOdeXEndPlusRect{162, 142, 34, 22};
constexpr Rect kOdeStepsRect{202, 142, 112, 22};

constexpr Rect num_method_rect(std::size_t idx) noexcept {
    return Rect{6 + static_cast<int>(idx) * 78, 28, 74, 22};
}

// ---- Root-finding screens ----

void draw_root_top_screen(C3D_RenderTarget* target, C2D_TextBuf buf, AppState& app) {
    const GraphFunction& fn = app.root_fn;
    const RootConfig& cfg = app.root_cfg;
    const RootResult& res = app.root_res;
    const bool show_graph = app.root_show_graph;
    const std::size_t scroll = app.root_scroll;

    C2D_TargetClear(target, kColorBgTop);
    C2D_SceneBegin(target);

    if (show_graph) {
        GraphState& plot = app.plot_scratch;
        plot.camera.reset();
        plot.degrees = false;
        plot.functions[0] = fn;
        plot.functions[0].visible = true;

        const bool has_b = (cfg.method == RootMethod::bisection || cfg.method == RootMethod::secant);
        double min_x = cfg.a;
        double max_x = cfg.a;
        if (has_b) {
            min_x = std::min(min_x, cfg.b);
            max_x = std::max(max_x, cfg.b);
        }
        if (res.iterations > 0) {
            min_x = std::min(min_x, res.root);
            max_x = std::max(max_x, res.root);
        }
        const double span = std::max(4.0, (max_x - min_x) * 1.6);
        plot.camera.center_x = 0.5 * (min_x + max_x);
        plot.camera.center_y = 0.0;
        plot.camera.scale_x = std::clamp(static_cast<double>(kGraphWidth) / span, 4.0, 400.0);
        plot.camera.scale_y = plot.camera.scale_x;

        draw_2d_axes_grid(plot.camera, 22.0f);

        // y = x reference line for Fixed-Point
        if (cfg.method == RootMethod::fixed_point) {
            const double wx_min = plot.camera.screen_to_world_x(0.0);
            const double wx_max = plot.camera.screen_to_world_x(static_cast<double>(kGraphWidth));
            const float sx0 = 0.0f;
            const float sy0 = static_cast<float>(plot.camera.world_to_screen_y(wx_min));
            const float sx1 = 400.0f;
            const float sy1 = static_cast<float>(plot.camera.world_to_screen_y(wx_max));
            C2D_DrawLine(sx0, sy0, kColorMuted, sx1, sy1, kColorMuted, 1.0f, 0.2f);
        }

        // Function curve
        const std::size_t count = sample_function(plot.functions[0], plot, app.sample_scratch.data(), app.sample_scratch.size());
        for (std::size_t i = 1; i < count; ++i) {
            const auto& prev = app.sample_scratch[i - 1];
            const auto& cur = app.sample_scratch[i];
            if (!cur.valid || !cur.connect_prev) {
                continue;
            }
            if ((prev.sy < 0.0f && cur.sy < 0.0f) || (prev.sy > 260.0f && cur.sy > 260.0f)) {
                continue;
            }
            C2D_DrawLine(prev.sx, prev.sy, kFnColors[0], cur.sx, cur.sy, kFnColors[0], 2.0f, 0.3f);
        }

        // Iteration markers & final root crosshair
        for (std::size_t i = 0; i < res.iterations; ++i) {
            const float ix = static_cast<float>(plot.camera.world_to_screen_x(res.table[i].x));
            const float iy = static_cast<float>(plot.camera.world_to_screen_y(
                (cfg.method == RootMethod::fixed_point) ? res.table[i].x : res.table[i].fx
            ));
            if (ix >= 2.0f && ix <= 398.0f && iy >= 24.0f && iy <= 238.0f) {
                C2D_DrawRectSolid(ix - 1.5f, iy - 1.5f, 0.4f, 3.0f, 3.0f, kFnColors[3]);
            }
        }
        if (res.iterations > 0) {
            const float rx = static_cast<float>(plot.camera.world_to_screen_x(res.root));
            const float ry = static_cast<float>(plot.camera.world_to_screen_y(
                (cfg.method == RootMethod::fixed_point) ? res.root : 0.0
            ));
            if (rx >= 0.0f && rx <= 400.0f && ry >= 22.0f && ry <= 240.0f) {
                C2D_DrawLine(rx - 7.0f, ry, kFnColors[1], rx + 7.0f, ry, kFnColors[1], 1.5f, 0.5f);
                C2D_DrawLine(rx, ry - 7.0f, kFnColors[1], rx, ry + 7.0f, kFnColors[1], 1.5f, 0.5f);
            }
        }

        C2D_DrawRectSolid(0.0f, 0.0f, 0.6f, 400.0f, 22.0f, kColorHeader);
        char hdr[96];
        if (res.converged()) {
            char rb[24];
            format_number(res.root, rb, sizeof(rb));
            std::snprintf(hdr, sizeof(hdr), "%s  |  root = %s (%zu iter)", root_method_name(cfg.method), rb, res.iterations);
        } else {
            std::snprintf(hdr, sizeof(hdr), "%s  |  %s", root_method_name(cfg.method), root_status_message(res.status));
        }
        draw_text(buf, hdr, 10.0f, 4.0f, 0.42f, res.converged() ? kColorAccent : kColorError);
        return;
    }

    // Table view
    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 400.0f, 24.0f, kColorHeader);
    char hdr[64];
    std::snprintf(hdr, sizeof(hdr), "3ds-Jnumcalc  |  ROOTS - %s", root_method_name(cfg.method));
    draw_text(buf, hdr, 10.0f, 5.0f, 0.46f, kColorText);

    // Summary bar
    C2D_DrawRectSolid(8.0f, 28.0f, 0.0f, 384.0f, 28.0f, kColorPanel);
    if (res.converged()) {
        char rb[24];
        format_number(res.root, rb, sizeof(rb));
        char summary[96];
        std::snprintf(summary, sizeof(summary), "Root x = %s   (%zu iterations)", rb, res.iterations);
        draw_text(buf, summary, 16.0f, 34.0f, 0.46f, kColorAccent);
    } else {
        draw_text(buf, root_status_message(res.status), 16.0f, 34.0f, 0.46f, kColorError);
    }

    // Table header & rows
    C2D_DrawRectSolid(8.0f, 60.0f, 0.0f, 384.0f, 172.0f, kColorEditor);
    C2D_DrawRectSolid(8.0f, 60.0f, 0.1f, 384.0f, 20.0f, kColorHeader);
    draw_text(buf, "k", 18.0f, 63.0f, 0.40f, kColorMuted);
    draw_text(buf, "x_k", 60.0f, 63.0f, 0.40f, kColorMuted);
    draw_text(buf, (cfg.method == RootMethod::fixed_point) ? "g(x)-x" : "f(x_k)", 180.0f, 63.0f, 0.40f, kColorMuted);
    draw_text(buf, "error", 380.0f, 63.0f, 0.40f, kColorMuted, C2D_AlignRight);

    constexpr std::size_t kVisibleRows = 7;
    if (res.iterations == 0) {
        draw_text(buf, "No iterations recorded", 200.0f, 134.0f, 0.44f, kColorMuted, C2D_AlignCenter);
    } else {
        const std::size_t start = std::min(scroll, (res.iterations > kVisibleRows) ? (res.iterations - kVisibleRows) : 0);
        const std::size_t end = std::min(res.iterations, start + kVisibleRows);
        for (std::size_t i = start; i < end; ++i) {
            const auto& row = res.table[i];
            const float y = 84.0f + static_cast<float>(i - start) * 20.0f;

            char kb[12];
            char xb[24];
            char fb[24];
            char eb[24];
            std::snprintf(kb, sizeof(kb), "%zu", row.iter);
            format_number(row.x, xb, sizeof(xb));
            std::snprintf(fb, sizeof(fb), "%.4g", row.fx);
            std::snprintf(eb, sizeof(eb), "%.3g", row.error);

            draw_text(buf, kb, 18.0f, y, 0.40f, kColorMuted);
            draw_text(buf, xb, 60.0f, y, 0.40f, kColorText);
            draw_text(buf, fb, 180.0f, y, 0.40f, kColorText);
            draw_text(buf, eb, 380.0f, y, 0.40f, kColorAccent, C2D_AlignRight);
        }
    }
}

void draw_root_bottom_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const GraphFunction& fn,
    const RootConfig& cfg,
    bool show_graph
) {
    C2D_TargetClear(target, kColorBgBottom);
    C2D_SceneBegin(target);

    draw_tab_bar(buf, AppMode::numerics);
    draw_button(buf, kNumSubModeRect, "Mod:Roots", kColorKeyFunc);
    draw_button(buf, kNumViewToggleRect, show_graph ? "Table" : "Graph", kColorKeyToggle);
    draw_button(buf, kNumHelpRect, "?", kColorKeyFunc);

    constexpr std::array<const char*, 4> kMethodLabels = {{"Bisect", "FixPt", "Newton", "Secant"}};
    for (std::size_t i = 0; i < 4; ++i) {
        const bool active = (static_cast<std::size_t>(cfg.method) == i);
        draw_button(buf, num_method_rect(i), kMethodLabels[i], active ? kColorKeyToggleOn : kColorKeyFunc);
    }

    C2D_DrawRectSolid(6.0f, 56.0f, 0.0f, 254.0f, 22.0f, kColorPanel);
    char fn_line[72];
    const char fn_prefix = (cfg.method == RootMethod::fixed_point) ? 'g' : 'f';
    if (fn.error != EvalError::none) {
        std::snprintf(fn_line, sizeof(fn_line), "%c(x): %s", fn_prefix, error_message(fn.error));
    } else {
        std::snprintf(fn_line, sizeof(fn_line), "%c(x) = %.24s", fn_prefix, fn.expr.data());
    }
    draw_text(buf, fn_line, 12.0f, 60.0f, 0.42f, (fn.error != EvalError::none) ? kColorError : kColorText);
    draw_button(buf, kNumEditRect, "Edit", kColorKeyFunc);

    C2D_DrawRectSolid(6.0f, 86.0f, 0.0f, 176.0f, 22.0f, kColorEditor);
    char ab[24];
    format_number(cfg.a, ab, sizeof(ab));
    char aline[48];
    const char* a_lbl = (cfg.method == RootMethod::bisection) ? "a =" : "x0 =";
    std::snprintf(aline, sizeof(aline), "%s %s", a_lbl, ab);
    draw_text(buf, aline, 12.0f, 90.0f, 0.44f, kColorText);
    draw_button(buf, kNumAMinusRect, "-", kColorKeyOp);
    draw_button(buf, kNumAPlusRect, "+", kColorKeyOp);

    const bool uses_b = (cfg.method == RootMethod::bisection || cfg.method == RootMethod::secant);
    C2D_DrawRectSolid(6.0f, 114.0f, 0.0f, 176.0f, 22.0f, kColorEditor);
    if (uses_b) {
        char bb[24];
        format_number(cfg.b, bb, sizeof(bb));
        char bline[48];
        const char* b_lbl = (cfg.method == RootMethod::bisection) ? "b =" : "x1 =";
        std::snprintf(bline, sizeof(bline), "%s %s", b_lbl, bb);
        draw_text(buf, bline, 12.0f, 118.0f, 0.44f, kColorText);
        draw_button(buf, kNumBMinusRect, "-", kColorKeyOp);
        draw_button(buf, kNumBPlusRect, "+", kColorKeyOp);
    } else {
        draw_text(buf, "(single initial guess)", 12.0f, 118.0f, 0.40f, kColorMuted);
    }

    char tol_lbl[32];
    std::snprintf(tol_lbl, sizeof(tol_lbl), "tol: %.0e", cfg.tol);
    draw_button(buf, kNumTolRect, tol_lbl, kColorKeyFunc);

    char max_lbl[32];
    std::snprintf(max_lbl, sizeof(max_lbl), "max: %zu", cfg.max_iter);
    draw_button(buf, kNumMaxIterRect, max_lbl, kColorKeyFunc);

    draw_button(buf, kNumSolveRect, "Solve (A)", kColorKeyAccent);
    draw_button(buf, kNumModeViewRect, show_graph ? "View: Table (Y)" : "View: Graph (Y)", kColorKeyToggle);
}

// ---- Interpolation screens ----

void draw_interp_top_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const InterpModel& model,
    double eval_x,
    std::size_t selected_pt,
    bool show_graph
) {
    C2D_TargetClear(target, kColorBgTop);
    C2D_SceneBegin(target);

    if (show_graph && model.ok()) {
        GraphCamera cam{};
        double min_x = model.pts[0].x;
        double max_x = model.pts[0].x;
        double min_y = model.pts[0].y;
        double max_y = model.pts[0].y;
        for (std::size_t i = 1; i < model.count; ++i) {
            min_x = std::min(min_x, model.pts[i].x);
            max_x = std::max(max_x, model.pts[i].x);
            min_y = std::min(min_y, model.pts[i].y);
            max_y = std::max(max_y, model.pts[i].y);
        }
        min_x = std::min(min_x, eval_x);
        max_x = std::max(max_x, eval_x);

        const double span_x = std::max(3.0, (max_x - min_x) * 1.4);
        const double span_y = std::max(3.0, (max_y - min_y) * 1.5);
        cam.center_x = 0.5 * (min_x + max_x);
        cam.center_y = 0.5 * (min_y + max_y);
        cam.scale_x = std::clamp(static_cast<double>(kGraphWidth) / span_x, 4.0, 400.0);
        cam.scale_y = std::clamp(static_cast<double>(kGraphHeight - 24) / span_y, 4.0, 400.0);

        draw_2d_axes_grid(cam, 22.0f);

        bool prev_ok = false;
        float prev_sx = 0.0f;
        float prev_sy = 0.0f;
        for (int px = 0; px < kGraphWidth; ++px) {
            const double wx = cam.screen_to_world_x(static_cast<double>(px));
            const auto ev = eval_interpolation(model, wx);
            if (!ev.ok()) {
                prev_ok = false;
                continue;
            }
            const float sx = static_cast<float>(px);
            const float sy = static_cast<float>(cam.world_to_screen_y(ev.value));
            if (prev_ok && std::fabs(sy - prev_sy) < 300.0f &&
                !((prev_sy < 0.0f && sy < 0.0f) || (prev_sy > 260.0f && sy > 260.0f))) {
                C2D_DrawLine(prev_sx, prev_sy, kFnColors[0], sx, sy, kFnColors[0], 2.0f, 0.3f);
            }
            prev_sx = sx;
            prev_sy = sy;
            prev_ok = true;
        }

        for (std::size_t i = 0; i < model.count; ++i) {
            const float px = static_cast<float>(cam.world_to_screen_x(model.pts[i].x));
            const float py = static_cast<float>(cam.world_to_screen_y(model.pts[i].y));
            if (px >= 2.0f && px <= 398.0f && py >= 24.0f && py <= 238.0f) {
                C2D_DrawRectSolid(px - 3.0f, py - 3.0f, 0.45f, 6.0f, 6.0f, kFnColors[3]);
            }
        }

        const auto ev = eval_interpolation(model, eval_x);
        C2D_DrawRectSolid(0.0f, 0.0f, 0.6f, 400.0f, 22.0f, kColorHeader);
        if (ev.ok()) {
            const float ex = static_cast<float>(cam.world_to_screen_x(eval_x));
            const float ey = static_cast<float>(cam.world_to_screen_y(ev.value));
            if (ex >= 0.0f && ex <= 400.0f && ey >= 22.0f && ey <= 240.0f) {
                C2D_DrawLine(ex - 6.0f, ey, kFnColors[1], ex + 6.0f, ey, kFnColors[1], 1.5f, 0.5f);
                C2D_DrawLine(ex, ey - 6.0f, kFnColors[1], ex, ey + 6.0f, kFnColors[1], 1.5f, 0.5f);
            }
            char xb[20];
            char yb[20];
            format_number(eval_x, xb, sizeof(xb));
            format_number(ev.value, yb, sizeof(yb));
            char hdr[96];
            if (model.method == InterpMethod::least_squares) {
                std::snprintf(hdr, sizeof(hdr), "%s(deg%zu) | P(%s)=%s  R2=%.4f",
                              interp_method_name(model.method), model.degree, xb, yb, model.r_squared);
            } else {
                std::snprintf(hdr, sizeof(hdr), "%s | P(%s) = %s",
                              interp_method_name(model.method), xb, yb);
            }
            draw_text(buf, hdr, 8.0f, 4.0f, 0.40f, kColorAccent);
        }
        return;
    }

    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 400.0f, 24.0f, kColorHeader);
    char hdr[64];
    std::snprintf(hdr, sizeof(hdr), "3ds-Jnumcalc  |  INTERP - %s", interp_method_name(model.method));
    draw_text(buf, hdr, 10.0f, 5.0f, 0.46f, kColorText);

    C2D_DrawRectSolid(8.0f, 28.0f, 0.0f, 384.0f, 36.0f, kColorPanel);
    if (!model.ok()) {
        draw_text(buf, interp_status_message(model.status), 16.0f, 38.0f, 0.46f, kColorError);
    } else {
        const auto ev = eval_interpolation(model, eval_x);
        char xb[20];
        char yb[20];
        format_number(eval_x, xb, sizeof(xb));
        format_number(ev.ok() ? ev.value : 0.0, yb, sizeof(yb));
        char line1[80];
        std::snprintf(line1, sizeof(line1), "P(%s) = %s", xb, ev.ok() ? yb : "err");
        draw_text(buf, line1, 16.0f, 32.0f, 0.46f, kColorAccent);

        if (model.method == InterpMethod::least_squares) {
            char line2[80];
            std::snprintf(line2, sizeof(line2), "deg=%zu   R^2=%.5f   RMSE=%.4g", model.degree, model.r_squared, model.rmse);
            draw_text(buf, line2, 16.0f, 48.0f, 0.40f, kColorMuted);
        } else {
            char line2[64];
            std::snprintf(line2, sizeof(line2), "Data points: %zu / %zu", model.count, kMaxDataPoints);
            draw_text(buf, line2, 16.0f, 48.0f, 0.40f, kColorMuted);
        }
    }

    C2D_DrawRectSolid(8.0f, 68.0f, 0.0f, 384.0f, 164.0f, kColorEditor);
    const std::size_t vis = std::min(model.count, std::size_t{14});
    for (std::size_t i = 0; i < vis; ++i) {
        const float col_x = (i < 7) ? 16.0f : 208.0f;
        const float row_y = 74.0f + static_cast<float>(i % 7) * 22.0f;
        char xb[16];
        char yb[16];
        format_number(model.pts[i].x, xb, sizeof(xb));
        format_number(model.pts[i].y, yb, sizeof(yb));
        char row[48];
        std::snprintf(row, sizeof(row), "%2zu: (%s, %s)", i + 1, xb, yb);
        draw_text(buf, row, col_x, row_y, 0.40f, (i == selected_pt) ? kColorAccent : kColorText);
    }
}

void draw_interp_bottom_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const DataPoint* pts,
    std::size_t count,
    std::size_t sel,
    InterpMethod method,
    std::size_t ls_deg,
    double eval_x,
    bool show_graph
) {
    C2D_TargetClear(target, kColorBgBottom);
    C2D_SceneBegin(target);

    draw_tab_bar(buf, AppMode::numerics);
    draw_button(buf, kNumSubModeRect, "Mod:Interp", kColorKeyFunc);
    draw_button(buf, kNumViewToggleRect, show_graph ? "Data" : "Graph", kColorKeyToggle);
    draw_button(buf, kNumHelpRect, "?", kColorKeyFunc);

    constexpr std::array<const char*, 4> kMethodLabels = {{"Lagrange", "Newton", "Spline", "LeastSq"}};
    for (std::size_t i = 0; i < 4; ++i) {
        const bool active = (static_cast<std::size_t>(method) == i);
        draw_button(buf, num_method_rect(i), kMethodLabels[i], active ? kColorKeyToggleOn : kColorKeyFunc);
    }

    draw_button(buf, kInterpPrevPtRect, "<", kColorKeyOp);
    C2D_DrawRectSolid(38.0f, 56.0f, 0.0f, 152.0f, 22.0f, kColorPanel);
    char pt_lbl[48];
    std::snprintf(pt_lbl, sizeof(pt_lbl), "Pt %zu / %zu", sel + 1, count);
    draw_text(buf, pt_lbl, 114.0f, 60.0f, 0.42f, kColorText, C2D_AlignCenter);
    draw_button(buf, kInterpNextPtRect, ">", kColorKeyOp);
    draw_button(buf, kInterpAddPtRect, "+Pt", kColorKeyFunc);
    draw_button(buf, kInterpDelPtRect, "-Pt", kColorKeyAction);

    const auto& pt = pts[sel];
    C2D_DrawRectSolid(6.0f, 86.0f, 0.0f, 176.0f, 22.0f, kColorEditor);
    char xb[20];
    format_number(pt.x, xb, sizeof(xb));
    char xline[40];
    std::snprintf(xline, sizeof(xline), "x%zu = %s", sel + 1, xb);
    draw_text(buf, xline, 12.0f, 90.0f, 0.44f, kColorText);
    draw_button(buf, kInterpXMinusRect, "-", kColorKeyOp);
    draw_button(buf, kInterpXPlusRect, "+", kColorKeyOp);

    C2D_DrawRectSolid(6.0f, 114.0f, 0.0f, 176.0f, 22.0f, kColorEditor);
    char yb[20];
    format_number(pt.y, yb, sizeof(yb));
    char yline[40];
    std::snprintf(yline, sizeof(yline), "y%zu = %s", sel + 1, yb);
    draw_text(buf, yline, 12.0f, 118.0f, 0.44f, kColorText);
    draw_button(buf, kInterpYMinusRect, "-", kColorKeyOp);
    draw_button(buf, kInterpYPlusRect, "+", kColorKeyOp);

    C2D_DrawRectSolid(6.0f, 144.0f, 0.0f, 114.0f, 24.0f, kColorEditor);
    char exb[16];
    format_number(eval_x, exb, sizeof(exb));
    char exline[32];
    std::snprintf(exline, sizeof(exline), "x = %s", exb);
    draw_text(buf, exline, 12.0f, 149.0f, 0.42f, kColorAccent);
    draw_button(buf, kInterpEvalMinusRect, "-", kColorKeyOp);
    draw_button(buf, kInterpEvalPlusRect, "+", kColorKeyOp);

    if (method == InterpMethod::least_squares) {
        char deg_lbl[24];
        std::snprintf(deg_lbl, sizeof(deg_lbl), "Deg: %zu", ls_deg);
        draw_button(buf, kInterpDegRect, deg_lbl, kColorKeyFunc);
    } else {
        C2D_DrawRectSolid(202.0f, 144.0f, 0.0f, 112.0f, 24.0f, kColorPanel);
        draw_text(buf, "L: 0.1 step", 258.0f, 150.0f, 0.38f, kColorMuted, C2D_AlignCenter);
    }

    draw_button(buf, kNumSolveRect, "Reset Pts (X)", kColorKeyAction);
    draw_button(buf, kNumModeViewRect, show_graph ? "View: Data (Y)" : "View: Graph (Y)", kColorKeyToggle);
}

// ---- Calculus screens ----

void draw_calculus_top_screen(C3D_RenderTarget* target, C2D_TextBuf buf, AppState& app) {
    const GraphFunction& fn = app.calc_fn;
    const IntConfig& cfg = app.int_cfg;
    const IntResult& int_res = app.int_res;
    const DiffResult& diff_res = app.diff_res;
    const double x0 = app.calc_x0;
    const bool show_graph = app.calc_show_graph;

    C2D_TargetClear(target, kColorBgTop);
    C2D_SceneBegin(target);

    if (show_graph && fn.visible && fn.error == EvalError::none) {
        GraphState& plot = app.plot_scratch;
        plot.camera.reset();
        plot.degrees = false;
        plot.functions[0] = fn;
        plot.functions[0].visible = true;

        const double lo_x = std::min(std::min(cfg.a, cfg.b), x0);
        const double hi_x = std::max(std::max(cfg.a, cfg.b), x0);
        const double span = std::max(4.0, (hi_x - lo_x) * 1.6);
        plot.camera.center_x = 0.5 * (lo_x + hi_x);
        plot.camera.center_y = 0.0;
        plot.camera.scale_x = std::clamp(static_cast<double>(kGraphWidth) / span, 4.0, 400.0);
        plot.camera.scale_y = plot.camera.scale_x;

        draw_2d_axes_grid(plot.camera, 22.0f);

        const float ay = static_cast<float>(plot.camera.world_to_screen_y(0.0));
        const std::size_t count = sample_function(plot.functions[0], plot, app.sample_scratch.data(), app.sample_scratch.size());
        const double int_lo = std::min(cfg.a, cfg.b);
        const double int_hi = std::max(cfg.a, cfg.b);
        const u32 shade = C2D_Color32(72, 169, 248, 70);

        for (std::size_t i = 0; i < count; ++i) {
            const auto& cur = app.sample_scratch[i];
            if (cur.valid && cur.wx >= int_lo && cur.wx <= int_hi) {
                const float y_top = std::clamp(std::min(cur.sy, ay), 22.0f, 240.0f);
                const float y_bot = std::clamp(std::max(cur.sy, ay), 22.0f, 240.0f);
                if (y_bot > y_top) {
                    C2D_DrawRectSolid(cur.sx, y_top, 0.2f, 1.0f, y_bot - y_top, shade);
                }
            }
            if (i > 0 && cur.valid && cur.connect_prev) {
                const auto& prev = app.sample_scratch[i - 1];
                if (!((prev.sy < 0.0f && cur.sy < 0.0f) || (prev.sy > 260.0f && cur.sy > 260.0f))) {
                    C2D_DrawLine(prev.sx, prev.sy, kFnColors[0], cur.sx, cur.sy, kFnColors[0], 2.0f, 0.3f);
                }
            }
        }

        if (diff_res.ok()) {
            const auto f0 = evaluate(fn.compiled, EvalContext{x0, 0.0, false});
            if (f0.ok()) {
                const double dx = 0.2 * span;
                const float tx0 = static_cast<float>(plot.camera.world_to_screen_x(x0 - dx));
                const float ty0 = static_cast<float>(plot.camera.world_to_screen_y(f0.value - diff_res.central * dx));
                const float tx1 = static_cast<float>(plot.camera.world_to_screen_x(x0 + dx));
                const float ty1 = static_cast<float>(plot.camera.world_to_screen_y(f0.value + diff_res.central * dx));
                C2D_DrawLine(tx0, ty0, kFnColors[1], tx1, ty1, kFnColors[1], 1.5f, 0.4f);
            }
        }

        C2D_DrawRectSolid(0.0f, 0.0f, 0.6f, 400.0f, 22.0f, kColorHeader);
        char hdr[96];
        if (int_res.ok()) {
            char vb[24];
            format_number(int_res.value, vb, sizeof(vb));
            std::snprintf(hdr, sizeof(hdr), "%s  |  Integral = %s", int_method_name(cfg.method), vb);
        } else {
            std::snprintf(hdr, sizeof(hdr), "%s  |  %s", int_method_name(cfg.method), calc_status_message(int_res.status));
        }
        draw_text(buf, hdr, 10.0f, 4.0f, 0.42f, int_res.ok() ? kColorAccent : kColorError);
        return;
    }

    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 400.0f, 24.0f, kColorHeader);
    char hdr[64];
    std::snprintf(hdr, sizeof(hdr), "3ds-Jnumcalc  |  CALCULUS - %s", int_method_name(cfg.method));
    draw_text(buf, hdr, 10.0f, 5.0f, 0.46f, kColorText);

    C2D_DrawRectSolid(8.0f, 30.0f, 0.0f, 384.0f, 84.0f, kColorPanel);
    char ab[16];
    char bb[16];
    format_number(cfg.a, ab, sizeof(ab));
    format_number(cfg.b, bb, sizeof(bb));
    char iline1[80];
    std::snprintf(iline1, sizeof(iline1), "Definite Integral on [%s, %s]  (evals: %zu)", ab, bb, int_res.evals);
    draw_text(buf, iline1, 16.0f, 38.0f, 0.42f, kColorMuted);

    if (int_res.ok()) {
        char vb[28];
        format_number(int_res.value, vb, sizeof(vb));
        char iline2[64];
        std::snprintf(iline2, sizeof(iline2), "I = %s", vb);
        draw_text(buf, iline2, 16.0f, 62.0f, 0.56f, kColorAccent);
        if (cfg.method == IntMethod::romberg) {
            char eb[32];
            std::snprintf(eb, sizeof(eb), "err est: %.2e", int_res.error_est);
            draw_text(buf, eb, 380.0f, 68.0f, 0.40f, kColorMuted, C2D_AlignRight);
        }
    } else {
        draw_text(buf, calc_status_message(int_res.status), 16.0f, 64.0f, 0.46f, kColorError);
    }

    C2D_DrawRectSolid(8.0f, 122.0f, 0.0f, 384.0f, 110.0f, kColorEditor);
    char xb[16];
    format_number(x0, xb, sizeof(xb));
    char dline1[64];
    std::snprintf(dline1, sizeof(dline1), "Numerical Derivatives at x0 = %s (h = 1e-4)", xb);
    draw_text(buf, dline1, 16.0f, 130.0f, 0.42f, kColorMuted);

    if (diff_res.ok()) {
        char cb[24];
        char fb[24];
        char bkb[24];
        char s2b[24];
        format_number(diff_res.central, cb, sizeof(cb));
        format_number(diff_res.forward, fb, sizeof(fb));
        format_number(diff_res.backward, bkb, sizeof(bkb));
        format_number(diff_res.second, s2b, sizeof(s2b));

        char dline2[64];
        char dline3[80];
        char dline4[64];
        std::snprintf(dline2, sizeof(dline2), "f'(x0) central  = %s", cb);
        std::snprintf(dline3, sizeof(dline3), "forward = %s   |   backward = %s", fb, bkb);
        std::snprintf(dline4, sizeof(dline4), "f''(x0)         = %s", s2b);
        draw_text(buf, dline2, 16.0f, 154.0f, 0.46f, kColorText);
        draw_text(buf, dline3, 16.0f, 178.0f, 0.38f, kColorMuted);
        draw_text(buf, dline4, 16.0f, 200.0f, 0.46f, kColorAccent);
    } else {
        draw_text(buf, calc_status_message(diff_res.status), 16.0f, 164.0f, 0.46f, kColorError);
    }
}

void draw_calculus_bottom_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const GraphFunction& fn,
    const IntConfig& cfg,
    double x0,
    bool show_graph
) {
    C2D_TargetClear(target, kColorBgBottom);
    C2D_SceneBegin(target);

    draw_tab_bar(buf, AppMode::numerics);
    draw_button(buf, kNumSubModeRect, "Mod:Calc", kColorKeyFunc);
    draw_button(buf, kNumViewToggleRect, show_graph ? "Info" : "Graph", kColorKeyToggle);
    draw_button(buf, kNumHelpRect, "?", kColorKeyFunc);

    constexpr std::array<const char*, 5> kMethodLabels = {{"Trap", "S1/3", "S3/8", "Romb", "Gauss"}};
    for (std::size_t i = 0; i < 5; ++i) {
        const bool active = (static_cast<std::size_t>(cfg.method) == i);
        draw_button(buf, calc_method_rect(i), kMethodLabels[i], active ? kColorKeyToggleOn : kColorKeyFunc);
    }

    C2D_DrawRectSolid(6.0f, 56.0f, 0.0f, 254.0f, 22.0f, kColorPanel);
    char fn_line[72];
    if (fn.error != EvalError::none) {
        std::snprintf(fn_line, sizeof(fn_line), "f(x): %s", error_message(fn.error));
    } else {
        std::snprintf(fn_line, sizeof(fn_line), "f(x) = %.24s", fn.expr.data());
    }
    draw_text(buf, fn_line, 12.0f, 60.0f, 0.42f, (fn.error != EvalError::none) ? kColorError : kColorText);
    draw_button(buf, kNumEditRect, "Edit", kColorKeyFunc);

    char ab[16];
    char bb[16];
    char xb[16];
    format_number(cfg.a, ab, sizeof(ab));
    format_number(cfg.b, bb, sizeof(bb));
    format_number(x0, xb, sizeof(xb));

    C2D_DrawRectSolid(6.0f, 86.0f, 0.0f, 176.0f, 22.0f, kColorEditor);
    char aline[32];
    std::snprintf(aline, sizeof(aline), "a = %s", ab);
    draw_text(buf, aline, 12.0f, 90.0f, 0.44f, kColorText);
    draw_button(buf, kNumAMinusRect, "-", kColorKeyOp);
    draw_button(buf, kNumAPlusRect, "+", kColorKeyOp);

    C2D_DrawRectSolid(6.0f, 114.0f, 0.0f, 176.0f, 22.0f, kColorEditor);
    char bline[32];
    std::snprintf(bline, sizeof(bline), "b = %s", bb);
    draw_text(buf, bline, 12.0f, 118.0f, 0.44f, kColorText);
    draw_button(buf, kNumBMinusRect, "-", kColorKeyOp);
    draw_button(buf, kNumBPlusRect, "+", kColorKeyOp);

    char n_lbl[16];
    std::snprintf(n_lbl, sizeof(n_lbl), "n:%zu", cfg.n);
    draw_button(buf, kCalcNRect, n_lbl, kColorKeyFunc);

    C2D_DrawRectSolid(6.0f, 142.0f, 0.0f, 176.0f, 22.0f, kColorEditor);
    char xline[32];
    std::snprintf(xline, sizeof(xline), "x0 = %s", xb);
    draw_text(buf, xline, 12.0f, 146.0f, 0.44f, kColorAccent);
    draw_button(buf, kCalcX0MinusRect, "-", kColorKeyOp);
    draw_button(buf, kCalcX0PlusRect, "+", kColorKeyOp);

    draw_button(buf, kNumSolveRect, "Compute (A)", kColorKeyAccent);
    draw_button(buf, kNumModeViewRect, show_graph ? "View: Info (Y)" : "View: Graph (Y)", kColorKeyToggle);
}

// ---- Linear systems screens ----

void draw_linalg_top_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const LinearSystem& sys,
    const LinearConfig& cfg,
    const LinearResult& res,
    std::size_t sel_r,
    std::size_t sel_c
) {
    C2D_TargetClear(target, kColorBgTop);
    C2D_SceneBegin(target);

    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 400.0f, 24.0f, kColorHeader);
    char hdr[64];
    std::snprintf(hdr, sizeof(hdr), "3ds-Jnumcalc  |  LINALG - %s", linear_method_name(cfg.method));
    draw_text(buf, hdr, 10.0f, 5.0f, 0.46f, kColorText);

    C2D_DrawRectSolid(8.0f, 28.0f, 0.0f, 384.0f, 128.0f, kColorEditor);
    const std::size_t n = sys.n;
    const float col_w = 368.0f / static_cast<float>(n + 1);
    for (std::size_t r = 0; r < n; ++r) {
        const float y = 34.0f + static_cast<float>(r) * 24.0f;
        for (std::size_t c = 0; c <= n; ++c) {
            const float x = 16.0f + static_cast<float>(c) * col_w;
            const bool selected = (r == sel_r && c == sel_c);
            if (selected) {
                C2D_DrawRectSolid(x - 3.0f, y - 2.0f, 0.1f, col_w - 4.0f, 20.0f, kColorKeyToggleOn);
            }
            if (c == n) {
                C2D_DrawRectSolid(x - 5.0f, y - 2.0f, 0.1f, 1.0f, 20.0f, kColorBorder);
            }
            const double val = (c < n) ? sys.a[r][c] : sys.b[r];
            char vb[16];
            format_number(val, vb, sizeof(vb));
            draw_text(buf, vb, x, y, 0.42f, selected ? kColorText : ((c == n) ? kColorAccent : kColorMuted));
        }
    }

    C2D_DrawRectSolid(8.0f, 160.0f, 0.0f, 384.0f, 74.0f, kColorPanel);
    if (!res.ok()) {
        draw_text(buf, linear_status_message(res.status), 16.0f, 174.0f, 0.48f, kColorError);
        return;
    }

    for (std::size_t i = 0; i < res.n; ++i) {
        const float col_x = 16.0f + static_cast<float>(i % 3) * 126.0f;
        const float row_y = 166.0f + static_cast<float>(i / 3) * 20.0f;
        const double val = (res.x[i] == 0.0) ? 0.0 : res.x[i];
        char item[32];
        std::snprintf(item, sizeof(item), "x%zu = %.6g", i + 1, val);
        draw_text(buf, item, col_x, row_y, 0.42f, kColorAccent);
    }

    char sline2[80];
    if (cfg.method == LinearMethod::jacobi || cfg.method == LinearMethod::gauss_seidel) {
        std::snprintf(sline2, sizeof(sline2), "||Ax - b|| = %.2e   |   iterations = %zu", res.residual_norm, res.iterations);
    } else {
        std::snprintf(sline2, sizeof(sline2), "||Ax - b|| = %.2e", res.residual_norm);
    }
    draw_text(buf, sline2, 16.0f, 210.0f, 0.38f, kColorMuted);
}

void draw_linalg_bottom_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const LinearSystem& sys,
    const LinearConfig& cfg,
    std::size_t sel_r,
    std::size_t sel_c
) {
    C2D_TargetClear(target, kColorBgBottom);
    C2D_SceneBegin(target);

    draw_tab_bar(buf, AppMode::numerics);
    draw_button(buf, kNumSubModeRect, "Mod:LinAlg", kColorKeyFunc);
    draw_button(buf, kNumHelpRect, "?", kColorKeyFunc);

    constexpr std::array<const char*, 4> kMethodLabels = {{"Gauss", "LU", "Jacobi", "G-Seid"}};
    for (std::size_t i = 0; i < 4; ++i) {
        const bool active = (static_cast<std::size_t>(cfg.method) == i);
        draw_button(buf, num_method_rect(i), kMethodLabels[i], active ? kColorKeyToggleOn : kColorKeyFunc);
    }

    draw_button(buf, kLinCellLeftRect, "<", kColorKeyOp);
    draw_button(buf, kLinCellRightRect, ">", kColorKeyOp);
    draw_button(buf, kLinCellUpRect, "^", kColorKeyOp);
    draw_button(buf, kLinCellDownRect, "v", kColorKeyOp);

    char sz_lbl[16];
    std::snprintf(sz_lbl, sizeof(sz_lbl), "n: %zux%zu", sys.n, sys.n);
    draw_button(buf, kLinSizeRect, sz_lbl, kColorKeyFunc);

    C2D_DrawRectSolid(6.0f, 92.0f, 0.0f, 174.0f, 28.0f, kColorEditor);
    const double val = (sel_c < sys.n) ? sys.a[sel_r][sel_c] : sys.b[sel_r];
    char vb[16];
    format_number(val, vb, sizeof(vb));
    char cell_lbl[40];
    if (sel_c < sys.n) {
        std::snprintf(cell_lbl, sizeof(cell_lbl), "A[%zu,%zu] = %s", sel_r + 1, sel_c + 1, vb);
    } else {
        std::snprintf(cell_lbl, sizeof(cell_lbl), "b[%zu] = %s", sel_r + 1, vb);
    }
    draw_text(buf, cell_lbl, 12.0f, 98.0f, 0.44f, kColorText);
    draw_button(buf, kLinValMinusRect, "-", kColorKeyOp);
    draw_button(buf, kLinValPlusRect, "+", kColorKeyOp);

    draw_text(buf, "D-Pad: select cell   |   Hold L: 0.1 step", 160.0f, 140.0f, 0.38f, kColorMuted, C2D_AlignCenter);

    draw_button(buf, kNumSolveRect, "Solve (A)", kColorKeyAccent);
    draw_button(buf, kNumModeViewRect, "Reset (X)", kColorKeyAction);
}

// ---- ODE screens ----

void draw_ode_top_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const OdeConfig& cfg,
    const OdeResult& res,
    bool show_graph,
    std::size_t scroll
) {
    C2D_TargetClear(target, kColorBgTop);
    C2D_SceneBegin(target);

    if (show_graph && res.ok() && res.count >= 2) {
        GraphCamera cam{};
        double min_x = res.points[0].x;
        double max_x = res.points[0].x;
        double min_y = res.points[0].y;
        double max_y = res.points[0].y;
        for (std::size_t i = 1; i < res.count; ++i) {
            min_x = std::min(min_x, res.points[i].x);
            max_x = std::max(max_x, res.points[i].x);
            min_y = std::min(min_y, res.points[i].y);
            max_y = std::max(max_y, res.points[i].y);
        }
        const double span_x = std::max(2.0, (max_x - min_x) * 1.25);
        const double span_y = std::max(2.0, (max_y - min_y) * 1.35);
        cam.center_x = 0.5 * (min_x + max_x);
        cam.center_y = 0.5 * (min_y + max_y);
        cam.scale_x = std::clamp(static_cast<double>(kGraphWidth) / span_x, 2.0, 400.0);
        cam.scale_y = std::clamp(static_cast<double>(kGraphHeight - 24) / span_y, 2.0, 400.0);

        draw_2d_axes_grid(cam, 22.0f, false);

        for (std::size_t i = 1; i < res.count; ++i) {
            const float x0 = static_cast<float>(cam.world_to_screen_x(res.points[i - 1].x));
            const float y0 = static_cast<float>(cam.world_to_screen_y(res.points[i - 1].y));
            const float x1 = static_cast<float>(cam.world_to_screen_x(res.points[i].x));
            const float y1 = static_cast<float>(cam.world_to_screen_y(res.points[i].y));
            C2D_DrawLine(x0, y0, kFnColors[2], x1, y1, kFnColors[2], 2.0f, 0.3f);
            C2D_DrawRectSolid(x1 - 1.5f, y1 - 1.5f, 0.4f, 3.0f, 3.0f, kFnColors[3]);
        }

        C2D_DrawRectSolid(0.0f, 0.0f, 0.6f, 400.0f, 22.0f, kColorHeader);
        char xb[16];
        char yb[20];
        const auto& last = res.points[res.count - 1];
        format_number(last.x, xb, sizeof(xb));
        format_number(last.y, yb, sizeof(yb));
        char hdr[80];
        std::snprintf(hdr, sizeof(hdr), "%s  |  y(%s) = %s", ode_method_name(cfg.method), xb, yb);
        draw_text(buf, hdr, 10.0f, 4.0f, 0.42f, kColorAccent);
        return;
    }

    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 400.0f, 24.0f, kColorHeader);
    char hdr[64];
    std::snprintf(hdr, sizeof(hdr), "3ds-Jnumcalc  |  ODE - %s", ode_method_name(cfg.method));
    draw_text(buf, hdr, 10.0f, 5.0f, 0.46f, kColorText);

    C2D_DrawRectSolid(8.0f, 28.0f, 0.0f, 384.0f, 28.0f, kColorPanel);
    if (res.ok() && res.count > 0) {
        char xb[16];
        char yb[20];
        const auto& last = res.points[res.count - 1];
        format_number(last.x, xb, sizeof(xb));
        format_number(last.y, yb, sizeof(yb));
        char sum[72];
        std::snprintf(sum, sizeof(sum), "y(%s) = %s   (%zu steps)", xb, yb, res.count - 1);
        draw_text(buf, sum, 16.0f, 34.0f, 0.46f, kColorAccent);
    } else {
        draw_text(buf, ode_status_message(res.status), 16.0f, 34.0f, 0.46f, kColorError);
    }

    C2D_DrawRectSolid(8.0f, 60.0f, 0.0f, 384.0f, 172.0f, kColorEditor);
    C2D_DrawRectSolid(8.0f, 60.0f, 0.1f, 384.0f, 20.0f, kColorHeader);
    draw_text(buf, "step", 18.0f, 63.0f, 0.40f, kColorMuted);
    draw_text(buf, "x_i", 100.0f, 63.0f, 0.40f, kColorMuted);
    draw_text(buf, "y_i", 240.0f, 63.0f, 0.40f, kColorMuted);

    constexpr std::size_t kVisibleRows = 7;
    if (res.count > 0) {
        const std::size_t start = std::min(scroll, (res.count > kVisibleRows) ? (res.count - kVisibleRows) : 0);
        const std::size_t end = std::min(res.count, start + kVisibleRows);
        for (std::size_t i = start; i < end; ++i) {
            const float y = 84.0f + static_cast<float>(i - start) * 20.0f;
            char ib[12];
            char xb[20];
            char yb[24];
            std::snprintf(ib, sizeof(ib), "%zu", i);
            format_number(res.points[i].x, xb, sizeof(xb));
            format_number(res.points[i].y, yb, sizeof(yb));
            draw_text(buf, ib, 18.0f, y, 0.40f, kColorMuted);
            draw_text(buf, xb, 100.0f, y, 0.40f, kColorText);
            draw_text(buf, yb, 240.0f, y, 0.40f, kColorAccent);
        }
    }
}

void draw_ode_bottom_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const GraphFunction& fn,
    const OdeConfig& cfg,
    bool show_graph
) {
    C2D_TargetClear(target, kColorBgBottom);
    C2D_SceneBegin(target);

    draw_tab_bar(buf, AppMode::numerics);
    draw_button(buf, kNumSubModeRect, "Mod:ODE", kColorKeyFunc);
    draw_button(buf, kNumViewToggleRect, show_graph ? "Table" : "Graph", kColorKeyToggle);
    draw_button(buf, kNumHelpRect, "?", kColorKeyFunc);

    constexpr std::array<const char*, 3> kMethodLabels = {{"Euler", "Heun", "RK4"}};
    for (std::size_t i = 0; i < 3; ++i) {
        const bool active = (static_cast<std::size_t>(cfg.method) == i);
        draw_button(buf, ode_method_rect(i), kMethodLabels[i], active ? kColorKeyToggleOn : kColorKeyFunc);
    }

    C2D_DrawRectSolid(6.0f, 56.0f, 0.0f, 254.0f, 22.0f, kColorPanel);
    char fn_line[72];
    if (fn.error != EvalError::none) {
        std::snprintf(fn_line, sizeof(fn_line), "y': %s", error_message(fn.error));
    } else {
        std::snprintf(fn_line, sizeof(fn_line), "y' = %.24s", fn.expr.data());
    }
    draw_text(buf, fn_line, 12.0f, 60.0f, 0.42f, (fn.error != EvalError::none) ? kColorError : kColorText);
    draw_button(buf, kNumEditRect, "Edit", kColorKeyFunc);

    char xb[16];
    char yb[16];
    char eb[16];
    format_number(cfg.x0, xb, sizeof(xb));
    format_number(cfg.y0, yb, sizeof(yb));
    format_number(cfg.x_end, eb, sizeof(eb));

    C2D_DrawRectSolid(6.0f, 86.0f, 0.0f, 176.0f, 22.0f, kColorEditor);
    char x0_line[32];
    std::snprintf(x0_line, sizeof(x0_line), "x0 = %s", xb);
    draw_text(buf, x0_line, 12.0f, 90.0f, 0.44f, kColorText);
    draw_button(buf, kNumAMinusRect, "-", kColorKeyOp);
    draw_button(buf, kNumAPlusRect, "+", kColorKeyOp);

    C2D_DrawRectSolid(6.0f, 114.0f, 0.0f, 176.0f, 22.0f, kColorEditor);
    char y0_line[32];
    std::snprintf(y0_line, sizeof(y0_line), "y0 = %s", yb);
    draw_text(buf, y0_line, 12.0f, 118.0f, 0.44f, kColorText);
    draw_button(buf, kNumBMinusRect, "-", kColorKeyOp);
    draw_button(buf, kNumBPlusRect, "+", kColorKeyOp);

    C2D_DrawRectSolid(6.0f, 142.0f, 0.0f, 114.0f, 22.0f, kColorEditor);
    char xe_line[32];
    std::snprintf(xe_line, sizeof(xe_line), "end=%s", eb);
    draw_text(buf, xe_line, 12.0f, 146.0f, 0.42f, kColorAccent);
    draw_button(buf, kOdeXEndMinusRect, "-", kColorKeyOp);
    draw_button(buf, kOdeXEndPlusRect, "+", kColorKeyOp);

    char st_lbl[24];
    std::snprintf(st_lbl, sizeof(st_lbl), "steps: %zu", cfg.steps);
    draw_button(buf, kOdeStepsRect, st_lbl, kColorKeyFunc);

    draw_button(buf, kNumSolveRect, "Solve (A)", kColorKeyAccent);
    draw_button(buf, kNumModeViewRect, show_graph ? "View: Table (Y)" : "View: Graph (Y)", kColorKeyToggle);
}

// ---- Submode update helpers ----

void update_roots(AppState& app, u32 k_down, double step_delta) {
    if (k_down & KEY_TOUCH) {
        touchPosition touch{};
        hidTouchRead(&touch);
        if (handle_tab_touch(app, touch.px, touch.py)) {
            return;
        }
        if (kNumSubModeRect.contains(touch.px, touch.py)) {
            app.num_sub = NumSubMode::interp;
        } else if (kNumViewToggleRect.contains(touch.px, touch.py) ||
                   kNumModeViewRect.contains(touch.px, touch.py)) {
            app.root_show_graph = !app.root_show_graph;
        } else if (kNumHelpRect.contains(touch.px, touch.py)) {
            app.return_mode = AppMode::numerics;
            app.help_page = 3;
            app.mode = AppMode::help;
        } else if (kNumEditRect.contains(touch.px, touch.py)) {
            clear_input(app.edit_calc);
            app.edit_calc.degrees = false;
            insert_text(app.edit_calc, app.root_fn.expr.data());
            app.mode = AppMode::root_edit;
        } else if (kNumAMinusRect.contains(touch.px, touch.py)) {
            app.root_cfg.a -= step_delta;
            run_root_solve(app);
        } else if (kNumAPlusRect.contains(touch.px, touch.py)) {
            app.root_cfg.a += step_delta;
            run_root_solve(app);
        } else if (kNumBMinusRect.contains(touch.px, touch.py)) {
            app.root_cfg.b -= step_delta;
            run_root_solve(app);
        } else if (kNumBPlusRect.contains(touch.px, touch.py)) {
            app.root_cfg.b += step_delta;
            run_root_solve(app);
        } else if (kNumTolRect.contains(touch.px, touch.py)) {
            if (app.root_cfg.tol > 1e-4) {
                app.root_cfg.tol = 1e-6;
            } else if (app.root_cfg.tol > 1e-7) {
                app.root_cfg.tol = 1e-9;
            } else {
                app.root_cfg.tol = 1e-3;
            }
            run_root_solve(app);
        } else if (kNumMaxIterRect.contains(touch.px, touch.py)) {
            if (app.root_cfg.max_iter < 24) {
                app.root_cfg.max_iter = 32;
            } else if (app.root_cfg.max_iter < 48) {
                app.root_cfg.max_iter = 64;
            } else {
                app.root_cfg.max_iter = 16;
            }
            run_root_solve(app);
        } else if (kNumSolveRect.contains(touch.px, touch.py)) {
            run_root_solve(app);
        } else {
            for (std::size_t i = 0; i < 4; ++i) {
                if (num_method_rect(i).contains(touch.px, touch.py)) {
                    app.root_cfg.method = static_cast<RootMethod>(i);
                    run_root_solve(app);
                    break;
                }
            }
        }
    }
    if ((k_down & KEY_DUP) && app.root_scroll > 0) {
        --app.root_scroll;
    }
    if ((k_down & KEY_DDOWN) && app.root_res.iterations > 7 && app.root_scroll + 7 < app.root_res.iterations) {
        ++app.root_scroll;
    }
    if (k_down & KEY_A) {
        run_root_solve(app);
    }
    if (k_down & KEY_Y) {
        app.root_show_graph = !app.root_show_graph;
    }
}

void update_interp(AppState& app, u32 k_down, double step_delta) {
    if (k_down & KEY_TOUCH) {
        touchPosition touch{};
        hidTouchRead(&touch);
        if (handle_tab_touch(app, touch.px, touch.py)) {
            return;
        }
        if (kNumSubModeRect.contains(touch.px, touch.py)) {
            app.num_sub = NumSubMode::calculus;
        } else if (kNumViewToggleRect.contains(touch.px, touch.py) ||
                   kNumModeViewRect.contains(touch.px, touch.py)) {
            app.interp_show_graph = !app.interp_show_graph;
        } else if (kNumHelpRect.contains(touch.px, touch.py)) {
            app.return_mode = AppMode::numerics;
            app.help_page = 3;
            app.mode = AppMode::help;
        } else if (kInterpPrevPtRect.contains(touch.px, touch.py)) {
            app.interp_sel = (app.interp_sel + app.interp_count - 1) % app.interp_count;
        } else if (kInterpNextPtRect.contains(touch.px, touch.py)) {
            app.interp_sel = (app.interp_sel + 1) % app.interp_count;
        } else if (kInterpAddPtRect.contains(touch.px, touch.py)) {
            if (app.interp_count < kMaxDataPoints) {
                const double new_x = app.interp_pts[app.interp_count - 1].x + 1.0;
                app.interp_pts[app.interp_count] = {new_x, 0.0};
                app.interp_sel = app.interp_count;
                ++app.interp_count;
                refit_interp(app);
            }
        } else if (kInterpDelPtRect.contains(touch.px, touch.py)) {
            if (app.interp_count > 2) {
                for (std::size_t i = app.interp_sel + 1; i < app.interp_count; ++i) {
                    app.interp_pts[i - 1] = app.interp_pts[i];
                }
                --app.interp_count;
                if (app.interp_sel >= app.interp_count) {
                    app.interp_sel = app.interp_count - 1;
                }
                refit_interp(app);
            }
        } else if (kInterpXMinusRect.contains(touch.px, touch.py)) {
            app.interp_pts[app.interp_sel].x -= step_delta;
            refit_interp(app);
        } else if (kInterpXPlusRect.contains(touch.px, touch.py)) {
            app.interp_pts[app.interp_sel].x += step_delta;
            refit_interp(app);
        } else if (kInterpYMinusRect.contains(touch.px, touch.py)) {
            app.interp_pts[app.interp_sel].y -= step_delta;
            refit_interp(app);
        } else if (kInterpYPlusRect.contains(touch.px, touch.py)) {
            app.interp_pts[app.interp_sel].y += step_delta;
            refit_interp(app);
        } else if (kInterpEvalMinusRect.contains(touch.px, touch.py)) {
            app.interp_eval_x -= step_delta;
        } else if (kInterpEvalPlusRect.contains(touch.px, touch.py)) {
            app.interp_eval_x += step_delta;
        } else if (app.interp_method == InterpMethod::least_squares &&
                   kInterpDegRect.contains(touch.px, touch.py)) {
            app.interp_ls_deg = (app.interp_ls_deg % kMaxPolyDegree) + 1;
            refit_interp(app);
        } else if (kNumSolveRect.contains(touch.px, touch.py)) {
            reset_interp_pts(app);
            refit_interp(app);
        } else {
            for (std::size_t i = 0; i < 4; ++i) {
                if (num_method_rect(i).contains(touch.px, touch.py)) {
                    app.interp_method = static_cast<InterpMethod>(i);
                    refit_interp(app);
                    break;
                }
            }
        }
    }
    if (k_down & KEY_DLEFT) {
        app.interp_eval_x -= step_delta;
    }
    if (k_down & KEY_DRIGHT) {
        app.interp_eval_x += step_delta;
    }
    if (k_down & KEY_X) {
        reset_interp_pts(app);
        refit_interp(app);
    }
    if (k_down & KEY_Y) {
        app.interp_show_graph = !app.interp_show_graph;
    }
}

void update_calculus(AppState& app, u32 k_down, double step_delta) {
    if (k_down & KEY_TOUCH) {
        touchPosition touch{};
        hidTouchRead(&touch);
        if (handle_tab_touch(app, touch.px, touch.py)) {
            return;
        }
        if (kNumSubModeRect.contains(touch.px, touch.py)) {
            app.num_sub = NumSubMode::linalg;
        } else if (kNumViewToggleRect.contains(touch.px, touch.py) ||
                   kNumModeViewRect.contains(touch.px, touch.py)) {
            app.calc_show_graph = !app.calc_show_graph;
        } else if (kNumHelpRect.contains(touch.px, touch.py)) {
            app.return_mode = AppMode::numerics;
            app.help_page = 3;
            app.mode = AppMode::help;
        } else if (kNumEditRect.contains(touch.px, touch.py)) {
            clear_input(app.edit_calc);
            app.edit_calc.degrees = false;
            insert_text(app.edit_calc, app.calc_fn.expr.data());
            app.mode = AppMode::calc_edit;
        } else if (kNumAMinusRect.contains(touch.px, touch.py)) {
            app.int_cfg.a -= step_delta;
            run_calculus(app);
        } else if (kNumAPlusRect.contains(touch.px, touch.py)) {
            app.int_cfg.a += step_delta;
            run_calculus(app);
        } else if (kNumBMinusRect.contains(touch.px, touch.py)) {
            app.int_cfg.b -= step_delta;
            run_calculus(app);
        } else if (kNumBPlusRect.contains(touch.px, touch.py)) {
            app.int_cfg.b += step_delta;
            run_calculus(app);
        } else if (kCalcX0MinusRect.contains(touch.px, touch.py)) {
            app.calc_x0 -= step_delta;
            run_calculus(app);
        } else if (kCalcX0PlusRect.contains(touch.px, touch.py)) {
            app.calc_x0 += step_delta;
            run_calculus(app);
        } else if (kCalcNRect.contains(touch.px, touch.py)) {
            if (app.int_cfg.method == IntMethod::romberg) {
                app.int_cfg.n = (app.int_cfg.n < 6) ? (app.int_cfg.n + 1) : 4;
            } else if (app.int_cfg.method == IntMethod::gauss_legendre) {
                app.int_cfg.n = (app.int_cfg.n < 5) ? (app.int_cfg.n + 1) : 2;
            } else {
                app.int_cfg.n = (app.int_cfg.n < 12) ? 12 : ((app.int_cfg.n < 24) ? 24 : 6);
            }
            run_calculus(app);
        } else if (kNumSolveRect.contains(touch.px, touch.py)) {
            run_calculus(app);
        } else {
            for (std::size_t i = 0; i < 5; ++i) {
                if (calc_method_rect(i).contains(touch.px, touch.py)) {
                    app.int_cfg.method = static_cast<IntMethod>(i);
                    if (app.int_cfg.method == IntMethod::romberg ||
                        app.int_cfg.method == IntMethod::gauss_legendre) {
                        app.int_cfg.n = 5;
                    } else {
                        app.int_cfg.n = 6;
                    }
                    run_calculus(app);
                    break;
                }
            }
        }
    }
    if (k_down & KEY_A) {
        run_calculus(app);
    }
    if (k_down & KEY_Y) {
        app.calc_show_graph = !app.calc_show_graph;
    }
}

void update_linalg(AppState& app, u32 k_down, double step_delta) {
    auto adjust_cell = [&](double delta) {
        if (app.lin_col < app.lin_sys.n) {
            app.lin_sys.a[app.lin_row][app.lin_col] += delta;
        } else {
            app.lin_sys.b[app.lin_row] += delta;
        }
        run_linalg(app);
    };

    if (k_down & KEY_TOUCH) {
        touchPosition touch{};
        hidTouchRead(&touch);
        if (handle_tab_touch(app, touch.px, touch.py)) {
            return;
        }
        if (kNumSubModeRect.contains(touch.px, touch.py)) {
            app.num_sub = NumSubMode::ode;
        } else if (kNumHelpRect.contains(touch.px, touch.py)) {
            app.return_mode = AppMode::numerics;
            app.help_page = 3;
            app.mode = AppMode::help;
        } else if (kLinCellLeftRect.contains(touch.px, touch.py)) {
            app.lin_col = (app.lin_col + app.lin_sys.n) % (app.lin_sys.n + 1);
        } else if (kLinCellRightRect.contains(touch.px, touch.py)) {
            app.lin_col = (app.lin_col + 1) % (app.lin_sys.n + 1);
        } else if (kLinCellUpRect.contains(touch.px, touch.py)) {
            app.lin_row = (app.lin_row + app.lin_sys.n - 1) % app.lin_sys.n;
        } else if (kLinCellDownRect.contains(touch.px, touch.py)) {
            app.lin_row = (app.lin_row + 1) % app.lin_sys.n;
        } else if (kLinSizeRect.contains(touch.px, touch.py)) {
            app.lin_sys.n = (app.lin_sys.n < kMaxMatrixSize) ? (app.lin_sys.n + 1) : 2;
            for (std::size_t i = 0; i < app.lin_sys.n; ++i) {
                if (app.lin_sys.a[i][i] == 0.0) {
                    app.lin_sys.a[i][i] = 1.0;
                }
            }
            app.lin_row = std::min(app.lin_row, app.lin_sys.n - 1);
            app.lin_col = std::min(app.lin_col, app.lin_sys.n);
            run_linalg(app);
        } else if (kLinValMinusRect.contains(touch.px, touch.py)) {
            adjust_cell(-step_delta);
        } else if (kLinValPlusRect.contains(touch.px, touch.py)) {
            adjust_cell(step_delta);
        } else if (kNumSolveRect.contains(touch.px, touch.py)) {
            run_linalg(app);
        } else if (kNumModeViewRect.contains(touch.px, touch.py)) {
            reset_linalg(app);
            run_linalg(app);
        } else {
            for (std::size_t i = 0; i < 4; ++i) {
                if (num_method_rect(i).contains(touch.px, touch.py)) {
                    app.lin_cfg.method = static_cast<LinearMethod>(i);
                    run_linalg(app);
                    break;
                }
            }
        }
    }
    if (k_down & KEY_DLEFT) {
        app.lin_col = (app.lin_col + app.lin_sys.n) % (app.lin_sys.n + 1);
    }
    if (k_down & KEY_DRIGHT) {
        app.lin_col = (app.lin_col + 1) % (app.lin_sys.n + 1);
    }
    if (k_down & KEY_DUP) {
        app.lin_row = (app.lin_row + app.lin_sys.n - 1) % app.lin_sys.n;
    }
    if (k_down & KEY_DDOWN) {
        app.lin_row = (app.lin_row + 1) % app.lin_sys.n;
    }
    if (k_down & KEY_A) {
        run_linalg(app);
    }
    if (k_down & KEY_X) {
        reset_linalg(app);
        run_linalg(app);
    }
}

void update_ode(AppState& app, u32 k_down, double step_delta) {
    if (k_down & KEY_TOUCH) {
        touchPosition touch{};
        hidTouchRead(&touch);
        if (handle_tab_touch(app, touch.px, touch.py)) {
            return;
        }
        if (kNumSubModeRect.contains(touch.px, touch.py)) {
            app.num_sub = NumSubMode::roots;
        } else if (kNumViewToggleRect.contains(touch.px, touch.py) ||
                   kNumModeViewRect.contains(touch.px, touch.py)) {
            app.ode_show_graph = !app.ode_show_graph;
        } else if (kNumHelpRect.contains(touch.px, touch.py)) {
            app.return_mode = AppMode::numerics;
            app.help_page = 3;
            app.mode = AppMode::help;
        } else if (kNumEditRect.contains(touch.px, touch.py)) {
            clear_input(app.edit_calc);
            app.edit_calc.degrees = false;
            insert_text(app.edit_calc, app.ode_fn.expr.data());
            app.mode = AppMode::ode_edit;
        } else if (kNumAMinusRect.contains(touch.px, touch.py)) {
            app.ode_cfg.x0 -= step_delta;
            run_ode(app);
        } else if (kNumAPlusRect.contains(touch.px, touch.py)) {
            app.ode_cfg.x0 += step_delta;
            run_ode(app);
        } else if (kNumBMinusRect.contains(touch.px, touch.py)) {
            app.ode_cfg.y0 -= step_delta;
            run_ode(app);
        } else if (kNumBPlusRect.contains(touch.px, touch.py)) {
            app.ode_cfg.y0 += step_delta;
            run_ode(app);
        } else if (kOdeXEndMinusRect.contains(touch.px, touch.py)) {
            app.ode_cfg.x_end -= step_delta;
            run_ode(app);
        } else if (kOdeXEndPlusRect.contains(touch.px, touch.py)) {
            app.ode_cfg.x_end += step_delta;
            run_ode(app);
        } else if (kOdeStepsRect.contains(touch.px, touch.py)) {
            if (app.ode_cfg.steps < 20) {
                app.ode_cfg.steps = 20;
            } else if (app.ode_cfg.steps < 40) {
                app.ode_cfg.steps = 40;
            } else if (app.ode_cfg.steps < 80) {
                app.ode_cfg.steps = 80;
            } else {
                app.ode_cfg.steps = 10;
            }
            run_ode(app);
        } else if (kNumSolveRect.contains(touch.px, touch.py)) {
            run_ode(app);
        } else {
            for (std::size_t i = 0; i < 3; ++i) {
                if (ode_method_rect(i).contains(touch.px, touch.py)) {
                    app.ode_cfg.method = static_cast<OdeMethod>(i);
                    run_ode(app);
                    break;
                }
            }
        }
    }
    if ((k_down & KEY_DUP) && app.ode_scroll > 0) {
        --app.ode_scroll;
    }
    if ((k_down & KEY_DDOWN) && app.ode_res.count > 7 && app.ode_scroll + 7 < app.ode_res.count) {
        ++app.ode_scroll;
    }
    if (k_down & KEY_A) {
        run_ode(app);
    }
    if (k_down & KEY_Y) {
        app.ode_show_graph = !app.ode_show_graph;
    }
}

} // namespace

// ---- Public screen API ----

void update_numerics_screen(AppState& app, u32 k_down, u32 k_held) {
    const double step_delta = (k_held & KEY_L) ? 0.1 : 0.5;
    switch (app.num_sub) {
    case NumSubMode::roots:
        update_roots(app, k_down, step_delta);
        break;
    case NumSubMode::interp:
        update_interp(app, k_down, step_delta);
        break;
    case NumSubMode::calculus:
        update_calculus(app, k_down, step_delta);
        break;
    case NumSubMode::linalg:
        update_linalg(app, k_down, step_delta);
        break;
    case NumSubMode::ode:
        update_ode(app, k_down, step_delta);
        break;
    }
}

void draw_numerics_screens(C3D_RenderTarget* top, C3D_RenderTarget* bottom, C2D_TextBuf buf, AppState& app) {
    switch (app.num_sub) {
    case NumSubMode::roots:
        draw_root_top_screen(top, buf, app);
        draw_root_bottom_screen(bottom, buf, app.root_fn, app.root_cfg, app.root_show_graph);
        break;
    case NumSubMode::interp:
        draw_interp_top_screen(top, buf, app.interp_model, app.interp_eval_x, app.interp_sel, app.interp_show_graph);
        draw_interp_bottom_screen(
            bottom,
            buf,
            app.interp_pts.data(),
            app.interp_count,
            app.interp_sel,
            app.interp_method,
            app.interp_ls_deg,
            app.interp_eval_x,
            app.interp_show_graph
        );
        break;
    case NumSubMode::calculus:
        draw_calculus_top_screen(top, buf, app);
        draw_calculus_bottom_screen(bottom, buf, app.calc_fn, app.int_cfg, app.calc_x0, app.calc_show_graph);
        break;
    case NumSubMode::linalg:
        draw_linalg_top_screen(top, buf, app.lin_sys, app.lin_cfg, app.lin_res, app.lin_row, app.lin_col);
        draw_linalg_bottom_screen(bottom, buf, app.lin_sys, app.lin_cfg, app.lin_row, app.lin_col);
        break;
    case NumSubMode::ode:
        draw_ode_top_screen(top, buf, app.ode_cfg, app.ode_res, app.ode_show_graph, app.ode_scroll);
        draw_ode_bottom_screen(bottom, buf, app.ode_fn, app.ode_cfg, app.ode_show_graph);
        break;
    }
}

} // namespace jnumcalc::ui
