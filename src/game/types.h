#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace Rogu {

using ResourceId = std::uint32_t;
using PetId = std::uint32_t;
using TileId = std::uint32_t;
using TrinketId = std::uint32_t;
inline constexpr TrinketId BrassBell = 1;

namespace StarterResource {
inline constexpr ResourceId TurnStart = 1;
inline constexpr ResourceId WhenHit = 2;
inline constexpr ResourceId Strike = 3;
inline constexpr ResourceId Guard = 4;
inline constexpr ResourceId Mend = 5;
inline constexpr ResourceId RelayRight = 6;
}

// Keep these IDs stable for future save data.
enum class CharacterId : std::uint32_t
{
    Keeper = 1,
    Tinker = 2,
    Scout = 3
};

enum class EventId : std::uint32_t
{
    Trader = 1, ScrapHeap, TollTroll, Storehouse, Stones,
    Kennel, Burrow, Den, Trail, Rest,
    Workshop, Cabinet, Toymaker, Quarry, Pawnshop,
    Campsite, WatchTower, ArmsDealer, WarBanner, Musket,
    Library, RoundTable, Anvil, Spare, Kiln,
    ClockTower, Ritual, BigBucket, House, Book,
    Salon, Mines, Cemetery, Shop, PetShop
};

struct GridPosition
{
    int x = 0;
    int y = 0;

    bool operator==(const GridPosition& other) const
    {
        return x == other.x && y == other.y;
    }
};

struct CombatStats
{
    int health = 1;
    int max_health = 1;
    int attack = 0;
    int defence = 0;
};

using TileSockets = std::array<std::optional<ResourceId>, 4>;

struct Tile
{
    static constexpr int EnergyPerRound = 100;
    TileId id = 0;
    TileSockets sockets{};
    int energy = EnergyPerRound;
    bool stunned = false;
};

struct PetGrid
{
    int width = 0;
    int height = 0;
    std::vector<std::optional<Tile>> cells;

    bool contains(GridPosition position) const
    {
        return position.x >= 0 && position.x < width &&
               position.y >= 0 && position.y < height;
    }

    std::optional<Tile>& at(GridPosition position)
    {
        return cells[static_cast<std::size_t>(position.y * width + position.x)];
    }

    const std::optional<Tile>& at(GridPosition position) const
    {
        return cells[static_cast<std::size_t>(position.y * width + position.x)];
    }
};

struct PetState
{
    PetId id = 0;
    CombatStats stats;
    PetGrid grid;
    std::optional<TrinketId> trinket;
};

} // namespace Rogu
