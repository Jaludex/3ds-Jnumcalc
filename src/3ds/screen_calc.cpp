#include "3ds/screen_calc.hpp"

#include <algorithm>
#include <cstdio>

namespace jnumcalc::ui {

namespace {

// ---- Graph edit quick-bar rects ----

constexpr Rect kEditVarXRect{4, 2, 30, 20};
constexpr Rect kEditVarARect{38, 2, 30, 20};
constexpr Rect kEditVarBRect{72, 2, 30, 20};
constexpr Rect kEditVarCRect{106, 2, 30, 20};
constexpr Rect kEdit3DXRect{4, 2, 26, 20};
constexpr Rect kEdit3DYRect{33, 2, 26, 20};
constexpr Rect kEdit3DARect{62, 2, 26, 20};
constexpr Rect kEdit3DBRect{91, 2, 26, 20};
constexpr Rect kEdit3DCRect{120, 2, 26, 20};
constexpr Rect kEditCancelRect{190, 2, 58, 20};
constexpr Rect kEditOkRect{254, 2, 60, 20};

// ---- Drawing helpers ----

u32 key_fill_color(const KeySpec& spec, const CalculatorState& state, bool pressed) {
    if (pressed) {
        return kColorKeyPressed;
    }
    if (spec.action == KeyAction::toggle_shift && state.shift) {
        return kColorKeyToggleOn;
    }
    if (spec.action == KeyAction::toggle_angle && state.degrees) {
        return kColorKeyToggleOn;
    }
    switch (spec.style) {
    case KeyStyle::number:
        return kColorKeyNumber;
    case KeyStyle::op:
        return kColorKeyOp;
    case KeyStyle::func:
        return kColorKeyFunc;
    case KeyStyle::action:
        return kColorKeyAction;
    case KeyStyle::accent:
        return kColorKeyAccent;
    case KeyStyle::toggle:
        return kColorKeyToggle;
    }
    return kColorKeyNumber;
}

void build_cursor_window(const CalculatorState& state, char* out, std::size_t out_size) {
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

void draw_calc_top_screen(
    C3D_RenderTarget* target,
    C2D_TextBuf buf,
    const CalculatorState& state,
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
    } else if (mode == AppMode::graph3d_edit) {
        char hdr[48];
        std::snprintf(hdr, sizeof(hdr), "3ds-Jnumcalc  |  EDIT z%zu(x,y)", edit_fn_idx + 1);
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
    } else if (mode == AppMode::graph3d_edit) {
        draw_text(buf, "Use x, y as variables and a, b, c for sliders", 200.0f, 70.0f, 0.44f, kColorMuted, C2D_AlignCenter);
        draw_text(buf, "Press = or OK to plot 3D, Cancel to discard", 200.0f, 94.0f, 0.44f, kColorMuted, C2D_AlignCenter);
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
            format_result(entry.result, state.prefer_fraction, num_buf, sizeof(num_buf));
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

    if (state.last_error != EvalError::none) {
        char err_buf[80];
        std::snprintf(err_buf, sizeof(err_buf), "Error: %s", error_message(state.last_error));
        draw_text(buf, err_buf, 16.0f, 206.0f, 0.48f, kColorError);
    } else if (mode == AppMode::calculator && state.just_evaluated) {
        char num_buf[48];
        format_result(state.last_ans, state.prefer_fraction, num_buf, sizeof(num_buf));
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
    const CalculatorState& state,
    int active_key,
    AppMode mode
) {
    C2D_TargetClear(target, kColorBgBottom);
    C2D_SceneBegin(target);

    if (mode == AppMode::graph_edit || mode == AppMode::graph3d_edit || mode == AppMode::root_edit ||
        mode == AppMode::calc_edit || mode == AppMode::ode_edit) {
        C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 320.0f, 24.0f, kColorHeader);
        if (mode == AppMode::graph3d_edit) {
            draw_button(buf, kEdit3DXRect, "x", kColorKeyFunc);
            draw_button(buf, kEdit3DYRect, "y", kColorKeyFunc);
            draw_button(buf, kEdit3DARect, "a", kColorKeyFunc);
            draw_button(buf, kEdit3DBRect, "b", kColorKeyFunc);
            draw_button(buf, kEdit3DCRect, "c", kColorKeyFunc);
        } else {
            draw_button(buf, kEditVarXRect, "x", kColorKeyFunc);
            if (mode == AppMode::graph_edit) {
                draw_button(buf, kEditVarARect, "a", kColorKeyFunc);
                draw_button(buf, kEditVarBRect, "b", kColorKeyFunc);
                draw_button(buf, kEditVarCRect, "c", kColorKeyFunc);
            } else if (mode == AppMode::ode_edit) {
                draw_button(buf, kEditVarARect, "y", kColorKeyFunc);
            }
        }
        draw_button(buf, kEditCancelRect, "Cancel", kColorKeyAction);
        draw_button(buf, kEditOkRect, "OK", kColorKeyAccent);
    } else {
        draw_tab_bar(buf, AppMode::calculator);
        draw_button(
            buf,
            kFracToggleRect,
            "S<=>D",
            state.prefer_fraction ? kColorKeyToggleOn : kColorKeyToggle
        );
        draw_button(buf, kCalcHelpRect, "?", kColorKeyFunc);
        if (state.shift) {
            draw_text(buf, "2nd", 268.0f, 5.0f, 0.44f, kColorAccent, C2D_AlignRight);
        }
        draw_text(buf, state.degrees ? "DEG" : "RAD", 314.0f, 5.0f, 0.44f, kColorAccent, C2D_AlignRight);
    }

    for (std::size_t i = 0; i < kKeypadCount; ++i) {
        const Rect r = key_rect(i);
        const KeySpec& spec = key_spec(i, state.shift, state.degrees);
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

} // namespace

// ---- Public screen API ----

void update_calc_screen(AppState& app, u32 k_down, u32 k_held) {
    CalculatorState& st = (app.mode == AppMode::calculator) ? app.calc : app.edit_calc;

    if (k_down & KEY_TOUCH) {
        touchPosition touch{};
        hidTouchRead(&touch);
        if (app.mode == AppMode::calculator) {
            if (handle_tab_touch(app, touch.px, touch.py)) {
                return;
            }
            if (kFracToggleRect.contains(touch.px, touch.py)) {
                toggle_fraction_mode(app.calc);
                app.active_key = -1;
            } else if (kCalcHelpRect.contains(touch.px, touch.py)) {
                app.return_mode = AppMode::calculator;
                app.help_page = 0;
                app.mode = AppMode::help;
                app.active_key = -1;
            } else {
                app.active_key = hit_test_key(touch.px, touch.py);
                if (app.active_key >= 0) {
                    press_key(app.calc, static_cast<std::size_t>(app.active_key));
                }
            }
        } else if (app.mode == AppMode::graph3d_edit) {
            if (kEdit3DXRect.contains(touch.px, touch.py)) {
                insert_text(app.edit_calc, "x");
            } else if (kEdit3DYRect.contains(touch.px, touch.py)) {
                insert_text(app.edit_calc, "y");
            } else if (kEdit3DARect.contains(touch.px, touch.py)) {
                insert_text(app.edit_calc, "a");
            } else if (kEdit3DBRect.contains(touch.px, touch.py)) {
                insert_text(app.edit_calc, "b");
            } else if (kEdit3DCRect.contains(touch.px, touch.py)) {
                insert_text(app.edit_calc, "c");
            } else if (kEditCancelRect.contains(touch.px, touch.py)) {
                app.mode = AppMode::grapher3d;
            } else if (kEditOkRect.contains(touch.px, touch.py)) {
                commit_active_edit(app);
            } else {
                app.active_key = hit_test_key(touch.px, touch.py);
                if (app.active_key >= 0) {
                    const auto& spec = key_spec(
                        static_cast<std::size_t>(app.active_key),
                        app.edit_calc.shift,
                        app.edit_calc.degrees
                    );
                    if (spec.action == KeyAction::evaluate) {
                        commit_active_edit(app);
                    } else {
                        press_key(app.edit_calc, static_cast<std::size_t>(app.active_key));
                    }
                }
            }
        } else {
            if (kEditVarXRect.contains(touch.px, touch.py)) {
                insert_text(app.edit_calc, "x");
            } else if (app.mode == AppMode::graph_edit && kEditVarARect.contains(touch.px, touch.py)) {
                insert_text(app.edit_calc, "a");
            } else if (app.mode == AppMode::graph_edit && kEditVarBRect.contains(touch.px, touch.py)) {
                insert_text(app.edit_calc, "b");
            } else if (app.mode == AppMode::graph_edit && kEditVarCRect.contains(touch.px, touch.py)) {
                insert_text(app.edit_calc, "c");
            } else if (app.mode == AppMode::ode_edit && kEditVarARect.contains(touch.px, touch.py)) {
                insert_text(app.edit_calc, "y");
            } else if (kEditCancelRect.contains(touch.px, touch.py)) {
                app.mode = (app.mode == AppMode::graph_edit) ? AppMode::grapher : AppMode::numerics;
            } else if (kEditOkRect.contains(touch.px, touch.py)) {
                commit_active_edit(app);
            } else {
                app.active_key = hit_test_key(touch.px, touch.py);
                if (app.active_key >= 0) {
                    const auto& spec = key_spec(
                        static_cast<std::size_t>(app.active_key),
                        app.edit_calc.shift,
                        app.edit_calc.degrees
                    );
                    if (spec.action == KeyAction::evaluate) {
                        commit_active_edit(app);
                    } else {
                        press_key(app.edit_calc, static_cast<std::size_t>(app.active_key));
                    }
                }
            }
        }
    } else if (!(k_held & KEY_TOUCH)) {
        app.active_key = -1;
    }

    if (k_down & KEY_DLEFT) {
        move_cursor_left(st);
    }
    if (k_down & KEY_DRIGHT) {
        move_cursor_right(st);
    }
    if (app.mode == AppMode::calculator) {
        if (k_down & KEY_DUP) {
            scroll_history_up(app.calc, 4);
        }
        if (k_down & KEY_DDOWN) {
            scroll_history_down(app.calc);
        }
        if (k_down & KEY_A) {
            evaluate_current(app.calc);
        }
        if (k_down & KEY_SELECT) {
            toggle_fraction_mode(app.calc);
        }
    } else if (k_down & KEY_A) {
        commit_active_edit(app);
    }
    if (k_down & KEY_B) {
        backspace(st);
    }
    if (k_down & KEY_X) {
        clear_input(st);
    }
    if (k_down & KEY_Y) {
        st.degrees = !st.degrees;
    }
    if (k_down & (KEY_L | KEY_R)) {
        st.shift = !st.shift;
    }
}

void draw_calc_screens(C3D_RenderTarget* top, C3D_RenderTarget* bottom, C2D_TextBuf buf, const AppState& app) {
    const CalculatorState& st = (app.mode == AppMode::calculator) ? app.calc : app.edit_calc;
    draw_calc_top_screen(top, buf, st, app.mode, app.edit_fn_idx);
    draw_keypad_bottom_screen(bottom, buf, st, app.active_key, app.mode);
}

} // namespace jnumcalc::ui
