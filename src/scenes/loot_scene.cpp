#include "loot_scene.h"

#include "../presentation/battle_visuals.h"

#include <algorithm>
#include <cmath>

namespace Rogu {

namespace {

constexpr UiRect ChooseEventBounds{260, 101, 280, 60};
constexpr UiRect RevealAllBounds{554, 101, 206, 60};
constexpr UiRect LootCardBounds{40, 76, 720, 188};
constexpr Graphics::Colour Cream{240, 224, 187};
constexpr Graphics::Colour Gold{221, 170, 98};
constexpr double FirstRevealTime = 0.12;
constexpr double InitialRevealGap = 0.5;
constexpr double MinimumRevealGap = 0.05;
constexpr double RevealGapMultiplier = 0.9;
constexpr double BurstDuration = 0.24;

const BattleOffer* loot_battle(const SceneContext& context)
{
    const auto* state = context.game_state;
    return state && state->phase == GamePhase::Loot ? state->current_battle() : nullptr;
}

bool contains(UiRect bounds, int x, int y)
{
    return x >= bounds.x && x < bounds.x + bounds.width &&
           y >= bounds.y && y < bounds.y + bounds.height;
}

void draw_reward(ResourceId item, int x, int y, double age, bool hovered, bool bonus)
{
    if (age >= BurstDuration) {
        draw_battle_loot(item, x, y, hovered);
        return;
    }

    constexpr double PopPeakTime = 0.075;
    constexpr double PopSettleTime = 0.16;
    constexpr double PeakScale = 1.13;
    const double settle = std::clamp((age - PopPeakTime) / (PopSettleTime - PopPeakTime), 0.0, 1.0);
    const double grow = std::min(age / PopPeakTime, 1.0);
    const double scale = 0.42 + (PeakScale - 0.42) * grow - (PeakScale - 1.0) * settle;
    const int size = static_cast<int>(std::lround(BattleLootSquare * scale));
    const int offset = (BattleLootSquare - size) / 2;
    const auto frame = hovered ? BattleIconFrame::Highlighted : BattleIconFrame::Normal;
    draw_battle_resource_icon(item, x + offset, y + offset, size, frame);

    const auto colour = bonus ? Graphics::Colour{255, 216, 115} : Graphics::Colour{201, 178, 133};
    const int particle_count = bonus ? 10 : 8;
    const double progress = age / BurstDuration;
    const double opacity = (1.0 - progress) * (bonus ? 1.0 : 0.8);
    const double travel = 1.0 - (1.0 - progress) * (1.0 - progress);
    const double centre_x = x + BattleLootSquare / 2.0;
    const double centre_y = y + BattleLootSquare / 2.0;
    constexpr double FullTurn = 6.283185307179586;
    for (int i = 0; i < particle_count; ++i) {
        const double angle = FullTurn * (i + 0.5) / particle_count;
        const double dx = std::cos(angle);
        const double dy = std::sin(angle);
        const double outer_radius = (bonus ? 34.0 : 30.0) + 2.0 * (i % 2);
        const SceneParticle particle{{centre_x + dx * 15.0, centre_y + dy * 15.0},
                                     {centre_x + dx * outer_radius, centre_y + dy * outer_radius},
                                     colour, bonus ? 4 : 3};
        particle.draw(travel, opacity);
    }
}

} // namespace

LootScene::LootScene()
    : SharedSceneHelpers("LOOT / BATTLE RESULTS")
{
    add_button("CHOOSE EVENT", ChooseEventBounds, SceneId::EventRouteSelection);
}

void LootScene::enter(const SceneContext& context)
{
    SharedSceneHelpers::enter(context);
    mouse_x = mouse_y = -1;
    reveal_all_pressed = false;

    const auto* battle = loot_battle(context);
    // Resuming from Pause re-enters the same scene, so keep its timeline.
    if (!battle || !reward_reveal_times.empty()) {
        return;
    }
    double next_reveal = FirstRevealTime;
    double gap = InitialRevealGap;
    for (const auto& enemy : battle->enemies) {
        const auto count = enemy.guaranteed_loot.size() + enemy.bonus_loot.size();
        for (std::size_t i = 0; i < count; ++i) {
            reward_reveal_times.push_back(next_reveal);
            next_reveal += gap;
            gap = std::max(MinimumRevealGap, gap * RevealGapMultiplier);
        }
    }
    if (!reward_reveal_times.empty()) {
        reveal_end = reward_reveal_times.back() + BurstDuration;
    }
}

SceneOutput LootScene::update(const SceneInput& input)
{
    mouse_x = input.mouse_x;
    mouse_y = input.mouse_y;
    if (revealing()) {
        const bool over_reveal_all = contains(RevealAllBounds, mouse_x, mouse_y);
        if (input.left_mouse_pressed) {
            reveal_all_pressed = over_reveal_all;
        }
        if (input.left_mouse_released) {
            if (reveal_all_pressed && over_reveal_all) {
                reveal_time = reveal_end;
            }
            reveal_all_pressed = false;
        }
        reveal_time = std::min(reveal_end, reveal_time + input.delta_time);
    }
    return SharedSceneHelpers::update(input);
}

void LootScene::render()
{
    int width = 0, height = 0;
    Graphics::screen_size(width, height);
    Graphics::draw_ui_rect(0, 0, width, height, {34, 30, 26});
    Graphics::draw_ui_text(40, height - 75, "BATTLE LOOT", Cream, 5);
    const auto& context = scene_context();
    const auto* battle = loot_battle(context);
    if (battle) {
        constexpr int GuaranteedX = 160;
        constexpr int BonusX = 470;
        constexpr Graphics::Colour Muted{169, 181, 164};
        Graphics::draw_ui_text(46, 656, "ENEMY", Muted, 2);
        Graphics::draw_ui_text(GuaranteedX, 656, "GUARANTEED", Gold, 2);
        Graphics::draw_ui_text(BonusX, 656, "BONUS", Gold, 2);
        int y = 584;
        std::size_t reward_index = 0;
        const ResourceDefinition* hovered_loot = nullptr;
        const auto draw_rewards = [&](const std::vector<ResourceId>& items, int x, bool bonus) {
            for (const auto item : items) {
                const double age = reveal_time - reward_reveal_times[reward_index++];
                if (age >= 0.0) {
                    const bool hovered = contains({x, y, BattleLootSquare, BattleLootSquare}, mouse_x, mouse_y);
                    draw_reward(item, x, y, revealing() ? age : BurstDuration, hovered, bonus);
                    if (hovered && context.content) {
                        hovered_loot = context.content->find_resource(item);
                    }
                }
                x += BattleLootStep;
            }
        };
        for (const auto& enemy : battle->enemies) {
            Graphics::draw_ui_rect(40, y - 8, 720, 62, {55, 48, 37});
            Graphics::draw_ui_text(46, y + 16, enemy.name, Cream, 2);
            draw_rewards(enemy.guaranteed_loot, GuaranteedX, false);
            draw_rewards(enemy.bonus_loot, BonusX, true);
            if (enemy.guaranteed_loot.empty()) {
                Graphics::draw_ui_text(GuaranteedX, y + 18, "NONE", Muted, 1);
            }
            if (enemy.bonus_loot.empty() && !revealing()) {
                Graphics::draw_ui_text(BonusX, y + 18, "NONE", Muted, 1);
            }
            y -= 75;
        }
        if (hovered_loot) {
            const auto& card = LootCardBounds;
            Graphics::draw_ui_rect(card.x + 4, card.y - 5, card.width, card.height, {20, 17, 15});
            draw_battle_loot_card(*hovered_loot, card.x, card.y, card.width, card.height);
            return;
        }
    }
    draw_buttons();
    if (revealing()) {
        auto button_state = ButtonState::Idle;
        if (contains(RevealAllBounds, mouse_x, mouse_y)) {
            button_state = reveal_all_pressed ? ButtonState::Pressed : ButtonState::Hovered;
        }
        draw_button("REVEAL ALL", RevealAllBounds, button_state);
    }
}

void LootScene::draw_button(const char* label, const UiRect& bounds, ButtonState state) const
{
    const bool primary = bounds.x == ChooseEventBounds.x;
    auto surface = primary ? Graphics::Colour{107, 65, 42} : Graphics::Colour{51, 47, 37};
    if (state == ButtonState::Hovered) {
        surface = primary ? Graphics::Colour{139, 87, 51} : Graphics::Colour{70, 61, 44};
    } else if (state == ButtonState::Pressed) {
        surface = primary ? Graphics::Colour{79, 48, 34} : Graphics::Colour{39, 35, 29};
    }

    const int x = bounds.x;
    const int y = bounds.y;
    const int w = bounds.width;
    const int h = bounds.height;
    const int centre_y = y + h / 2;
    Graphics::draw_ui_rect(x + 3, y - 4, w, h, {21, 17, 14});
    const auto edge = primary || state != ButtonState::Idle ? Gold : Graphics::Colour{150, 124, 84};
    Graphics::draw_ui_rect(x, y, w, h, edge);
    Graphics::draw_ui_rect(x + 2, y + 2, w - 4, h - 4, surface);
    Graphics::draw_ui_rect(x + 4, y + h - 5, w - 8, 1, {238, 197, 135, 0.38});
    Graphics::draw_ui_rect(x + 4, y + 4, w - 8, 2, {21, 17, 14, 0.36});

    if (primary) {
        Graphics::draw_ui_text(x + 20, centre_y - 10, label, Cream, 3);
        const double tip = x + w - 15.0;
        const double arrow_y = centre_y;
        Graphics::draw_ui_rect(x + w - 35, centre_y - 1, 12, 3, Cream);
        draw_ui_triangle({tip - 10, arrow_y - 8}, {tip, arrow_y}, {tip - 10, arrow_y + 8}, Cream);
    } else {
        const int spark_x = x + 26;
        Graphics::draw_ui_rect(spark_x - 1, centre_y - 8, 3, 17, edge);
        Graphics::draw_ui_rect(spark_x - 8, centre_y - 1, 17, 3, edge);
        Graphics::draw_ui_text(x + 49, centre_y - 7, label, Cream, 2);
    }
}

} // namespace Rogu
