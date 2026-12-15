#pragma once

#include "../game/types.h"
#include "../../rogu_graphics.h"

namespace Rogu {

struct ResourceVisual
{
    ResourceId id;
    Graphics::Colour colour;
    std::array<const char*, 9> pixels;
};

inline constexpr int ResourceGlyphSize = 9;

inline constexpr ResourceVisual ResourceVisuals[] = {
    {StarterResource::TurnStart, {239, 188, 94}, {
        "....X....", ".X..X..X.", "..X...X..", "...XXX...",
        "XX.XXX.XX", "...XXX...", "..X...X..", ".X..X..X.", "....X...."}},
    {StarterResource::WhenHit, {227, 149, 104}, {
        ".....XX..", "....XXX..", "...XXX...", "..XXX....",
        ".XXXXXXX.", "...XXX...", "..XXX....", ".XXX.....", ".XX......"}},
    {StarterResource::Strike, {231, 110, 92}, {
        "......XXX", ".....XXXX", "....XXXXX", "...XXXX..",
        "..XXXX...", ".XXXX....", "..XX.....", ".X..X....", "X........"}},
    {StarterResource::Guard, {118, 178, 206}, {
        ".XXXXXXX.", ".XXXXXXX.", ".XX...XX.", ".XX...XX.",
        ".XX...XX.", "..XX.XX..", "..XXXXX..", "...XXX...", "....X...."}},
    {StarterResource::Mend, {124, 197, 145}, {
        "...XXX...", "...XXX...", "...XXX...", "XXXXXXXXX",
        "XXXXXXXXX", "XXXXXXXXX", "...XXX...", "...XXX...", "...XXX..."}},
    {StarterResource::RelayRight, {189, 154, 221}, {
        "....X....", ".....X...", "......X..", ".X.....X.",
        "..XXXXXXX", ".X.....X.", "......X..", ".....X...", "....X...."}}
};

inline const ResourceVisual* find_resource_visual(ResourceId id)
{
    for (const auto& visual : ResourceVisuals) {
        if (visual.id == id) {
            return &visual;
        }
    }
    return nullptr;
}

template <typename DrawPixel>
void draw_resource_pixels(ResourceId id, DrawPixel draw_pixel)
{
    if (const auto* visual = find_resource_visual(id)) {
        for (int y = 0; y < ResourceGlyphSize; ++y) {
            for (int x = 0; x < ResourceGlyphSize; ++x) {
                if (visual->pixels[y][x] == 'X') {
                    draw_pixel(x, y, visual->colour);
                }
            }
        }
    }
}

} // namespace Rogu
