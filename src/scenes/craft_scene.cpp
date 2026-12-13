#include "craft_scene.h"

#include "../presentation/resource_visuals.h"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <string_view>

namespace Rogu {

namespace {

using Graphics::Colour;
using Graphics::Vec2;

constexpr UiRect Inventory{28, 351, 219, 334};
constexpr UiRect Details{28, 153, 219, 184};
constexpr UiRect Workspace{268, 153, 504, 532};
constexpr UiRect TeamArea{300, 230, 440, 316};
constexpr UiRect BoardArea{320, 183, 400, 344};
constexpr UiRect ClosePet{704, 618, 35, 35};
constexpr UiRect PetTrinket{661, 581, 63, 28};
constexpr UiRect PreviousPage{44, 359, 54, 24};
constexpr UiRect NextPage{175, 359, 54, 24};
constexpr std::size_t PageSize = 12;
constexpr int BoardCentreX = 520;
constexpr Colour Cream{240, 224, 187};
constexpr Colour Gold{221, 170, 98};
constexpr Colour Muted{163, 171, 151};
constexpr Colour Border{103, 110, 96};
constexpr Colour TileFace{14, 17, 17};
constexpr Colour Highlight{103, 111, 108};
constexpr Colour Replace{238, 100, 82};

bool contains(UiRect bounds, int x, int y)
{
    return x >= bounds.x && x < bounds.x + bounds.width &&
           y >= bounds.y && y < bounds.y + bounds.height;
}

void fill(UiRect bounds, Colour colour)
{
    Graphics::draw_ui_rect(bounds.x, bounds.y, bounds.width, bounds.height, colour);
}

UiRect inset(UiRect bounds, int padding)
{
    return {bounds.x + padding, bounds.y + padding,
            bounds.width - 2 * padding, bounds.height - 2 * padding};
}

void frame(UiRect bounds, Colour edge, Colour inside, int weight = 1)
{
    fill(bounds, edge);
    fill(inset(bounds, weight), inside);
}

void centered_text(int x, int y, const char* text, Colour colour, int scale)
{
    const int width = (6 * static_cast<int>(std::string_view(text).size()) - 1) * scale;
    Graphics::draw_ui_text(x - width / 2, y, text, colour, scale);
}

void paragraph(int x, int y, std::string_view text, Colour colour)
{
    constexpr std::size_t columns = 15;
    std::istringstream words{std::string(text)};
    std::string word;
    std::string line;
    while (words >> word) {
        if (!line.empty() && line.size() + 1 + word.size() > columns) {
            Graphics::draw_ui_text(x, y, line.c_str(), colour, 2);
            y -= 18;
            line.clear();
        }
        if (!line.empty()) {
            line += ' ';
        }
        line += word;
    }
    Graphics::draw_ui_text(x, y, line.c_str(), colour, 2);
}

void draw_badge(int x, int y, int radius, bool trigger)
{
    const Colour ink{152, 157, 144};
    const auto half_width = [=](int row) {
        const int edge = radius - std::abs(row);
        return trigger ? std::min(radius, 5 + 2 * edge) : radius - std::max(0, 4 - edge);
    };
    for (int row = -radius; row <= radius; ++row) {
        const int width = half_width(row);
        if (std::abs(row) == radius) {
            fill({x - width, y + row, 2 * width + 1, 1}, ink);
        } else {
            const int stroke = std::max(1, width - half_width(row + (row < 0 ? -1 : 1)));
            fill({x - width, y + row, stroke, 1}, ink);
            fill({x + width - stroke + 1, y + row, stroke, 1}, ink);
        }
    }
}

void draw_symbol(const ContentRegistry* content, ResourceId resource, int x, int y, int scale,
                 double opacity = 1.0, bool badge = true)
{
    const int half_size = ResourceGlyphSize * scale / 2;
    if (const auto* definition = badge && content ? content->find_resource(resource) : nullptr) {
        draw_badge(x, y, half_size + 5, definition->role == ResourceDefinition::Role::Trigger);
    }
    draw_resource_pixels(resource, [&](int column, int row, Colour colour) {
        colour.a = opacity;
        fill({x - half_size + column * scale, y - half_size + (ResourceGlyphSize - 1 - row) * scale,
              scale, scale}, colour);
    });
}

void draw_triangle(Vec2 a, Vec2 b, Vec2 c, Colour colour)
{
    std::array<Vec2, 3> points{a, b, c};
    std::sort(points.begin(), points.end(), [](Vec2 left, Vec2 right) { return left.y < right.y; });
    const auto [bottom, middle, top] = points;
    const auto edge_x = [](Vec2 start, Vec2 end, double y) {
        return start.x + (end.x - start.x) * (y - start.y) / (end.y - start.y);
    };
    for (int y = static_cast<int>(std::ceil(bottom.y - 0.5)); y + 0.5 < top.y; ++y) {
        const double sample_y = y + 0.5;
        const double left = edge_x(bottom, top, sample_y);
        const double right = sample_y < middle.y ? edge_x(bottom, middle, sample_y)
                                                 : edge_x(middle, top, sample_y);
        const int start = static_cast<int>(std::ceil(std::min(left, right) - 0.5));
        const int end = static_cast<int>(std::ceil(std::max(left, right) - 0.5));
        fill({start, y, end - start, 1}, colour);
    }
}

void draw_workspace(double time)
{
    fill({Workspace.x + 4, Workspace.y - 5, Workspace.width, Workspace.height}, {16, 23, 22});
    fill(Workspace, {57, 64, 59});
    static constexpr std::array<Vec2, 4> corners{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
    constexpr int segments = 12;
    const auto rim = [](int index) {
        index %= 4 * segments;
        const auto first = corners[index / segments];
        const auto last = corners[(index / segments + 1) % corners.size()];
        const double t = static_cast<double>(index % segments) / segments;
        return Vec2{first.x + (last.x - first.x) * t, first.y + (last.y - first.y) * t};
    };
    const auto point = [](UiRect bounds, Vec2 unit) {
        return Vec2{bounds.x + bounds.width * unit.x, bounds.y + bounds.height * unit.y};
    };
    const auto inner = [&](int index) {
        index %= 4 * segments;
        auto location = point(inset(Workspace, 16), rim(index));
        location.x += 5.0 * std::sin(time * 1.25 + index * 2.17);
        location.y += 5.0 * std::sin(time * 1.07 + index * 2.63);
        return location;
    };
    for (int index = 0; index < 4 * segments; ++index) {
        const Vec2 outer_a = point(Workspace, rim(index));
        const Vec2 outer_b = point(Workspace, rim(index + 1));
        const Vec2 inner_a = inner(index);
        const Vec2 inner_b = inner(index + 1);
        const int shade = 77 + static_cast<int>(6 * std::sin(index * 2.19 + time * 0.62));
        draw_triangle(outer_a, outer_b, inner_b, {shade, shade, shade - 1});
        draw_triangle(outer_a, inner_b, inner_a, {shade - 6, shade - 6, shade - 7});
    }
}

struct InventoryStack
{
    ResourceId id;
    std::size_t index;
    int count;
};

std::vector<InventoryStack> inventory_stacks(const GameState& state)
{
    std::vector<InventoryStack> stacks;
    for (std::size_t index = 0; index < state.resources.size(); ++index) {
        const auto id = state.resources[index];
        const auto existing = std::find_if(stacks.begin(), stacks.end(),
                                           [id](const InventoryStack& stack) { return stack.id == id; });
        if (existing == stacks.end()) {
            stacks.push_back({id, index, 1});
        } else {
            ++existing->count;
        }
    }
    return stacks;
}

UiRect inventory_bounds(std::size_t index)
{
    return {44 + static_cast<int>(index % 3) * 65, 570 - static_cast<int>(index / 3) * 59, 54, 50};
}

std::optional<std::size_t> inventory_at(std::size_t count, std::size_t page, int x, int y)
{
    for (std::size_t slot = 0; slot < PageSize && page * PageSize + slot < count; ++slot) {
        if (contains(inventory_bounds(slot), x, y)) {
            return page * PageSize + slot;
        }
    }
    return std::nullopt;
}

int tile_step(const PetGrid& grid, UiRect area)
{
    return std::max(1, std::min({154, area.width / grid.width, area.height / grid.height}));
}

UiRect tile_bounds(const PetGrid& grid, GridPosition cell, UiRect area = BoardArea)
{
    const int step = tile_step(grid, area);
    const int gap = step / 18;
    return {area.x + (area.width - grid.width * step) / 2 + cell.x * step + gap / 2,
            area.y + (area.height - grid.height * step) / 2 + (grid.height - 1 - cell.y) * step + gap / 2,
            step - gap, step - gap};
}

UiRect socket_bounds(UiRect tile, std::size_t socket)
{
    const int pad = tile.width / 8;
    const int space = tile.width / 14;
    const int size = (tile.width - 2 * pad - space) / 2;
    return {tile.x + pad + static_cast<int>(socket % 2) * (size + space),
            tile.y + pad + (1 - static_cast<int>(socket / 2)) * (size + space), size, size};
}

struct BoardHit
{
    bool over_tile = false;
    std::optional<SocketAddress> socket;
};

BoardHit hit_board(const GameState& state, std::size_t pet, int x, int y)
{
    if (pet >= state.player_pets.size()) {
        return {};
    }
    const PetGrid& grid = state.player_pets[pet].grid;
    if (grid.width <= 0 || grid.height <= 0) {
        return {};
    }
    for (int row = 0; row < grid.height; ++row) {
        for (int column = 0; column < grid.width; ++column) {
            const GridPosition cell{column, row};
            const auto bounds = tile_bounds(grid, cell);
            if (!grid.at(cell) || !contains(bounds, x, y)) {
                continue;
            }
            for (std::size_t socket = 0; socket < grid.at(cell)->sockets.size(); ++socket) {
                if (contains(socket_bounds(bounds, socket), x, y)) {
                    return {true, SocketAddress{pet, cell, socket}};
                }
            }
            return {true, std::nullopt};
        }
    }
    // Gaps inside the board are invalid sockets, not a drag-off removal.
    const auto top_left = tile_bounds(grid, {0, 0});
    const auto bottom_right = tile_bounds(grid, {grid.width - 1, grid.height - 1});
    const UiRect board{top_left.x, bottom_right.y, bottom_right.x + bottom_right.width - top_left.x,
                       top_left.y + top_left.height - bottom_right.y};
    return {contains(board, x, y), std::nullopt};
}

void draw_trinket(int x, int y, int scale, Colour colour = Gold)
{
    fill({x - 2 * scale, y - scale, 5 * scale, 4 * scale}, colour);
    fill({x - 3 * scale, y - 2 * scale, 7 * scale, scale}, colour);
    fill({x, y - 4 * scale, scale, scale}, colour);
    fill({x, y + 3 * scale, scale, scale}, colour);
}

std::string pet_name(const PetState& pet)
{
    return pet.id == 1 ? "STARTER PET" : "PET " + std::to_string(pet.id);
}

void draw_pet_header(const PetState& pet, bool hovering_trinket, bool trinket_held)
{
    const auto& stats = pet.stats;
    const std::string stat_line = "HP " + std::to_string(stats.health) + " OF " +
        std::to_string(stats.max_health) + "   ATK " + std::to_string(stats.attack) +
        "   DEF " + std::to_string(stats.defence);
    Graphics::draw_ui_text(301, 623, pet_name(pet).c_str(), Cream, 3);
    Graphics::draw_ui_text(301, 598, stat_line.c_str(), Muted, 2);
    frame(PetTrinket, hovering_trinket ? Gold : Border, {39, 45, 41});
    if (pet.trinket && !trinket_held) {
        draw_trinket(692, 595, 2);
    } else {
        centered_text(692, 592, "-", Muted, 1);
    }
    centered_text(692, 568, "TRINKET", Muted, 1);
    fill({301, 562, 438, 1}, Border);
}

void draw_pet_body(const PetGrid& grid, UiRect area)
{
    if (grid.width <= 0 || grid.height <= 0) {
        return;
    }
    const int step = tile_step(grid, area);
    const int join = (step / 18 + 1) / 2;
    const int rim = std::max(1, step / 36);
    const auto paint_footprint = [&](int padding, Colour colour) {
        for (int row = 0; row < grid.height; ++row) {
            for (int column = 0; column < grid.width; ++column) {
                const GridPosition cell{column, row};
                if (grid.at(cell)) {
                    fill(inset(tile_bounds(grid, cell, area), -padding), colour);
                }
            }
        }
    };
    // Paint shared layers so the rim follows the shape and the tile seams share one backing.
    paint_footprint(join + rim, {128, 127, 108});
    paint_footprint(join, {57, 63, 54});
}

void draw_tiles(const ContentRegistry* content, const PetState& pet, UiRect area,
                const std::optional<SocketAddress>& hovered = {},
                const SocketAddress* origin = nullptr, const std::optional<ResourceDrop>& drop = {})
{
    const auto& grid = pet.grid;
    draw_pet_body(grid, area);
    for (int row = 0; row < grid.height; ++row) {
        for (int column = 0; column < grid.width; ++column) {
            const GridPosition cell{column, row};
            const auto& tile = grid.at(cell);
            if (!tile) {
                continue;
            }
            const UiRect bounds = tile_bounds(grid, cell, area);
            frame(bounds, {104, 108, 97}, TileFace, bounds.width >= 60 ? 2 : 1);
            if (bounds.width >= 60) {
                fill({bounds.x + 2, bounds.y + bounds.height - 5, bounds.width - 4, 3}, {53, 60, 55});
            }

            auto sockets = tile->sockets;
            if (origin && origin->cell == cell) {
                sockets[origin->socket].reset();
            }
            const bool target_tile = hovered && hovered->cell == cell;
            if (target_tile && drop && !drop->replaced) {
                sockets = drop->sockets;
            }
            for (std::size_t index = 0; index < sockets.size(); ++index) {
                const UiRect socket = socket_bounds(bounds, index);
                const bool target = target_tile && index == hovered->socket;
                const bool replace = target && drop && drop->replaced;
                frame(socket, replace ? Replace : target ? Highlight : Colour{40, 46, 44},
                      target && !replace ? Colour{53, 60, 59} : TileFace);
                const int scale = std::max(1, socket.width / 14);
                if (sockets[index] && socket.width >= ResourceGlyphSize) {
                    draw_symbol(content, *sockets[index], socket.x + socket.width / 2,
                                socket.y + socket.height / 2, scale, target && drop && !replace ? 0.70 : 1.0,
                                socket.width >= scale * ResourceGlyphSize + 12);
                }
            }
        }
    }
}

struct InventoryTab
{
    CraftInventory id;
    UiRect bounds;
    const char* label;
};

constexpr InventoryTab Tabs[] = {
    {CraftInventory::Resources, {40, 645, 66, 29}, "RESOURCES"},
    {CraftInventory::Pets, {107, 645, 49, 29}, "PETS"},
    {CraftInventory::Trinkets, {157, 645, 77, 29}, "TRINKETS"}
};

std::size_t inventory_count(const GameState& state, CraftInventory tab, std::size_t stacks)
{
    switch (tab) {
    case CraftInventory::Pets: return state.reserve_pets.size();
    case CraftInventory::Trinkets: return state.trinkets.size();
    default: return stacks;
    }
}

std::size_t last_page(std::size_t count)
{
    return count == 0 ? 0 : (count - 1) / PageSize;
}

std::optional<CraftInventory> tab_at(int x, int y)
{
    for (const auto& tab : Tabs) {
        if (contains(tab.bounds, x, y)) {
            return tab.id;
        }
    }
    return std::nullopt;
}

bool over_storage(CraftInventory target, CraftInventory active, int x, int y)
{
    return tab_at(x, y) == target || (target == active && contains(Inventory, x, y));
}

std::size_t team_slots(const GameState& state)
{
    return std::max(state.team_capacity, state.player_pets.size());
}

UiRect team_card(std::size_t size, std::size_t index)
{
    const auto columns = size <= 5 ? size :
        std::min(size, static_cast<std::size_t>(std::ceil(std::sqrt(size * 1.4))));
    const auto rows = (size + columns - 1) / columns;
    const auto row = index / columns;
    const auto row_size = std::min(columns, size - row * columns);
    const int step_x = std::max(1, TeamArea.width / static_cast<int>(columns));
    const int step_y = std::max(1, TeamArea.height / static_cast<int>(rows));
    const int width = std::max(1, std::min(140, step_x - 8));
    const int height = std::max(1, std::min(203, step_y - 8));
    return {BoardCentreX - static_cast<int>(row_size) * step_x / 2 +
                static_cast<int>(index % columns) * step_x + (step_x - width) / 2,
            TeamArea.y + TeamArea.height / 2 + static_cast<int>(rows) * step_y / 2 -
                (static_cast<int>(row) + 1) * step_y + (step_y - height) / 2,
            width, height};
}

std::optional<std::size_t> team_at(const GameState& state, int x, int y)
{
    const auto size = team_slots(state);
    for (std::size_t index = 0; index < size; ++index) {
        if (contains(team_card(size, index), x, y)) {
            return index;
        }
    }
    return std::nullopt;
}

UiRect card_board(UiRect card)
{
    const int size = std::max(1, std::min(card.width - 14, card.height - 50));
    return {card.x + (card.width - size) / 2, card.y + (card.height - size) / 2, size, size};
}

UiRect card_trinket(UiRect card)
{
    const int size = std::min({24, card.width / 3, card.height / 4});
    return {card.x + card.width - size - 4, card.y + 4, size, size};
}

UiRect zoom_rect(UiRect from, UiRect to, double progress)
{
    const double t = progress * progress * (3.0 - 2.0 * progress);
    const auto lerp = [t](int a, int b) { return a + static_cast<int>(std::lround((b - a) * t)); };
    return {lerp(from.x, to.x), lerp(from.y, to.y),
            lerp(from.width, to.width), lerp(from.height, to.height)};
}

void draw_team(const ContentRegistry* content, const GameState& state,
               std::optional<std::size_t> hover, std::optional<std::size_t> hidden,
               const PetLocation* pet, const TrinketLocation* trinket)
{
    const auto size = team_slots(state);
    const std::string count = std::to_string(state.player_pets.size()) + " OF " +
                              std::to_string(state.team_capacity) + " SLOTS";
    Graphics::draw_ui_text(301, 623, "TEAM", Cream, 3);
    Graphics::draw_ui_text(301, 598, count.c_str(), Muted, 2);
    fill({301, 562, 438, 1}, Border);
    for (std::size_t index = 0; index < size; ++index) {
        if (hidden == index) {
            continue;
        }
        const auto bounds = team_card(size, index);
        const bool occupied = index < state.player_pets.size();
        const bool holding = pet && !pet->in_reserve && pet->index == index;
        const bool replace_pet = pet && pet->in_reserve && occupied &&
                                 state.player_pets.size() >= state.team_capacity;
        const bool replace_trinket = trinket && occupied && state.player_pets[index].trinket &&
                                     (!trinket->equipped || trinket->index != index);
        const Colour edge = hover == index ? (replace_pet || replace_trinket ? Replace : Gold) : Border;
        frame(bounds, edge, occupied ? Colour{32, 42, 38} : Colour{49, 57, 52});
        const int x = bounds.x + bounds.width / 2;
        if (!occupied || holding) {
            if (bounds.width >= 40 && bounds.height >= 30) {
                centered_text(x, bounds.y + bounds.height / 2, "OPEN", Muted, 1);
            }
            continue;
        }
        const auto& team_pet = state.player_pets[index];
        if (bounds.width >= 68 && bounds.height >= 38) {
            centered_text(x, bounds.y + bounds.height - 20, pet_name(team_pet).c_str(), Cream, 1);
        }
        draw_tiles(content, team_pet, card_board(bounds));
        const auto gear = card_trinket(bounds);
        if (gear.width >= 14) {
            frame(gear, Border, {24, 32, 29});
            if (team_pet.trinket && (!trinket || !trinket->equipped || trinket->index != index)) {
                draw_trinket(gear.x + gear.width / 2, gear.y + gear.height / 2, 1);
            }
        }
    }
    centered_text(BoardCentreX, 194, pet || trinket ? "DROP ON A TEAM SLOT" : "SELECT A PET TO CRAFT",
                  Muted, 2);
}

} // namespace

CraftScene::CraftScene()
    : SharedSceneHelpers("CRAFT", "fade-black")
{
    add_button("MAIN MENU", {28, 52, 187, 49}, SceneId::Title);
    add_button("CHOOSE BATTLE", {503, 52, 269, 49}, SceneId::BattleRouteSelection);
}

void CraftScene::enter(const SceneContext& context)
{
    SharedSceneHelpers::enter(context);
    mouse_x = mouse_y = -1;
    held_item.reset();
    dragging = false;
}

SceneOutput CraftScene::update(const SceneInput& input)
{
    mouse_x = input.mouse_x;
    mouse_y = input.mouse_y;
    border_time += input.delta_time;
    auto* state = scene_context().game_state;
    if (!state) {
        return SharedSceneHelpers::update(input);
    }
    if (focused_pet && (!opening_pet || zoom < 1.0)) {
        zoom = std::clamp(zoom + (opening_pet ? 1.0 : -1.0) * input.delta_time / 0.24, 0.0, 1.0);
        if (!opening_pet && zoom == 0.0) {
            focused_pet.reset();
        }
        return {};
    }

    const auto board = focused_pet ? hit_board(*state, *focused_pet, mouse_x, mouse_y) : BoardHit{};
    const auto field = focused_pet ? std::nullopt : team_at(*state, mouse_x, mouse_y);
    const bool field_pet = field && *field < state->player_pets.size();
    const auto tab = tab_at(mouse_x, mouse_y);
    const bool cancel = input.key_down(SceneKey::Escape);
    if (focused_pet && !held_item &&
        (cancel || (input.left_mouse_pressed && contains(ClosePet, mouse_x, mouse_y)))) {
        opening_pet = false;
        return {};
    }

    if (input.left_mouse_pressed && !held_item) {
        if (tab) {
            inventory = *tab;
            inventory_page = 0;
            return {};
        }
        if (board.socket && state->resource_at(*board.socket)) {
            held_item = ResourceLocation{*board.socket};
        } else if (focused_pet && contains(PetTrinket, mouse_x, mouse_y) &&
                   state->trinket_at({*focused_pet, true})) {
            held_item = TrinketLocation{*focused_pet, true};
        } else if (field_pet) {
            const auto gear = card_trinket(team_card(team_slots(*state), *field));
            if (contains(gear, mouse_x, mouse_y) && state->trinket_at({*field, true})) {
                held_item = TrinketLocation{*field, true};
            } else {
                held_item = PetLocation{*field, false};
            }
        } else if (contains(Inventory, mouse_x, mouse_y)) {
            const auto stacks = inventory == CraftInventory::Resources ? inventory_stacks(*state)
                                                                      : std::vector<InventoryStack>{};
            const auto count = inventory_count(*state, inventory, stacks.size());
            const auto last = last_page(count);
            inventory_page = std::min(inventory_page, last);
            if (contains(PreviousPage, mouse_x, mouse_y) && inventory_page > 0) {
                --inventory_page;
            } else if (contains(NextPage, mouse_x, mouse_y) && inventory_page < last) {
                ++inventory_page;
            } else if (const auto slot = inventory_at(count, inventory_page, mouse_x, mouse_y)) {
                if (inventory == CraftInventory::Resources) {
                    held_item = ResourceLocation{stacks[*slot].index};
                } else if (inventory == CraftInventory::Pets && !focused_pet) {
                    held_item = PetLocation{*slot, true};
                } else if (inventory == CraftInventory::Trinkets) {
                    held_item = TrinketLocation{*slot, false};
                }
            }
            if (!held_item) {
                return {};
            }
        }
        press_x = mouse_x;
        press_y = mouse_y;
    }
    if (!held_item) {
        return SharedSceneHelpers::update(input);
    }
    dragging = dragging || std::abs(mouse_x - press_x) + std::abs(mouse_y - press_y) >= 5;
    if (input.left_mouse_released && !cancel) {
        if (const auto* pet = std::get_if<PetLocation>(&*held_item)) {
            if (dragging && field) {
                state->place_pet(*pet, *field);
            } else if (dragging && !pet->in_reserve &&
                       over_storage(CraftInventory::Pets, inventory, mouse_x, mouse_y)) {
                state->return_pet(pet->index);
                inventory = CraftInventory::Pets;
                inventory_page = 0;
            } else if (!dragging && !pet->in_reserve && field == pet->index) {
                focused_pet = pet->index;
                opening_pet = true;
            }
        } else if (dragging) {
            if (const auto* resource = std::get_if<ResourceLocation>(&*held_item)) {
                if (board.socket) {
                    state->drop_resource(*resource, *board.socket);
                } else if (!board.over_tile) {
                    if (const auto* origin = std::get_if<SocketAddress>(resource)) {
                        state->return_resource(*origin);
                    }
                }
            } else if (const auto* trinket = std::get_if<TrinketLocation>(&*held_item)) {
                if (field_pet) {
                    state->equip_trinket(*trinket, *field);
                } else if (focused_pet && contains(PetTrinket, mouse_x, mouse_y)) {
                    state->equip_trinket(*trinket, *focused_pet);
                } else if (trinket->equipped &&
                           over_storage(CraftInventory::Trinkets, inventory, mouse_x, mouse_y)) {
                    state->return_trinket(trinket->index);
                    inventory = CraftInventory::Trinkets;
                    inventory_page = 0;
                }
            }
        }
    }
    if (input.left_mouse_released || !input.left_mouse_down || cancel) {
        held_item.reset();
        dragging = false;
    }
    return {};
}

void CraftScene::render()
{
    const auto& context = scene_context();
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    fill({0, 0, width, height}, {26, 36, 34});
    centered_text(width / 2, 735, scene_title(), Cream, 4);
    fill({28, 706, width - 56, 1}, Border);
    fill({28, 123, width - 56, 1}, Border);
    frame(Inventory, Border, {38, 48, 43});
    frame(Details, Border, {38, 48, 43});
    for (const auto& tab : Tabs) {
        const bool active = inventory == tab.id;
        frame(tab.bounds, active || contains(tab.bounds, mouse_x, mouse_y) ? Gold : Border,
              active ? Colour{83, 62, 43} : Colour{29, 39, 35});
        centered_text(tab.bounds.x + tab.bounds.width / 2, 656, tab.label, active ? Cream : Muted, 1);
    }
    Graphics::draw_ui_text(44, 310, "DETAILS", Gold, 2);
    fill({44, 635, 185, 1}, Border);
    draw_workspace(border_time);

    if (context.game_state) {
        const auto& state = *context.game_state;
        const auto area = "AREA " + std::to_string(state.area);
        Graphics::draw_ui_text(28, 740, area.c_str(), Muted, 2);
        const auto stacks = inventory == CraftInventory::Resources ? inventory_stacks(state)
                                                                  : std::vector<InventoryStack>{};
        const auto count = inventory_count(state, inventory, stacks.size());
        const auto last = last_page(count);
        const auto page = std::min(inventory_page, last);
        const auto hovered = inventory_at(count, page, mouse_x, mouse_y);
        const bool editing = focused_pet && *focused_pet < state.player_pets.size();
        const bool settled = editing && opening_pet && zoom == 1.0;
        const auto board = settled ? hit_board(state, *focused_pet, mouse_x, mouse_y) : BoardHit{};
        const auto field = editing ? std::nullopt : team_at(state, mouse_x, mouse_y);
        const auto* held = dragging && held_item ? &*held_item : nullptr;
        const auto* resource = held ? std::get_if<ResourceLocation>(held) : nullptr;
        const auto* pet = held ? std::get_if<PetLocation>(held) : nullptr;
        const auto* trinket = held ? std::get_if<TrinketLocation>(held) : nullptr;
        const auto active = resource ? state.resource_at(*resource) : std::nullopt;
        const auto drop = active && board.socket ? state.preview_drop(*resource, *board.socket) : std::nullopt;
        const auto* origin = resource ? std::get_if<SocketAddress>(resource) : nullptr;
        const auto* inventory_origin = resource ? std::get_if<std::size_t>(resource) : nullptr;

        for (std::size_t slot = 0, index = page * PageSize; slot < PageSize && index < count; ++slot, ++index) {
            const auto bounds = inventory_bounds(slot);
            frame(bounds, hovered == index ? Gold : Border, {26, 34, 32});
            if (inventory == CraftInventory::Resources) {
                const auto& stack = stacks[index];
                const int quantity = stack.count - (inventory_origin && *inventory_origin == stack.index ? 1 : 0);
                if (quantity > 0) {
                    draw_symbol(context.content, stack.id, bounds.x + 27, bounds.y + 27, 3);
                    Graphics::draw_ui_text(bounds.x + 43, bounds.y + 4, std::to_string(quantity).c_str(), Muted, 1);
                }
            } else if (inventory == CraftInventory::Pets && !(pet && pet->in_reserve && pet->index == index)) {
                draw_tiles(context.content, state.reserve_pets[index],
                           {bounds.x + 7, bounds.y + 5, bounds.width - 14, bounds.height - 10});
            } else if (inventory == CraftInventory::Trinkets &&
                       !(trinket && !trinket->equipped && trinket->index == index)) {
                draw_trinket(bounds.x + 27, bounds.y + 26, 3);
            }
        }
        if (count == 0) {
            centered_text(138, 592, inventory == CraftInventory::Pets ? "NO RESERVE PETS" :
                          inventory == CraftInventory::Trinkets ? "NO STORED TRINKETS" : "NO LOOSE RESOURCES", Muted, 1);
        }
        if (last > 0) {
            frame(PreviousPage, page > 0 ? Gold : Border, {26, 34, 32});
            frame(NextPage, page < last ? Gold : Border, {26, 34, 32});
            centered_text(71, 368, "PREV", Muted, 1);
            centered_text(202, 368, "NEXT", Muted, 1);
            const auto page_label = std::to_string(page + 1) + " OF " + std::to_string(last + 1);
            centered_text(138, 368, page_label.c_str(), Cream, 1);
        }

        if (!editing || zoom < 0.28) {
            draw_team(context.content, state, field, focused_pet, pet, trinket);
        }
        if (editing) {
            const auto& selected = state.player_pets[*focused_pet];
            const auto from = card_board(team_card(team_slots(state), *focused_pet));
            draw_tiles(context.content, selected, zoom_rect(from, BoardArea, zoom), board.socket, origin, drop);
            if (settled) {
                const bool holding = trinket && trinket->equipped && trinket->index == *focused_pet;
                draw_pet_header(selected, contains(PetTrinket, mouse_x, mouse_y), holding);
                frame(ClosePet, contains(ClosePet, mouse_x, mouse_y) ? Gold : Border, {28, 38, 34});
                centered_text(721, 629, "X", Cream, 2);
            }
        }

        auto examined = active;
        if (drop && drop->replaced) {
            examined = drop->replaced;
        } else if (!active && hovered && inventory == CraftInventory::Resources) {
            examined = stacks[*hovered].id;
        } else if (!active && board.socket) {
            examined = state.resource_at(*board.socket);
        }
        auto gear = trinket ? state.trinket_at(*trinket) : std::nullopt;
        if (!gear && hovered && inventory == CraftInventory::Trinkets) {
            gear = state.trinket_at({*hovered, false});
        } else if (!gear && settled && contains(PetTrinket, mouse_x, mouse_y)) {
            gear = state.trinket_at({*focused_pet, true});
        } else if (!gear && field && *field < state.player_pets.size() &&
                   contains(card_trinket(team_card(team_slots(state), *field)), mouse_x, mouse_y)) {
            gear = state.trinket_at({*field, true});
        }
        const auto* info = examined && context.content ? context.content->find_resource(*examined) : nullptr;
        const auto* gear_info = gear && context.content ? context.content->find_trinket(*gear) : nullptr;
        if (info) {
            Graphics::draw_ui_text(44, 272, info->name.c_str(), Cream, 2);
            const bool trigger = info->role == ResourceDefinition::Role::Trigger;
            Graphics::draw_ui_text(44, 250, trigger ? "TRIGGER" : "OUTCOME", Gold, 1);
            paragraph(44, 232, info->description, Muted);
            Graphics::draw_ui_text(44, 166, "EFFECTS INACTIVE", Muted, 1);
        } else if (gear_info) {
            Graphics::draw_ui_text(44, 272, gear_info->name, Cream, 2);
            paragraph(44, 232, gear_info->description, Muted);
            Graphics::draw_ui_text(44, 166, "EFFECTS INACTIVE", Muted, 1);
        } else if (inventory == CraftInventory::Pets) {
            if (hovered) {
                const auto& stored = state.reserve_pets[*hovered];
                Graphics::draw_ui_text(44, 272, pet_name(stored).c_str(), Cream, 2);
            }
            paragraph(44, hovered ? 240 : 269, editing ? "Close the board to deploy pets." :
                      "Drag a reserve pet onto the team.", Muted);
            if (!editing && !hovered) {
                paragraph(44, 201, "Drag team pets here to store them.", Cream);
            }
        } else if (inventory == CraftInventory::Trinkets) {
            paragraph(44, 269, "Drag a trinket onto a pet or its trinket slot.", Muted);
        } else {
            paragraph(44, 269, "Hover a resource to read its effect.", Muted);
            if (editing) {
                paragraph(44, 193, "Drag into a socket to place.", Cream);
            }
        }
        if (active) {
            if (drop && drop->replaced) {
                centered_text(BoardCentreX, 183, "DROP TO REPLACE", Replace, 2);
            } else if (origin && !board.over_tile) {
                centered_text(BoardCentreX, 183, "DROP TO RETURN", Gold, 2);
            }
            draw_symbol(context.content, *active, mouse_x + 22, mouse_y + 22, 3);
        } else if (pet) {
            const auto& pets = pet->in_reserve ? state.reserve_pets : state.player_pets;
            if (pet->index < pets.size()) {
                draw_tiles(context.content, pets[pet->index], {mouse_x + 10, mouse_y + 10, 55, 55});
            }
        } else if (trinket) {
            draw_trinket(mouse_x + 17, mouse_y + 18, 3);
        }
    }
    draw_buttons();
}

void CraftScene::draw_button(const char* label, const UiRect& bounds, ButtonState state) const
{
    const bool route = std::string_view(label) == "CHOOSE BATTLE";
    Colour colour = route ? Colour{116, 75, 47} : Colour{37, 47, 42};
    if (state == ButtonState::Hovered) {
        colour = route ? Colour{152, 98, 56} : Colour{54, 65, 57};
    } else if (state == ButtonState::Pressed) {
        colour = route ? Colour{90, 55, 35} : Colour{28, 37, 33};
    }
    frame(bounds, Gold, colour);
    centered_text(bounds.x + bounds.width / 2, bounds.y + bounds.height / 2 - 10, label, Cream, 3);
}

} // namespace Rogu
