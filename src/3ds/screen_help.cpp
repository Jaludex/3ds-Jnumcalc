#include "3ds/screen_help.hpp"

#include "app/help.hpp"

#include <cstdio>

namespace jnumcalc::ui {

namespace {

constexpr Rect kHelpPrevRect{16, 178, 86, 40};
constexpr Rect kHelpNextRect{117, 178, 86, 40};
constexpr Rect kHelpBackRect{218, 178, 86, 40};

void draw_help_top_screen(C3D_RenderTarget* target, C2D_TextBuf buf, std::size_t page_idx) {
    C2D_TargetClear(target, kColorBgTop);
    C2D_SceneBegin(target);

    const auto& page = kHelpPages[page_idx];

    C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 400.0f, 24.0f, kColorHeader);
    char hdr[64];
    std::snprintf(hdr, sizeof(hdr), "3ds-Jnumcalc  |  HELP (%zu/%zu)", page_idx + 1, kHelpPageCount);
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
    for (std::size_t i = 0; i < kHelpPageCount; ++i) {
        const float y = 35.0f + static_cast<float>(i) * 21.0f;
        const bool active = (i == page_idx);
        C2D_DrawRectSolid(22.0f, y - 1.0f, 0.1f, 276.0f, 19.0f, active ? kColorKeyToggleOn : kColorEditor);
        char line[64];
        std::snprintf(line, sizeof(line), "%zu. %s", i + 1, kHelpPages[i].title);
        draw_text(buf, line, 30.0f, y + 1.0f, 0.38f, active ? kColorText : kColorMuted);
    }

    draw_button(buf, kHelpPrevRect, "< Prev", kColorKeyFunc);
    draw_button(buf, kHelpNextRect, "Next >", kColorKeyFunc);
    draw_button(buf, kHelpBackRect, "Back", kColorKeyAccent);
}

} // namespace

// ---- Public screen API ----

void update_help_screen(AppState& app, u32 k_down) {
    if (k_down & KEY_TOUCH) {
        touchPosition touch{};
        hidTouchRead(&touch);
        if (kHelpPrevRect.contains(touch.px, touch.py)) {
            app.help_page = (app.help_page + kHelpPageCount - 1) % kHelpPageCount;
        } else if (kHelpNextRect.contains(touch.px, touch.py)) {
            app.help_page = (app.help_page + 1) % kHelpPageCount;
        } else if (kHelpBackRect.contains(touch.px, touch.py)) {
            app.mode = app.return_mode;
        }
    }
    if (k_down & (KEY_DLEFT | KEY_L)) {
        app.help_page = (app.help_page + kHelpPageCount - 1) % kHelpPageCount;
    }
    if (k_down & (KEY_DRIGHT | KEY_R)) {
        app.help_page = (app.help_page + 1) % kHelpPageCount;
    }
    if (k_down & (KEY_A | KEY_B)) {
        app.mode = app.return_mode;
    }
}

void draw_help_screens(C3D_RenderTarget* top, C3D_RenderTarget* bottom, C2D_TextBuf buf, const AppState& app) {
    draw_help_top_screen(top, buf, app.help_page);
    draw_help_bottom_screen(bottom, buf, app.help_page);
}

} // namespace jnumcalc::ui
