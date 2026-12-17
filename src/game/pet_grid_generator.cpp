#include "pet_grid_generator.h"

#include "../content/content_registry.h"

#include <algorithm>
#include <cassert>

namespace Rogu {

PetGridGenerator::PetGridGenerator(const ContentRegistry& content)
{
    for (auto resource : content.resource_ids()) {
        const auto* definition = content.find_resource(resource);
        assert(definition);
        if (definition->role == ResourceDefinition::Role::Trigger) {
            triggers.push_back(resource);
        } else {
            outcomes.push_back(resource);
            if (resource != StarterResource::RelayRight) {
                final_tile_outcomes.push_back(resource);
            }
        }
    }
}

PetGrid PetGridGenerator::generate(std::mt19937& random) const
{
    assert(can_generate());
    const auto count = std::uniform_int_distribution<std::size_t>(1, 4)(random);
    constexpr std::array<GridPosition, 4> directions{{{1, 0}, {-1, 0}, {0, 1}, {0, -1}}};
    std::vector<GridPosition> footprint{{0, 0}};
    while (footprint.size() < count) {
        std::vector<GridPosition> open;
        for (const auto cell : footprint) {
            for (const auto direction : directions) {
                const GridPosition next{cell.x + direction.x, cell.y + direction.y};
                if (std::find(footprint.begin(), footprint.end(), next) == footprint.end() &&
                    std::find(open.begin(), open.end(), next) == open.end()) {
                    open.push_back(next);
                }
            }
        }
        footprint.push_back(open[std::uniform_int_distribution<std::size_t>(0, open.size() - 1)(random)]);
    }

    const auto [left, right] = std::minmax_element(footprint.begin(), footprint.end(),
        [](GridPosition a, GridPosition b) { return a.x < b.x; });
    const auto [top, bottom] = std::minmax_element(footprint.begin(), footprint.end(),
        [](GridPosition a, GridPosition b) { return a.y < b.y; });
    const int width = right->x - left->x + 1;
    const int height = bottom->y - top->y + 1;
    PetGrid grid{width, height, std::vector<std::optional<Tile>>(width * height)};
    for (std::size_t index = 0; index < footprint.size(); ++index) {
        const auto position = footprint[index];
        Tile tile{static_cast<TileId>(index + 1)};
        tile.sockets[0] = triggers[std::uniform_int_distribution<std::size_t>(0, triggers.size() - 1)(random)];
        const bool has_right = std::find(footprint.begin(), footprint.end(),
                                         GridPosition{position.x + 1, position.y}) != footprint.end();
        const auto& tile_outcomes = has_right ? outcomes : final_tile_outcomes;
        const int outcome_count = std::uniform_int_distribution<int>(1, 3)(random);
        for (int i = 1; i <= outcome_count; ++i) {
            tile.sockets[i] = tile_outcomes[std::uniform_int_distribution<std::size_t>(0, tile_outcomes.size() - 1)(random)];
        }
        grid.at({position.x - left->x, position.y - top->y}) = tile;
    }
    return grid;
}

} // namespace Rogu
