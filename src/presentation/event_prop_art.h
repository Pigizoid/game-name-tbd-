#pragma once

#include "../../rogu_graphics.h"

#include <random>

namespace Rogu::EventPropArt {

Graphics::Mesh make_campfire_base();
Graphics::Mesh make_flame(Graphics::Colour base, Graphics::Colour tip);
Graphics::Mesh make_camp_tent(Graphics::Colour canvas);
Graphics::Mesh make_watch_tower();
Graphics::Mesh make_watch_tower_moon();
Graphics::Mesh make_arms_rack();
Graphics::Mesh make_resource_straps();
Graphics::Mesh make_dealer_silhouette(Graphics::Colour colour);
Graphics::Mesh make_banner_pole();
Graphics::Mesh make_banner_cloth(double phase);
Graphics::Mesh make_musket();
Graphics::Mesh make_bookshelf(int arrangement);
Graphics::Mesh make_floating_book();
Graphics::Mesh make_round_table(double foot_height);
Graphics::Mesh make_anvil();
Graphics::Mesh make_spare_ghost();
Graphics::Mesh make_bowling_pin();
Graphics::Mesh make_kiln();
Graphics::Mesh make_clock_tower();
Graphics::Mesh make_clock_hand(double length, double width, Graphics::Colour colour);
inline constexpr Graphics::Vec3 ClockFaceCentre{0.0, 7.48, -1.40};
Graphics::Mesh make_ritual_monolith();
Graphics::Mesh make_dead_tree();
Graphics::Mesh make_ritual_circle(std::mt19937& random);
Graphics::Mesh make_big_bucket();
Graphics::Mesh make_cottage();
Graphics::Mesh make_open_book();
Graphics::Mesh make_mine_rails();
Graphics::Mesh make_minecart();
Graphics::Mesh make_mine_support();
Graphics::Mesh make_mine_lantern();
Graphics::Mesh make_pickaxe();
Graphics::Mesh make_cemetery_fence();
Graphics::Mesh make_gravestone(int variant);
Graphics::Mesh make_trinket_pedestal();
inline constexpr double PedestalHeight = 0.44;

inline constexpr int FilingDrawerCount = 4;
inline constexpr double FilingDrawerBottom = 0.20;
inline constexpr double FilingDrawerStep = 0.83;
Graphics::Mesh make_filing_cabinet(Graphics::Colour colour);
Graphics::Mesh make_filing_drawer(Graphics::Colour colour);

} // namespace Rogu::EventPropArt
