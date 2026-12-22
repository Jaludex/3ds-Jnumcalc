#pragma once

#include "3ds/ui_common.hpp"

namespace jnumcalc::ui {

void update_graph2d_screen(AppState& app, u32 k_down, u32 k_held);
void draw_graph2d_screens(C3D_RenderTarget* top, C3D_RenderTarget* bottom, C2D_TextBuf buf, AppState& app);

} // namespace jnumcalc::ui
