#pragma once

#include "../../rogu_graphics.h"

namespace Rogu::EventPropArt {

Graphics::Mesh make_campfire_base();
Graphics::Mesh make_flame(Graphics::Colour base, Graphics::Colour tip);
Graphics::Mesh make_trinket_pedestal();
inline constexpr double PedestalHeight = 0.44;

inline constexpr int FilingDrawerCount = 4;
inline constexpr double FilingDrawerBottom = 0.20;
inline constexpr double FilingDrawerStep = 0.83;
Graphics::Mesh make_filing_cabinet(Graphics::Colour colour);
Graphics::Mesh make_filing_drawer(Graphics::Colour colour);

} // namespace Rogu::EventPropArt
