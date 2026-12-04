#include "core/eval.hpp"

#include <citro2d.h>
#include <3ds.h>

#include <cstdio>

namespace {

// ---- Palette ----

constexpr u32 kColorBgTop = C2D_Color32(18, 22, 30, 255);
constexpr u32 kColorBgBottom = C2D_Color32(24, 29, 40, 255);
constexpr u32 kColorPanel = C2D_Color32(36, 44, 60, 255);
constexpr u32 kColorAccent = C2D_Color32(72, 169, 248, 255);
constexpr u32 kColorText = C2D_Color32(240, 244, 248, 255);
constexpr u32 kColorMuted = C2D_Color32(152, 166, 188, 255);

// ---- Text helpers ----

void parse_static_text(C2D_Text& out, C2D_TextBuf buf, const char* content) {
    C2D_TextParse(&out, buf, content);
    C2D_TextOptimize(&out);
}

} // namespace

int main() {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    C3D_RenderTarget* top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget* bottom = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);

    C2D_TextBuf text_buf = C2D_TextBufNew(256);
    C2D_Text title_text{};
    C2D_Text sample_text{};
    C2D_Text hint_text{};
    C2D_Text bottom_text{};

    const auto compiled = jnumcalc::compile_expr("a*x^2 + b*x + c");
    jnumcalc::EvalContext ctx{};
    ctx.x = 2.5;
    ctx.set_param('a', 1.0);
    ctx.set_param('b', -3.0);
    ctx.set_param('c', 2.0);

    const auto sample = compiled.ok()
        ? jnumcalc::evaluate(compiled.expr, ctx)
        : jnumcalc::EvalResult{0.0, compiled.error};
    char sample_line[96];
    if (sample.ok()) {
        std::snprintf(sample_line, sizeof(sample_line), "f(x) = x^2 - 3x + 2   |   f(2.5) = %.4f", sample.value);
    } else {
        std::snprintf(sample_line, sizeof(sample_line), "Core evaluation error");
    }

    parse_static_text(title_text, text_buf, "3ds-Jnumcalc");
    parse_static_text(sample_text, text_buf, sample_line);
    parse_static_text(hint_text, text_buf, "Press START to exit");
    parse_static_text(bottom_text, text_buf, "Touch keypad & graph controls coming next");

    while (aptMainLoop()) {
        hidScanInput();
        const u32 k_down = hidKeysDown();
        if (k_down & KEY_START) {
            break;
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

        // ---- Top screen (400x240) ----
        C2D_TargetClear(top, kColorBgTop);
        C2D_SceneBegin(top);
        C2D_DrawRectSolid(20.0f, 20.0f, 0.0f, 360.0f, 160.0f, kColorPanel);
        C2D_DrawRectSolid(20.0f, 20.0f, 0.1f, 360.0f, 4.0f, kColorAccent);
        C2D_DrawText(&title_text, C2D_WithColor, 36.0f, 38.0f, 0.5f, 0.75f, 0.75f, kColorText);
        C2D_DrawText(&sample_text, C2D_WithColor, 36.0f, 94.0f, 0.5f, 0.52f, 0.52f, kColorAccent);
        C2D_DrawText(&hint_text, C2D_WithColor, 36.0f, 204.0f, 0.5f, 0.5f, 0.5f, kColorMuted);

        // ---- Bottom screen (320x240) ----
        C2D_TargetClear(bottom, kColorBgBottom);
        C2D_SceneBegin(bottom);
        C2D_DrawRectSolid(16.0f, 16.0f, 0.0f, 288.0f, 208.0f, kColorPanel);
        C2D_DrawText(&bottom_text, C2D_WithColor | C2D_AlignCenter, 160.0f, 110.0f, 0.5f, 0.48f, 0.48f, kColorMuted);

        C3D_FrameEnd(0);
    }

    C2D_TextBufDelete(text_buf);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
