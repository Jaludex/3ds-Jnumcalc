#pragma once

#include "3ds/renderer3d.hpp"
#include "3ds/ui_common.hpp"

namespace jnumcalc::ui {

void update_graph3d_screen(AppState& app, u32 k_down, u32 k_held);
void draw_graph3d_screens(
    C3D_RenderTarget* top_left,
    C3D_RenderTarget* top_right,
    C3D_RenderTarget* bottom,
    C2D_TextBuf buf,
    AppState& app,
    Renderer3D& renderer
);

} // namespace jnumcalc::ui
