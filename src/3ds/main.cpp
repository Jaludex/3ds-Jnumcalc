#include "app/calculator.hpp"
#include "app/grapher.hpp"
#include "app/help.hpp"
#include "core/calculus.hpp"
#include "core/interp.hpp"
#include "core/linalg.hpp"
#include "core/ode.hpp"
#include "core/roots.hpp"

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

// ---- Numerics (root-finding & interpolation) rects ----

constexpr jnumcalc::Rect kNumSubModeRect{154, 2, 74, 20};
constexpr jnumcalc::Rect kNumViewToggleRect{232, 2, 54, 20};
constexpr jnumcalc::Rect kNumHelpRect{290, 2, 26, 20};
constexpr jnumcalc::Rect kNumEditRect{264, 56, 50, 22};

constexpr jnumcalc::Rect kNumAMinusRect{186, 86, 40, 22};
constexpr jnumcalc::Rect kNumAPlusRect{230, 86, 40, 22};
constexpr jnumcalc::Rect kNumBMinusRect{186, 114, 40, 22};
constexpr jnumcalc::Rect kNumBPlusRect{230, 114, 40, 22};
constexpr jnumcalc::Rect kNumTolRect{6, 144, 150, 24};
constexpr jnumcalc::Rect kNumMaxIterRect{164, 144, 150, 24};
constexpr jnumcalc::Rect kNumSolveRect{6, 184, 150, 40};
constexpr jnumcalc::Rect kNumModeViewRect{164, 184, 150, 40};

constexpr jnumcalc::Rect kInterpPrevPtRect{6, 56, 28, 22};
constexpr jnumcalc::Rect kInterpNextPtRect{194, 56, 28, 22};
constexpr jnumcalc::Rect kInterpAddPtRect{226, 56, 42, 22};
constexpr jnumcalc::Rect kInterpDelPtRect{272, 56, 42, 22};
constexpr jnumcalc::Rect kInterpXMinusRect{186, 86, 40, 22};
constexpr jnumcalc::Rect kInterpXPlusRect{230, 86, 40, 22};
constexpr jnumcalc::Rect kInterpYMinusRect{186, 114, 40, 22};
constexpr jnumcalc::Rect kInterpYPlusRect{230, 114, 40, 22};
constexpr jnumcalc::Rect kInterpEvalMinusRect{124, 144, 34, 24};
constexpr jnumcalc::Rect kInterpEvalPlusRect{162, 144, 34, 24};
constexpr jnumcalc::Rect kInterpDegRect{202, 144, 112, 24};

constexpr jnumcalc::Rect calc_method_rect(std::size_t idx) noexcept {
    return jnumcalc::Rect{4 + static_cast<int>(idx) * 63, 28, 60, 22};
}

constexpr jnumcalc::Rect kCalcX0MinusRect{186, 142, 40, 22};
constexpr jnumcalc::Rect kCalcX0PlusRect{230, 142, 40, 22};
constexpr jnumcalc::Rect kCalcNRect{274, 86, 40, 50};

// ---- LinAlg & ODE rects ----

constexpr jnumcalc::Rect kLinCellLeftRect{6, 56, 32, 22};
constexpr jnumcalc::Rect kLinCellRightRect{42, 56, 32, 22};
constexpr jnumcalc::Rect kLinCellUpRect{78, 56, 32, 22};
constexpr jnumcalc::Rect kLinCellDownRect{114, 56, 32, 22};
constexpr jnumcalc::Rect kLinSizeRect{248, 56, 66, 22};
constexpr jnumcalc::Rect kLinValMinusRect{186, 92, 46, 28};
constexpr jnumcalc::Rect kLinValPlusRect{238, 92, 46, 28};

constexpr jnumcalc::Rect ode_method_rect(std::size_t idx) noexcept {
    return jnumcalc::Rect{6 + static_cast<int>(idx) * 104, 28, 100, 22};
}

constexpr jnumcalc::Rect kOdeXEndMinusRect{124, 142, 34, 22};
constexpr jnumcalc::Rect kOdeXEndPlusRect{162, 142, 34, 22};
constexpr jnumcalc::Rect kOdeStepsRect{202, 142, 112, 22};

constexpr jnumcalc::Rect num_method_rect(std::size_t idx) noexcept {
    return jnumcalc::Rect{6 + static_cast<int>(idx) * 78, 28, 74, 22};
}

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
    } else if (mode == AppMode::root_edit) {
        draw_text(buf, "3ds-Jnumcalc  |  EDIT ROOT FN", 10.0f, 5.0f, 0.48f, kColorText);
    } else if (mode == AppMode::calc_edit) {
        draw_text(buf, "3ds-Jnumcalc  |  EDIT INTEGRAND", 10.0f, 5.0f, 0.48f, kColorText);
    } else if (mode == AppMode::ode_edit) {
        draw_text(buf, "3ds-Jnumcalc  |  EDIT y' = f(x,y)", 10.0f, 5.0f, 0.48f, kColorText);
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
    } else if (mode == AppMode::root_edit || mode == AppMode::calc_edit) {
        draw_text(buf, "Use x as variable for f(x)", 200.0f, 70.0f, 0.44f, kColorMuted, C2D_AlignCenter);
        draw_text(buf, "Press = or OK to compute, Cancel to discard", 200.0f, 94.0f, 0.44f, kColorMuted, C2D_AlignCenter);
    } else if (mode == AppMode::ode_edit) {
        draw_text(buf, "Use x and y as variables for y' = f(x, y)", 200.0f, 70.0f, 0.44f, kColorMuted, C2D_AlignCenter);
        draw_text(buf, "Press = or OK to solve ODE, Cancel to discard", 200.0f, 94.0f, 0.44f, kColorMuted, C2D_AlignCenter);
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
    if (mode == AppMode::graph_edit || mode == AppMode::root_edit ||
        mode == AppMode::calc_edit || mode == AppMode::ode_edit) {
        draw_button(buf, kEditVarXRect, "x", kColorKeyFunc);
        if (mode == AppMode::graph_edit) {
            draw_button(buf, kEditVarARect, "a", kColorKeyFunc);
            draw_button(buf, kEditVarBRect, "b", kColorKeyFunc);
            draw_button(buf, kEditVarCRect, "c", kColorKeyFunc);
        } else if (mode == AppMode::ode_edit) {
            draw_button(buf, kEditVarARect, "y", kColorKeyFunc);
        }
        draw_button(buf, kEditCancelRect, "Cancel", kColorKeyAction);
        draw_button(buf, kEditOkRect, "OK", kColorKeyAccent);
    } else {
        draw_button(buf, jnumcalc::kTabCalcRect, "CALC", kColorKeyToggleOn);
        draw_button(buf, jnumcalc::kTabGraphRect, "GRAPH", kColorKeyToggle);
        draw_button(buf, jnumcalc::kTabNumRect, "NUM", kColorKeyToggle);
        draw_button(
            buf,
            jnumcalc::kFracToggleRect,
            "S<=>D",
            state.prefer_fraction ? kColorKeyToggleOn : kColorKeyToggle
        );
        draw_button(buf, jnumcalc::kCalcHelpRect, "?", kColorKeyFunc);
        if (state.shift) {
            draw_text(buf, "2nd", 268.0f, 5.0f, 0.44f, kColorAccent, C2D_AlignRight);
        }
        draw_text(buf, state.degrees ? "DEG" : "RAD", 314.0f, 5.0f, 0.44f, kColorAccent, C2D_AlignRight);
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
    draw_button(buf, jnumcalc::kTabNumRect, "NUM", kColorKeyToggle);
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

    C2D_DrawRectSolid(12.0f, 30.0f, 0.0f, 296.0f, 138.0f, kColorPanel);
    for (std::size_t i = 0; i < jnumcalc::kHelpPageCount; ++i) {
        const float y = 35.0f + static_cast<float>(i) * 21.0f;
        const bool active = (i == page_idx);
        C2D_DrawRectSolid(22.0f, y - 1.0f, 0.1f, 276.0f, 19.0f, active ? kColorKeyToggleOn : kColorEditor);
        char line[64];
        std::snprintf(line, sizeof(line), "%zu. %s", i + 1, jnumcalc::kHelpPages[i].title);
        draw_text(buf, line, 30.0f, y + 1.0f, 0.38f, active ? kColorText : kColorMuted);
    }

    draw_button(buf, kHelpPrevRect, "< Prev", kColorKeyFunc);
    draw_button(buf, kHelpNextRect, "Next >", kColorKeyFunc);
    draw_button(buf, kHelpBackRect, "Back", kColorKeyAccent);
}

// ---- Numerics (root-finding) screens ----

void draw_root_top_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const jnumcalc::GraphFunction& fn,
    const jnumcalc::RootConfig& cfg,
    const jnumcalc::RootResult& res,
    bool show_graph,
    std::size_t scroll
) {
    C2D_TargetClear(target, kColorBgTop);
    C2D_SceneBegin(target);

    if (show_graph) {
        static jnumcalc::GraphState plot{};
        plot.camera.reset();
        plot.degrees = false;
        plot.functions[0] = fn;
        plot.functions[0].visible = true;

        const bool has_b = (cfg.method == jnumcalc::RootMethod::bisection || cfg.method == jnumcalc::RootMethod::secant);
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
        plot.camera.scale_x = std::clamp(static_cast<double>(jnumcalc::kGraphWidth) / span, 4.0, 400.0);
        plot.camera.scale_y = plot.camera.scale_x;

        // Grid & axes
        const double step_x = jnumcalc::GraphCamera::grid_step(plot.camera.scale_x);
        const double step_y = jnumcalc::GraphCamera::grid_step(plot.camera.scale_y);
        const double wx_min = plot.camera.screen_to_world_x(0.0);
        const double wx_max = plot.camera.screen_to_world_x(static_cast<double>(jnumcalc::kGraphWidth));
        const double wy_min = plot.camera.screen_to_world_y(static_cast<double>(jnumcalc::kGraphHeight));
        const double wy_max = plot.camera.screen_to_world_y(0.0);

        for (double wx = std::floor(wx_min / step_x) * step_x; wx <= wx_max + step_x * 0.5; wx += step_x) {
            const float sx = static_cast<float>(plot.camera.world_to_screen_x(wx));
            if (sx >= 0.0f && sx <= 400.0f) {
                C2D_DrawLine(sx, 22.0f, kColorGrid, sx, 240.0f, kColorGrid, 1.0f, 0.0f);
            }
        }
        for (double wy = std::floor(wy_min / step_y) * step_y; wy <= wy_max + step_y * 0.5; wy += step_y) {
            const float sy = static_cast<float>(plot.camera.world_to_screen_y(wy));
            if (sy >= 22.0f && sy <= 240.0f) {
                C2D_DrawLine(0.0f, sy, kColorGrid, 400.0f, sy, kColorGrid, 1.0f, 0.0f);
            }
        }

        const float ax = static_cast<float>(plot.camera.world_to_screen_x(0.0));
        const float ay = static_cast<float>(plot.camera.world_to_screen_y(0.0));
        if (ax >= 0.0f && ax <= 400.0f) {
            C2D_DrawLine(ax, 22.0f, kColorAxis, ax, 240.0f, kColorAxis, 1.5f, 0.1f);
        }
        if (ay >= 22.0f && ay <= 240.0f) {
            C2D_DrawLine(0.0f, ay, kColorAxis, 400.0f, ay, kColorAxis, 1.5f, 0.1f);
        }

        // y = x reference line for Fixed-Point
        if (cfg.method == jnumcalc::RootMethod::fixed_point) {
            const float sx0 = 0.0f;
            const float sy0 = static_cast<float>(plot.camera.world_to_screen_y(wx_min));
            const float sx1 = 400.0f;
            const float sy1 = static_cast<float>(plot.camera.world_to_screen_y(wx_max));
            C2D_DrawLine(sx0, sy0, kColorMuted, sx1, sy1, kColorMuted, 1.0f, 0.2f);
        }

        // Function curve
        static std::array<jnumcalc::GraphSample, jnumcalc::kGraphWidth> samples{};
        const std::size_t count = jnumcalc::sample_function(plot.functions[0], plot, samples.data(), samples.size());
        for (std::size_t i = 1; i < count; ++i) {
            const auto& prev = samples[i - 1];
            const auto& cur = samples[i];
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
                (cfg.method == jnumcalc::RootMethod::fixed_point) ? res.table[i].x : res.table[i].fx
            ));
            if (ix >= 2.0f && ix <= 398.0f && iy >= 24.0f && iy <= 238.0f) {
                C2D_DrawRectSolid(ix - 1.5f, iy - 1.5f, 0.4f, 3.0f, 3.0f, kFnColors[3]);
            }
        }
        if (res.iterations > 0) {
            const float rx = static_cast<float>(plot.camera.world_to_screen_x(res.root));
            const float ry = static_cast<float>(plot.camera.world_to_screen_y(
                (cfg.method == jnumcalc::RootMethod::fixed_point) ? res.root : 0.0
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
            jnumcalc::format_number(res.root, rb, sizeof(rb));
            std::snprintf(hdr, sizeof(hdr), "%s  |  root = %s (%zu iter)", jnumcalc::root_method_name(cfg.method), rb, res.iterations);
        } else {
            std::snprintf(hdr, sizeof(hdr), "%s  |  %s", jnumcalc::root_method_name(cfg.method), jnumcalc::root_status_message(res.status));
        }
        draw_text(buf, hdr, 10.0f, 4.0f, 0.42f, res.converged() ? kColorAccent : kColorError);
        return;
    }

    // Table view
    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 400.0f, 24.0f, kColorHeader);
    char hdr[64];
    std::snprintf(hdr, sizeof(hdr), "3ds-Jnumcalc  |  ROOTS - %s", jnumcalc::root_method_name(cfg.method));
    draw_text(buf, hdr, 10.0f, 5.0f, 0.46f, kColorText);

    // Summary bar
    C2D_DrawRectSolid(8.0f, 28.0f, 0.0f, 384.0f, 28.0f, kColorPanel);
    if (res.converged()) {
        char rb[24];
        jnumcalc::format_number(res.root, rb, sizeof(rb));
        char summary[96];
        std::snprintf(summary, sizeof(summary), "Root x = %s   (%zu iterations)", rb, res.iterations);
        draw_text(buf, summary, 16.0f, 34.0f, 0.46f, kColorAccent);
    } else {
        draw_text(buf, jnumcalc::root_status_message(res.status), 16.0f, 34.0f, 0.46f, kColorError);
    }

    // Table header & rows
    C2D_DrawRectSolid(8.0f, 60.0f, 0.0f, 384.0f, 172.0f, kColorEditor);
    C2D_DrawRectSolid(8.0f, 60.0f, 0.1f, 384.0f, 20.0f, kColorHeader);
    draw_text(buf, "k", 18.0f, 63.0f, 0.40f, kColorMuted);
    draw_text(buf, "x_k", 60.0f, 63.0f, 0.40f, kColorMuted);
    draw_text(buf, (cfg.method == jnumcalc::RootMethod::fixed_point) ? "g(x)-x" : "f(x_k)", 180.0f, 63.0f, 0.40f, kColorMuted);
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
            jnumcalc::format_number(row.x, xb, sizeof(xb));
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
    const jnumcalc::GraphFunction& fn,
    const jnumcalc::RootConfig& cfg,
    bool show_graph
) {
    C2D_TargetClear(target, kColorBgBottom);
    C2D_SceneBegin(target);

    // Top bar
    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 320.0f, 24.0f, kColorHeader);
    draw_button(buf, jnumcalc::kTabCalcRect, "CALC", kColorKeyToggle);
    draw_button(buf, jnumcalc::kTabGraphRect, "GRAPH", kColorKeyToggle);
    draw_button(buf, jnumcalc::kTabNumRect, "NUM", kColorKeyToggleOn);
    draw_button(buf, kNumSubModeRect, "Mod:Roots", kColorKeyFunc);
    draw_button(buf, kNumViewToggleRect, show_graph ? "Table" : "Graph", kColorKeyToggle);
    draw_button(buf, kNumHelpRect, "?", kColorKeyFunc);

    // Method selector
    constexpr std::array<const char*, 4> kMethodLabels = {{"Bisect", "FixPt", "Newton", "Secant"}};
    for (std::size_t i = 0; i < 4; ++i) {
        const bool active = (static_cast<std::size_t>(cfg.method) == i);
        draw_button(buf, num_method_rect(i), kMethodLabels[i], active ? kColorKeyToggleOn : kColorKeyFunc);
    }

    // Expression box
    C2D_DrawRectSolid(6.0f, 56.0f, 0.0f, 254.0f, 22.0f, kColorPanel);
    char fn_line[72];
    const char fn_prefix = (cfg.method == jnumcalc::RootMethod::fixed_point) ? 'g' : 'f';
    if (fn.error != jnumcalc::EvalError::none) {
        std::snprintf(fn_line, sizeof(fn_line), "%c(x): %s", fn_prefix, jnumcalc::error_message(fn.error));
    } else {
        std::snprintf(fn_line, sizeof(fn_line), "%c(x) = %.24s", fn_prefix, fn.expr.data());
    }
    draw_text(buf, fn_line, 12.0f, 60.0f, 0.42f, (fn.error != jnumcalc::EvalError::none) ? kColorError : kColorText);
    draw_button(buf, kNumEditRect, "Edit", kColorKeyFunc);

    // Parameter a / x0
    C2D_DrawRectSolid(6.0f, 86.0f, 0.0f, 176.0f, 22.0f, kColorEditor);
    char ab[24];
    jnumcalc::format_number(cfg.a, ab, sizeof(ab));
    char aline[48];
    const char* a_lbl = (cfg.method == jnumcalc::RootMethod::bisection) ? "a =" : "x0 =";
    std::snprintf(aline, sizeof(aline), "%s %s", a_lbl, ab);
    draw_text(buf, aline, 12.0f, 90.0f, 0.44f, kColorText);
    draw_button(buf, kNumAMinusRect, "-", kColorKeyOp);
    draw_button(buf, kNumAPlusRect, "+", kColorKeyOp);

    // Parameter b / x1
    const bool uses_b = (cfg.method == jnumcalc::RootMethod::bisection || cfg.method == jnumcalc::RootMethod::secant);
    C2D_DrawRectSolid(6.0f, 114.0f, 0.0f, 176.0f, 22.0f, kColorEditor);
    if (uses_b) {
        char bb[24];
        jnumcalc::format_number(cfg.b, bb, sizeof(bb));
        char bline[48];
        const char* b_lbl = (cfg.method == jnumcalc::RootMethod::bisection) ? "b =" : "x1 =";
        std::snprintf(bline, sizeof(bline), "%s %s", b_lbl, bb);
        draw_text(buf, bline, 12.0f, 118.0f, 0.44f, kColorText);
        draw_button(buf, kNumBMinusRect, "-", kColorKeyOp);
        draw_button(buf, kNumBPlusRect, "+", kColorKeyOp);
    } else {
        draw_text(buf, "(single initial guess)", 12.0f, 118.0f, 0.40f, kColorMuted);
    }

    // Tolerance & Max Iterations
    char tol_lbl[32];
    std::snprintf(tol_lbl, sizeof(tol_lbl), "tol: %.0e", cfg.tol);
    draw_button(buf, kNumTolRect, tol_lbl, kColorKeyFunc);

    char max_lbl[32];
    std::snprintf(max_lbl, sizeof(max_lbl), "max: %zu", cfg.max_iter);
    draw_button(buf, kNumMaxIterRect, max_lbl, kColorKeyFunc);

    // Action buttons
    draw_button(buf, kNumSolveRect, "Solve (A)", kColorKeyAccent);
    draw_button(buf, kNumModeViewRect, show_graph ? "View: Table (Y)" : "View: Graph (Y)", kColorKeyToggle);
}

// ---- Numerics (interpolation) screens ----

void draw_interp_top_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const jnumcalc::InterpModel& model,
    double eval_x,
    std::size_t selected_pt,
    bool show_graph
) {
    C2D_TargetClear(target, kColorBgTop);
    C2D_SceneBegin(target);

    if (show_graph && model.ok()) {
        jnumcalc::GraphCamera cam{};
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
        cam.scale_x = std::clamp(static_cast<double>(jnumcalc::kGraphWidth) / span_x, 4.0, 400.0);
        cam.scale_y = std::clamp(static_cast<double>(jnumcalc::kGraphHeight - 24) / span_y, 4.0, 400.0);

        const double step_x = jnumcalc::GraphCamera::grid_step(cam.scale_x);
        const double step_y = jnumcalc::GraphCamera::grid_step(cam.scale_y);
        const double wx_min = cam.screen_to_world_x(0.0);
        const double wx_max = cam.screen_to_world_x(400.0);
        const double wy_min = cam.screen_to_world_y(240.0);
        const double wy_max = cam.screen_to_world_y(22.0);

        for (double wx = std::floor(wx_min / step_x) * step_x; wx <= wx_max + step_x * 0.5; wx += step_x) {
            const float sx = static_cast<float>(cam.world_to_screen_x(wx));
            if (sx >= 0.0f && sx <= 400.0f) {
                C2D_DrawLine(sx, 22.0f, kColorGrid, sx, 240.0f, kColorGrid, 1.0f, 0.0f);
            }
        }
        for (double wy = std::floor(wy_min / step_y) * step_y; wy <= wy_max + step_y * 0.5; wy += step_y) {
            const float sy = static_cast<float>(cam.world_to_screen_y(wy));
            if (sy >= 22.0f && sy <= 240.0f) {
                C2D_DrawLine(0.0f, sy, kColorGrid, 400.0f, sy, kColorGrid, 1.0f, 0.0f);
            }
        }

        const float ax = static_cast<float>(cam.world_to_screen_x(0.0));
        const float ay = static_cast<float>(cam.world_to_screen_y(0.0));
        if (ax >= 0.0f && ax <= 400.0f) {
            C2D_DrawLine(ax, 22.0f, kColorAxis, ax, 240.0f, kColorAxis, 1.5f, 0.1f);
        }
        if (ay >= 22.0f && ay <= 240.0f) {
            C2D_DrawLine(0.0f, ay, kColorAxis, 400.0f, ay, kColorAxis, 1.5f, 0.1f);
        }

        // Curve
        bool prev_ok = false;
        float prev_sx = 0.0f;
        float prev_sy = 0.0f;
        for (int px = 0; px < jnumcalc::kGraphWidth; ++px) {
            const double wx = cam.screen_to_world_x(static_cast<double>(px));
            const auto ev = jnumcalc::eval_interpolation(model, wx);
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

        // Data points
        for (std::size_t i = 0; i < model.count; ++i) {
            const float px = static_cast<float>(cam.world_to_screen_x(model.pts[i].x));
            const float py = static_cast<float>(cam.world_to_screen_y(model.pts[i].y));
            if (px >= 2.0f && px <= 398.0f && py >= 24.0f && py <= 238.0f) {
                C2D_DrawRectSolid(px - 3.0f, py - 3.0f, 0.45f, 6.0f, 6.0f, kFnColors[3]);
            }
        }

        // Eval crosshair
        const auto ev = jnumcalc::eval_interpolation(model, eval_x);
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
            jnumcalc::format_number(eval_x, xb, sizeof(xb));
            jnumcalc::format_number(ev.value, yb, sizeof(yb));
            char hdr[96];
            if (model.method == jnumcalc::InterpMethod::least_squares) {
                std::snprintf(hdr, sizeof(hdr), "%s(deg%zu) | P(%s)=%s  R2=%.4f",
                              jnumcalc::interp_method_name(model.method), model.degree, xb, yb, model.r_squared);
            } else {
                std::snprintf(hdr, sizeof(hdr), "%s | P(%s) = %s",
                              jnumcalc::interp_method_name(model.method), xb, yb);
            }
            draw_text(buf, hdr, 8.0f, 4.0f, 0.40f, kColorAccent);
        }
        return;
    }

    // Data / summary view
    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 400.0f, 24.0f, kColorHeader);
    char hdr[64];
    std::snprintf(hdr, sizeof(hdr), "3ds-Jnumcalc  |  INTERP - %s", jnumcalc::interp_method_name(model.method));
    draw_text(buf, hdr, 10.0f, 5.0f, 0.46f, kColorText);

    C2D_DrawRectSolid(8.0f, 28.0f, 0.0f, 384.0f, 36.0f, kColorPanel);
    if (!model.ok()) {
        draw_text(buf, jnumcalc::interp_status_message(model.status), 16.0f, 38.0f, 0.46f, kColorError);
    } else {
        const auto ev = jnumcalc::eval_interpolation(model, eval_x);
        char xb[20];
        char yb[20];
        jnumcalc::format_number(eval_x, xb, sizeof(xb));
        jnumcalc::format_number(ev.ok() ? ev.value : 0.0, yb, sizeof(yb));
        char line1[80];
        std::snprintf(line1, sizeof(line1), "P(%s) = %s", xb, ev.ok() ? yb : "err");
        draw_text(buf, line1, 16.0f, 32.0f, 0.46f, kColorAccent);

        if (model.method == jnumcalc::InterpMethod::least_squares) {
            char line2[80];
            std::snprintf(line2, sizeof(line2), "deg=%zu   R^2=%.5f   RMSE=%.4g", model.degree, model.r_squared, model.rmse);
            draw_text(buf, line2, 16.0f, 48.0f, 0.40f, kColorMuted);
        } else {
            char line2[64];
            std::snprintf(line2, sizeof(line2), "Data points: %zu / %zu", model.count, jnumcalc::kMaxDataPoints);
            draw_text(buf, line2, 16.0f, 48.0f, 0.40f, kColorMuted);
        }
    }

    // Points table (2 columns, up to 8 rows)
    C2D_DrawRectSolid(8.0f, 68.0f, 0.0f, 384.0f, 164.0f, kColorEditor);
    const std::size_t vis = std::min(model.count, std::size_t{14});
    for (std::size_t i = 0; i < vis; ++i) {
        const float col_x = (i < 7) ? 16.0f : 208.0f;
        const float row_y = 74.0f + static_cast<float>(i % 7) * 22.0f;
        char xb[16];
        char yb[16];
        jnumcalc::format_number(model.pts[i].x, xb, sizeof(xb));
        jnumcalc::format_number(model.pts[i].y, yb, sizeof(yb));
        char row[48];
        std::snprintf(row, sizeof(row), "%2zu: (%s, %s)", i + 1, xb, yb);
        draw_text(buf, row, col_x, row_y, 0.40f, (i == selected_pt) ? kColorAccent : kColorText);
    }
}

void draw_interp_bottom_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const jnumcalc::DataPoint* pts,
    std::size_t count,
    std::size_t sel,
    jnumcalc::InterpMethod method,
    std::size_t ls_deg,
    double eval_x,
    bool show_graph
) {
    C2D_TargetClear(target, kColorBgBottom);
    C2D_SceneBegin(target);

    // Top bar
    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 320.0f, 24.0f, kColorHeader);
    draw_button(buf, jnumcalc::kTabCalcRect, "CALC", kColorKeyToggle);
    draw_button(buf, jnumcalc::kTabGraphRect, "GRAPH", kColorKeyToggle);
    draw_button(buf, jnumcalc::kTabNumRect, "NUM", kColorKeyToggleOn);
    draw_button(buf, kNumSubModeRect, "Mod:Interp", kColorKeyFunc);
    draw_button(buf, kNumViewToggleRect, show_graph ? "Data" : "Graph", kColorKeyToggle);
    draw_button(buf, kNumHelpRect, "?", kColorKeyFunc);

    // Method selector
    constexpr std::array<const char*, 4> kMethodLabels = {{"Lagrange", "Newton", "Spline", "LeastSq"}};
    for (std::size_t i = 0; i < 4; ++i) {
        const bool active = (static_cast<std::size_t>(method) == i);
        draw_button(buf, num_method_rect(i), kMethodLabels[i], active ? kColorKeyToggleOn : kColorKeyFunc);
    }

    // Point selector row
    draw_button(buf, kInterpPrevPtRect, "<", kColorKeyOp);
    C2D_DrawRectSolid(38.0f, 56.0f, 0.0f, 152.0f, 22.0f, kColorPanel);
    char pt_lbl[48];
    std::snprintf(pt_lbl, sizeof(pt_lbl), "Pt %zu / %zu", sel + 1, count);
    draw_text(buf, pt_lbl, 114.0f, 60.0f, 0.42f, kColorText, C2D_AlignCenter);
    draw_button(buf, kInterpNextPtRect, ">", kColorKeyOp);
    draw_button(buf, kInterpAddPtRect, "+Pt", kColorKeyFunc);
    draw_button(buf, kInterpDelPtRect, "-Pt", kColorKeyAction);

    // x_i and y_i editors
    const auto& pt = pts[sel];
    C2D_DrawRectSolid(6.0f, 86.0f, 0.0f, 176.0f, 22.0f, kColorEditor);
    char xb[20];
    jnumcalc::format_number(pt.x, xb, sizeof(xb));
    char xline[40];
    std::snprintf(xline, sizeof(xline), "x%zu = %s", sel + 1, xb);
    draw_text(buf, xline, 12.0f, 90.0f, 0.44f, kColorText);
    draw_button(buf, kInterpXMinusRect, "-", kColorKeyOp);
    draw_button(buf, kInterpXPlusRect, "+", kColorKeyOp);

    C2D_DrawRectSolid(6.0f, 114.0f, 0.0f, 176.0f, 22.0f, kColorEditor);
    char yb[20];
    jnumcalc::format_number(pt.y, yb, sizeof(yb));
    char yline[40];
    std::snprintf(yline, sizeof(yline), "y%zu = %s", sel + 1, yb);
    draw_text(buf, yline, 12.0f, 118.0f, 0.44f, kColorText);
    draw_button(buf, kInterpYMinusRect, "-", kColorKeyOp);
    draw_button(buf, kInterpYPlusRect, "+", kColorKeyOp);

    // eval_x & degree
    C2D_DrawRectSolid(6.0f, 144.0f, 0.0f, 114.0f, 24.0f, kColorEditor);
    char exb[16];
    jnumcalc::format_number(eval_x, exb, sizeof(exb));
    char exline[32];
    std::snprintf(exline, sizeof(exline), "x = %s", exb);
    draw_text(buf, exline, 12.0f, 149.0f, 0.42f, kColorAccent);
    draw_button(buf, kInterpEvalMinusRect, "-", kColorKeyOp);
    draw_button(buf, kInterpEvalPlusRect, "+", kColorKeyOp);

    if (method == jnumcalc::InterpMethod::least_squares) {
        char deg_lbl[24];
        std::snprintf(deg_lbl, sizeof(deg_lbl), "Deg: %zu", ls_deg);
        draw_button(buf, kInterpDegRect, deg_lbl, kColorKeyFunc);
    } else {
        C2D_DrawRectSolid(202.0f, 144.0f, 0.0f, 112.0f, 24.0f, kColorPanel);
        draw_text(buf, "L: 0.1 step", 258.0f, 150.0f, 0.38f, kColorMuted, C2D_AlignCenter);
    }

    // Bottom action buttons
    draw_button(buf, kNumSolveRect, "Reset Pts (X)", kColorKeyAction);
    draw_button(buf, kNumModeViewRect, show_graph ? "View: Data (Y)" : "View: Graph (Y)", kColorKeyToggle);
}

// ---- Numerics (calculus) screens ----

void draw_calculus_top_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const jnumcalc::GraphFunction& fn,
    const jnumcalc::IntConfig& cfg,
    const jnumcalc::IntResult& int_res,
    const jnumcalc::DiffResult& diff_res,
    double x0,
    bool show_graph
) {
    C2D_TargetClear(target, kColorBgTop);
    C2D_SceneBegin(target);

    if (show_graph && fn.visible && fn.error == jnumcalc::EvalError::none) {
        static jnumcalc::GraphState plot{};
        plot.camera.reset();
        plot.degrees = false;
        plot.functions[0] = fn;
        plot.functions[0].visible = true;

        const double lo_x = std::min(std::min(cfg.a, cfg.b), x0);
        const double hi_x = std::max(std::max(cfg.a, cfg.b), x0);
        const double span = std::max(4.0, (hi_x - lo_x) * 1.6);
        plot.camera.center_x = 0.5 * (lo_x + hi_x);
        plot.camera.center_y = 0.0;
        plot.camera.scale_x = std::clamp(static_cast<double>(jnumcalc::kGraphWidth) / span, 4.0, 400.0);
        plot.camera.scale_y = plot.camera.scale_x;

        const double step_x = jnumcalc::GraphCamera::grid_step(plot.camera.scale_x);
        const double step_y = jnumcalc::GraphCamera::grid_step(plot.camera.scale_y);
        const double wx_min = plot.camera.screen_to_world_x(0.0);
        const double wx_max = plot.camera.screen_to_world_x(400.0);
        const double wy_min = plot.camera.screen_to_world_y(240.0);
        const double wy_max = plot.camera.screen_to_world_y(22.0);

        for (double wx = std::floor(wx_min / step_x) * step_x; wx <= wx_max + step_x * 0.5; wx += step_x) {
            const float sx = static_cast<float>(plot.camera.world_to_screen_x(wx));
            if (sx >= 0.0f && sx <= 400.0f) {
                C2D_DrawLine(sx, 22.0f, kColorGrid, sx, 240.0f, kColorGrid, 1.0f, 0.0f);
            }
        }
        for (double wy = std::floor(wy_min / step_y) * step_y; wy <= wy_max + step_y * 0.5; wy += step_y) {
            const float sy = static_cast<float>(plot.camera.world_to_screen_y(wy));
            if (sy >= 22.0f && sy <= 240.0f) {
                C2D_DrawLine(0.0f, sy, kColorGrid, 400.0f, sy, kColorGrid, 1.0f, 0.0f);
            }
        }

        const float ax = static_cast<float>(plot.camera.world_to_screen_x(0.0));
        const float ay = static_cast<float>(plot.camera.world_to_screen_y(0.0));
        if (ax >= 0.0f && ax <= 400.0f) {
            C2D_DrawLine(ax, 22.0f, kColorAxis, ax, 240.0f, kColorAxis, 1.5f, 0.1f);
        }
        if (ay >= 22.0f && ay <= 240.0f) {
            C2D_DrawLine(0.0f, ay, kColorAxis, 400.0f, ay, kColorAxis, 1.5f, 0.1f);
        }

        static std::array<jnumcalc::GraphSample, jnumcalc::kGraphWidth> samples{};
        const std::size_t count = jnumcalc::sample_function(plot.functions[0], plot, samples.data(), samples.size());
        const double int_lo = std::min(cfg.a, cfg.b);
        const double int_hi = std::max(cfg.a, cfg.b);
        const u32 shade = C2D_Color32(72, 169, 248, 70);

        for (std::size_t i = 0; i < count; ++i) {
            const auto& cur = samples[i];
            if (cur.valid && cur.wx >= int_lo && cur.wx <= int_hi) {
                const float y_top = std::clamp(std::min(cur.sy, ay), 22.0f, 240.0f);
                const float y_bot = std::clamp(std::max(cur.sy, ay), 22.0f, 240.0f);
                if (y_bot > y_top) {
                    C2D_DrawRectSolid(cur.sx, y_top, 0.2f, 1.0f, y_bot - y_top, shade);
                }
            }
            if (i > 0 && cur.valid && cur.connect_prev) {
                const auto& prev = samples[i - 1];
                if (!((prev.sy < 0.0f && cur.sy < 0.0f) || (prev.sy > 260.0f && cur.sy > 260.0f))) {
                    C2D_DrawLine(prev.sx, prev.sy, kFnColors[0], cur.sx, cur.sy, kFnColors[0], 2.0f, 0.3f);
                }
            }
        }

        // Tangent line at x0
        if (diff_res.ok()) {
            const auto f0 = jnumcalc::evaluate(fn.compiled, jnumcalc::EvalContext{x0, 0.0, false});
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
            jnumcalc::format_number(int_res.value, vb, sizeof(vb));
            std::snprintf(hdr, sizeof(hdr), "%s  |  Integral = %s", jnumcalc::int_method_name(cfg.method), vb);
        } else {
            std::snprintf(hdr, sizeof(hdr), "%s  |  %s", jnumcalc::int_method_name(cfg.method), jnumcalc::calc_status_message(int_res.status));
        }
        draw_text(buf, hdr, 10.0f, 4.0f, 0.42f, int_res.ok() ? kColorAccent : kColorError);
        return;
    }

    // Info view
    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 400.0f, 24.0f, kColorHeader);
    char hdr[64];
    std::snprintf(hdr, sizeof(hdr), "3ds-Jnumcalc  |  CALCULUS - %s", jnumcalc::int_method_name(cfg.method));
    draw_text(buf, hdr, 10.0f, 5.0f, 0.46f, kColorText);

    // Integral card
    C2D_DrawRectSolid(8.0f, 30.0f, 0.0f, 384.0f, 84.0f, kColorPanel);
    char ab[16];
    char bb[16];
    jnumcalc::format_number(cfg.a, ab, sizeof(ab));
    jnumcalc::format_number(cfg.b, bb, sizeof(bb));
    char iline1[80];
    std::snprintf(iline1, sizeof(iline1), "Definite Integral on [%s, %s]  (evals: %zu)", ab, bb, int_res.evals);
    draw_text(buf, iline1, 16.0f, 38.0f, 0.42f, kColorMuted);

    if (int_res.ok()) {
        char vb[28];
        jnumcalc::format_number(int_res.value, vb, sizeof(vb));
        char iline2[64];
        std::snprintf(iline2, sizeof(iline2), "I = %s", vb);
        draw_text(buf, iline2, 16.0f, 62.0f, 0.56f, kColorAccent);
        if (cfg.method == jnumcalc::IntMethod::romberg) {
            char eb[32];
            std::snprintf(eb, sizeof(eb), "err est: %.2e", int_res.error_est);
            draw_text(buf, eb, 380.0f, 68.0f, 0.40f, kColorMuted, C2D_AlignRight);
        }
    } else {
        draw_text(buf, jnumcalc::calc_status_message(int_res.status), 16.0f, 64.0f, 0.46f, kColorError);
    }

    // Differentiation card
    C2D_DrawRectSolid(8.0f, 122.0f, 0.0f, 384.0f, 110.0f, kColorEditor);
    char xb[16];
    jnumcalc::format_number(x0, xb, sizeof(xb));
    char dline1[64];
    std::snprintf(dline1, sizeof(dline1), "Numerical Derivatives at x0 = %s (h = 1e-4)", xb);
    draw_text(buf, dline1, 16.0f, 130.0f, 0.42f, kColorMuted);

    if (diff_res.ok()) {
        char cb[24];
        char fb[24];
        char bkb[24];
        char s2b[24];
        jnumcalc::format_number(diff_res.central, cb, sizeof(cb));
        jnumcalc::format_number(diff_res.forward, fb, sizeof(fb));
        jnumcalc::format_number(diff_res.backward, bkb, sizeof(bkb));
        jnumcalc::format_number(diff_res.second, s2b, sizeof(s2b));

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
        draw_text(buf, jnumcalc::calc_status_message(diff_res.status), 16.0f, 164.0f, 0.46f, kColorError);
    }
}

void draw_calculus_bottom_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const jnumcalc::GraphFunction& fn,
    const jnumcalc::IntConfig& cfg,
    double x0,
    bool show_graph
) {
    C2D_TargetClear(target, kColorBgBottom);
    C2D_SceneBegin(target);

    // Top bar
    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 320.0f, 24.0f, kColorHeader);
    draw_button(buf, jnumcalc::kTabCalcRect, "CALC", kColorKeyToggle);
    draw_button(buf, jnumcalc::kTabGraphRect, "GRAPH", kColorKeyToggle);
    draw_button(buf, jnumcalc::kTabNumRect, "NUM", kColorKeyToggleOn);
    draw_button(buf, kNumSubModeRect, "Mod:Calc", kColorKeyFunc);
    draw_button(buf, kNumViewToggleRect, show_graph ? "Info" : "Graph", kColorKeyToggle);
    draw_button(buf, kNumHelpRect, "?", kColorKeyFunc);

    // 5 method buttons
    constexpr std::array<const char*, 5> kMethodLabels = {{"Trap", "S1/3", "S3/8", "Romb", "Gauss"}};
    for (std::size_t i = 0; i < 5; ++i) {
        const bool active = (static_cast<std::size_t>(cfg.method) == i);
        draw_button(buf, calc_method_rect(i), kMethodLabels[i], active ? kColorKeyToggleOn : kColorKeyFunc);
    }

    // Expression box
    C2D_DrawRectSolid(6.0f, 56.0f, 0.0f, 254.0f, 22.0f, kColorPanel);
    char fn_line[72];
    if (fn.error != jnumcalc::EvalError::none) {
        std::snprintf(fn_line, sizeof(fn_line), "f(x): %s", jnumcalc::error_message(fn.error));
    } else {
        std::snprintf(fn_line, sizeof(fn_line), "f(x) = %.24s", fn.expr.data());
    }
    draw_text(buf, fn_line, 12.0f, 60.0f, 0.42f, (fn.error != jnumcalc::EvalError::none) ? kColorError : kColorText);
    draw_button(buf, kNumEditRect, "Edit", kColorKeyFunc);

    // Limits a, b and parameter n
    char ab[16];
    char bb[16];
    char xb[16];
    jnumcalc::format_number(cfg.a, ab, sizeof(ab));
    jnumcalc::format_number(cfg.b, bb, sizeof(bb));
    jnumcalc::format_number(x0, xb, sizeof(xb));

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

    // x0 for differentiation
    C2D_DrawRectSolid(6.0f, 142.0f, 0.0f, 176.0f, 22.0f, kColorEditor);
    char xline[32];
    std::snprintf(xline, sizeof(xline), "x0 = %s", xb);
    draw_text(buf, xline, 12.0f, 146.0f, 0.44f, kColorAccent);
    draw_button(buf, kCalcX0MinusRect, "-", kColorKeyOp);
    draw_button(buf, kCalcX0PlusRect, "+", kColorKeyOp);

    // Bottom action buttons
    draw_button(buf, kNumSolveRect, "Compute (A)", kColorKeyAccent);
    draw_button(buf, kNumModeViewRect, show_graph ? "View: Info (Y)" : "View: Graph (Y)", kColorKeyToggle);
}

// ---- Numerics (linear systems) screens ----

void draw_linalg_top_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const jnumcalc::LinearSystem& sys,
    const jnumcalc::LinearConfig& cfg,
    const jnumcalc::LinearResult& res,
    std::size_t sel_r,
    std::size_t sel_c
) {
    C2D_TargetClear(target, kColorBgTop);
    C2D_SceneBegin(target);

    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 400.0f, 24.0f, kColorHeader);
    char hdr[64];
    std::snprintf(hdr, sizeof(hdr), "3ds-Jnumcalc  |  LINALG - %s", jnumcalc::linear_method_name(cfg.method));
    draw_text(buf, hdr, 10.0f, 5.0f, 0.46f, kColorText);

    // Augmented matrix [A | b]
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
            jnumcalc::format_number(val, vb, sizeof(vb));
            draw_text(buf, vb, x, y, 0.42f, selected ? kColorText : ((c == n) ? kColorAccent : kColorMuted));
        }
    }

    // Solution panel
    C2D_DrawRectSolid(8.0f, 160.0f, 0.0f, 384.0f, 74.0f, kColorPanel);
    if (!res.ok()) {
        draw_text(buf, jnumcalc::linear_status_message(res.status), 16.0f, 174.0f, 0.48f, kColorError);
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
    if (cfg.method == jnumcalc::LinearMethod::jacobi || cfg.method == jnumcalc::LinearMethod::gauss_seidel) {
        std::snprintf(sline2, sizeof(sline2), "||Ax - b|| = %.2e   |   iterations = %zu", res.residual_norm, res.iterations);
    } else {
        std::snprintf(sline2, sizeof(sline2), "||Ax - b|| = %.2e", res.residual_norm);
    }
    draw_text(buf, sline2, 16.0f, 210.0f, 0.38f, kColorMuted);
}

void draw_linalg_bottom_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const jnumcalc::LinearSystem& sys,
    const jnumcalc::LinearConfig& cfg,
    std::size_t sel_r,
    std::size_t sel_c
) {
    C2D_TargetClear(target, kColorBgBottom);
    C2D_SceneBegin(target);

    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 320.0f, 24.0f, kColorHeader);
    draw_button(buf, jnumcalc::kTabCalcRect, "CALC", kColorKeyToggle);
    draw_button(buf, jnumcalc::kTabGraphRect, "GRAPH", kColorKeyToggle);
    draw_button(buf, jnumcalc::kTabNumRect, "NUM", kColorKeyToggleOn);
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
    jnumcalc::format_number(val, vb, sizeof(vb));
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

// ---- Numerics (ODEs) screens ----

void draw_ode_top_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const jnumcalc::OdeConfig& cfg,
    const jnumcalc::OdeResult& res,
    bool show_graph,
    std::size_t scroll
) {
    C2D_TargetClear(target, kColorBgTop);
    C2D_SceneBegin(target);

    if (show_graph && res.ok() && res.count >= 2) {
        jnumcalc::GraphCamera cam{};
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
        cam.scale_x = std::clamp(static_cast<double>(jnumcalc::kGraphWidth) / span_x, 2.0, 400.0);
        cam.scale_y = std::clamp(static_cast<double>(jnumcalc::kGraphHeight - 24) / span_y, 2.0, 400.0);

        const float ax = static_cast<float>(cam.world_to_screen_x(0.0));
        const float ay = static_cast<float>(cam.world_to_screen_y(0.0));
        if (ax >= 0.0f && ax <= 400.0f) {
            C2D_DrawLine(ax, 22.0f, kColorAxis, ax, 240.0f, kColorAxis, 1.5f, 0.1f);
        }
        if (ay >= 22.0f && ay <= 240.0f) {
            C2D_DrawLine(0.0f, ay, kColorAxis, 400.0f, ay, kColorAxis, 1.5f, 0.1f);
        }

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
        jnumcalc::format_number(last.x, xb, sizeof(xb));
        jnumcalc::format_number(last.y, yb, sizeof(yb));
        char hdr[80];
        std::snprintf(hdr, sizeof(hdr), "%s  |  y(%s) = %s", jnumcalc::ode_method_name(cfg.method), xb, yb);
        draw_text(buf, hdr, 10.0f, 4.0f, 0.42f, kColorAccent);
        return;
    }

    // Table view
    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 400.0f, 24.0f, kColorHeader);
    char hdr[64];
    std::snprintf(hdr, sizeof(hdr), "3ds-Jnumcalc  |  ODE - %s", jnumcalc::ode_method_name(cfg.method));
    draw_text(buf, hdr, 10.0f, 5.0f, 0.46f, kColorText);

    C2D_DrawRectSolid(8.0f, 28.0f, 0.0f, 384.0f, 28.0f, kColorPanel);
    if (res.ok() && res.count > 0) {
        char xb[16];
        char yb[20];
        const auto& last = res.points[res.count - 1];
        jnumcalc::format_number(last.x, xb, sizeof(xb));
        jnumcalc::format_number(last.y, yb, sizeof(yb));
        char sum[72];
        std::snprintf(sum, sizeof(sum), "y(%s) = %s   (%zu steps)", xb, yb, res.count - 1);
        draw_text(buf, sum, 16.0f, 34.0f, 0.46f, kColorAccent);
    } else {
        draw_text(buf, jnumcalc::ode_status_message(res.status), 16.0f, 34.0f, 0.46f, kColorError);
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
            jnumcalc::format_number(res.points[i].x, xb, sizeof(xb));
            jnumcalc::format_number(res.points[i].y, yb, sizeof(yb));
            draw_text(buf, ib, 18.0f, y, 0.40f, kColorMuted);
            draw_text(buf, xb, 100.0f, y, 0.40f, kColorText);
            draw_text(buf, yb, 240.0f, y, 0.40f, kColorAccent);
        }
    }
}

void draw_ode_bottom_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const jnumcalc::GraphFunction& fn,
    const jnumcalc::OdeConfig& cfg,
    bool show_graph
) {
    C2D_TargetClear(target, kColorBgBottom);
    C2D_SceneBegin(target);

    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 320.0f, 24.0f, kColorHeader);
    draw_button(buf, jnumcalc::kTabCalcRect, "CALC", kColorKeyToggle);
    draw_button(buf, jnumcalc::kTabGraphRect, "GRAPH", kColorKeyToggle);
    draw_button(buf, jnumcalc::kTabNumRect, "NUM", kColorKeyToggleOn);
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
    if (fn.error != jnumcalc::EvalError::none) {
        std::snprintf(fn_line, sizeof(fn_line), "y': %s", jnumcalc::error_message(fn.error));
    } else {
        std::snprintf(fn_line, sizeof(fn_line), "y' = %.24s", fn.expr.data());
    }
    draw_text(buf, fn_line, 12.0f, 60.0f, 0.42f, (fn.error != jnumcalc::EvalError::none) ? kColorError : kColorText);
    draw_button(buf, kNumEditRect, "Edit", kColorKeyFunc);

    char xb[16];
    char yb[16];
    char eb[16];
    jnumcalc::format_number(cfg.x0, xb, sizeof(xb));
    jnumcalc::format_number(cfg.y0, yb, sizeof(yb));
    jnumcalc::format_number(cfg.x_end, eb, sizeof(eb));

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

    static jnumcalc::RootConfig root_cfg{};
    static jnumcalc::GraphFunction root_fn{};
    static jnumcalc::RootResult root_res{};
    NumSubMode num_sub = NumSubMode::roots;
    bool root_show_graph = false;
    std::size_t root_scroll = 0;

    static std::array<jnumcalc::DataPoint, jnumcalc::kMaxDataPoints> interp_pts{};
    std::size_t interp_count = 5;
    std::size_t interp_sel = 0;
    jnumcalc::InterpMethod interp_method = jnumcalc::InterpMethod::lagrange;
    std::size_t interp_ls_deg = 1;
    double interp_eval_x = 0.5;
    bool interp_show_graph = true;
    static jnumcalc::InterpModel interp_model{};

    auto reset_interp_pts = [&]() {
        interp_pts[0] = {-2.0, 1.0};
        interp_pts[1] = {-1.0, 0.0};
        interp_pts[2] = {0.0, 1.0};
        interp_pts[3] = {1.0, 2.0};
        interp_pts[4] = {2.0, 0.0};
        interp_count = 5;
        interp_sel = 0;
        interp_eval_x = 0.5;
    };

    auto refit_interp = [&]() {
        interp_model = jnumcalc::fit_interpolation(interp_pts.data(), interp_count, interp_method, interp_ls_deg);
    };

    reset_interp_pts();
    refit_interp();

    static jnumcalc::GraphFunction calc_fn{};
    static jnumcalc::IntConfig int_cfg{};
    static jnumcalc::IntResult int_res{};
    static jnumcalc::DiffResult diff_res{};
    double calc_x0 = 1.0;
    bool calc_show_graph = false;

    auto compile_fn_into = [](jnumcalc::GraphFunction& fn, std::string_view expr) {
        const std::size_t len = std::min(expr.size(), jnumcalc::kMaxInputLen);
        for (std::size_t i = 0; i < len; ++i) {
            fn.expr[i] = expr[i];
        }
        fn.expr[len] = '\0';
        const auto compiled = jnumcalc::compile_expr(std::string_view{fn.expr.data(), len});
        fn.compiled = compiled.expr;
        fn.error = compiled.error;
        fn.visible = compiled.ok();
    };

    auto run_calculus = [&]() {
        if (calc_fn.error != jnumcalc::EvalError::none || calc_fn.compiled.empty()) {
            int_res = jnumcalc::IntResult{};
            diff_res = jnumcalc::DiffResult{};
            return;
        }
        const jnumcalc::EvalContext ctx{};
        int_res = jnumcalc::integrate(calc_fn.compiled, ctx, int_cfg);
        diff_res = jnumcalc::differentiate(calc_fn.compiled, ctx, calc_x0);
    };

    compile_fn_into(calc_fn, "x^2");
    run_calculus();

    static jnumcalc::LinearSystem lin_sys{};
    static jnumcalc::LinearConfig lin_cfg{};
    static jnumcalc::LinearResult lin_res{};
    std::size_t lin_row = 0;
    std::size_t lin_col = 0;

    auto reset_linalg = [&]() {
        lin_sys = jnumcalc::LinearSystem{};
        lin_sys.n = 3;
        lin_sys.a[0][0] = 4.0;  lin_sys.a[0][1] = -1.0; lin_sys.a[0][2] = 0.0;  lin_sys.b[0] = 3.0;
        lin_sys.a[1][0] = -1.0; lin_sys.a[1][1] = 4.0;  lin_sys.a[1][2] = -1.0; lin_sys.b[1] = 2.0;
        lin_sys.a[2][0] = 0.0;  lin_sys.a[2][1] = -1.0; lin_sys.a[2][2] = 4.0;  lin_sys.b[2] = 3.0;
        lin_row = 0;
        lin_col = 0;
    };

    auto run_linalg = [&]() {
        lin_res = jnumcalc::solve_linear(lin_sys, lin_cfg);
    };

    reset_linalg();
    run_linalg();

    static jnumcalc::GraphFunction ode_fn{};
    static jnumcalc::OdeConfig ode_cfg{};
    static jnumcalc::OdeResult ode_res{};
    bool ode_show_graph = true;
    std::size_t ode_scroll = 0;

    auto run_ode = [&]() {
        ode_scroll = 0;
        if (ode_fn.error != jnumcalc::EvalError::none || ode_fn.compiled.empty()) {
            ode_res = jnumcalc::OdeResult{};
            ode_res.status = jnumcalc::OdeStatus::eval_error;
            return;
        }
        ode_res = jnumcalc::solve_ode(ode_fn.compiled, jnumcalc::EvalContext{}, ode_cfg);
    };

    compile_fn_into(ode_fn, "y");
    run_ode();

    auto set_root_expr = [&](std::string_view expr) {
        const std::size_t len = std::min(expr.size(), jnumcalc::kMaxInputLen);
        for (std::size_t i = 0; i < len; ++i) {
            root_fn.expr[i] = expr[i];
        }
        root_fn.expr[len] = '\0';
        const auto compiled = jnumcalc::compile_expr(std::string_view{root_fn.expr.data(), len});
        root_fn.compiled = compiled.expr;
        root_fn.error = compiled.error;
        root_fn.visible = compiled.ok();
    };

    auto run_root_solve = [&]() {
        root_scroll = 0;
        if (root_fn.error != jnumcalc::EvalError::none || root_fn.compiled.empty()) {
            root_res = jnumcalc::RootResult{};
            root_res.status = jnumcalc::RootStatus::eval_error;
            return;
        }
        jnumcalc::EvalContext ctx{};
        root_res = jnumcalc::solve_root(root_fn.compiled, ctx, root_cfg);
    };

    set_root_expr("x^3 - x - 2");
    run_root_solve();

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

    auto commit_root_edit = [&]() {
        set_root_expr(std::string_view{edit_calc.input.data(), edit_calc.input_len});
        run_root_solve();
        mode = AppMode::numerics;
    };

    auto commit_calc_edit = [&]() {
        compile_fn_into(calc_fn, std::string_view{edit_calc.input.data(), edit_calc.input_len});
        run_calculus();
        mode = AppMode::numerics;
    };

    auto commit_ode_edit = [&]() {
        compile_fn_into(ode_fn, std::string_view{edit_calc.input.data(), edit_calc.input_len});
        run_ode();
        mode = AppMode::numerics;
    };

    while (aptMainLoop()) {
        hidScanInput();
        const u32 k_down = hidKeysDown();
        const u32 k_held = hidKeysHeld();

        if (k_down & KEY_START) {
            break;
        }

        if (mode == AppMode::calculator || mode == AppMode::graph_edit ||
            mode == AppMode::root_edit || mode == AppMode::calc_edit || mode == AppMode::ode_edit) {
            jnumcalc::CalculatorState& st = (mode == AppMode::calculator) ? calc : edit_calc;

            if (k_down & KEY_TOUCH) {
                touchPosition touch{};
                hidTouchRead(&touch);
                if (mode == AppMode::calculator) {
                    if (jnumcalc::kTabGraphRect.contains(touch.px, touch.py)) {
                        graph.degrees = calc.degrees;
                        mode = AppMode::grapher;
                        active_key = -1;
                    } else if (jnumcalc::kTabNumRect.contains(touch.px, touch.py)) {
                        mode = AppMode::numerics;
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
                    } else if (mode == AppMode::graph_edit && kEditVarARect.contains(touch.px, touch.py)) {
                        jnumcalc::insert_text(edit_calc, "a");
                    } else if (mode == AppMode::graph_edit && kEditVarBRect.contains(touch.px, touch.py)) {
                        jnumcalc::insert_text(edit_calc, "b");
                    } else if (mode == AppMode::graph_edit && kEditVarCRect.contains(touch.px, touch.py)) {
                        jnumcalc::insert_text(edit_calc, "c");
                    } else if (mode == AppMode::ode_edit && kEditVarARect.contains(touch.px, touch.py)) {
                        jnumcalc::insert_text(edit_calc, "y");
                    } else if (kEditCancelRect.contains(touch.px, touch.py)) {
                        mode = (mode == AppMode::graph_edit) ? AppMode::grapher : AppMode::numerics;
                    } else if (kEditOkRect.contains(touch.px, touch.py)) {
                        if (mode == AppMode::graph_edit) {
                            commit_graph_edit();
                        } else if (mode == AppMode::root_edit) {
                            commit_root_edit();
                        } else if (mode == AppMode::calc_edit) {
                            commit_calc_edit();
                        } else {
                            commit_ode_edit();
                        }
                    } else {
                        active_key = jnumcalc::hit_test_key(touch.px, touch.py);
                        if (active_key >= 0) {
                            const auto& spec = jnumcalc::key_spec(
                                static_cast<std::size_t>(active_key),
                                edit_calc.shift,
                                edit_calc.degrees
                            );
                            if (spec.action == jnumcalc::KeyAction::evaluate) {
                                if (mode == AppMode::graph_edit) {
                                    commit_graph_edit();
                                } else if (mode == AppMode::root_edit) {
                                    commit_root_edit();
                                } else if (mode == AppMode::calc_edit) {
                                    commit_calc_edit();
                                } else {
                                    commit_ode_edit();
                                }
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
                    if (mode == AppMode::graph_edit) {
                        commit_graph_edit();
                    } else if (mode == AppMode::root_edit) {
                        commit_root_edit();
                    } else if (mode == AppMode::calc_edit) {
                        commit_calc_edit();
                    } else {
                        commit_ode_edit();
                    }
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
                } else if (jnumcalc::kTabNumRect.contains(touch.px, touch.py)) {
                    mode = AppMode::numerics;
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
        } else if (mode == AppMode::numerics) {
            const double step_delta = (k_held & KEY_L) ? 0.1 : 0.5;
            if (num_sub == NumSubMode::roots) {
                if (k_down & KEY_TOUCH) {
                    touchPosition touch{};
                    hidTouchRead(&touch);
                    if (jnumcalc::kTabCalcRect.contains(touch.px, touch.py)) {
                        mode = AppMode::calculator;
                    } else if (jnumcalc::kTabGraphRect.contains(touch.px, touch.py)) {
                        mode = AppMode::grapher;
                    } else if (kNumSubModeRect.contains(touch.px, touch.py)) {
                        num_sub = NumSubMode::interp;
                    } else if (kNumViewToggleRect.contains(touch.px, touch.py) ||
                               kNumModeViewRect.contains(touch.px, touch.py)) {
                        root_show_graph = !root_show_graph;
                    } else if (kNumHelpRect.contains(touch.px, touch.py)) {
                        return_mode = AppMode::numerics;
                        help_page = 3;
                        mode = AppMode::help;
                    } else if (kNumEditRect.contains(touch.px, touch.py)) {
                        jnumcalc::clear_input(edit_calc);
                        edit_calc.degrees = false;
                        jnumcalc::insert_text(edit_calc, root_fn.expr.data());
                        mode = AppMode::root_edit;
                    } else if (kNumAMinusRect.contains(touch.px, touch.py)) {
                        root_cfg.a -= step_delta;
                        run_root_solve();
                    } else if (kNumAPlusRect.contains(touch.px, touch.py)) {
                        root_cfg.a += step_delta;
                        run_root_solve();
                    } else if (kNumBMinusRect.contains(touch.px, touch.py)) {
                        root_cfg.b -= step_delta;
                        run_root_solve();
                    } else if (kNumBPlusRect.contains(touch.px, touch.py)) {
                        root_cfg.b += step_delta;
                        run_root_solve();
                    } else if (kNumTolRect.contains(touch.px, touch.py)) {
                        if (root_cfg.tol > 1e-4) {
                            root_cfg.tol = 1e-6;
                        } else if (root_cfg.tol > 1e-7) {
                            root_cfg.tol = 1e-9;
                        } else {
                            root_cfg.tol = 1e-3;
                        }
                        run_root_solve();
                    } else if (kNumMaxIterRect.contains(touch.px, touch.py)) {
                        if (root_cfg.max_iter < 24) {
                            root_cfg.max_iter = 32;
                        } else if (root_cfg.max_iter < 48) {
                            root_cfg.max_iter = 64;
                        } else {
                            root_cfg.max_iter = 16;
                        }
                        run_root_solve();
                    } else if (kNumSolveRect.contains(touch.px, touch.py)) {
                        run_root_solve();
                    } else {
                        for (std::size_t i = 0; i < 4; ++i) {
                            if (num_method_rect(i).contains(touch.px, touch.py)) {
                                root_cfg.method = static_cast<jnumcalc::RootMethod>(i);
                                run_root_solve();
                                break;
                            }
                        }
                    }
                }
                if (k_down & KEY_DUP) {
                    if (root_scroll > 0) {
                        --root_scroll;
                    }
                }
                if (k_down & KEY_DDOWN) {
                    if (root_res.iterations > 7 && root_scroll + 7 < root_res.iterations) {
                        ++root_scroll;
                    }
                }
                if (k_down & KEY_A) {
                    run_root_solve();
                }
                if (k_down & KEY_Y) {
                    root_show_graph = !root_show_graph;
                }
            } else if (num_sub == NumSubMode::interp) {
                // NumSubMode::interp
                if (k_down & KEY_TOUCH) {
                    touchPosition touch{};
                    hidTouchRead(&touch);
                    if (jnumcalc::kTabCalcRect.contains(touch.px, touch.py)) {
                        mode = AppMode::calculator;
                    } else if (jnumcalc::kTabGraphRect.contains(touch.px, touch.py)) {
                        mode = AppMode::grapher;
                    } else if (kNumSubModeRect.contains(touch.px, touch.py)) {
                        num_sub = NumSubMode::calculus;
                    } else if (kNumViewToggleRect.contains(touch.px, touch.py) ||
                               kNumModeViewRect.contains(touch.px, touch.py)) {
                        interp_show_graph = !interp_show_graph;
                    } else if (kNumHelpRect.contains(touch.px, touch.py)) {
                        return_mode = AppMode::numerics;
                        help_page = 3;
                        mode = AppMode::help;
                    } else if (kInterpPrevPtRect.contains(touch.px, touch.py)) {
                        interp_sel = (interp_sel + interp_count - 1) % interp_count;
                    } else if (kInterpNextPtRect.contains(touch.px, touch.py)) {
                        interp_sel = (interp_sel + 1) % interp_count;
                    } else if (kInterpAddPtRect.contains(touch.px, touch.py)) {
                        if (interp_count < jnumcalc::kMaxDataPoints) {
                            const double new_x = interp_pts[interp_count - 1].x + 1.0;
                            interp_pts[interp_count] = {new_x, 0.0};
                            interp_sel = interp_count;
                            ++interp_count;
                            refit_interp();
                        }
                    } else if (kInterpDelPtRect.contains(touch.px, touch.py)) {
                        if (interp_count > 2) {
                            for (std::size_t i = interp_sel + 1; i < interp_count; ++i) {
                                interp_pts[i - 1] = interp_pts[i];
                            }
                            --interp_count;
                            if (interp_sel >= interp_count) {
                                interp_sel = interp_count - 1;
                            }
                            refit_interp();
                        }
                    } else if (kInterpXMinusRect.contains(touch.px, touch.py)) {
                        interp_pts[interp_sel].x -= step_delta;
                        refit_interp();
                    } else if (kInterpXPlusRect.contains(touch.px, touch.py)) {
                        interp_pts[interp_sel].x += step_delta;
                        refit_interp();
                    } else if (kInterpYMinusRect.contains(touch.px, touch.py)) {
                        interp_pts[interp_sel].y -= step_delta;
                        refit_interp();
                    } else if (kInterpYPlusRect.contains(touch.px, touch.py)) {
                        interp_pts[interp_sel].y += step_delta;
                        refit_interp();
                    } else if (kInterpEvalMinusRect.contains(touch.px, touch.py)) {
                        interp_eval_x -= step_delta;
                    } else if (kInterpEvalPlusRect.contains(touch.px, touch.py)) {
                        interp_eval_x += step_delta;
                    } else if (interp_method == jnumcalc::InterpMethod::least_squares &&
                               kInterpDegRect.contains(touch.px, touch.py)) {
                        interp_ls_deg = (interp_ls_deg % jnumcalc::kMaxPolyDegree) + 1;
                        refit_interp();
                    } else if (kNumSolveRect.contains(touch.px, touch.py)) {
                        reset_interp_pts();
                        refit_interp();
                    } else {
                        for (std::size_t i = 0; i < 4; ++i) {
                            if (num_method_rect(i).contains(touch.px, touch.py)) {
                                interp_method = static_cast<jnumcalc::InterpMethod>(i);
                                refit_interp();
                                break;
                            }
                        }
                    }
                }
                if (k_down & KEY_DLEFT) {
                    interp_eval_x -= step_delta;
                }
                if (k_down & KEY_DRIGHT) {
                    interp_eval_x += step_delta;
                }
                if (k_down & KEY_X) {
                    reset_interp_pts();
                    refit_interp();
                }
                if (k_down & KEY_Y) {
                    interp_show_graph = !interp_show_graph;
                }
            } else if (num_sub == NumSubMode::calculus) {
                // NumSubMode::calculus
                if (k_down & KEY_TOUCH) {
                    touchPosition touch{};
                    hidTouchRead(&touch);
                    if (jnumcalc::kTabCalcRect.contains(touch.px, touch.py)) {
                        mode = AppMode::calculator;
                    } else if (jnumcalc::kTabGraphRect.contains(touch.px, touch.py)) {
                        mode = AppMode::grapher;
                    } else if (kNumSubModeRect.contains(touch.px, touch.py)) {
                        num_sub = NumSubMode::linalg;
                    } else if (kNumViewToggleRect.contains(touch.px, touch.py) ||
                               kNumModeViewRect.contains(touch.px, touch.py)) {
                        calc_show_graph = !calc_show_graph;
                    } else if (kNumHelpRect.contains(touch.px, touch.py)) {
                        return_mode = AppMode::numerics;
                        help_page = 3;
                        mode = AppMode::help;
                    } else if (kNumEditRect.contains(touch.px, touch.py)) {
                        jnumcalc::clear_input(edit_calc);
                        edit_calc.degrees = false;
                        jnumcalc::insert_text(edit_calc, calc_fn.expr.data());
                        mode = AppMode::calc_edit;
                    } else if (kNumAMinusRect.contains(touch.px, touch.py)) {
                        int_cfg.a -= step_delta;
                        run_calculus();
                    } else if (kNumAPlusRect.contains(touch.px, touch.py)) {
                        int_cfg.a += step_delta;
                        run_calculus();
                    } else if (kNumBMinusRect.contains(touch.px, touch.py)) {
                        int_cfg.b -= step_delta;
                        run_calculus();
                    } else if (kNumBPlusRect.contains(touch.px, touch.py)) {
                        int_cfg.b += step_delta;
                        run_calculus();
                    } else if (kCalcX0MinusRect.contains(touch.px, touch.py)) {
                        calc_x0 -= step_delta;
                        run_calculus();
                    } else if (kCalcX0PlusRect.contains(touch.px, touch.py)) {
                        calc_x0 += step_delta;
                        run_calculus();
                    } else if (kCalcNRect.contains(touch.px, touch.py)) {
                        if (int_cfg.method == jnumcalc::IntMethod::romberg) {
                            int_cfg.n = (int_cfg.n < 6) ? (int_cfg.n + 1) : 4;
                        } else if (int_cfg.method == jnumcalc::IntMethod::gauss_legendre) {
                            int_cfg.n = (int_cfg.n < 5) ? (int_cfg.n + 1) : 2;
                        } else {
                            int_cfg.n = (int_cfg.n < 12) ? 12 : ((int_cfg.n < 24) ? 24 : 6);
                        }
                        run_calculus();
                    } else if (kNumSolveRect.contains(touch.px, touch.py)) {
                        run_calculus();
                    } else {
                        for (std::size_t i = 0; i < 5; ++i) {
                            if (calc_method_rect(i).contains(touch.px, touch.py)) {
                                int_cfg.method = static_cast<jnumcalc::IntMethod>(i);
                                if (int_cfg.method == jnumcalc::IntMethod::romberg) {
                                    int_cfg.n = 5;
                                } else if (int_cfg.method == jnumcalc::IntMethod::gauss_legendre) {
                                    int_cfg.n = 5;
                                } else {
                                    int_cfg.n = 6;
                                }
                                run_calculus();
                                break;
                            }
                        }
                    }
                }
                if (k_down & KEY_A) {
                    run_calculus();
                }
                if (k_down & KEY_Y) {
                    calc_show_graph = !calc_show_graph;
                }
            } else if (num_sub == NumSubMode::linalg) {
                // NumSubMode::linalg
                auto adjust_cell = [&](double delta) {
                    if (lin_col < lin_sys.n) {
                        lin_sys.a[lin_row][lin_col] += delta;
                    } else {
                        lin_sys.b[lin_row] += delta;
                    }
                    run_linalg();
                };

                if (k_down & KEY_TOUCH) {
                    touchPosition touch{};
                    hidTouchRead(&touch);
                    if (jnumcalc::kTabCalcRect.contains(touch.px, touch.py)) {
                        mode = AppMode::calculator;
                    } else if (jnumcalc::kTabGraphRect.contains(touch.px, touch.py)) {
                        mode = AppMode::grapher;
                    } else if (kNumSubModeRect.contains(touch.px, touch.py)) {
                        num_sub = NumSubMode::ode;
                    } else if (kNumHelpRect.contains(touch.px, touch.py)) {
                        return_mode = AppMode::numerics;
                        help_page = 3;
                        mode = AppMode::help;
                    } else if (kLinCellLeftRect.contains(touch.px, touch.py)) {
                        lin_col = (lin_col + lin_sys.n) % (lin_sys.n + 1);
                    } else if (kLinCellRightRect.contains(touch.px, touch.py)) {
                        lin_col = (lin_col + 1) % (lin_sys.n + 1);
                    } else if (kLinCellUpRect.contains(touch.px, touch.py)) {
                        lin_row = (lin_row + lin_sys.n - 1) % lin_sys.n;
                    } else if (kLinCellDownRect.contains(touch.px, touch.py)) {
                        lin_row = (lin_row + 1) % lin_sys.n;
                    } else if (kLinSizeRect.contains(touch.px, touch.py)) {
                        lin_sys.n = (lin_sys.n < jnumcalc::kMaxMatrixSize) ? (lin_sys.n + 1) : 2;
                        for (std::size_t i = 0; i < lin_sys.n; ++i) {
                            if (lin_sys.a[i][i] == 0.0) {
                                lin_sys.a[i][i] = 1.0;
                            }
                        }
                        lin_row = std::min(lin_row, lin_sys.n - 1);
                        lin_col = std::min(lin_col, lin_sys.n);
                        run_linalg();
                    } else if (kLinValMinusRect.contains(touch.px, touch.py)) {
                        adjust_cell(-step_delta);
                    } else if (kLinValPlusRect.contains(touch.px, touch.py)) {
                        adjust_cell(step_delta);
                    } else if (kNumSolveRect.contains(touch.px, touch.py)) {
                        run_linalg();
                    } else if (kNumModeViewRect.contains(touch.px, touch.py)) {
                        reset_linalg();
                        run_linalg();
                    } else {
                        for (std::size_t i = 0; i < 4; ++i) {
                            if (num_method_rect(i).contains(touch.px, touch.py)) {
                                lin_cfg.method = static_cast<jnumcalc::LinearMethod>(i);
                                run_linalg();
                                break;
                            }
                        }
                    }
                }
                if (k_down & KEY_DLEFT) {
                    lin_col = (lin_col + lin_sys.n) % (lin_sys.n + 1);
                }
                if (k_down & KEY_DRIGHT) {
                    lin_col = (lin_col + 1) % (lin_sys.n + 1);
                }
                if (k_down & KEY_DUP) {
                    lin_row = (lin_row + lin_sys.n - 1) % lin_sys.n;
                }
                if (k_down & KEY_DDOWN) {
                    lin_row = (lin_row + 1) % lin_sys.n;
                }
                if (k_down & KEY_A) {
                    run_linalg();
                }
                if (k_down & KEY_X) {
                    reset_linalg();
                    run_linalg();
                }
            } else {
                // NumSubMode::ode
                if (k_down & KEY_TOUCH) {
                    touchPosition touch{};
                    hidTouchRead(&touch);
                    if (jnumcalc::kTabCalcRect.contains(touch.px, touch.py)) {
                        mode = AppMode::calculator;
                    } else if (jnumcalc::kTabGraphRect.contains(touch.px, touch.py)) {
                        mode = AppMode::grapher;
                    } else if (kNumSubModeRect.contains(touch.px, touch.py)) {
                        num_sub = NumSubMode::roots;
                    } else if (kNumViewToggleRect.contains(touch.px, touch.py) ||
                               kNumModeViewRect.contains(touch.px, touch.py)) {
                        ode_show_graph = !ode_show_graph;
                    } else if (kNumHelpRect.contains(touch.px, touch.py)) {
                        return_mode = AppMode::numerics;
                        help_page = 3;
                        mode = AppMode::help;
                    } else if (kNumEditRect.contains(touch.px, touch.py)) {
                        jnumcalc::clear_input(edit_calc);
                        edit_calc.degrees = false;
                        jnumcalc::insert_text(edit_calc, ode_fn.expr.data());
                        mode = AppMode::ode_edit;
                    } else if (kNumAMinusRect.contains(touch.px, touch.py)) {
                        ode_cfg.x0 -= step_delta;
                        run_ode();
                    } else if (kNumAPlusRect.contains(touch.px, touch.py)) {
                        ode_cfg.x0 += step_delta;
                        run_ode();
                    } else if (kNumBMinusRect.contains(touch.px, touch.py)) {
                        ode_cfg.y0 -= step_delta;
                        run_ode();
                    } else if (kNumBPlusRect.contains(touch.px, touch.py)) {
                        ode_cfg.y0 += step_delta;
                        run_ode();
                    } else if (kOdeXEndMinusRect.contains(touch.px, touch.py)) {
                        ode_cfg.x_end -= step_delta;
                        run_ode();
                    } else if (kOdeXEndPlusRect.contains(touch.px, touch.py)) {
                        ode_cfg.x_end += step_delta;
                        run_ode();
                    } else if (kOdeStepsRect.contains(touch.px, touch.py)) {
                        if (ode_cfg.steps < 20) {
                            ode_cfg.steps = 20;
                        } else if (ode_cfg.steps < 40) {
                            ode_cfg.steps = 40;
                        } else if (ode_cfg.steps < 80) {
                            ode_cfg.steps = 80;
                        } else {
                            ode_cfg.steps = 10;
                        }
                        run_ode();
                    } else if (kNumSolveRect.contains(touch.px, touch.py)) {
                        run_ode();
                    } else {
                        for (std::size_t i = 0; i < 3; ++i) {
                            if (ode_method_rect(i).contains(touch.px, touch.py)) {
                                ode_cfg.method = static_cast<jnumcalc::OdeMethod>(i);
                                run_ode();
                                break;
                            }
                        }
                    }
                }
                if (k_down & KEY_DUP) {
                    if (ode_scroll > 0) {
                        --ode_scroll;
                    }
                }
                if (k_down & KEY_DDOWN) {
                    if (ode_res.count > 7 && ode_scroll + 7 < ode_res.count) {
                        ++ode_scroll;
                    }
                }
                if (k_down & KEY_A) {
                    run_ode();
                }
                if (k_down & KEY_Y) {
                    ode_show_graph = !ode_show_graph;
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
        } else if (mode == AppMode::numerics) {
            if (num_sub == NumSubMode::roots) {
                draw_root_top_screen(top, text_buf, root_fn, root_cfg, root_res, root_show_graph, root_scroll);
                draw_root_bottom_screen(bottom, text_buf, root_fn, root_cfg, root_show_graph);
            } else if (num_sub == NumSubMode::interp) {
                draw_interp_top_screen(top, text_buf, interp_model, interp_eval_x, interp_sel, interp_show_graph);
                draw_interp_bottom_screen(
                    bottom,
                    text_buf,
                    interp_pts.data(),
                    interp_count,
                    interp_sel,
                    interp_method,
                    interp_ls_deg,
                    interp_eval_x,
                    interp_show_graph
                );
            } else if (num_sub == NumSubMode::calculus) {
                draw_calculus_top_screen(top, text_buf, calc_fn, int_cfg, int_res, diff_res, calc_x0, calc_show_graph);
                draw_calculus_bottom_screen(bottom, text_buf, calc_fn, int_cfg, calc_x0, calc_show_graph);
            } else if (num_sub == NumSubMode::linalg) {
                draw_linalg_top_screen(top, text_buf, lin_sys, lin_cfg, lin_res, lin_row, lin_col);
                draw_linalg_bottom_screen(bottom, text_buf, lin_sys, lin_cfg, lin_row, lin_col);
            } else {
                draw_ode_top_screen(top, text_buf, ode_cfg, ode_res, ode_show_graph, ode_scroll);
                draw_ode_bottom_screen(bottom, text_buf, ode_fn, ode_cfg, ode_show_graph);
            }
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
