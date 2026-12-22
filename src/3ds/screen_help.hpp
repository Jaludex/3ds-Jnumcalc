#pragma once

#include "3ds/ui_common.hpp"

namespace jnumcalc::ui {

void update_help_screen(AppState& app, u32 k_down);
void draw_help_screens(C3D_RenderTarget* top, C3D_RenderTarget* bottom, C2D_TextBuf buf, const AppState& app);

} // namespace jnumcalc::ui
