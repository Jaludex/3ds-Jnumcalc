#include "3ds/screen_graph3d.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace jnumcalc::ui {

namespace {

// ---- 3D bottom-screen rects (320x240) ----

constexpr Rect k3DModeRect{154, 2, 42, 20};
constexpr Rect k3DTraceRect{199, 2, 44, 20};
constexpr Rect k3DResetRect{246, 2, 40, 20};
constexpr Rect k3DHelpRect{290, 2, 26, 20};

constexpr Rect surface_toggle_rect(std::size_t idx) noexcept {
    const int y = 28 + static_cast<int>(idx) * 20;
    return Rect{6, y, 18, 18};
}

constexpr Rect surface_edit_rect(std::size_t idx) noexcept {
    const int y = 28 + static_cast<int>(idx) * 20;
    return Rect{268, y, 46, 18};
}

constexpr Rect k3DDomRect{6, 70, 74, 20};
constexpr Rect k3DZRect{84, 70, 74, 20};
constexpr Rect k3DAxesRect{162, 70, 68, 20};
constexpr Rect k3DPresetRect{234, 70, 80, 20};

constexpr Rect slider3d_rect(std::size_t idx) noexcept {
    const int y = 94 + static_cast<int>(idx) * 20;
    return Rect{34, y, 224, 18};
}

constexpr Rect k3DDragModeRect{6, 156, 150, 20};
constexpr Rect k3DOriginRect{164, 156, 150, 20};
constexpr Rect k3DOrbitPadRect{6, 180, 308, 54};

constexpr std::array<const char*, 4> kPresets3D = {{
    "a*sin(x)*cos(y) + c",
    "a*(x^2 - y^2)/5 + c",
    "a*exp(-(x^2+y^2)/4)*4 + c",
    "a*sin(b*sqrt(x^2+y^2)) + c",
}};

const char* render_mode_label(RenderMode3D m) noexcept {
    switch (m) {
    case RenderMode3D::both:
        return "Both";
    case RenderMode3D::solid:
        return "Solid";
    case RenderMode3D::wire:
        return "Wire";
    }
    return "Both";
}

void cycle_render_mode(AppState& app) noexcept {
    switch (app.render_mode_3d) {
    case RenderMode3D::both:
        app.render_mode_3d = RenderMode3D::solid;
        break;
    case RenderMode3D::solid:
        app.render_mode_3d = RenderMode3D::wire;
        break;
    case RenderMode3D::wire:
        app.render_mode_3d = RenderMode3D::both;
        break;
    }
}

void draw_top_hud(C3D_RenderTarget* target, C2D_TextBuf buf, const AppState& app) {
    C2D_Prepare();
    C2D_SceneTarget(target);
    C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);

    if (app.trace_3d) {
        C2D_DrawRectSolid(0.0f, 0.0f, 0.4f, 400.0f, 22.0f, kColorHeader);
        char xb[16];
        char yb[16];
        format_number(app.trace_3d_x, xb, sizeof(xb));
        format_number(app.trace_3d_y, yb, sizeof(yb));
        char badge[112];
        if (app.probe_3d.ok()) {
            char zb[16];
            format_number(app.probe_3d.z, zb, sizeof(zb));
            std::snprintf(badge, sizeof(badge), "z%zu(%s, %s) = %s", app.active_surface_3d + 1, xb, yb, zb);
            draw_text(buf, badge, 8.0f, 4.0f, 0.41f, kFnColors[app.active_surface_3d]);
        } else {
            std::snprintf(badge, sizeof(badge), "z%zu(%s, %s) = undef", app.active_surface_3d + 1, xb, yb);
            draw_text(buf, badge, 8.0f, 4.0f, 0.41f, kColorError);
        }
    } else {
        C2D_DrawRectSolid(0.0f, 0.0f, 0.4f, 400.0f, 18.0f, C2D_Color32(16, 20, 28, 180));
        char hdr[96];
        std::snprintf(
            hdr,
            sizeof(hdr),
            "3D | %s | X:[%.1f,%.1f] Y:[%.1f,%.1f] Z:+/-%.0f",
            render_mode_label(app.render_mode_3d),
            app.graph3d.x_min,
            app.graph3d.x_max,
            app.graph3d.y_min,
            app.graph3d.y_max,
            app.graph3d.z_range
        );
        draw_text(buf, hdr, 8.0f, 2.0f, 0.36f, kColorMuted);
    }

    if (app.show_axes_3d) {
        draw_text(buf, "X", 350.0f, 222.0f, 0.38f, C2D_Color32(235, 88, 88, 255));
        draw_text(buf, "Y", 366.0f, 222.0f, 0.38f, C2D_Color32(86, 214, 140, 255));
        draw_text(buf, "Z", 382.0f, 222.0f, 0.38f, C2D_Color32(96, 184, 255, 255));
    }

    C2D_Flush();
}

void draw_graph3d_bottom_screen(C3D_RenderTarget* target, C2D_TextBuf buf, const AppState& app) {
    C2D_TargetClear(target, kColorBgBottom);
    C2D_SceneBegin(target);

    draw_tab_bar(buf, AppMode::grapher3d);
    draw_button(buf, k3DModeRect, render_mode_label(app.render_mode_3d), kColorKeyFunc);
    draw_button(buf, k3DTraceRect, "Trace", app.trace_3d ? kColorKeyToggleOn : kColorKeyToggle);
    draw_button(buf, k3DResetRect, "Rst", kColorKeyAction);
    draw_button(buf, k3DHelpRect, "?", kColorKeyFunc);

    // Surface rows
    for (std::size_t i = 0; i < kMaxSurfaces; ++i) {
        const auto& fn = app.graph3d.surfaces[i];
        const Rect tog = surface_toggle_rect(i);
        const Rect edt = surface_edit_rect(i);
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
            std::snprintf(row_text, sizeof(row_text), "z%zu(x,y) = (empty)", i + 1);
        } else if (fn.error != EvalError::none) {
            std::snprintf(row_text, sizeof(row_text), "z%zu: %s", i + 1, error_message(fn.error));
        } else {
            std::snprintf(row_text, sizeof(row_text), "z%zu: %.28s", i + 1, fn.expr.data());
        }
        draw_text(
            buf,
            row_text,
            28.0f,
            y + 2.0f,
            0.40f,
            (fn.error != EvalError::none) ? kColorError : (fn.visible ? kColorText : kColorMuted)
        );
        draw_button(buf, edt, "Edit", (app.active_surface_3d == i) ? kColorKeyToggleOn : kColorKeyFunc);
    }

    // Domain, Z range, Axes, Preset row
    char dom_lbl[24];
    std::snprintf(dom_lbl, sizeof(dom_lbl), "Dom:+/-%.0f", 0.5 * (app.graph3d.x_max - app.graph3d.x_min));
    draw_button(buf, k3DDomRect, dom_lbl, kColorKeyFunc);

    char z_lbl[24];
    std::snprintf(z_lbl, sizeof(z_lbl), "Z:+/-%.0f", app.graph3d.z_range);
    draw_button(buf, k3DZRect, z_lbl, kColorKeyFunc);

    draw_button(buf, k3DAxesRect, "Axes", app.show_axes_3d ? kColorKeyToggleOn : kColorKeyToggle);
    draw_button(buf, k3DPresetRect, "Preset", kColorKeyOp);

    // Parameter sliders
    for (std::size_t i = 0; i < kMaxSliders; ++i) {
        const auto& s = app.graph3d.sliders[i];
        const Rect tr = slider3d_rect(i);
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

    draw_button(
        buf,
        k3DDragModeRect,
        app.drag_pan_3d ? "Drag: Pan XY" : "Drag: Orbit",
        app.drag_pan_3d ? kColorKeyToggleOn : kColorKeyFunc
    );
    draw_button(buf, k3DOriginRect, "Origin (0,0)", kColorKeyOp);

    // Touch orbit / pan pad
    C2D_DrawRectSolid(
        static_cast<float>(k3DOrbitPadRect.x),
        static_cast<float>(k3DOrbitPadRect.y),
        0.0f,
        static_cast<float>(k3DOrbitPadRect.w),
        static_cast<float>(k3DOrbitPadRect.h),
        kColorEditor
    );
    draw_text(
        buf,
        app.drag_pan_3d ? "Drag here: Pan XY  |  CirclePad: Orbit  |  L/R: Zoom"
                        : "Drag here or CirclePad: Orbit  |  L/R: Zoom",
        160.0f,
        191.0f,
        0.37f,
        kColorMuted,
        C2D_AlignCenter
    );
    draw_text(
        buf,
        app.trace_3d ? "D-Pad: Move probe (x,y)  |  A: Mode  |  Y: Trace"
                     : "D-Pad: Pan XY domain  |  A: Mode  |  Y: Trace",
        160.0f,
        210.0f,
        0.37f,
        kColorMuted,
        C2D_AlignCenter
    );
}

} // namespace

// ---- Public screen API ----

void update_graph3d_screen(AppState& app, u32 k_down, u32 k_held) {
    Graph3DState& g = app.graph3d;

    if (k_down & KEY_TOUCH) {
        touchPosition touch{};
        hidTouchRead(&touch);
        app.prev_touch = touch;

        if (handle_tab_touch(app, touch.px, touch.py)) {
            return;
        }
        if (k3DModeRect.contains(touch.px, touch.py)) {
            cycle_render_mode(app);
        } else if (k3DTraceRect.contains(touch.px, touch.py)) {
            app.trace_3d = !app.trace_3d;
            if (app.trace_3d) {
                app.trace_3d_x = 0.5 * (g.x_min + g.x_max);
                app.trace_3d_y = 0.5 * (g.y_min + g.y_max);
                app.probe_3d_dirty = true;
            }
        } else if (k3DResetRect.contains(touch.px, touch.py)) {
            g.camera.reset();
            g.x_min = -5.0;
            g.x_max = 5.0;
            g.y_min = -5.0;
            g.y_max = 5.0;
            g.z_range = 5.0;
            g.dirty = true;
            app.probe_3d_dirty = true;
        } else if (k3DHelpRect.contains(touch.px, touch.py)) {
            app.return_mode = AppMode::grapher3d;
            app.help_page = 2;
            app.mode = AppMode::help;
        } else if (k3DDomRect.contains(touch.px, touch.py)) {
            const double half = 0.5 * (g.x_max - g.x_min);
            const double next = (half < 4.0) ? 5.0 : ((half < 8.0) ? 10.0 : 3.0);
            const double cx = 0.5 * (g.x_min + g.x_max);
            const double cy = 0.5 * (g.y_min + g.y_max);
            g.x_min = cx - next;
            g.x_max = cx + next;
            g.y_min = cy - next;
            g.y_max = cy + next;
            g.dirty = true;
            app.probe_3d_dirty = true;
        } else if (k3DZRect.contains(touch.px, touch.py)) {
            g.z_range = (g.z_range < 3.0) ? 5.0 : ((g.z_range < 8.0) ? 10.0 : 2.0);
            g.dirty = true;
            app.probe_3d_dirty = true;
        } else if (k3DAxesRect.contains(touch.px, touch.py)) {
            app.show_axes_3d = !app.show_axes_3d;
            g.dirty = true;
        } else if (k3DPresetRect.contains(touch.px, touch.py)) {
            app.preset_3d_idx = (app.preset_3d_idx + 1) % kPresets3D.size();
            set_surface_expr(g, 0, kPresets3D[app.preset_3d_idx]);
            g.surfaces[0].visible = true;
            app.active_surface_3d = 0;
            g.dirty = true;
            app.probe_3d_dirty = true;
        } else if (k3DDragModeRect.contains(touch.px, touch.py)) {
            app.drag_pan_3d = !app.drag_pan_3d;
        } else if (k3DOriginRect.contains(touch.px, touch.py)) {
            const double half_x = 0.5 * (g.x_max - g.x_min);
            const double half_y = 0.5 * (g.y_max - g.y_min);
            g.x_min = -half_x;
            g.x_max = half_x;
            g.y_min = -half_y;
            g.y_max = half_y;
            app.trace_3d_x = 0.0;
            app.trace_3d_y = 0.0;
            g.dirty = true;
            app.probe_3d_dirty = true;
        } else if (k3DOrbitPadRect.contains(touch.px, touch.py)) {
            app.orbiting_touch_3d = true;
        } else {
            for (std::size_t i = 0; i < kMaxSurfaces; ++i) {
                if (surface_toggle_rect(i).contains(touch.px, touch.py)) {
                    g.surfaces[i].visible = !g.surfaces[i].visible;
                    if (g.surfaces[i].visible) {
                        app.active_surface_3d = i;
                    }
                    g.dirty = true;
                    app.probe_3d_dirty = true;
                    break;
                }
                if (surface_edit_rect(i).contains(touch.px, touch.py)) {
                    app.edit_fn_idx = i;
                    clear_input(app.edit_calc);
                    app.edit_calc.degrees = g.degrees;
                    insert_text(app.edit_calc, g.surfaces[i].expr.data());
                    app.mode = AppMode::graph3d_edit;
                    break;
                }
            }
            for (std::size_t i = 0; i < kMaxSliders; ++i) {
                const Rect tr = slider3d_rect(i);
                if (tr.contains(touch.px, touch.py)) {
                    app.active_slider_3d = static_cast<int>(i);
                    const double t = static_cast<double>(touch.px - tr.x) / static_cast<double>(tr.w);
                    g.sliders[i].set_from_normalized(t);
                    g.coarse = true;
                    g.dirty = true;
                    app.probe_3d_dirty = true;
                    break;
                }
            }
        }
    } else if (k_held & KEY_TOUCH) {
        touchPosition touch{};
        hidTouchRead(&touch);
        if (app.active_slider_3d >= 0) {
            const auto idx = static_cast<std::size_t>(app.active_slider_3d);
            const Rect tr = slider3d_rect(idx);
            const double t = static_cast<double>(touch.px - tr.x) / static_cast<double>(tr.w);
            g.sliders[idx].set_from_normalized(t);
            g.coarse = true;
            g.dirty = true;
            app.probe_3d_dirty = true;
        } else if (app.orbiting_touch_3d) {
            const float dx = static_cast<float>(touch.px - app.prev_touch.px);
            const float dy = static_cast<float>(touch.py - app.prev_touch.py);
            if (!app.drag_pan_3d) {
                g.camera.orbit(-dx * 0.015f, dy * 0.015f);
            } else if (dx != 0.0f || dy != 0.0f) {
                const double cy = std::cos(static_cast<double>(g.camera.yaw));
                const double sy = std::sin(static_cast<double>(g.camera.yaw));
                const double right_x = -sy;
                const double right_y = cy;
                const double fwd_x = -cy;
                const double fwd_y = -sy;
                const double scale_x = (g.x_max - g.x_min) / 160.0;
                const double scale_y = (g.y_max - g.y_min) / 160.0;
                const double shift_x = (-static_cast<double>(dx) * right_x + static_cast<double>(dy) * fwd_x) * scale_x;
                const double shift_y = (-static_cast<double>(dx) * right_y + static_cast<double>(dy) * fwd_y) * scale_y;
                g.x_min += shift_x;
                g.x_max += shift_x;
                g.y_min += shift_y;
                g.y_max += shift_y;
                g.coarse = true;
                g.dirty = true;
                app.probe_3d_dirty = true;
            }
        }
        app.prev_touch = touch;
    } else {
        if (app.active_slider_3d >= 0 || app.orbiting_touch_3d) {
            app.active_slider_3d = -1;
            app.orbiting_touch_3d = false;
            if (g.coarse) {
                g.coarse = false;
                g.dirty = true;
            }
        }
    }

    // Circle Pad: orbit
    circlePosition cp{};
    hidCircleRead(&cp);
    if (std::abs(cp.dx) > 16 || std::abs(cp.dy) > 16) {
        const float dyaw = -static_cast<float>(cp.dx) * 0.00035f;
        const float dpitch = static_cast<float>(cp.dy) * 0.00030f;
        g.camera.orbit(dyaw, dpitch);
    }

    // D-Pad: move probe in Trace mode, or pan domain box
    const double probe_step = 0.01 * (g.x_max - g.x_min);
    const double pan_step = 0.03 * (g.x_max - g.x_min);
    if (app.trace_3d) {
        bool moved = false;
        if (k_held & KEY_DLEFT) {
            app.trace_3d_x = std::max(g.x_min, app.trace_3d_x - probe_step);
            moved = true;
        }
        if (k_held & KEY_DRIGHT) {
            app.trace_3d_x = std::min(g.x_max, app.trace_3d_x + probe_step);
            moved = true;
        }
        if (k_held & KEY_DUP) {
            app.trace_3d_y = std::min(g.y_max, app.trace_3d_y + probe_step);
            moved = true;
        }
        if (k_held & KEY_DDOWN) {
            app.trace_3d_y = std::max(g.y_min, app.trace_3d_y - probe_step);
            moved = true;
        }
        if (moved) {
            app.probe_3d_dirty = true;
        }
    } else {
        bool panned = false;
        if (k_held & KEY_DLEFT) {
            g.x_min -= pan_step;
            g.x_max -= pan_step;
            panned = true;
        }
        if (k_held & KEY_DRIGHT) {
            g.x_min += pan_step;
            g.x_max += pan_step;
            panned = true;
        }
        if (k_held & KEY_DUP) {
            g.y_min += pan_step;
            g.y_max += pan_step;
            panned = true;
        }
        if (k_held & KEY_DDOWN) {
            g.y_min -= pan_step;
            g.y_max -= pan_step;
            panned = true;
        }
        if (panned) {
            g.dirty = true;
            app.probe_3d_dirty = true;
        }
    }

    if (k_held & KEY_L) {
        g.camera.zoom_by(1.02f);
    }
    if (k_held & KEY_R) {
        g.camera.zoom_by(0.98f);
    }
    if (k_down & KEY_X) {
        g.camera.reset();
        g.x_min = -5.0;
        g.x_max = 5.0;
        g.y_min = -5.0;
        g.y_max = 5.0;
        g.z_range = 5.0;
        g.dirty = true;
        app.probe_3d_dirty = true;
    }
    if (k_down & KEY_Y) {
        app.trace_3d = !app.trace_3d;
        if (app.trace_3d) {
            app.trace_3d_x = 0.5 * (g.x_min + g.x_max);
            app.trace_3d_y = 0.5 * (g.y_min + g.y_max);
            app.probe_3d_dirty = true;
        }
    }
    if (k_down & KEY_A) {
        cycle_render_mode(app);
    }
    if (k_down & KEY_SELECT) {
        app.active_surface_3d = (app.active_surface_3d + 1) % kMaxSurfaces;
        app.probe_3d_dirty = true;
    }
}

void draw_graph3d_screens(
    C3D_RenderTarget* top_left,
    C3D_RenderTarget* top_right,
    C3D_RenderTarget* bottom,
    C2D_TextBuf buf,
    AppState& app,
    Renderer3D& renderer
) {
    if (app.graph3d.dirty) {
        renderer.rebuild_geometry(app.graph3d, app.show_axes_3d);
        app.graph3d.dirty = false;
        app.probe_3d_dirty = true;
    }
    if (app.probe_3d_dirty) {
        renderer.update_probe(
            app.graph3d,
            app.active_surface_3d,
            app.trace_3d_x,
            app.trace_3d_y,
            app.trace_3d,
            app.probe_3d
        );
        app.probe_3d_dirty = false;
    }

    const float slider = osGet3DSliderState();
    const float iod = (slider > 0.02f) ? (slider * app.graph3d.camera.distance * 0.055f) : 0.0f;

    renderer.render_eye(top_left, app.graph3d, app.render_mode_3d, app.show_axes_3d, app.trace_3d, -iod);
    draw_top_hud(top_left, buf, app);

    if (iod > 0.0f) {
        renderer.render_eye(top_right, app.graph3d, app.render_mode_3d, app.show_axes_3d, app.trace_3d, iod);
        draw_top_hud(top_right, buf, app);
    }

    // Restore Citro2D GPU state before drawing the bottom touch screen.
    C2D_Prepare();
    draw_graph3d_bottom_screen(bottom, buf, app);
}

} // namespace jnumcalc::ui
