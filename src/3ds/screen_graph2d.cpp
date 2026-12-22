#include "3ds/screen_graph2d.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace jnumcalc::ui {

namespace {

void draw_graph_top_screen(C3D_RenderTarget* target, C2D_TextBuf buf, AppState& app) {
    C2D_TargetClear(target, kColorBgTop);
    C2D_SceneBegin(target);

    const GraphState& graph = app.graph;
    const GraphCamera& cam = graph.camera;

    draw_2d_axes_grid(cam, 0.0f);

    // Axis tick labels
    const double step_x = GraphCamera::grid_step(cam.scale_x);
    const double wx_min = cam.screen_to_world_x(0.0);
    const double wx_max = cam.screen_to_world_x(static_cast<double>(kGraphWidth));
    const float axis_y = static_cast<float>(cam.world_to_screen_y(0.0));
    const float label_y = std::clamp(axis_y + 3.0f, 22.0f, 224.0f);
    const double first_x = std::floor(wx_min / step_x) * step_x;
    for (double wx = first_x; wx <= wx_max + step_x * 0.5; wx += step_x) {
        if (std::fabs(wx) < step_x * 0.25) {
            continue;
        }
        const float sx = static_cast<float>(cam.world_to_screen_x(wx));
        if (sx >= 18.0f && sx <= 382.0f) {
            char lbl[24];
            format_number(wx, lbl, sizeof(lbl));
            draw_text(buf, lbl, sx, label_y, 0.34f, kColorMuted, C2D_AlignCenter);
        }
    }

    // Plot visible functions
    for (std::size_t f = 0; f < kMaxGraphFunctions; ++f) {
        const auto& fn = graph.functions[f];
        if (!fn.visible || fn.error != EvalError::none || fn.compiled.empty()) {
            continue;
        }
        const std::size_t count = sample_function(fn, graph, app.sample_scratch.data(), app.sample_scratch.size());
        const u32 color = kFnColors[f];

        for (std::size_t i = 1; i < count; ++i) {
            const auto& prev = app.sample_scratch[i - 1];
            const auto& cur = app.sample_scratch[i];
            if (!cur.valid || !cur.connect_prev) {
                continue;
            }
            if ((prev.sy < -40.0f && cur.sy < -40.0f) || (prev.sy > 280.0f && cur.sy > 280.0f)) {
                continue;
            }
            C2D_DrawLine(prev.sx, prev.sy, color, cur.sx, cur.sy, color, 2.0f, 0.3f);
        }
    }

    // Trace crosshair & overlay
    if (graph.trace_enabled) {
        const auto tr = evaluate_trace(graph);
        const float tx = static_cast<float>(cam.world_to_screen_x(graph.trace_x));
        if (tr.ok()) {
            const float ty = static_cast<float>(cam.world_to_screen_y(tr.value));
            if (tx >= 0.0f && tx <= 400.0f && ty >= 0.0f && ty <= 240.0f) {
                const u32 color = kFnColors[graph.active_fn];
                C2D_DrawLine(tx - 6.0f, ty, color, tx + 6.0f, ty, color, 1.5f, 0.5f);
                C2D_DrawLine(tx, ty - 6.0f, color, tx, ty + 6.0f, color, 1.5f, 0.5f);
                C2D_DrawRectSolid(tx - 2.0f, ty - 2.0f, 0.55f, 4.0f, 4.0f, kColorText);
            }

            char xb[24];
            char yb[24];
            format_number(graph.trace_x, xb, sizeof(xb));
            format_number(tr.value, yb, sizeof(yb));
            char badge[80];
            std::snprintf(badge, sizeof(badge), "f%zu(%s) = %s", graph.active_fn + 1, xb, yb);
            C2D_DrawRectSolid(0.0f, 0.0f, 0.4f, 400.0f, 20.0f, kColorHeader);
            draw_text(buf, badge, 10.0f, 3.0f, 0.42f, kFnColors[graph.active_fn]);
        } else {
            char xb[24];
            format_number(graph.trace_x, xb, sizeof(xb));
            char badge[80];
            std::snprintf(badge, sizeof(badge), "f%zu(%s) = undef", graph.active_fn + 1, xb);
            C2D_DrawRectSolid(0.0f, 0.0f, 0.4f, 400.0f, 20.0f, kColorHeader);
            draw_text(buf, badge, 10.0f, 3.0f, 0.42f, kColorError);
        }
    }
}

void draw_graph_bottom_screen(C3D_RenderTarget* target, C2D_TextBuf buf, const GraphState& graph) {
    C2D_TargetClear(target, kColorBgBottom);
    C2D_SceneBegin(target);

    // Top bar
    draw_tab_bar(buf, AppMode::grapher);
    draw_button(buf, kGraphTraceRect, "Trace", graph.trace_enabled ? kColorKeyToggleOn : kColorKeyToggle);
    draw_button(buf, kGraphResetRect, "Reset", kColorKeyAction);
    draw_button(buf, kGraphZoomOutRect, "-", kColorKeyOp);
    draw_button(buf, kGraphZoomInRect, "+", kColorKeyOp);
    draw_button(buf, kGraphHelpRect, "?", kColorKeyFunc);

    // Function rows
    for (std::size_t i = 0; i < kMaxGraphFunctions; ++i) {
        const auto& fn = graph.functions[i];
        const Rect tog = graph_fn_toggle_rect(i);
        const Rect edt = graph_fn_edit_rect(i);
        const float y = static_cast<float>(tog.y);

        C2D_DrawRectSolid(4.0f, y - 1.0f, 0.0f, 312.0f, 20.0f, kColorPanel);
        C2D_DrawRectSolid(
            static_cast<float>(tog.x),
            static_cast<float>(tog.y),
            0.1f,
            static_cast<float>(tog.w),
            static_cast<float>(tog.h),
            fn.visible ? kFnColors[i] : kColorEditor
        );

        char row_text[64];
        if (fn.expr[0] == '\0') {
            std::snprintf(row_text, sizeof(row_text), "f%zu(x) = (empty)", i + 1);
        } else if (fn.error != EvalError::none) {
            std::snprintf(row_text, sizeof(row_text), "f%zu(x): %s", i + 1, error_message(fn.error));
        } else {
            std::snprintf(row_text, sizeof(row_text), "f%zu: %.28s", i + 1, fn.expr.data());
        }
        draw_text(
            buf,
            row_text,
            28.0f,
            y + 2.0f,
            0.40f,
            (fn.error != EvalError::none) ? kColorError : (fn.visible ? kColorText : kColorMuted)
        );
        draw_button(buf, edt, "Edit", (graph.active_fn == i) ? kColorKeyToggleOn : kColorKeyFunc);
    }

    // Parameter sliders
    for (std::size_t i = 0; i < kMaxSliders; ++i) {
        const auto& s = graph.sliders[i];
        const Rect tr = graph_slider_rect(i);
        const float y = static_cast<float>(tr.y);

        char name_lbl[8];
        std::snprintf(name_lbl, sizeof(name_lbl), "%c =", s.name);
        draw_text(buf, name_lbl, 8.0f, y + 2.0f, 0.42f, kColorAccent);

        C2D_DrawRectSolid(static_cast<float>(tr.x), y + 6.0f, 0.0f, static_cast<float>(tr.w), 6.0f, kColorEditor);
        const float t = static_cast<float>(s.normalized());
        const float fill_w = static_cast<float>(tr.w) * t;
        C2D_DrawRectSolid(static_cast<float>(tr.x), y + 6.0f, 0.1f, fill_w, 6.0f, kColorAccent);
        C2D_DrawRectSolid(static_cast<float>(tr.x) + fill_w - 4.0f, y + 2.0f, 0.2f, 8.0f, 14.0f, kColorText);

        char val_lbl[16];
        format_number(s.value, val_lbl, sizeof(val_lbl));
        draw_text(buf, val_lbl, 314.0f, y + 2.0f, 0.42f, kColorText, C2D_AlignRight);
    }

    // Touch pan pad
    C2D_DrawRectSolid(
        static_cast<float>(kGraphPanRect.x),
        static_cast<float>(kGraphPanRect.y),
        0.0f,
        static_cast<float>(kGraphPanRect.w),
        static_cast<float>(kGraphPanRect.h),
        kColorEditor
    );
    draw_text(
        buf,
        "Drag here to pan  |  L/R: Zoom  |  CirclePad: Move  |  START: Exit",
        160.0f,
        200.0f,
        0.37f,
        kColorMuted,
        C2D_AlignCenter
    );
}

} // namespace

// ---- Public screen API ----

void update_graph2d_screen(AppState& app, u32 k_down, u32 k_held) {
    GraphState& graph = app.graph;

    if (k_down & KEY_TOUCH) {
        touchPosition touch{};
        hidTouchRead(&touch);
        app.prev_touch = touch;

        if (handle_tab_touch(app, touch.px, touch.py)) {
            return;
        }
        if (kGraphTraceRect.contains(touch.px, touch.py)) {
            graph.trace_enabled = !graph.trace_enabled;
            if (graph.trace_enabled) {
                graph.trace_x = graph.camera.center_x;
            }
        } else if (kGraphResetRect.contains(touch.px, touch.py)) {
            graph.camera.reset();
        } else if (kGraphZoomOutRect.contains(touch.px, touch.py)) {
            graph.camera.zoom_by(0.8);
        } else if (kGraphZoomInRect.contains(touch.px, touch.py)) {
            graph.camera.zoom_by(1.25);
        } else if (kGraphHelpRect.contains(touch.px, touch.py)) {
            app.return_mode = AppMode::grapher;
            app.help_page = 1;
            app.mode = AppMode::help;
        } else if (kGraphPanRect.contains(touch.px, touch.py)) {
            app.panning_touch = true;
        } else {
            for (std::size_t i = 0; i < kMaxGraphFunctions; ++i) {
                if (graph_fn_toggle_rect(i).contains(touch.px, touch.py)) {
                    graph.functions[i].visible = !graph.functions[i].visible;
                    if (graph.functions[i].visible) {
                        graph.active_fn = i;
                    }
                    break;
                }
                if (graph_fn_edit_rect(i).contains(touch.px, touch.py)) {
                    app.edit_fn_idx = i;
                    clear_input(app.edit_calc);
                    app.edit_calc.degrees = graph.degrees;
                    insert_text(app.edit_calc, graph.functions[i].expr.data());
                    app.mode = AppMode::graph_edit;
                    break;
                }
            }
            for (std::size_t i = 0; i < kMaxSliders; ++i) {
                const auto tr = graph_slider_rect(i);
                if (tr.contains(touch.px, touch.py)) {
                    app.active_slider = static_cast<int>(i);
                    const double t = static_cast<double>(touch.px - tr.x) / static_cast<double>(tr.w);
                    graph.sliders[i].set_from_normalized(t);
                    break;
                }
            }
        }
    } else if (k_held & KEY_TOUCH) {
        touchPosition touch{};
        hidTouchRead(&touch);
        if (app.active_slider >= 0) {
            const auto idx = static_cast<std::size_t>(app.active_slider);
            const auto tr = graph_slider_rect(idx);
            const double t = static_cast<double>(touch.px - tr.x) / static_cast<double>(tr.w);
            graph.sliders[idx].set_from_normalized(t);
        } else if (app.panning_touch) {
            const double dx = static_cast<double>(touch.px - app.prev_touch.px);
            const double dy = static_cast<double>(touch.py - app.prev_touch.py);
            graph.camera.pan_pixels(dx, dy);
        }
        app.prev_touch = touch;
    } else {
        app.active_slider = -1;
        app.panning_touch = false;
    }

    // Circle Pad & D-Pad
    circlePosition cp{};
    hidCircleRead(&cp);
    if (std::abs(cp.dx) > 16 || std::abs(cp.dy) > 16) {
        const double vx = static_cast<double>(cp.dx) / 36.0;
        const double vy = static_cast<double>(cp.dy) / 36.0;
        if (graph.trace_enabled) {
            graph.trace_x += vx / graph.camera.scale_x;
        } else {
            graph.camera.pan_pixels(-vx, vy);
        }
    }

    if (k_held & KEY_DLEFT) {
        if (graph.trace_enabled) {
            graph.trace_x -= 2.5 / graph.camera.scale_x;
        } else {
            graph.camera.pan_pixels(3.0, 0.0);
        }
    }
    if (k_held & KEY_DRIGHT) {
        if (graph.trace_enabled) {
            graph.trace_x += 2.5 / graph.camera.scale_x;
        } else {
            graph.camera.pan_pixels(-3.0, 0.0);
        }
    }
    if ((k_held & KEY_DUP) && !graph.trace_enabled) {
        graph.camera.pan_pixels(0.0, 3.0);
    }
    if ((k_held & KEY_DDOWN) && !graph.trace_enabled) {
        graph.camera.pan_pixels(0.0, -3.0);
    }

    if (k_held & KEY_L) {
        graph.camera.zoom_by(0.97);
    }
    if (k_held & KEY_R) {
        graph.camera.zoom_by(1.03);
    }
    if (k_down & KEY_X) {
        graph.camera.reset();
    }
    if (k_down & KEY_Y) {
        graph.trace_enabled = !graph.trace_enabled;
        if (graph.trace_enabled) {
            graph.trace_x = graph.camera.center_x;
        }
    }
    if (k_down & KEY_A) {
        for (std::size_t step = 1; step <= kMaxGraphFunctions; ++step) {
            const std::size_t cand = (graph.active_fn + step) % kMaxGraphFunctions;
            if (graph.functions[cand].visible) {
                graph.active_fn = cand;
                break;
            }
        }
    }
}

void draw_graph2d_screens(C3D_RenderTarget* top, C3D_RenderTarget* bottom, C2D_TextBuf buf, AppState& app) {
    draw_graph_top_screen(top, buf, app);
    draw_graph_bottom_screen(bottom, buf, app.graph);
}

} // namespace jnumcalc::ui
