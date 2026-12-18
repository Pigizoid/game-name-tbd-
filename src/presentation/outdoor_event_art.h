#pragma once

#include "../../rogu_graphics.h"

namespace Rogu::OutdoorEventArt {

inline constexpr double GroundHeight = -2.35;
inline constexpr Graphics::Vec3 DenMouth{-0.55, GroundHeight, 10.8};
inline constexpr Graphics::Vec3 TrailSignPosition{0.03, GroundHeight, 16.6};

inline constexpr std::size_t QuarryRoadSegmentsPerTier = 6;
inline constexpr std::size_t QuarryFadeCorner = 2 * QuarryRoadSegmentsPerTier;
using QuarryRoute = std::array<Graphics::Vec3, 5 * QuarryRoadSegmentsPerTier + 1>;
const QuarryRoute& quarry_route();

Graphics::Mesh make_burrow();
Graphics::Mesh make_dust_particle();
Graphics::Mesh make_den_cliff();
Graphics::Mesh make_trail_ground();
Graphics::Mesh make_trail_sign();
Graphics::Mesh make_quarry();
Graphics::Mesh make_night_woodline();

} // namespace Rogu::OutdoorEventArt
