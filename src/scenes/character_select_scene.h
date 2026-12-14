#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

class CharacterSelectScene final : public SharedSceneHelpers
{
public:
    CharacterSelectScene();
    void enter(const SceneContext& context) override;
    void leave() override;
    SceneOutput update(const SceneInput& input) override;
    void render() override;
    double transition_duration(SceneTransitionPhase phase) const override;
    void render_transition(SceneTransitionPhase phase, double progress) override;

private:
    void render_wardrobe(double openness);
    void draw_button(const char* label, const UiRect& bounds, ButtonState state) const override;

    Graphics::RenderList render_list;
    Graphics::InstanceId left_door = 0;
    Graphics::InstanceId right_door = 0;
    Graphics::InstanceId right_door_preview = 0;
    std::optional<Graphics::InstanceId> left_door_text;
    Graphics::InstanceId outfit = 0;
    Graphics::InstanceId departing_outfit = 0;

    std::size_t displayed_outfit = 0;
    std::size_t incoming_outfit = 0;
    double outfit_progress = 1.0;
    double rendered_outfit_progress = -1.0;
    int outfit_direction = 1;
    int requested_direction = 1;
    int hovered_door = 0;
    double door_focus = 0.0;
    double rendered_focus = 0.0;
    double rendered_openness = -1.0;
};

} // namespace Rogu
