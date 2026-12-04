#include "app/calculator.hpp"

#include <citro2d.h>
#include <3ds.h>

#include <algorithm>
#include <cstdio>

namespace {

// ---- Palette ----

constexpr u32 kColorBgTop = C2D_Color32(16, 20, 28, 255);
constexpr u32 kColorBgBottom = C2D_Color32(18, 22, 31, 255);
constexpr u32 kColorHeader = C2D_Color32(26, 33, 46, 255);
constexpr u32 kColorPanel = C2D_Color32(30, 38, 52, 255);
constexpr u32 kColorEditor = C2D_Color32(22, 28, 40, 255);
constexpr u32 kColorBorder = C2D_Color32(54, 67, 92, 255);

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

// ---- Drawing helpers ----

void draw_text(C2D_TextBuf buf, const char* str, float x, float y, float scale, u32 color, u32 flags = 0) {
    C2D_Text text{};
    C2D_TextParse(&text, buf, str);
    C2D_TextOptimize(&text);
    C2D_DrawText(&text, C2D_WithColor | flags, x, y, 0.5f, scale, scale, color);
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

void draw_top_screen(C3D_RenderTarget* target, C2D_TextBuf buf, const jnumcalc::CalculatorState& state) {
    constexpr std::size_t kVisibleRows = 4;

    C2D_TargetClear(target, kColorBgTop);
    C2D_SceneBegin(target);

    // Header
    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 400.0f, 24.0f, kColorHeader);
    draw_text(buf, "3ds-Jnumcalc  |  SCIENTIFIC", 10.0f, 5.0f, 0.48f, kColorText);
    if (state.shift) {
        draw_text(buf, "2nd", 274.0f, 5.0f, 0.46f, kColorAccent, C2D_AlignRight);
    }
    draw_text(buf, state.prefer_fraction ? "FRAC" : "DEC", 336.0f, 5.0f, 0.46f, kColorAccent, C2D_AlignRight);
    draw_text(buf, state.degrees ? "DEG" : "RAD", 390.0f, 5.0f, 0.46f, kColorAccent, C2D_AlignRight);

    // History panel
    C2D_DrawRectSolid(8.0f, 28.0f, 0.0f, 384.0f, 128.0f, kColorPanel);
    if (state.history_count == 0) {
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
    } else if (state.just_evaluated) {
        char num_buf[48];
        jnumcalc::format_result(state.last_ans, state.prefer_fraction, num_buf, sizeof(num_buf));
        char ans_buf[64];
        std::snprintf(ans_buf, sizeof(ans_buf), "= %s", num_buf);
        draw_text(buf, ans_buf, 384.0f, 204.0f, 0.54f, kColorAccent, C2D_AlignRight);
    } else {
        draw_text(buf, "A:=  B:DEL  X:AC  Y:RAD/DEG  L/R:2nd  START:Exit", 16.0f, 208.0f, 0.38f, kColorMuted);
    }
}

void draw_bottom_screen(C3D_RenderTarget* target, C2D_TextBuf buf, const jnumcalc::CalculatorState& state, int active_key) {
    C2D_TargetClear(target, kColorBgBottom);
    C2D_SceneBegin(target);

    // Status bar
    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 320.0f, 24.0f, kColorHeader);
    draw_text(buf, "Touch keypad", 8.0f, 5.0f, 0.46f, kColorMuted);
    C2D_DrawRectSolid(
        static_cast<float>(jnumcalc::kFracToggleRect.x),
        static_cast<float>(jnumcalc::kFracToggleRect.y),
        0.0f,
        static_cast<float>(jnumcalc::kFracToggleRect.w),
        static_cast<float>(jnumcalc::kFracToggleRect.h),
        state.prefer_fraction ? kColorKeyToggleOn : kColorKeyToggle
    );
    draw_text(
        buf,
        "S<=>D",
        static_cast<float>(jnumcalc::kFracToggleRect.x) + static_cast<float>(jnumcalc::kFracToggleRect.w) * 0.5f,
        4.0f,
        0.44f,
        kColorText,
        C2D_AlignCenter
    );
    if (state.shift) {
        draw_text(buf, "2nd", 252.0f, 5.0f, 0.45f, kColorAccent, C2D_AlignRight);
    }
    draw_text(buf, state.degrees ? "DEG" : "RAD", 312.0f, 5.0f, 0.45f, kColorAccent, C2D_AlignRight);

    // 7x5 Keypad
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

} // namespace

int main() {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    C3D_RenderTarget* top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget* bottom = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    C2D_TextBuf text_buf = C2D_TextBufNew(2048);

    jnumcalc::CalculatorState state{};
    int active_key = -1;

    while (aptMainLoop()) {
        hidScanInput();
        const u32 k_down = hidKeysDown();
        const u32 k_held = hidKeysHeld();

        if (k_down & KEY_START) {
            break;
        }

        if (k_down & KEY_TOUCH) {
            touchPosition touch{};
            hidTouchRead(&touch);
            if (jnumcalc::kFracToggleRect.contains(touch.px, touch.py)) {
                jnumcalc::toggle_fraction_mode(state);
                active_key = -1;
            } else {
                active_key = jnumcalc::hit_test_key(touch.px, touch.py);
                if (active_key >= 0) {
                    jnumcalc::press_key(state, static_cast<std::size_t>(active_key));
                }
            }
        } else if (!(k_held & KEY_TOUCH)) {
            active_key = -1;
        }

        if (k_down & KEY_DLEFT) {
            jnumcalc::move_cursor_left(state);
        }
        if (k_down & KEY_DRIGHT) {
            jnumcalc::move_cursor_right(state);
        }
        if (k_down & KEY_DUP) {
            jnumcalc::scroll_history_up(state, 4);
        }
        if (k_down & KEY_DDOWN) {
            jnumcalc::scroll_history_down(state);
        }
        if (k_down & KEY_A) {
            jnumcalc::evaluate_current(state);
        }
        if (k_down & KEY_B) {
            jnumcalc::backspace(state);
        }
        if (k_down & KEY_X) {
            jnumcalc::clear_input(state);
        }
        if (k_down & KEY_Y) {
            state.degrees = !state.degrees;
        }
        if (k_down & (KEY_L | KEY_R)) {
            state.shift = !state.shift;
        }
        if (k_down & KEY_SELECT) {
            jnumcalc::toggle_fraction_mode(state);
        }

        C2D_TextBufClear(text_buf);
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        draw_top_screen(top, text_buf, state);
        draw_bottom_screen(bottom, text_buf, state, active_key);
        C3D_FrameEnd(0);
    }

    C2D_TextBufDelete(text_buf);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
