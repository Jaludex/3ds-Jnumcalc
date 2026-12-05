#include "app/calculator.hpp"
#include "app/grapher.hpp"
#include "app/help.hpp"

#include <citro2d.h>
#include <3ds.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

u32 __stacksize__ = 64 * 1024;

namespace {

// ---- App mode ----

enum class AppMode {
    calculator,
    grapher,
    graph_edit,
    help,
};

// ---- Palette ----

constexpr u32 kColorBgTop = C2D_Color32(16, 20, 28, 255);
constexpr u32 kColorBgBottom = C2D_Color32(18, 22, 31, 255);
constexpr u32 kColorHeader = C2D_Color32(26, 33, 46, 255);
constexpr u32 kColorPanel = C2D_Color32(30, 38, 52, 255);
constexpr u32 kColorEditor = C2D_Color32(22, 28, 40, 255);
constexpr u32 kColorBorder = C2D_Color32(54, 67, 92, 255);
constexpr u32 kColorGrid = C2D_Color32(34, 42, 58, 255);
constexpr u32 kColorAxis = C2D_Color32(96, 112, 140, 255);

constexpr u32 kColorKeyNumber = C2D_Color32(48, 58, 78, 255);
constexpr u32 kColorKeyOp = C2D_Color32(58, 74, 104, 255);
constexpr u32 kColorKeyFunc = C2D_Color32(36, 46, 66, 255);
constexpr u32 kColorKeyAction = C2D_Color32(82, 48, 58, 255);
constexpr u32 kColorKeyAccent = C2D_Color32(44, 126, 214, 255);
constexpr u32 kColorKeyToggle = C2D_Color32(42, 62, 82, 255);
constexpr u32 kColorKeyToggleOn = C2D_Color32(66, 138, 208, 255);
constexpr u32 kColorKeyPressed = C2D_Color32(104, 168, 240, 255);

constexpr u32 kColorText = C2D_Color32(240, 244, 250, 255);
constexpr u32 kColorMuted = C2D_Color32(150, 166, 190, 255);
constexpr u32 kColorAccent = C2D_Color32(96, 184, 255, 255);
constexpr u32 kColorError = C2D_Color32(245, 108, 108, 255);

constexpr std::array<u32, jnumcalc::kMaxGraphFunctions> kFnColors = {{
    C2D_Color32(72, 178, 255, 255),
    C2D_Color32(255, 112, 112, 255),
    C2D_Color32(86, 214, 140, 255),
    C2D_Color32(250, 196, 84, 255),
}};

// ---- Graph edit quick-bar rects ----

constexpr jnumcalc::Rect kEditVarXRect{4, 2, 30, 20};
constexpr jnumcalc::Rect kEditVarARect{38, 2, 30, 20};
constexpr jnumcalc::Rect kEditVarBRect{72, 2, 30, 20};
constexpr jnumcalc::Rect kEditVarCRect{106, 2, 30, 20};
constexpr jnumcalc::Rect kEditCancelRect{190, 2, 58, 20};
constexpr jnumcalc::Rect kEditOkRect{254, 2, 60, 20};

constexpr jnumcalc::Rect kHelpPrevRect{16, 178, 86, 40};
constexpr jnumcalc::Rect kHelpNextRect{117, 178, 86, 40};
constexpr jnumcalc::Rect kHelpBackRect{218, 178, 86, 40};

// ---- Drawing helpers ----

void draw_text(C2D_TextBuf buf, const char* str, float x, float y, float scale, u32 color, u32 flags = 0) {
    C2D_Text text{};
    C2D_TextParse(&text, buf, str);
    C2D_TextOptimize(&text);
    C2D_DrawText(&text, C2D_WithColor | flags, x, y, 0.5f, scale, scale, color);
}

void draw_button(C2D_TextBuf buf, const jnumcalc::Rect& r, const char* label, u32 fill, u32 text_color = kColorText) {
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

u32 key_fill_color(const jnumcalc::KeySpec& spec, const jnumcalc::CalculatorState& state, bool pressed) {
    if (pressed) {
        return kColorKeyPressed;
    }
    if (spec.action == jnumcalc::KeyAction::toggle_shift && state.shift) {
        return kColorKeyToggleOn;
    }
    if (spec.action == jnumcalc::KeyAction::toggle_angle && state.degrees) {
        return kColorKeyToggleOn;
    }
    switch (spec.style) {
    case jnumcalc::KeyStyle::number:
        return kColorKeyNumber;
    case jnumcalc::KeyStyle::op:
        return kColorKeyOp;
    case jnumcalc::KeyStyle::func:
        return kColorKeyFunc;
    case jnumcalc::KeyStyle::action:
        return kColorKeyAction;
    case jnumcalc::KeyStyle::accent:
        return kColorKeyAccent;
    case jnumcalc::KeyStyle::toggle:
        return kColorKeyToggle;
    }
    return kColorKeyNumber;
}

void build_cursor_window(const jnumcalc::CalculatorState& state, char* out, std::size_t out_size) {
    constexpr std::size_t kWindowChars = 34;
    std::size_t start = 0;
    if (state.cursor > kWindowChars) {
        start = state.cursor - kWindowChars;
    }
    const std::size_t end = std::min(state.input_len, start + kWindowChars + 4);

    std::size_t pos = 0;
    if (start > 0 && pos + 3 < out_size) {
        out[pos++] = '.';
        out[pos++] = '.';
        out[pos++] = '.';
    }
    for (std::size_t i = start; i < end && pos + 2 < out_size; ++i) {
        if (i == state.cursor) {
            out[pos++] = '|';
        }
        out[pos++] = state.input[i];
    }
    if (state.cursor == state.input_len && pos + 1 < out_size) {
        out[pos++] = '|';
    }
    out[pos] = '\0';
}

// ---- Calculator & edit screens ----

void draw_calc_top_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const jnumcalc::CalculatorState& state,
    AppMode mode,
    std::size_t edit_fn_idx
) {
    constexpr std::size_t kVisibleRows = 4;

    C2D_TargetClear(target, kColorBgTop);
    C2D_SceneBegin(target);

    // Header
    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 400.0f, 24.0f, kColorHeader);
    if (mode == AppMode::graph_edit) {
        char hdr[48];
        std::snprintf(hdr, sizeof(hdr), "3ds-Jnumcalc  |  EDIT f%zu(x)", edit_fn_idx + 1);
        draw_text(buf, hdr, 10.0f, 5.0f, 0.48f, kColorText);
    } else {
        draw_text(buf, "3ds-Jnumcalc  |  SCIENTIFIC", 10.0f, 5.0f, 0.48f, kColorText);
    }
    if (state.shift) {
        draw_text(buf, "2nd", 274.0f, 5.0f, 0.46f, kColorAccent, C2D_AlignRight);
    }
    if (mode == AppMode::calculator) {
        draw_text(buf, state.prefer_fraction ? "FRAC" : "DEC", 336.0f, 5.0f, 0.46f, kColorAccent, C2D_AlignRight);
    }
    draw_text(buf, state.degrees ? "DEG" : "RAD", 390.0f, 5.0f, 0.46f, kColorAccent, C2D_AlignRight);

    // History panel
    C2D_DrawRectSolid(8.0f, 28.0f, 0.0f, 384.0f, 128.0f, kColorPanel);
    if (mode == AppMode::graph_edit) {
        draw_text(buf, "Use x for variable and a, b, c for sliders", 200.0f, 70.0f, 0.44f, kColorMuted, C2D_AlignCenter);
        draw_text(buf, "Press = or OK to plot, Cancel to discard", 200.0f, 94.0f, 0.44f, kColorMuted, C2D_AlignCenter);
    } else if (state.history_count == 0) {
        draw_text(buf, "History empty - tap keys or press A to evaluate", 200.0f, 84.0f, 0.44f, kColorMuted, C2D_AlignCenter);
    } else {
        const std::size_t total = state.history_count;
        const std::size_t end_idx = (state.scroll_offset < total) ? (total - state.scroll_offset) : 0;
        const std::size_t start_idx = (end_idx > kVisibleRows) ? (end_idx - kVisibleRows) : 0;

        for (std::size_t row = 0; row < (end_idx - start_idx); ++row) {
            const auto& entry = state.history[start_idx + row];
            const float row_y = 31.0f + static_cast<float>(row) * 31.0f;
            if (row > 0) {
                C2D_DrawRectSolid(14.0f, row_y - 2.0f, 0.1f, 372.0f, 1.0f, kColorBorder);
            }
            draw_text(buf, entry.expr.data(), 16.0f, row_y, 0.42f, kColorMuted);

            char num_buf[48];
            jnumcalc::format_result(entry.result, state.prefer_fraction, num_buf, sizeof(num_buf));
            char res_buf[56];
            std::snprintf(res_buf, sizeof(res_buf), "= %s", num_buf);
            draw_text(buf, res_buf, 384.0f, row_y + 13.0f, 0.46f, kColorText, C2D_AlignRight);
        }

        if (start_idx > 0) {
            draw_text(buf, "^", 386.0f, 29.0f, 0.42f, kColorAccent, C2D_AlignRight);
        }
        if (state.scroll_offset > 0) {
            draw_text(buf, "v", 386.0f, 140.0f, 0.42f, kColorAccent, C2D_AlignRight);
        }
    }

    // Editor & status panel
    C2D_DrawRectSolid(8.0f, 160.0f, 0.0f, 384.0f, 74.0f, kColorEditor);
    C2D_DrawRectSolid(8.0f, 160.0f, 0.1f, 384.0f, 2.0f, kColorAccent);

    char editor_buf[96];
    build_cursor_window(state, editor_buf, sizeof(editor_buf));
    draw_text(buf, editor_buf, 16.0f, 170.0f, 0.56f, kColorText);

    if (state.last_error != jnumcalc::EvalError::none) {
        char err_buf[80];
        std::snprintf(err_buf, sizeof(err_buf), "Error: %s", jnumcalc::error_message(state.last_error));
        draw_text(buf, err_buf, 16.0f, 206.0f, 0.48f, kColorError);
    } else if (mode == AppMode::calculator && state.just_evaluated) {
        char num_buf[48];
        jnumcalc::format_result(state.last_ans, state.prefer_fraction, num_buf, sizeof(num_buf));
        char ans_buf[64];
        std::snprintf(ans_buf, sizeof(ans_buf), "= %s", num_buf);
        draw_text(buf, ans_buf, 384.0f, 204.0f, 0.54f, kColorAccent, C2D_AlignRight);
    } else {
        draw_text(buf, "A:=  B:DEL  X:AC  Y:RAD/DEG  L/R:2nd  START:Exit", 16.0f, 208.0f, 0.38f, kColorMuted);
    }
}

void draw_keypad_bottom_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const jnumcalc::CalculatorState& state,
    int active_key,
    AppMode mode
) {
    C2D_TargetClear(target, kColorBgBottom);
    C2D_SceneBegin(target);

    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 320.0f, 24.0f, kColorHeader);
    if (mode == AppMode::graph_edit) {
        draw_button(buf, kEditVarXRect, "x", kColorKeyFunc);
        draw_button(buf, kEditVarARect, "a", kColorKeyFunc);
        draw_button(buf, kEditVarBRect, "b", kColorKeyFunc);
        draw_button(buf, kEditVarCRect, "c", kColorKeyFunc);
        draw_button(buf, kEditCancelRect, "Cancel", kColorKeyAction);
        draw_button(buf, kEditOkRect, "OK", kColorKeyAccent);
    } else {
        draw_button(buf, jnumcalc::kTabCalcRect, "CALC", kColorKeyToggleOn);
        draw_button(buf, jnumcalc::kTabGraphRect, "GRAPH", kColorKeyToggle);
        draw_button(
            buf,
            jnumcalc::kFracToggleRect,
            "S<=>D",
            state.prefer_fraction ? kColorKeyToggleOn : kColorKeyToggle
        );
        draw_button(buf, jnumcalc::kCalcHelpRect, "?", kColorKeyFunc);
        if (state.shift) {
            draw_text(buf, "2nd", 252.0f, 5.0f, 0.45f, kColorAccent, C2D_AlignRight);
        }
        draw_text(buf, state.degrees ? "DEG" : "RAD", 312.0f, 5.0f, 0.45f, kColorAccent, C2D_AlignRight);
    }

    for (std::size_t i = 0; i < jnumcalc::kKeypadCount; ++i) {
        const jnumcalc::Rect r = jnumcalc::key_rect(i);
        const jnumcalc::KeySpec& spec = jnumcalc::key_spec(i, state.shift, state.degrees);
        const bool pressed = (active_key == static_cast<int>(i));
        const u32 fill = key_fill_color(spec, state, pressed);

        C2D_DrawRectSolid(
            static_cast<float>(r.x),
            static_cast<float>(r.y),
            0.0f,
            static_cast<float>(r.w),
            static_cast<float>(r.h),
            fill
        );

        const float text_x = static_cast<float>(r.x) + static_cast<float>(r.w) * 0.5f;
        const float text_y = static_cast<float>(r.y) + 6.0f;
        draw_text(buf, spec.label, text_x, text_y, 0.46f, kColorText, C2D_AlignCenter);
    }
}

// ---- Grapher screens ----

void draw_graph_top_screen(C3D_RenderTarget* target, C2D_TextBuf buf, const jnumcalc::GraphState& graph) {
    C2D_TargetClear(target, kColorBgTop);
    C2D_SceneBegin(target);

    const jnumcalc::GraphCamera& cam = graph.camera;

    // Grid lines
    const double step_x = jnumcalc::GraphCamera::grid_step(cam.scale_x);
    const double step_y = jnumcalc::GraphCamera::grid_step(cam.scale_y);

    const double wx_min = cam.screen_to_world_x(0.0);
    const double wx_max = cam.screen_to_world_x(static_cast<double>(jnumcalc::kGraphWidth));
    const double wy_min = cam.screen_to_world_y(static_cast<double>(jnumcalc::kGraphHeight));
    const double wy_max = cam.screen_to_world_y(0.0);

    const double first_x = std::floor(wx_min / step_x) * step_x;
    for (double wx = first_x; wx <= wx_max + step_x * 0.5; wx += step_x) {
        const float sx = static_cast<float>(cam.world_to_screen_x(wx));
        if (sx >= 0.0f && sx <= static_cast<float>(jnumcalc::kGraphWidth)) {
            C2D_DrawLine(sx, 0.0f, kColorGrid, sx, static_cast<float>(jnumcalc::kGraphHeight), kColorGrid, 1.0f, 0.0f);
        }
    }

    const double first_y = std::floor(wy_min / step_y) * step_y;
    for (double wy = first_y; wy <= wy_max + step_y * 0.5; wy += step_y) {
        const float sy = static_cast<float>(cam.world_to_screen_y(wy));
        if (sy >= 0.0f && sy <= static_cast<float>(jnumcalc::kGraphHeight)) {
            C2D_DrawLine(0.0f, sy, kColorGrid, static_cast<float>(jnumcalc::kGraphWidth), sy, kColorGrid, 1.0f, 0.0f);
        }
    }

    // X and Y axes
    const float axis_x = static_cast<float>(cam.world_to_screen_x(0.0));
    const float axis_y = static_cast<float>(cam.world_to_screen_y(0.0));
    if (axis_x >= 0.0f && axis_x <= static_cast<float>(jnumcalc::kGraphWidth)) {
        C2D_DrawLine(axis_x, 0.0f, kColorAxis, axis_x, static_cast<float>(jnumcalc::kGraphHeight), kColorAxis, 1.5f, 0.1f);
    }
    if (axis_y >= 0.0f && axis_y <= static_cast<float>(jnumcalc::kGraphHeight)) {
        C2D_DrawLine(0.0f, axis_y, kColorAxis, static_cast<float>(jnumcalc::kGraphWidth), axis_y, kColorAxis, 1.5f, 0.1f);
    }

    // Axis tick labels
    const float label_y = std::clamp(axis_y + 3.0f, 22.0f, 224.0f);
    for (double wx = first_x; wx <= wx_max + step_x * 0.5; wx += step_x) {
        if (std::fabs(wx) < step_x * 0.25) {
            continue;
        }
        const float sx = static_cast<float>(cam.world_to_screen_x(wx));
        if (sx >= 18.0f && sx <= 382.0f) {
            char lbl[24];
            jnumcalc::format_number(wx, lbl, sizeof(lbl));
            draw_text(buf, lbl, sx, label_y, 0.34f, kColorMuted, C2D_AlignCenter);
        }
    }

    // Plot visible functions
    static std::array<jnumcalc::GraphSample, jnumcalc::kGraphWidth> samples{};
    for (std::size_t f = 0; f < jnumcalc::kMaxGraphFunctions; ++f) {
        const auto& fn = graph.functions[f];
        if (!fn.visible || fn.error != jnumcalc::EvalError::none || fn.compiled.empty()) {
            continue;
        }
        const std::size_t count = jnumcalc::sample_function(fn, graph, samples.data(), samples.size());
        const u32 color = kFnColors[f];

        for (std::size_t i = 1; i < count; ++i) {
            const auto& prev = samples[i - 1];
            const auto& cur = samples[i];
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
        const auto tr = jnumcalc::evaluate_trace(graph);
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
            jnumcalc::format_number(graph.trace_x, xb, sizeof(xb));
            jnumcalc::format_number(tr.value, yb, sizeof(yb));
            char badge[80];
            std::snprintf(badge, sizeof(badge), "f%zu(%s) = %s", graph.active_fn + 1, xb, yb);
            C2D_DrawRectSolid(0.0f, 0.0f, 0.4f, 400.0f, 20.0f, kColorHeader);
            draw_text(buf, badge, 10.0f, 3.0f, 0.42f, kFnColors[graph.active_fn]);
        } else {
            char xb[24];
            jnumcalc::format_number(graph.trace_x, xb, sizeof(xb));
            char badge[80];
            std::snprintf(badge, sizeof(badge), "f%zu(%s) = undef", graph.active_fn + 1, xb);
            C2D_DrawRectSolid(0.0f, 0.0f, 0.4f, 400.0f, 20.0f, kColorHeader);
            draw_text(buf, badge, 10.0f, 3.0f, 0.42f, kColorError);
        }
    }
}

void draw_graph_bottom_screen(C3D_RenderTarget* target, C2D_TextBuf buf, const jnumcalc::GraphState& graph) {
    C2D_TargetClear(target, kColorBgBottom);
    C2D_SceneBegin(target);

    // Top bar
    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 320.0f, 24.0f, kColorHeader);
    draw_button(buf, jnumcalc::kTabCalcRect, "CALC", kColorKeyToggle);
    draw_button(buf, jnumcalc::kTabGraphRect, "GRAPH", kColorKeyToggleOn);
    draw_button(buf, jnumcalc::kGraphTraceRect, "Trace", graph.trace_enabled ? kColorKeyToggleOn : kColorKeyToggle);
    draw_button(buf, jnumcalc::kGraphResetRect, "Reset", kColorKeyAction);
    draw_button(buf, jnumcalc::kGraphZoomOutRect, "-", kColorKeyOp);
    draw_button(buf, jnumcalc::kGraphZoomInRect, "+", kColorKeyOp);
    draw_button(buf, jnumcalc::kGraphHelpRect, "?", kColorKeyFunc);

    // Function rows
    for (std::size_t i = 0; i < jnumcalc::kMaxGraphFunctions; ++i) {
        const auto& fn = graph.functions[i];
        const jnumcalc::Rect tog = jnumcalc::graph_fn_toggle_rect(i);
        const jnumcalc::Rect edt = jnumcalc::graph_fn_edit_rect(i);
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
        } else if (fn.error != jnumcalc::EvalError::none) {
            std::snprintf(row_text, sizeof(row_text), "f%zu(x): %s", i + 1, jnumcalc::error_message(fn.error));
        } else {
            std::snprintf(row_text, sizeof(row_text), "f%zu: %.28s", i + 1, fn.expr.data());
        }
        draw_text(
            buf,
            row_text,
            28.0f,
            y + 2.0f,
            0.40f,
            (fn.error != jnumcalc::EvalError::none) ? kColorError : (fn.visible ? kColorText : kColorMuted)
        );
        draw_button(buf, edt, "Edit", (graph.active_fn == i) ? kColorKeyToggleOn : kColorKeyFunc);
    }

    // Parameter sliders
    for (std::size_t i = 0; i < jnumcalc::kMaxSliders; ++i) {
        const auto& s = graph.sliders[i];
        const jnumcalc::Rect tr = jnumcalc::graph_slider_rect(i);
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
        jnumcalc::format_number(s.value, val_lbl, sizeof(val_lbl));
        draw_text(buf, val_lbl, 314.0f, y + 2.0f, 0.42f, kColorText, C2D_AlignRight);
    }

    // Touch pan pad
    C2D_DrawRectSolid(
        static_cast<float>(jnumcalc::kGraphPanRect.x),
        static_cast<float>(jnumcalc::kGraphPanRect.y),
        0.0f,
        static_cast<float>(jnumcalc::kGraphPanRect.w),
        static_cast<float>(jnumcalc::kGraphPanRect.h),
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

// ---- Help screens ----

void draw_help_top_screen(C3D_RenderTarget* target, C2D_TextBuf buf, std::size_t page_idx) {
    C2D_TargetClear(target, kColorBgTop);
    C2D_SceneBegin(target);

    const auto& page = jnumcalc::kHelpPages[page_idx];

    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 400.0f, 24.0f, kColorHeader);
    char hdr[64];
    std::snprintf(hdr, sizeof(hdr), "3ds-Jnumcalc  |  HELP (%zu/%zu)", page_idx + 1, jnumcalc::kHelpPageCount);
    draw_text(buf, hdr, 10.0f, 5.0f, 0.48f, kColorText);

    C2D_DrawRectSolid(8.0f, 30.0f, 0.0f, 384.0f, 202.0f, kColorPanel);
    C2D_DrawRectSolid(8.0f, 30.0f, 0.1f, 384.0f, 2.0f, kColorAccent);
    draw_text(buf, page.title, 18.0f, 38.0f, 0.56f, kColorAccent);

    for (std::size_t i = 0; i < page.line_count; ++i) {
        const float y = 66.0f + static_cast<float>(i) * 20.0f;
        draw_text(buf, page.lines[i], 18.0f, y, 0.42f, kColorText);
    }
}

void draw_help_bottom_screen(C3D_RenderTarget* target, C2D_TextBuf buf, std::size_t page_idx) {
    C2D_TargetClear(target, kColorBgBottom);
    C2D_SceneBegin(target);

    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 320.0f, 24.0f, kColorHeader);
    draw_text(buf, "Instructions & Controls", 10.0f, 5.0f, 0.46f, kColorText);

    C2D_DrawRectSolid(12.0f, 36.0f, 0.0f, 296.0f, 126.0f, kColorPanel);
    for (std::size_t i = 0; i < jnumcalc::kHelpPageCount; ++i) {
        const float y = 50.0f + static_cast<float>(i) * 34.0f;
        const bool active = (i == page_idx);
        C2D_DrawRectSolid(24.0f, y - 4.0f, 0.1f, 272.0f, 26.0f, active ? kColorKeyToggleOn : kColorEditor);
        char line[64];
        std::snprintf(line, sizeof(line), "%zu. %s", i + 1, jnumcalc::kHelpPages[i].title);
        draw_text(buf, line, 34.0f, y + 1.0f, 0.46f, active ? kColorText : kColorMuted);
    }

    draw_button(buf, kHelpPrevRect, "< Prev", kColorKeyFunc);
    draw_button(buf, kHelpNextRect, "Next >", kColorKeyFunc);
    draw_button(buf, kHelpBackRect, "Back", kColorKeyAccent);
}

} // namespace

int main() {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    C3D_RenderTarget* top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget* bottom = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    C2D_TextBuf text_buf = C2D_TextBufNew(4096);

    AppMode mode = AppMode::calculator;
    AppMode return_mode = AppMode::calculator;
    std::size_t help_page = 0;
    static jnumcalc::CalculatorState calc{};
    static jnumcalc::CalculatorState edit_calc{};
    static jnumcalc::GraphState graph{};
    jnumcalc::init_graph_state(graph);

    std::size_t edit_fn_idx = 0;
    int active_key = -1;
    int active_slider = -1;
    bool panning_touch = false;
    touchPosition prev_touch{};

    auto commit_graph_edit = [&]() {
        const std::string_view expr{edit_calc.input.data(), edit_calc.input_len};
        const bool ok = jnumcalc::set_function_expr(graph, edit_fn_idx, expr);
        if (ok && edit_calc.input_len > 0) {
            graph.functions[edit_fn_idx].visible = true;
            graph.active_fn = edit_fn_idx;
        }
        mode = AppMode::grapher;
    };

    while (aptMainLoop()) {
        hidScanInput();
        const u32 k_down = hidKeysDown();
        const u32 k_held = hidKeysHeld();

        if (k_down & KEY_START) {
            break;
        }

        if (mode == AppMode::calculator || mode == AppMode::graph_edit) {
            jnumcalc::CalculatorState& st = (mode == AppMode::calculator) ? calc : edit_calc;

            if (k_down & KEY_TOUCH) {
                touchPosition touch{};
                hidTouchRead(&touch);
                if (mode == AppMode::calculator) {
                    if (jnumcalc::kTabGraphRect.contains(touch.px, touch.py)) {
                        graph.degrees = calc.degrees;
                        mode = AppMode::grapher;
                        active_key = -1;
                    } else if (jnumcalc::kFracToggleRect.contains(touch.px, touch.py)) {
                        jnumcalc::toggle_fraction_mode(calc);
                        active_key = -1;
                    } else if (jnumcalc::kCalcHelpRect.contains(touch.px, touch.py)) {
                        return_mode = AppMode::calculator;
                        mode = AppMode::help;
                        active_key = -1;
                    } else {
                        active_key = jnumcalc::hit_test_key(touch.px, touch.py);
                        if (active_key >= 0) {
                            jnumcalc::press_key(calc, static_cast<std::size_t>(active_key));
                        }
                    }
                } else {
                    if (kEditVarXRect.contains(touch.px, touch.py)) {
                        jnumcalc::insert_text(edit_calc, "x");
                    } else if (kEditVarARect.contains(touch.px, touch.py)) {
                        jnumcalc::insert_text(edit_calc, "a");
                    } else if (kEditVarBRect.contains(touch.px, touch.py)) {
                        jnumcalc::insert_text(edit_calc, "b");
                    } else if (kEditVarCRect.contains(touch.px, touch.py)) {
                        jnumcalc::insert_text(edit_calc, "c");
                    } else if (kEditCancelRect.contains(touch.px, touch.py)) {
                        mode = AppMode::grapher;
                    } else if (kEditOkRect.contains(touch.px, touch.py)) {
                        commit_graph_edit();
                    } else {
                        active_key = jnumcalc::hit_test_key(touch.px, touch.py);
                        if (active_key >= 0) {
                            const auto& spec = jnumcalc::key_spec(
                                static_cast<std::size_t>(active_key),
                                edit_calc.shift,
                                edit_calc.degrees
                            );
                            if (spec.action == jnumcalc::KeyAction::evaluate) {
                                commit_graph_edit();
                            } else {
                                jnumcalc::press_key(edit_calc, static_cast<std::size_t>(active_key));
                            }
                        }
                    }
                }
            } else if (!(k_held & KEY_TOUCH)) {
                active_key = -1;
            }

            if (k_down & KEY_DLEFT) {
                jnumcalc::move_cursor_left(st);
            }
            if (k_down & KEY_DRIGHT) {
                jnumcalc::move_cursor_right(st);
            }
            if (mode == AppMode::calculator) {
                if (k_down & KEY_DUP) {
                    jnumcalc::scroll_history_up(calc, 4);
                }
                if (k_down & KEY_DDOWN) {
                    jnumcalc::scroll_history_down(calc);
                }
                if (k_down & KEY_A) {
                    jnumcalc::evaluate_current(calc);
                }
                if (k_down & KEY_SELECT) {
                    jnumcalc::toggle_fraction_mode(calc);
                }
            } else {
                if (k_down & KEY_A) {
                    commit_graph_edit();
                }
            }
            if (k_down & KEY_B) {
                jnumcalc::backspace(st);
            }
            if (k_down & KEY_X) {
                jnumcalc::clear_input(st);
            }
            if (k_down & KEY_Y) {
                st.degrees = !st.degrees;
            }
            if (k_down & (KEY_L | KEY_R)) {
                st.shift = !st.shift;
            }
        } else if (mode == AppMode::grapher) {
            // AppMode::grapher
            if (k_down & KEY_TOUCH) {
                touchPosition touch{};
                hidTouchRead(&touch);
                prev_touch = touch;

                if (jnumcalc::kTabCalcRect.contains(touch.px, touch.py)) {
                    calc.degrees = graph.degrees;
                    mode = AppMode::calculator;
                } else if (jnumcalc::kGraphTraceRect.contains(touch.px, touch.py)) {
                    graph.trace_enabled = !graph.trace_enabled;
                    if (graph.trace_enabled) {
                        graph.trace_x = graph.camera.center_x;
                    }
                } else if (jnumcalc::kGraphResetRect.contains(touch.px, touch.py)) {
                    graph.camera.reset();
                } else if (jnumcalc::kGraphZoomOutRect.contains(touch.px, touch.py)) {
                    graph.camera.zoom_by(0.8);
                } else if (jnumcalc::kGraphZoomInRect.contains(touch.px, touch.py)) {
                    graph.camera.zoom_by(1.25);
                } else if (jnumcalc::kGraphHelpRect.contains(touch.px, touch.py)) {
                    return_mode = AppMode::grapher;
                    mode = AppMode::help;
                } else if (jnumcalc::kGraphPanRect.contains(touch.px, touch.py)) {
                    panning_touch = true;
                } else {
                    for (std::size_t i = 0; i < jnumcalc::kMaxGraphFunctions; ++i) {
                        if (jnumcalc::graph_fn_toggle_rect(i).contains(touch.px, touch.py)) {
                            graph.functions[i].visible = !graph.functions[i].visible;
                            if (graph.functions[i].visible) {
                                graph.active_fn = i;
                            }
                            break;
                        }
                        if (jnumcalc::graph_fn_edit_rect(i).contains(touch.px, touch.py)) {
                            edit_fn_idx = i;
                            jnumcalc::clear_input(edit_calc);
                            edit_calc.degrees = graph.degrees;
                            jnumcalc::insert_text(edit_calc, graph.functions[i].expr.data());
                            mode = AppMode::graph_edit;
                            break;
                        }
                    }
                    for (std::size_t i = 0; i < jnumcalc::kMaxSliders; ++i) {
                        const auto tr = jnumcalc::graph_slider_rect(i);
                        if (tr.contains(touch.px, touch.py)) {
                            active_slider = static_cast<int>(i);
                            const double t = static_cast<double>(touch.px - tr.x) / static_cast<double>(tr.w);
                            graph.sliders[i].set_from_normalized(t);
                            break;
                        }
                    }
                }
            } else if (k_held & KEY_TOUCH) {
                touchPosition touch{};
                hidTouchRead(&touch);
                if (active_slider >= 0) {
                    const auto idx = static_cast<std::size_t>(active_slider);
                    const auto tr = jnumcalc::graph_slider_rect(idx);
                    const double t = static_cast<double>(touch.px - tr.x) / static_cast<double>(tr.w);
                    graph.sliders[idx].set_from_normalized(t);
                } else if (panning_touch) {
                    const double dx = static_cast<double>(touch.px - prev_touch.px);
                    const double dy = static_cast<double>(touch.py - prev_touch.py);
                    graph.camera.pan_pixels(dx, dy);
                }
                prev_touch = touch;
            } else {
                active_slider = -1;
                panning_touch = false;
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
                for (std::size_t step = 1; step <= jnumcalc::kMaxGraphFunctions; ++step) {
                    const std::size_t cand = (graph.active_fn + step) % jnumcalc::kMaxGraphFunctions;
                    if (graph.functions[cand].visible) {
                        graph.active_fn = cand;
                        break;
                    }
                }
            }
        }

        if (mode == AppMode::help) {
            if (k_down & KEY_TOUCH) {
                touchPosition touch{};
                hidTouchRead(&touch);
                if (kHelpPrevRect.contains(touch.px, touch.py)) {
                    help_page = (help_page + jnumcalc::kHelpPageCount - 1) % jnumcalc::kHelpPageCount;
                } else if (kHelpNextRect.contains(touch.px, touch.py)) {
                    help_page = (help_page + 1) % jnumcalc::kHelpPageCount;
                } else if (kHelpBackRect.contains(touch.px, touch.py)) {
                    mode = return_mode;
                }
            }
            if (k_down & (KEY_DLEFT | KEY_L)) {
                help_page = (help_page + jnumcalc::kHelpPageCount - 1) % jnumcalc::kHelpPageCount;
            }
            if (k_down & (KEY_DRIGHT | KEY_R)) {
                help_page = (help_page + 1) % jnumcalc::kHelpPageCount;
            }
            if (k_down & (KEY_A | KEY_B)) {
                mode = return_mode;
            }
        }

        C2D_TextBufClear(text_buf);
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        if (mode == AppMode::help) {
            draw_help_top_screen(top, text_buf, help_page);
            draw_help_bottom_screen(bottom, text_buf, help_page);
        } else if (mode == AppMode::grapher) {
            draw_graph_top_screen(top, text_buf, graph);
            draw_graph_bottom_screen(bottom, text_buf, graph);
        } else {
            const jnumcalc::CalculatorState& st = (mode == AppMode::calculator) ? calc : edit_calc;
            draw_calc_top_screen(top, text_buf, st, mode, edit_fn_idx);
            draw_keypad_bottom_screen(bottom, text_buf, st, active_key, mode);
        }
        C3D_FrameEnd(0);
    }

    C2D_TextBufDelete(text_buf);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
