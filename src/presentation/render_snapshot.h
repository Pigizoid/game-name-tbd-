#pragma once

#include "../game/types.h"

#include <string>
#include <vector>

namespace Rogu {

enum class RenderLayer
{
    Background,
    Gameplay,
    Effects,
    Foreground,
    Ui
};

struct RenderSprite
{
    RenderLayer layer = RenderLayer::Gameplay;
    std::string asset;
    float x = 0.0f;
    float y = 0.0f;
    float depth = 0.0f;
};

struct RenderSnapshot
{
    std::vector<RenderSprite> sprites;
};

} // namespace Rogu
