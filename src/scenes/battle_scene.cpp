#include "battle_scene.h"

#include "../presentation/battle_visuals.h"
#include "../presentation/combat_stat_visuals.h"

namespace Rogu {

namespace {

using Graphics::Colour;

constexpr Colour Background{23, 30, 28};
constexpr Colour ArenaWall{35, 45, 41};
constexpr Colour ArenaFloor{29, 38, 34};
constexpr Colour Border{88, 105, 95};
constexpr Colour Cream{240, 224, 187};
constexpr Colour Muted{169, 181, 164};
constexpr Colour Gold{221, 170, 98};

constexpr UiRect Arena{28, 148, 744, 540};
constexpr int ArenaOverhang = 28;
constexpr int LeftEdge = Arena.x + 22;
constexpr int RightEdge = Arena.x + Arena.width - 22;
constexpr int CentreLine = LeftEdge + (RightEdge - LeftEdge) * 60 / 100;
constexpr int FormationGap = 10;
constexpr int Ground = 326;
constexpr int DividerBottom = Arena.y + 35;
constexpr int DividerTop = Arena.y + Arena.height - 44;
constexpr UiRect Inspector{482, 481, 278, 135};
constexpr UiRect CloseInspector{728, 586, 22, 21};
constexpr double PopDuration = 0.10;

struct ChainDisplay
{
    std::vector<std::vector<ResourceId>> outcomes;
    std::optional<BattleStep> last_action;
    double pop_time_left;
    int screen_height;

    void draw(std::size_t actor, int centre, int bottom, int slot_width) const
    {
        if (actor >= outcomes.size() || slot_width < 22) {
            return;
        }
        const int size = std::min(28, slot_width - 6);
        const int stride = size + 4;
        const int left = centre - size / 2;
        const bool popping = pop_time_left > 0.0 && last_action &&
                             last_action->actor == actor && last_action->outcome;
        const double remaining = popping ? pop_time_left / PopDuration : 0.0;
        if (popping) {
            draw_battle_resource_icon(*last_action->outcome, left, bottom, size, true, remaining);
        }
        int y = bottom + static_cast<int>(std::lround(stride * remaining));
        bool next = true;
        for (const auto resource : outcomes[actor]) {
            if (y >= screen_height) {
                break;
            }
            draw_battle_resource_icon(resource, left, y, size, next && !popping);
            y += stride;
            next = false;
        }
    }
};

struct SpeedControl
{
    const char* label;
    double interval;
};

constexpr std::array<SpeedControl, 5> Speeds{{
    {"STOPPED", 0.0}, {"SLOW", 0.70}, {"NORMAL", 0.32}, {"FAST", 0.12}, {"FASTEST", 0.0}
}};

UiRect speed_control(std::size_t index)
{
    return {148 + 126 * static_cast<int>(index), 47, 120, 48};
}

void fill(UiRect bounds, Colour colour)
{
    Graphics::draw_ui_rect(bounds.x, bounds.y, bounds.width, bounds.height, colour);
}

bool contains(UiRect bounds, int x, int y)
{
    return x >= bounds.x && x < bounds.x + bounds.width &&
           y >= bounds.y && y < bounds.y + bounds.height;
}

void centred_text(int x, int y, std::string_view label, Colour colour, int scale)
{
    const int width = (static_cast<int>(label.size()) * 6 - 1) * scale;
    Graphics::draw_ui_text(x - width / 2, y, label.data(), colour, scale);
}

void draw_platform(int x, int width, bool occupied, bool highlighted = false)
{
    const int radius = width / 2;
    constexpr int height = 7;
    const Colour colour = highlighted ? Colour{137, 107, 65} :
                          occupied ? Colour{17, 26, 23} : Colour{40, 51, 45};
    for (int row = -height; row <= height; ++row) {
        const double offset = static_cast<double>(row) / height;
        const int span = static_cast<int>(radius * std::sqrt(1.0 - offset * offset));
        fill({x - span, Ground + row, 2 * span + 1, 1}, colour);
    }
}

int grid_step(const PetGrid& grid, UiRect area)
{
    if (grid.width <= 0 || grid.height <= 0) {
        return 0;
    }
    return std::min(area.width / grid.width, area.height / grid.height);
}

std::optional<ResourceId> draw_battle_grid(const PetGrid& grid, UiRect area,
                                           int mouse_x = -1, int mouse_y = -1)
{
    const int step = grid_step(grid, area);
    if (step < 4) {
        return {};
    }
    const int left = area.x + (area.width - grid.width * step) / 2;
    const int bottom = area.y;
    std::optional<ResourceId> hovered_resource;
    for (int row = 0; row < grid.height; ++row) {
        for (int column = 0; column < grid.width; ++column) {
            const auto& tile = grid.at({column, row});
            if (!tile) {
                continue;
            }
            const int x = left + column * step;
            const int y = bottom + (grid.height - row - 1) * step;
            fill({x, y, step, step}, {116, 124, 108});
            fill({x + 1, y + 1, step - 2, step - 2}, {23, 30, 29});

            const int socket_step = (step - 4) / 2;
            const int socket_size = socket_step - 1;
            if (socket_size < 2) {
                continue;
            }
            for (std::size_t index = 0; index < tile->sockets.size(); ++index) {
                const int socket_x = x + 2 + static_cast<int>(index % 2) * socket_step;
                const int socket_y = y + 2 + (1 - static_cast<int>(index / 2)) * socket_step;
                const UiRect socket{socket_x, socket_y, socket_size, socket_size};
                if (tile->sockets[index] && contains(socket, mouse_x, mouse_y)) {
                    hovered_resource = tile->sockets[index];
                    fill(socket, Gold);
                    fill({socket.x + 1, socket.y + 1, socket.width - 2, socket.height - 2},
                         {58, 53, 39});
                } else {
                    fill(socket, {36, 46, 43});
                }
                if (!tile->sockets[index] || socket_size < ResourceGlyphSize) {
                    continue;
                }
                const int scale = socket_size >= 20 ? 2 : 1;
                const int padding = (socket_size - ResourceGlyphSize * scale) / 2;
                draw_resource_pixels(*tile->sockets[index], [&](int glyph_x, int glyph_y, Colour colour) {
                    fill({socket_x + padding + glyph_x * scale,
                          socket_y + padding + (ResourceGlyphSize - 1 - glyph_y) * scale,
                          scale, scale}, colour);
                });
            }
        }
    }
    return hovered_resource;
}

void draw_unit_stats(int centre, int spacing, const char* name, const CombatStats& stats,
                     Colour label_colour = Cream)
{
    if (spacing >= static_cast<int>(std::string_view(name).size()) * 6) {
        centred_text(centre, Ground - 36, name, label_colour, 1);
    }
    if (spacing >= 50) {
        draw_combat_stats(centre - 18, Ground - 64, stats, HealthDisplay::Current, 2,
                          CombatStatLayout::Column);
    } else if (spacing >= 26) {
        draw_combat_stats(centre - 9, Ground - 52, stats, HealthDisplay::Current, 1,
                          CombatStatLayout::Column);
    }
}

void draw_player_formation(const GameState& state, const BattleCombat& combat,
                           const ChainDisplay& chains)
{
    const auto slots = std::max(state.team_capacity, state.player_pets.size());
    const int right = CentreLine - FormationGap;
    const int spacing = (right - LeftEdge) / static_cast<int>(std::max<std::size_t>(1, slots));
    if (spacing <= 0) {
        return;
    }
    for (std::size_t index = 0; index < slots; ++index) {
        const int centre = right - spacing / 2 - static_cast<int>(index) * spacing;
        const auto* pet = state.pet_at(index);
        const bool alive = pet && combat.player_stats(index).health > 0;
        draw_platform(centre, std::min(112, std::max(1, spacing - 8)), alive);
        if (!pet) {
            continue;
        }
        if (alive) {
            const int board_size = std::min(104, spacing - 12);
            const UiRect board{centre - board_size / 2, Ground + 7, board_size, board_size};
            draw_battle_grid(pet->grid, board);
            chains.draw(index, centre, board.y + grid_step(pet->grid, board) * pet->grid.height + 8, spacing);
        }
        const std::string name = pet->id == 1 ? "STARTER PET" : "PET " + std::to_string(pet->id);
        draw_unit_stats(centre, spacing, name.c_str(), combat.player_stats(index), alive ? Cream : Muted);
    }
}

int enemy_slot_count(const BattleOffer& battle)
{
    return std::max(3, static_cast<int>(battle.enemies.size()));
}

UiRect enemy_slot(const BattleOffer& battle, std::size_t index)
{
    const int left = CentreLine + FormationGap;
    const int spacing = (RightEdge - left) / enemy_slot_count(battle);
    return {left + static_cast<int>(index) * spacing, Ground - 118, spacing, 214};
}

void draw_enemy_formation(const BattleOffer& battle, const BattleCombat& combat,
                          const ChainDisplay& chains,
                          std::optional<std::size_t> hovered,
                          std::optional<std::size_t> inspected)
{
    for (std::size_t index = 0; index < static_cast<std::size_t>(enemy_slot_count(battle)); ++index) {
        const UiRect slot = enemy_slot(battle, index);
        const int centre = slot.x + slot.width / 2;
        const bool occupied = index < battle.enemies.size();
        const bool alive = occupied && combat.enemy_stats(index).health > 0;
        const bool highlighted = index == hovered || index == inspected;
        draw_platform(centre, slot.width - 8, alive, highlighted);
        if (occupied) {
            const auto& enemy = battle.enemies[index];
            if (alive) {
                const int size = std::min(88, slot.width - 8);
                draw_battle_enemy(enemy, centre, Ground + 5, size);
                chains.draw(combat.enemy_actor_index(index), centre, Ground + 13 + size, slot.width);
            }
            draw_unit_stats(centre, slot.width, enemy.name, combat.enemy_stats(index),
                            highlighted ? Gold : alive ? Cream : Muted);
        }
    }
}

void draw_enemy_inspector(const BattleEnemy& enemy, const ContentRegistry* content,
                          int mouse_x, int mouse_y)
{
    fill({Inspector.x + 3, Inspector.y - 4, Inspector.width, Inspector.height}, {16, 23, 22});
    fill(Inspector, Gold);
    fill({Inspector.x + 1, Inspector.y + 1, Inspector.width - 2, Inspector.height - 2}, {27, 35, 33});
    Graphics::draw_ui_text(Inspector.x + 12, 589, enemy.name, Cream, 2);
    fill(CloseInspector, contains(CloseInspector, mouse_x, mouse_y) ? Colour{65, 56, 40} : ArenaWall);
    centred_text(CloseInspector.x + CloseInspector.width / 2, CloseInspector.y + 4, "X", Cream, 2);
    fill({Inspector.x + 12, 581, Inspector.width - 24, 1}, Border);
    const int board_height = std::min(78, 62 * enemy.grid.height);
    const auto resource = draw_battle_grid(enemy.grid,
                                          {Inspector.x + 12, 490 + (84 - board_height) / 2,
                                           Inspector.width - 24, board_height},
                                          mouse_x, mouse_y);
    if (resource && content) {
        if (const auto* definition = content->find_resource(*resource)) {
            draw_battle_loot_card(*definition, Inspector.x, Inspector.y - 79, Inspector.width);
        }
    }
}

const char* result_label(BattleResult result)
{
    switch (result) {
    case BattleResult::Victory: return "VICTORY";
    case BattleResult::Defeat: return "DEFEAT";
    case BattleResult::Stalemate: return "STALEMATE";
    }
    return "";
}

} // namespace

BattleScene::BattleScene() : SharedSceneHelpers("BATTLE") {}

void BattleScene::enter(const SceneContext& context)
{
    SharedSceneHelpers::enter(context);
    border_time = 0.0;
    mouse_x = mouse_y = -1;
    hovered_enemy.reset();
    pressed_enemy.reset();
    pressed_speed.reset();
    close_pressed = false;
}

SceneOutput BattleScene::update(const SceneInput& input)
{
    border_time += input.delta_time;
    mouse_x = input.mouse_x;
    mouse_y = input.mouse_y;
    hovered_enemy.reset();
    auto* state = scene_context().game_state;
    if (const auto* battle = state ? state->current_battle() : nullptr) {
        for (std::size_t index = 0; index < battle->enemies.size(); ++index) {
            if (contains(enemy_slot(*battle, index), mouse_x, mouse_y)) {
                hovered_enemy = index;
                break;
            }
        }
    }
    std::optional<std::size_t> hovered_speed;
    for (std::size_t index = 0; index < Speeds.size(); ++index) {
        if (contains(speed_control(index), mouse_x, mouse_y)) {
            hovered_speed = index;
            break;
        }
    }
    const bool over_close = inspected_enemy && contains(CloseInspector, mouse_x, mouse_y);
    if (input.left_mouse_pressed) {
        pressed_enemy = hovered_enemy;
        close_pressed = over_close;
        pressed_speed = hovered_speed;
    }
    if (input.left_mouse_released) {
        if (close_pressed && over_close) {
            inspected_enemy.reset();
        } else if (pressed_enemy && pressed_enemy == hovered_enemy) {
            inspected_enemy = inspected_enemy == hovered_enemy ? std::nullopt : hovered_enemy;
        }
        if (pressed_speed && pressed_speed == hovered_speed && speed != *pressed_speed) {
            speed = *pressed_speed;
            step_time = 0.0;
        }
        pressed_enemy.reset();
        pressed_speed.reset();
        close_pressed = false;
    }
    auto* combat = state ? state->combat() : nullptr;
    const auto* content = scene_context().content;
    if (!combat || !content || speed == 0) {
        return {};
    }
    pop_time_left = std::max(0.0, pop_time_left - input.delta_time);
    if (const auto result = combat->result()) {
        result_time += input.delta_time;
        if (result_time >= 1.0) {
            const bool won = *result == BattleResult::Victory;
            state->finish_battle(won);
            return {SceneAction::None, won ? SceneId::Loot : SceneId::GameOver};
        }
        return {};
    }

    const double interval = Speeds[speed].interval;
    if (interval == 0.0) {
        // Leave time to process input even when a long chain has no playback delay.
        pop_time_left = 0.0;
        for (int step = 0; step < 256 && !combat->result(); ++step) {
            combat->step(*content);
        }
    } else {
        step_time += input.delta_time;
        if (step_time >= interval) {
            combat->step(*content);
            const auto& action = combat->last_action();
            pop_time_left = action && action->outcome ? PopDuration : 0.0;
            step_time = 0.0;
        }
    }
    return {};
}

void BattleScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    fill({0, 0, width, height}, Background);
    const auto* state = scene_context().game_state;
    const auto* combat = state ? state->combat() : nullptr;
    Colour wall = ArenaWall;
    Colour floor = ArenaFloor;
    if (combat && combat->bloodlust()) {
        wall = {63, 34, 41};
        floor = {44, 25, 34};
    } else if (combat && combat->frenzy()) {
        wall = {58, 46, 32};
        floor = {41, 35, 28};
    }
    draw_workspace_frame({-ArenaOverhang, Arena.y, width + 2 * ArenaOverhang, Arena.height},
                         border_time, wall);
    const int floor_bottom = Arena.y + 22;
    fill({0, floor_bottom, width, Ground + 28 - floor_bottom}, floor);
    fill({0, Ground + 20, width, 1}, Border);
    fill({CentreLine - 1, DividerBottom, 3, DividerTop - DividerBottom}, {117, 86, 48});
    fill({CentreLine, DividerBottom, 1, DividerTop - DividerBottom}, Gold);
    fill({CentreLine - 3, DividerBottom, 7, 2}, Gold);
    fill({CentreLine - 3, DividerTop - 2, 7, 2}, Gold);
    centred_text((LeftEdge + CentreLine) / 2, Arena.y + Arena.height - 59, "YOUR TEAM", Muted, 2);
    centred_text((CentreLine + RightEdge) / 2, Arena.y + Arena.height - 59, "ENEMIES", Muted, 2);

    if (state && combat) {
        const auto* content = scene_context().content;
        const ChainDisplay chains{content ? combat->pending_outcomes(*content) :
                                           std::vector<std::vector<ResourceId>>{},
                                  combat->last_action(), pop_time_left, height};
        draw_player_formation(*state, *combat, chains);
        if (const auto* battle = state->current_battle()) {
            draw_enemy_formation(*battle, *combat, chains, hovered_enemy, inspected_enemy);
            if (inspected_enemy && *inspected_enemy < battle->enemies.size()) {
                draw_enemy_inspector(battle->enemies[*inspected_enemy], content, mouse_x, mouse_y);
            } else if (!battle->enemies.empty()) {
                centred_text((CentreLine + RightEdge) / 2, 610, "CLICK AN ENEMY TO INSPECT", Muted, 1);
            }
        }
        const auto area = "AREA " + std::to_string(state->area);
        Graphics::draw_ui_text(663, height - 67, area.c_str(), Gold, 2);
        std::string round = "ROUND " + std::to_string(combat->round());
        if (combat->bloodlust()) {
            round += "  BLOODLUST";
        } else if (combat->frenzy()) {
            round += "  FRENZY";
        }
        centred_text(width / 2, height - 67, round, Gold, 2);
        if (const auto result = combat->result()) {
            centred_text(width / 2, 116, result_label(*result), Gold, 2);
        } else if (const auto& action = combat->last_action()) {
            const auto* resource = content && action->outcome ? content->find_resource(*action->outcome) : nullptr;
            std::string detail = combat->enemy_actor(action->actor) ? "ENEMY  " : "TEAM  ";
            detail += resource ? resource->name : "ATTACK";
            if (action->frenzy_hit) {
                detail += "  1 FRENZY DAMAGE";
            }
            centred_text(width / 2, 116, detail, Cream, 2);
        }
    }

    Graphics::draw_ui_text(28, height - 72, "BATTLE", Cream, 4);
    Graphics::draw_ui_text(28, 65, "PLAY SPEED", Muted, 1);
    for (std::size_t index = 0; index < Speeds.size(); ++index) {
        const auto bounds = speed_control(index);
        const bool hovered = contains(bounds, mouse_x, mouse_y);
        fill(bounds, index == speed || hovered ? Gold : Border);
        fill({bounds.x + 1, bounds.y + 1, bounds.width - 2, bounds.height - 2},
             index == speed ? Colour{65, 56, 40} : ArenaWall);
        centred_text(bounds.x + bounds.width / 2, bounds.y + 17, Speeds[index].label, Cream, 2);
    }
}

} // namespace Rogu
