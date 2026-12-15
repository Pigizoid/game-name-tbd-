#include "battle_route_scene.h"

#include "../presentation/battle_visuals.h"

namespace Rogu {

namespace {

using Graphics::Colour;

constexpr Colour Background{23, 30, 28};
constexpr Colour Panel{35, 45, 41};
constexpr Colour Inset{27, 35, 33};
constexpr Colour Border{88, 105, 95};
constexpr Colour Cream{240, 224, 187};
constexpr Colour Gold{221, 170, 98};
constexpr Colour Muted{169, 181, 164};
constexpr Colour Selected{65, 56, 40};

constexpr UiRect Preview{28, 130, 514, 558};
constexpr UiRect Actions{62, 550, 446, 39};
constexpr std::array<UiRect, 5> Controls{{{562, 538, 210, 104}, {562, 416, 210, 104},
                                         {562, 294, 210, 104}, {28, 47, 180, 48},
                                         {562, 47, 210, 48}}};
constexpr int Back = 3;
constexpr int Fight = 4;

void fill(UiRect bounds, Colour colour)
{
    Graphics::draw_ui_rect(bounds.x, bounds.y, bounds.width, bounds.height, colour);
}

void frame(UiRect bounds, Colour edge, Colour inside, int weight = 1)
{
    fill(bounds, edge);
    fill({bounds.x + weight, bounds.y + weight,
          bounds.width - weight * 2, bounds.height - weight * 2}, inside);
}

bool contains(UiRect bounds, int x, int y)
{
    return x >= bounds.x && x < bounds.x + bounds.width &&
           y >= bounds.y && y < bounds.y + bounds.height;
}

UiRect enemy_bounds(std::size_t index, std::size_t count)
{
    const int spacing = std::min(150, 474 / static_cast<int>(count));
    const int centre = Preview.x + Preview.width / 2 + static_cast<int>(index) * spacing
                       - (static_cast<int>(count) - 1) * spacing / 2;
    const int width = spacing - 14;
    return {centre - width / 2, 350, width, 145};
}

const char* trigger_label(const ResourceDefinition& trigger)
{
    switch (trigger.id) {
    case StarterResource::TurnStart: return "WHEN TURN STARTS";
    case StarterResource::WhenHit: return "WHEN HIT";
    default: return trigger.name.c_str();
    }
}

void draw_arrow(int x, int y, Colour colour)
{
    fill({x, y - 1, 10, 2}, colour);
    draw_enemy_triangle({{{double(x + 7), double(y - 4)}, {double(x + 14), double(y)},
                          {double(x + 7), double(y + 4)}}}, colour);
}

void draw_actions(const BattleEnemy& enemy, const ContentRegistry& content)
{
    const int height = 44 * static_cast<int>(enemy.grid.cells.size()) + 18;
    const UiRect popup{Actions.x, Actions.y - height - 4, Actions.width, height};
    frame(popup, Gold, Inset);
    int y = popup.y + popup.height - 25;
    for (const auto& tile : enemy.grid.cells) {
        if (!tile || !tile->sockets.front()) {
            continue;
        }
        const auto* trigger = content.find_resource(*tile->sockets.front());
        if (!trigger) {
            continue;
        }
        Graphics::draw_ui_text(popup.x + 12, y, trigger_label(*trigger), Gold, 2);
        std::string outcomes;
        for (std::size_t i = 1; i < tile->sockets.size(); ++i) {
            const auto socket = tile->sockets[i];
            const auto* outcome = socket ? content.find_resource(*socket) : nullptr;
            if (outcome) {
                if (!outcomes.empty()) {
                    outcomes += ", ";
                }
                outcomes += outcome->name;
            }
        }
        const int scale = outcomes.size() <= 34 ? 2 : 1;
        draw_arrow(popup.x + 12, y - 13, Gold);
        Graphics::draw_ui_text(popup.x + 33, y - 19, outcomes.c_str(), Cream, scale);
        y -= 44;
    }
}

void draw_offer(const BattleOffer& offer, std::size_t inspected, const ContentRegistry& content,
                int mouse_x, int mouse_y)
{
    const auto& enemy = offer.enemies[inspected];
    const auto stats = "HP " + std::to_string(enemy.stats.max_health) +
                       "   ATK " + std::to_string(enemy.stats.attack) +
                       "   DEF " + std::to_string(enemy.stats.defence);
    frame({48, 537, 474, 131}, Border, Inset);
    Graphics::draw_ui_text(62, 629, enemy.name, Cream, 3);
    Graphics::draw_ui_text(62, 601, stats.c_str(), Gold, 2);
    const bool showing_actions = contains(Actions, mouse_x, mouse_y);
    frame(Actions, showing_actions ? Gold : Border, showing_actions ? Selected : Panel);
    const auto actions = "ACTIONS (" + std::to_string(enemy.grid.cells.size()) + ")";
    Graphics::draw_ui_text(74, 562, actions.c_str(), Cream, 2);
    Graphics::draw_ui_text(418, 565, "HOVER TO VIEW", Muted, 1);

    Graphics::draw_ui_text(48, 509, "ENEMY LINEUP", Muted, 2);
    for (std::size_t i = 0; i < offer.enemies.size(); ++i) {
        const auto bounds = enemy_bounds(i, offer.enemies.size());
        const bool active = i == inspected;
        frame(bounds, active ? Gold : Border, active ? Selected : Inset, active ? 2 : 1);
        draw_battle_enemy(offer.enemies[i], bounds.x + bounds.width / 2, bounds.y + 35,
                          std::min(100, bounds.width - 16));
        const int scale = bounds.width >= 100 ? 2 : 1;
        Graphics::draw_ui_text(bounds.x + 9, bounds.y + 13, offer.enemies[i].name, Cream, scale);
    }
    Graphics::draw_ui_text(48, 330, "HOVER AN ENEMY TO INSPECT", Muted, 1);
    fill({48, 312, 474, 1}, Border);

    Graphics::draw_ui_text(48, 279, "GUARANTEED LOOT", Gold, 2);
    Graphics::draw_ui_text(410, 281, enemy.name, Muted, 2);
    const ResourceDefinition* hovered_loot = nullptr;
    for (std::size_t i = 0; i < enemy.guaranteed_loot.size(); ++i) {
        const int x = 48 + static_cast<int>(i) * BattleLootStep;
        constexpr int y = 220;
        const auto resource = enemy.guaranteed_loot[i];
        const bool over = contains({x, y, BattleLootSquare, BattleLootSquare}, mouse_x, mouse_y);
        draw_battle_loot(resource, x, y, over);
        if (over) {
            hovered_loot = content.find_resource(resource);
        }
    }
    if (enemy.guaranteed_loot.empty()) {
        Graphics::draw_ui_text(48, 236, "NO GUARANTEED DROPS", Muted, 2);
    }
    if (hovered_loot) {
        draw_battle_loot_card(*hovered_loot, 48, 138);
    }
    if (showing_actions) {
        draw_actions(enemy, content);
    }
}

} // namespace

BattleRouteScene::BattleRouteScene()
    : SharedSceneHelpers("CHOOSE A BATTLE", "fade-black", "fade-black")
{
}

void BattleRouteScene::enter(const SceneContext& context)
{
    SharedSceneHelpers::enter(context);
    selected = inspected_enemy = 0;
    hovered = pressed = -1;
    mouse_x = mouse_y = -1;
    if (context.game_state && context.content) {
        context.game_state->prepare_battle_offers(*context.content);
    }
}

SceneOutput BattleRouteScene::update(const SceneInput& input)
{
    auto* state = scene_context().game_state;
    mouse_x = input.mouse_x;
    mouse_y = input.mouse_y;
    hovered = -1;
    for (std::size_t i = 0; i < Controls.size(); ++i) {
        if (contains(Controls[i], input.mouse_x, input.mouse_y)) {
            hovered = static_cast<int>(i);
            break;
        }
    }
    if (state && state->battle_offers()) {
        const auto& enemies = (*state->battle_offers())[selected].enemies;
        for (std::size_t i = 0; i < enemies.size(); ++i) {
            if (contains(enemy_bounds(i, enemies.size()), input.mouse_x, input.mouse_y)) {
                inspected_enemy = i;
                break;
            }
        }
    }
    if (input.left_mouse_pressed) {
        pressed = hovered;
    }
    if (!input.left_mouse_released) {
        return {};
    }
    const int clicked = pressed == hovered ? pressed : -1;
    pressed = -1;
    if (clicked == Back) {
        return {SceneAction::BackRequested, SceneId::Craft};
    }
    if (clicked == Fight && state && state->choose_battle(selected)) {
        return {SceneAction::None, SceneId::Battle};
    }
    if (clicked >= 0 && clicked < Back && state && state->battle_offers()) {
        selected = static_cast<std::size_t>(clicked);
        inspected_enemy = 0;
    }
    return {};
}

void BattleRouteScene::render()
{
    const auto& context = scene_context();
    const auto* state = context.game_state;
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    fill({0, 0, width, height}, Background);
    Graphics::draw_ui_text(28, 728, scene_title(), Cream, 4);
    if (state) {
        const auto area = "AREA " + std::to_string(state->area);
        Graphics::draw_ui_text(664, 732, area.c_str(), Gold, 2);
    }
    frame(Preview, Border, Panel);
    Graphics::draw_ui_text(562, 661, "BATTLE ROUTES", Gold, 2);
    if (state && state->battle_offers() && context.content) {
        const auto& offers = *state->battle_offers();
        draw_offer(offers[selected], inspected_enemy, *context.content, mouse_x, mouse_y);
        for (std::size_t i = 0; i < offers.size(); ++i) {
            const auto bounds = Controls[i];
            const bool active = i == selected;
            const bool over = static_cast<int>(i) == hovered;
            const bool down = over && hovered == pressed;
            frame(bounds, active || over ? Gold : Border, down ? Inset : active ? Selected : Panel,
                  active ? 2 : 1);
            const auto label = "BATTLE " + std::to_string(i + 1);
            const auto count = offers[i].enemies.size();
            const auto lineup = std::to_string(count) + (count == 1 ? " ENEMY" : " ENEMIES");
            Graphics::draw_ui_text(bounds.x + 15, bounds.y + 65, label.c_str(), Cream, 3);
            Graphics::draw_ui_text(bounds.x + 15, bounds.y + 35, lineup.c_str(), Muted, 2);
            if (active) {
                Graphics::draw_ui_text(bounds.x + 15, bounds.y + 12, "SELECTED", Gold, 1);
            }
        }
    } else {
        Graphics::draw_ui_text(48, 592, "NO BATTLES AVAILABLE", Muted, 2);
    }
    frame(Controls[Back], hovered == Back ? Gold : Border,
          pressed == Back && hovered == Back ? Inset : Panel);
    Graphics::draw_ui_text(42, 63, "BACK TO CRAFT", Cream, 2);
    if (state && state->battle_offers()) {
        frame(Controls[Fight], Gold, pressed == Fight && hovered == Fight ? Inset :
              hovered == Fight ? Colour{117, 86, 48} : Selected, 2);
        Graphics::draw_ui_text(600, 62, "FIGHT", Cream, 3);
        draw_arrow(715, 71, Gold);
    }
}

} // namespace Rogu
