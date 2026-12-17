#pragma once

#include "../content/content_registry.h"
#include "../../rogu_graphics.h"

namespace Rogu {

void draw_trinket_icon(const ContentRegistry* content, TrinketId id, int x, int y, int scale);
const Graphics::Mesh& trinket_mesh(TrinketAppearance appearance);

} // namespace Rogu
