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
constexpr int RoundLabelOffset = 67;
constexpr double PopDuration = 0.10;
constexpr double InactivePopDuration = 0.24;
constexpr double BurstDuration = 0.23;
constexpr double FlashDuration = 0.22;
constexpr double StatChangeDuration = 0.55;

constexpr UiRect fight_button(int width, int height)
{
    constexpr int button_width = 144;
    constexpr int button_height = 58;
    constexpr int round_label_height = 14;
    return {(width - button_width) / 2, height - RoundLabelOffset + (round_label_height - button_height) / 2,
            button_width, button_height};
}

constexpr UiRect inspector_bounds(bool enemy)
{
    return {enemy ? 482 : LeftEdge, 489, 278, 178};
}

constexpr UiRect close_inspector(UiRect panel)
{
    return {panel.x + panel.width - 32, panel.y + panel.height - 30, 22, 21};
}

int chain_icon_size(int slot_width)
{
    return std::min(28, slot_width - 6);
}

struct UnitBody
{
    UiRect bounds;
    int slot_width;

    int chain_bottom() const { return bounds.y + bounds.height + 8; }
    Graphics::Vec2 centre() const
    {
        return {bounds.x + bounds.width / 2.0, bounds.y + bounds.height / 2.0};
    }
    Graphics::Vec2 chain_origin() const
    {
        return {centre().x, chain_bottom() + chain_icon_size(slot_width) / 2.0};
    }
};

struct ChainDisplay
{
    std::vector<std::vector<ResourceId>> outcomes;
    std::optional<BattleStep> last_action;
    double pop_time_left;
    double pop_fade_duration;
    int screen_height;
    std::optional<std::size_t> flash_target;
    double flash_time_left;

    const BattleStep* popping_for(std::size_t actor) const
    {
        return pop_time_left > 0.0 && last_action && last_action->actor == actor ? &*last_action : nullptr;
    }

    double pop_strength() const
    {
        return pop_time_left > 0.0 ? std::min(1.0, pop_time_left / pop_fade_duration) : 0.0;
    }

    void draw(std::size_t actor, int centre, int bottom, int slot_width) const
    {
        if (actor >= outcomes.size() || slot_width < 22) {
            return;
        }
        const int size = chain_icon_size(slot_width);
        const int stride = size + 4;
        const int left = centre - size / 2;
        const auto* popping = popping_for(actor);
        const double remaining = popping ? pop_strength() : 0.0;
        if (popping) {
            const auto frame = last_action->inaction == BattleInaction::None
                                   ? BattleIconFrame::Highlighted : BattleIconFrame::Inactive;
            draw_battle_resource_icon(last_action->resource, left, bottom, size, frame, remaining);
        }
        int y = bottom + static_cast<int>(std::lround(stride * remaining));
        bool next = true;
        for (const auto resource : outcomes[actor]) {
            if (y >= screen_height) {
                break;
            }
            draw_battle_resource_icon(resource, left, y, size,
                                      next && !popping ? BattleIconFrame::Highlighted : BattleIconFrame::Normal);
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
constexpr std::size_t NormalSpeed = 2;
constexpr std::size_t FastSpeed = 3;
constexpr std::size_t FastPopsPerIncrease = 25;
constexpr double FastRateIncrease = 1.10;
constexpr int StepsPerFrame = 256;

UiRect speed_control(std::size_t index)
{
    return {148 + 126 * static_cast<int>(index), 47, 120, 48};
}

void fill(UiRect bounds, Colour colour)
{
    Graphics::draw_ui_rect(bounds.x, bounds.y, bounds.width, bounds.height, colour);
}

void draw_hit_flash(const UnitBody& body, std::size_t actor, const ChainDisplay& chains)
{
    if (actor != chains.flash_target || chains.flash_time_left <= 0.0) {
        return;
    }
    const auto& bounds = body.bounds;
    constexpr int padding = 5;
    constexpr int stroke = 2;
    const UiRect halo{bounds.x - padding, bounds.y - padding, bounds.width + 2 * padding,
                      bounds.height + 2 * padding};
    const double strength = chains.flash_time_left / FlashDuration;
    const Colour edge{Gold.r, Gold.g, Gold.b, strength};
    fill(halo, {Gold.r, Gold.g, Gold.b, strength * 0.20});
    fill({halo.x, halo.y, halo.width, stroke}, edge);
    fill({halo.x, halo.y + halo.height - stroke, halo.width, stroke}, edge);
    fill({halo.x, halo.y + stroke, stroke, halo.height - 2 * stroke}, edge);
    fill({halo.x + halo.width - stroke, halo.y + stroke, stroke, halo.height - 2 * stroke}, edge);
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

struct HoveredSocket
{
    ResourceId resource;
    int energy;
};

std::optional<HoveredSocket> draw_battle_grid(const PetGrid& grid, UiRect area,
                                             const BattleStep* popping, double flash,
                                             int mouse_x = -1, int mouse_y = -1)
{
    const int step = grid_step(grid, area);
    if (step < 4) {
        return {};
    }
    const int left = area.x + (area.width - grid.width * step) / 2;
    const int bottom = area.y;
    std::optional<HoveredSocket> hovered_resource;
    for (int row = 0; row < grid.height; ++row) {
        for (int column = 0; column < grid.width; ++column) {
            const GridPosition cell{column, row};
            const auto& tile = grid.at(cell);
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
            const double energy = std::clamp(tile->energy / double(Tile::EnergyPerRound), 0.0, 1.0);
            for (std::size_t index = 0; index < tile->sockets.size(); ++index) {
                const int socket_x = x + 2 + static_cast<int>(index % 2) * socket_step;
                const int socket_y = y + 2 + (1 - static_cast<int>(index / 2)) * socket_step;
                const UiRect socket{socket_x, socket_y, socket_size, socket_size};
                const auto resource = tile->sockets[index];
                if (!resource) {
                    fill(socket, {36, 46, 43});
                    continue;
                }
                const double opacity = energy > 0.0 ? 1.0 : 0.25;
                fill(socket, {32, 43, 39, opacity});
                const int energy_height = static_cast<int>(std::lround(socket.height * energy));
                if (energy_height > 0) {
                    fill({socket.x, socket.y, socket.width, energy_height}, {51, 70, 61});
                }
                if (socket_size >= ResourceGlyphSize) {
                    const int scale = socket_size >= 20 ? 2 : 1;
                    const int padding = (socket_size - ResourceGlyphSize * scale) / 2;
                    draw_resource_pixels(*resource, [&](int glyph_x, int glyph_y, Colour colour) {
                        colour.a = opacity;
                        fill({socket_x + padding + glyph_x * scale,
                              socket_y + padding + (ResourceGlyphSize - 1 - glyph_y) * scale,
                              scale, scale}, colour);
                    });
                }
                const bool hovered = contains(socket, mouse_x, mouse_y);
                const bool flashed = popping && popping->tile == cell && popping->socket == index;
                if (hovered) {
                    hovered_resource = HoveredSocket{*resource, tile->energy};
                }
                if (hovered || flashed) {
                    auto rim = flashed && popping->inaction != BattleInaction::None ? InactiveOutcomeColour : Gold;
                    rim.a = hovered ? 1.0 : flash;
                    fill({socket.x, socket.y, socket.width, 1}, rim);
                    fill({socket.x, socket.y + socket.height - 1, socket.width, 1}, rim);
                    fill({socket.x, socket.y + 1, 1, socket.height - 2}, rim);
                    fill({socket.x + socket.width - 1, socket.y + 1, 1, socket.height - 2}, rim);
                }
            }
        }
    }
    return hovered_resource;
}

struct StatColumn
{
    int x;
    int y;
    int scale;
};

StatColumn stat_column(int centre, int spacing)
{
    if (spacing >= 50) {
        return {centre - 18, Ground - 64, 2};
    }
    return {centre - 9, Ground - 52, spacing >= 26 ? 1 : 0};
}

void draw_unit_stats(int centre, int spacing, const char* name, const CombatStats& stats,
                     Colour label_colour = Cream)
{
    if (spacing >= static_cast<int>(std::string_view(name).size()) * 6) {
        centred_text(centre, Ground - 36, name, label_colour, 1);
    }
    const auto column = stat_column(centre, spacing);
    if (column.scale > 0) {
        draw_combat_stats(column.x, column.y, stats, HealthDisplay::Current, column.scale,
                          CombatStatLayout::Column);
    }
}

int player_spacing(const GameState& state)
{
    const auto slots = std::max(state.team_capacity, state.player_pets.size());
    const int right = CentreLine - FormationGap;
    return (right - LeftEdge) / static_cast<int>(std::max<std::size_t>(1, slots));
}

int player_centre(std::size_t slot, int spacing, double advance = 0.0)
{
    return CentreLine - FormationGap - spacing / 2 - static_cast<int>(slot) * spacing +
           static_cast<int>(std::lround(spacing * advance));
}

UnitBody player_body(const PetGrid& grid, int centre, int spacing)
{
    const int size = std::max(0, std::min(104, spacing - 12));
    const int step = grid_step(grid, {0, 0, size, size});
    const int width = grid.width * step;
    return {{centre - width / 2, Ground + 7, width, grid.height * step}, spacing};
}

std::string battle_pet_name(const PetState& pet)
{
    return pet.id == 1 ? "STARTER PET" : "PET " + std::to_string(pet.id);
}

void draw_player_formation(const GameState& state, const BattleCombat& combat,
                           const ChainDisplay& chains, double advance,
                           std::optional<std::size_t> hovered, std::optional<std::size_t> inspected)
{
    const auto slots = std::max(state.team_capacity, state.player_pets.size());
    const int spacing = player_spacing(state);
    if (spacing <= 0) {
        return;
    }
    for (std::size_t index = 0; index < slots; ++index) {
        draw_platform(player_centre(index, spacing), std::min(112, std::max(1, spacing - 8)), false);
    }
    for (std::size_t index = 0; index < slots; ++index) {
        const auto* pet = state.pet_at(index);
        if (!pet || combat.player_stats(index).health <= 0) {
            continue;
        }
        const int centre = player_centre(index, spacing, advance);
        const bool highlighted = hovered == index || inspected == index;
        draw_platform(centre, std::min(112, std::max(1, spacing - 8)), true, highlighted);
        const auto body = player_body(pet->grid, centre, spacing);
        draw_hit_flash(body, index, chains);
        draw_battle_grid(combat.unit_grid(index), body.bounds, chains.popping_for(index), chains.pop_strength());
        chains.draw(index, centre, body.chain_bottom(), spacing);
        const auto name = battle_pet_name(*pet);
        draw_unit_stats(centre, spacing, name.c_str(), combat.player_stats(index), highlighted ? Gold : Cream);
    }
}

int enemy_slot_count(const BattleOffer& battle)
{
    return std::max(3, static_cast<int>(battle.enemies.size()));
}

UiRect enemy_slot(const BattleOffer& battle, std::size_t index, double advance = 0.0)
{
    const int left = CentreLine + FormationGap;
    const int spacing = (RightEdge - left) / enemy_slot_count(battle);
    return {left + static_cast<int>(index) * spacing - static_cast<int>(std::lround(spacing * advance)),
            Ground - 118, spacing, 214};
}

UnitBody enemy_body(UiRect slot)
{
    const int size = std::max(0, std::min(88, slot.width - 8));
    return {{slot.x + slot.width / 2 - size / 2, Ground + 5, size, size}, slot.width};
}

std::optional<UnitBody> body_for_actor(const GameState& state, const BattleCombat& combat,
                                      std::size_t actor, double advance)
{
    if (combat.enemy_actor(actor)) {
        const auto* battle = state.current_battle();
        const auto slot = actor - combat.enemy_actor_index(0);
        if (battle && slot < battle->enemies.size()) {
            return enemy_body(enemy_slot(*battle, slot, advance));
        }
    } else if (const auto* pet = state.pet_at(actor)) {
        const int spacing = player_spacing(state);
        return player_body(pet->grid, player_centre(actor, spacing, advance), spacing);
    }
    return {};
}

void draw_enemy_formation(const BattleOffer& battle, const BattleCombat& combat,
                          const ChainDisplay& chains, double advance,
                          std::optional<std::size_t> hovered,
                          std::optional<std::size_t> inspected)
{
    for (std::size_t index = 0; index < static_cast<std::size_t>(enemy_slot_count(battle)); ++index) {
        const UiRect slot = enemy_slot(battle, index);
        draw_platform(slot.x + slot.width / 2, slot.width - 8, false);
    }
    for (std::size_t index = 0; index < battle.enemies.size(); ++index) {
        if (combat.enemy_stats(index).health <= 0) {
            continue;
        }
        const UiRect slot = enemy_slot(battle, index, advance);
        const int centre = slot.x + slot.width / 2;
        const auto actor = combat.enemy_actor_index(index);
        const bool highlighted = actor == hovered || actor == inspected;
        draw_platform(centre, slot.width - 8, true, highlighted);
        const auto& enemy = battle.enemies[index];
        const auto body = enemy_body(slot);
        draw_hit_flash(body, actor, chains);
        draw_battle_enemy(enemy, centre, Ground + 5, body.bounds.width);
        chains.draw(actor, centre, body.chain_bottom(), slot.width);
        draw_unit_stats(centre, slot.width, enemy.name, combat.enemy_stats(index), highlighted ? Gold : Cream);
    }
}

void draw_unit_inspector(const PetGrid& grid, std::string_view name, UiRect panel,
                         const ContentRegistry* content, const BattleStep* popping, double flash,
                         int mouse_x, int mouse_y)
{
    const auto close = close_inspector(panel);
    const int panel_top = panel.y + panel.height;
    fill({panel.x + 3, panel.y - 4, panel.width, panel.height}, {16, 23, 22});
    fill(panel, Gold);
    fill({panel.x + 1, panel.y + 1, panel.width - 2, panel.height - 2}, {27, 35, 33});
    Graphics::draw_ui_text(panel.x + 12, panel_top - 27, name.data(), Cream, 2);
    fill(close, contains(close, mouse_x, mouse_y) ? Colour{65, 56, 40} : ArenaWall);
    centred_text(close.x + close.width / 2, close.y + 4, "X", Cream, 2);
    fill({panel.x + 12, panel_top - 35, panel.width - 24, 1}, Border);
    const int available_height = panel.height - 43;
    const int board_height = std::min(available_height, 62 * grid.height);
    const auto socket = draw_battle_grid(grid,
                                        {panel.x + 12, panel.y + 4 + (available_height - board_height) / 2,
                                         panel.width - 24, board_height}, popping, flash, mouse_x, mouse_y);
    if (socket && content) {
        if (const auto* definition = content->find_resource(socket->resource)) {
            const int card_y = panel.y - 79;
            draw_battle_loot_card(*definition, panel.x, card_y, panel.width);
            const auto energy = "TILE ENERGY " + std::to_string(socket->energy) +
                                " / " + std::to_string(Tile::EnergyPerRound);
            Graphics::draw_ui_text(panel.x + 12, card_y + 6, energy.c_str(),
                                   socket->energy > 0 ? Gold : InactiveOutcomeColour, 1);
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

const char* inaction_label(BattleInaction inaction)
{
    switch (inaction) {
    case BattleInaction::FullHealth: return "FULL HP";
    case BattleInaction::NoTarget: return "NO TARGET";
    case BattleInaction::ZeroAttack: return "ZERO ATTACK";
    case BattleInaction::NoLinkedTile: return "NO TILE TO THE RIGHT";
    case BattleInaction::LinkedTileUnavailable: return "LINKED TILE DISABLED";
    case BattleInaction::NoLinkedOutcomes: return "NO LINKED OUTCOMES";
    case BattleInaction::NoEffect: return "NO EFFECT";
    case BattleInaction::None: return nullptr;
    }
    return nullptr;
}

} // namespace

BattleScene::BattleScene() : SharedSceneHelpers("BATTLE") {}

void BattleScene::FormationMotion::shift(std::size_t slots, bool animate)
{
    start = offset();
    target += slots;
    progress = animate ? 0.0 : 1.0;
}

void BattleScene::enter(const SceneContext& context)
{
    SharedSceneHelpers::enter(context);
    border_time = 0.0;
    mouse_x = mouse_y = -1;
    hovered_actor.reset();
    pressed_actor.reset();
    pressed_speed.reset();
    fight_pressed = false;
    close_pressed = false;
}

SceneOutput BattleScene::update(const SceneInput& input)
{
    border_time += input.delta_time;
    mouse_x = input.mouse_x;
    mouse_y = input.mouse_y;
    hovered_actor.reset();
    auto* state = scene_context().game_state;
    auto* combat = state ? state->combat() : nullptr;
    bool over_fight = false;
    if (combat && !started) {
        int width = 0, height = 0;
        Graphics::screen_size(width, height);
        over_fight = contains(fight_button(width, height), mouse_x, mouse_y);
    }
    if (combat && !over_fight) {
        const int spacing = player_spacing(*state);
        for (std::size_t index = 0; index < state->player_pets.size(); ++index) {
            const int centre = player_centre(index, spacing, formations[0].offset());
            if (state->pet_at(index) && combat->player_stats(index).health > 0 &&
                contains({centre - spacing / 2, Ground - 118, spacing, 236}, mouse_x, mouse_y)) {
                hovered_actor = index;
                break;
            }
        }
    }
    if (const auto* battle = state ? state->current_battle() : nullptr;
        battle && !hovered_actor && !over_fight) {
        for (std::size_t index = 0; index < battle->enemies.size(); ++index) {
            if (combat && combat->enemy_stats(index).health > 0 &&
                contains(enemy_slot(*battle, index, formations[1].offset()), mouse_x, mouse_y)) {
                hovered_actor = combat->enemy_actor_index(index);
                break;
            }
        }
    }
    std::optional<std::size_t> hovered_speed;
    if (started) {
        for (std::size_t index = 0; index < Speeds.size(); ++index) {
            if (contains(speed_control(index), mouse_x, mouse_y)) {
                hovered_speed = index;
                break;
            }
        }
    }
    const bool over_close = combat && inspected_actor &&
        contains(close_inspector(inspector_bounds(combat->enemy_actor(*inspected_actor))), mouse_x, mouse_y);
    if (input.left_mouse_pressed) {
        pressed_actor = hovered_actor;
        close_pressed = over_close;
        pressed_speed = hovered_speed;
        fight_pressed = over_fight;
    }
    if (input.left_mouse_released) {
        const bool start = fight_pressed && over_fight;
        if (close_pressed && over_close) {
            inspected_actor.reset();
        } else if (pressed_actor && pressed_actor == hovered_actor) {
            inspected_actor = inspected_actor == hovered_actor ? std::nullopt : hovered_actor;
        }
        if (pressed_speed && pressed_speed == hovered_speed && speed != *pressed_speed) {
            speed = *pressed_speed;
            if (speed == FastSpeed) {
                fast_pops = 0;
            }
        }
        pressed_actor.reset();
        pressed_speed.reset();
        fight_pressed = false;
        close_pressed = false;
        if (start) {
            started = true;
            speed = NormalSpeed;
            return {};
        }
    }
    const auto* content = scene_context().content;
    if (!combat || !content || !started || speed == 0) {
        return {};
    }
    pop_time_left = std::max(0.0, pop_time_left - input.delta_time);
    flash_time_left = std::max(0.0, flash_time_left - input.delta_time);
    for (auto& burst : bursts) {
        burst.time_left -= input.delta_time;
    }
    bursts.erase(std::remove_if(bursts.begin(), bursts.end(), [](const PopBurst& burst) {
        return burst.time_left <= 0.0;
    }), bursts.end());
    for (auto& change : stat_changes) {
        change.time_left -= input.delta_time;
    }
    stat_changes.erase(std::remove_if(stat_changes.begin(), stat_changes.end(), [](const StatChange& change) {
        return change.time_left <= 0.0;
    }), stat_changes.end());
    const double interval = Speeds[speed].interval;
    const bool fast = speed == FastSpeed;
    const auto fast_scale = [&] {
        return fast ? std::pow(1.0 / FastRateIncrease, fast_pops / FastPopsPerIncrease) : 1.0;
    };
    const double motion_interval = interval * fast_scale();
    for (auto& formation : formations) {
        formation.progress = motion_interval > 0.0
                             ? std::min(1.0, formation.progress + input.delta_time / motion_interval) : 1.0;
    }
    if (const auto result = combat->result()) {
        result_time += input.delta_time;
        if (result_time >= 1.0) {
            const bool won = *result == BattleResult::Victory;
            state->finish_battle(won);
            return {SceneAction::None, won ? SceneId::Loot : SceneId::GameOver};
        }
        return {};
    }

    const std::array old_fronts{combat->front_slot(false), combat->front_slot(true)};
    if (interval == 0.0) {
        // Leave time to process input even when a long chain has no playback delay.
        pop_time_left = 0.0;
        flash_time_left = 0.0;
        defeated_flash.reset();
        bursts.clear();
        stat_changes.clear();
        step_progress = 0.0;
        for (int step = 0; step < StepsPerFrame && !combat->result(); ++step) {
            combat->step(*content);
        }
    } else {
        double remaining_time = input.delta_time;
        const int step_limit = fast ? StepsPerFrame : 1;
        for (int step = 0; step < step_limit && !combat->result(); ++step) {
            const double time_scale = fast_scale();
            const double step_interval = interval * time_scale;
            const double time_to_step = step_interval * (1.0 - step_progress);
            if (remaining_time < time_to_step) {
                step_progress += remaining_time / step_interval;
                break;
            }
            remaining_time -= time_to_step;
            const auto arriving = combat->pending_impact();
            const auto previous = arriving ? combat->unit_stats(arriving->target) : CombatStats{};
            combat->step(*content);
            step_progress = 0.0;
            if (arriving) {
                flash_target = arriving->target;
                flash_time_left = FlashDuration;
                defeated_flash.reset();
                const auto target = arriving->target;
                const auto& stats = combat->unit_stats(target);
                const auto side = combat->enemy_actor(target);
                if (const auto body = body_for_actor(*state, *combat, target, formations[side].offset())) {
                    if (stats.health <= 0) {
                        defeated_flash = body->bounds;
                    }
                    const auto column = stat_column(static_cast<int>(std::lround(body->centre().x)), body->slot_width);
                    if (column.scale > 0) {
                        const std::array amounts{stats.health - previous.health, stats.attack - previous.attack,
                                                 stats.defence - previous.defence};
                        for (int row = 0; row < static_cast<int>(amounts.size()); ++row) {
                            if (amounts[row] != 0) {
                                stat_changes.push_back({column.x + (CombatStatIconSize + 7) * column.scale,
                                    column.y + (8 - row * CombatStatRowStep) * column.scale,
                                    amounts[row], body->slot_width >= 82 ? column.scale : 1, StatChangeDuration});
                            }
                        }
                    }
                }
            } else if (const auto& action = combat->last_action()) {
                if (fast) {
                    ++fast_pops;
                }
                pop_fade_duration = PopDuration * time_scale;
                pop_time_left = action->inaction == BattleInaction::None
                                    ? pop_fade_duration
                                    : std::min(InactivePopDuration * time_scale, step_interval);
                const auto body = body_for_actor(*state, *combat, action->actor,
                                                 formations[combat->enemy_actor(action->actor)].offset());
                const auto* visual = find_resource_visual(action->resource);
                if (body && visual) {
                    bursts.push_back({body->chain_origin(), body->bounds, visual->colour, BurstDuration});
                }
            }
        }
    }
    for (std::size_t side = 0; side < formations.size(); ++side) {
        const auto front = combat->front_slot(side != 0);
        if (front && old_fronts[side] && *front > *old_fronts[side]) {
            formations[side].shift(*front - *old_fronts[side], interval != 0.0);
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
    if (!combat || !inspected_actor || combat->enemy_actor(*inspected_actor)) {
        centred_text((LeftEdge + CentreLine) / 2, Arena.y + Arena.height - 59, "YOUR TEAM", Muted, 2);
    }
    if (!combat || !inspected_actor || !combat->enemy_actor(*inspected_actor)) {
        centred_text((CentreLine + RightEdge) / 2, Arena.y + Arena.height - 59, "ENEMIES", Muted, 2);
    }

    if (state && combat) {
        const auto* content = scene_context().content;
        const ChainDisplay chains{started && content ? combat->pending_chain(*content) :
                                           std::vector<std::vector<ResourceId>>{},
                                  combat->last_action(), pop_time_left, pop_fade_duration,
                                  height, flash_target, flash_time_left};
        if (defeated_flash && flash_target && flash_time_left > 0.0) {
            draw_hit_flash({*defeated_flash, 0}, *flash_target, chains);
        }
        draw_player_formation(*state, *combat, chains, formations[0].offset(), hovered_actor, inspected_actor);
        const auto* battle = state->current_battle();
        if (battle) {
            draw_enemy_formation(*battle, *combat, chains, formations[1].offset(), hovered_actor, inspected_actor);
        }
        if (inspected_actor) {
            const auto actor = *inspected_actor;
            const bool enemy = combat->enemy_actor(actor);
            const auto name = enemy ? battle->enemies[actor - combat->enemy_actor_index(0)].name
                                    : battle_pet_name(*state->pet_at(actor));
            draw_unit_inspector(combat->unit_grid(actor), name, inspector_bounds(enemy), content,
                                chains.popping_for(actor), chains.pop_strength(), mouse_x, mouse_y);
        } else {
            centred_text((LeftEdge + CentreLine) / 2, 610, "CLICK A PET TO INSPECT", Muted, 1);
            if (battle && !battle->enemies.empty()) {
                centred_text((CentreLine + RightEdge) / 2, 610, "CLICK AN ENEMY TO INSPECT", Muted, 1);
            }
        }
        constexpr std::array<Graphics::Vec2, 5> landing_points{{
            {0.27, 0.42}, {0.38, 0.54}, {0.50, 0.65}, {0.63, 0.51}, {0.73, 0.42}
        }};
        for (const auto& burst : bursts) {
            const double opacity = burst.time_left / BurstDuration;
            for (std::size_t i = 0; i < landing_points.size(); ++i) {
                const auto point = landing_points[i];
                const Graphics::Vec2 end{burst.body.x + burst.body.width * point.x,
                                         burst.body.y + burst.body.height * point.y};
                SceneParticle{burst.origin, end, burst.colour, i % 2 == 0 ? 3 : 4}.draw(1.0 - opacity, opacity);
            }
        }
        if (const auto& impact = combat->pending_impact()) {
            const auto source = body_for_actor(*state, *combat, impact->actor,
                                               formations[combat->enemy_actor(impact->actor)].offset());
            const auto target = body_for_actor(*state, *combat, impact->target,
                                               formations[combat->enemy_actor(impact->target)].offset());
            if (source && target) {
                SceneParticle{source->chain_origin(), target->centre(), Gold, 12,
                              SceneParticleShape::Cube}.draw(step_progress);
            }
        }
        for (const auto& change : stat_changes) {
            const double life = change.time_left / StatChangeDuration;
            const auto amount = (change.amount > 0 ? "+" : "") + std::to_string(change.amount);
            const int y = change.y + static_cast<int>(std::lround(12 * (1.0 - life)));
            auto colour = change.amount > 0 ? Colour{124, 211, 154} : InactiveOutcomeColour;
            colour.a = life;
            Graphics::draw_ui_text(change.x + 1, y - 1, amount.c_str(), {17, 22, 20, life}, change.scale);
            Graphics::draw_ui_text(change.x, y, amount.c_str(), colour, change.scale);
        }
        const auto area = "AREA " + std::to_string(state->area);
        Graphics::draw_ui_text(663, height - 67, area.c_str(), Gold, 2);
        if (started) {
            std::string round = "ROUND " + std::to_string(combat->round());
            if (combat->bloodlust()) {
                round += "  BLOODLUST";
            } else if (combat->frenzy()) {
                round += "  FRENZY";
            }
            centred_text(width / 2, height - RoundLabelOffset, round, Gold, 2);
        }
        if (const auto result = combat->result()) {
            centred_text(width / 2, 116, result_label(*result), Gold, 2);
        } else if (const auto& action = combat->last_action()) {
            const auto* resource = content ? content->find_resource(action->resource) : nullptr;
            std::string detail = combat->enemy_actor(action->actor) ? "ENEMY  " : "TEAM  ";
            detail += resource ? resource->name : "RESOURCE";
            const auto* reason = inaction_label(action->inaction);
            if (reason) {
                detail += "  ";
                detail += reason;
            }
            if (action->frenzy_hit) {
                detail += "  1 FRENZY DAMAGE";
            }
            centred_text(width / 2, 116, detail, reason ? InactiveOutcomeColour : Cream, 2);
        }
    }

    if (combat && !started) {
        const auto button = fight_button(width, height);
        const bool hovered = contains(button, mouse_x, mouse_y);
        fill({button.x + 3, button.y - 3, button.width, button.height}, {16, 23, 22});
        fill(button, Gold);
        fill({button.x + 2, button.y + 2, button.width - 4, button.height - 4},
             hovered && fight_pressed ? Colour{65, 48, 28} :
             hovered ? Colour{143, 100, 50} : Colour{104, 72, 36});
        centred_text(button.x + button.width / 2, button.y + (button.height - 28) / 2,
                      "FIGHT", Cream, 4);
    }
    Graphics::draw_ui_text(28, height - 72, "BATTLE", Cream, 4);
    Graphics::draw_ui_text(28, 65, "PLAY SPEED", Muted, 1);
    for (std::size_t index = 0; index < Speeds.size(); ++index) {
        const auto bounds = speed_control(index);
        const bool hovered = started && contains(bounds, mouse_x, mouse_y);
        fill(bounds, index == speed || hovered ? Gold : Border);
        fill({bounds.x + 1, bounds.y + 1, bounds.width - 2, bounds.height - 2},
             index == speed ? Colour{65, 56, 40} : ArenaWall);
        centred_text(bounds.x + bounds.width / 2, bounds.y + 17, Speeds[index].label,
                      started || index == speed ? Cream : Muted, 2);
    }
}

} // namespace Rogu
