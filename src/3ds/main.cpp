#include "3ds/renderer3d.hpp"
#include "3ds/screen_calc.hpp"
#include "3ds/screen_graph2d.hpp"
#include "3ds/screen_graph3d.hpp"
#include "3ds/screen_help.hpp"
#include "3ds/screen_numerics.hpp"
#include "3ds/ui_common.hpp"

#include <citro2d.h>
#include <3ds.h>

u32 __stacksize__ = 64 * 1024;

namespace {

constexpr u32 kDisplayTransferFlags =
    GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | GX_TRANSFER_RAW_COPY(0) |
    GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) |
    GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO);

} // namespace

int main() {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    C3D_RenderTarget* top_left = C3D_RenderTargetCreate(240, 400, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
    C3D_RenderTarget* top_right = C3D_RenderTargetCreate(240, 400, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
    C3D_RenderTargetSetOutput(top_left, GFX_TOP, GFX_LEFT, kDisplayTransferFlags);
    C3D_RenderTargetSetOutput(top_right, GFX_TOP, GFX_RIGHT, kDisplayTransferFlags);
    C3D_RenderTarget* bottom = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    C2D_TextBuf text_buf = C2D_TextBufNew(4096);

    // Keep AppState and Renderer3D in BSS to stay well within the 64 KB 3DS stack.
    static jnumcalc::ui::AppState app{};
    static jnumcalc::ui::Renderer3D renderer3d{};
    jnumcalc::ui::init_app_state(app);
    renderer3d.init();

    bool stereo_enabled = false;

    while (aptMainLoop()) {
        hidScanInput();
        const u32 k_down = hidKeysDown();
        const u32 k_held = hidKeysHeld();

        if (k_down & KEY_START) {
            break;
        }

        if (app.mode == jnumcalc::ui::AppMode::grapher) {
            jnumcalc::ui::update_graph2d_screen(app, k_down, k_held);
        } else if (app.mode == jnumcalc::ui::AppMode::grapher3d) {
            jnumcalc::ui::update_graph3d_screen(app, k_down, k_held);
        } else if (app.mode == jnumcalc::ui::AppMode::numerics) {
            jnumcalc::ui::update_numerics_screen(app, k_down, k_held);
        } else if (app.mode == jnumcalc::ui::AppMode::help) {
            jnumcalc::ui::update_help_screen(app, k_down);
        } else {
            jnumcalc::ui::update_calc_screen(app, k_down, k_held);
        }

        const bool want_stereo = (app.mode == jnumcalc::ui::AppMode::grapher3d) && (osGet3DSliderState() > 0.02f);
        if (want_stereo != stereo_enabled) {
            gfxSet3D(want_stereo);
            stereo_enabled = want_stereo;
        }

        C2D_TextBufClear(text_buf);
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        if (app.mode == jnumcalc::ui::AppMode::help) {
            jnumcalc::ui::draw_help_screens(top_left, bottom, text_buf, app);
        } else if (app.mode == jnumcalc::ui::AppMode::grapher) {
            jnumcalc::ui::draw_graph2d_screens(top_left, bottom, text_buf, app);
        } else if (app.mode == jnumcalc::ui::AppMode::grapher3d) {
            jnumcalc::ui::draw_graph3d_screens(top_left, top_right, bottom, text_buf, app, renderer3d);
        } else if (app.mode == jnumcalc::ui::AppMode::numerics) {
            jnumcalc::ui::draw_numerics_screens(top_left, bottom, text_buf, app);
        } else {
            jnumcalc::ui::draw_calc_screens(top_left, bottom, text_buf, app);
        }
        C3D_FrameEnd(0);
    }

    C2D_Prepare();
    C2D_TextBufDelete(text_buf);
    renderer3d.shutdown();
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
