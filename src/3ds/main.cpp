#include "3ds/screen_calc.hpp"
#include "3ds/screen_graph2d.hpp"
#include "3ds/screen_help.hpp"
#include "3ds/screen_numerics.hpp"
#include "3ds/ui_common.hpp"

#include <citro2d.h>
#include <3ds.h>

u32 __stacksize__ = 64 * 1024;

int main() {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    C3D_RenderTarget* top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget* bottom = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    C2D_TextBuf text_buf = C2D_TextBufNew(4096);

    // Keep AppState in BSS to stay well within the 64 KB 3DS stack.
    static jnumcalc::ui::AppState app{};
    jnumcalc::ui::init_app_state(app);

    while (aptMainLoop()) {
        hidScanInput();
        const u32 k_down = hidKeysDown();
        const u32 k_held = hidKeysHeld();

        if (k_down & KEY_START) {
            break;
        }

        if (app.mode == jnumcalc::ui::AppMode::grapher) {
            jnumcalc::ui::update_graph2d_screen(app, k_down, k_held);
        } else if (app.mode == jnumcalc::ui::AppMode::numerics) {
            jnumcalc::ui::update_numerics_screen(app, k_down, k_held);
        } else if (app.mode == jnumcalc::ui::AppMode::help) {
            jnumcalc::ui::update_help_screen(app, k_down);
        } else {
            jnumcalc::ui::update_calc_screen(app, k_down, k_held);
        }

        C2D_TextBufClear(text_buf);
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        if (app.mode == jnumcalc::ui::AppMode::help) {
            jnumcalc::ui::draw_help_screens(top, bottom, text_buf, app);
        } else if (app.mode == jnumcalc::ui::AppMode::grapher) {
            jnumcalc::ui::draw_graph2d_screens(top, bottom, text_buf, app);
        } else if (app.mode == jnumcalc::ui::AppMode::numerics) {
            jnumcalc::ui::draw_numerics_screens(top, bottom, text_buf, app);
        } else {
            jnumcalc::ui::draw_calc_screens(top, bottom, text_buf, app);
        }
        C3D_FrameEnd(0);
    }

    C2D_TextBufDelete(text_buf);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
