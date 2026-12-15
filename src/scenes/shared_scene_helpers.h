#pragma once

#include "../presentation/scene.h"

#include <optional>
#include <string_view>
#include <vector>

namespace Rogu {

// UI pixels measured from the bottom-left of the viewport.
struct UiRect
{
    int x;
    int y;
    int width;
    int height;
};

enum class SceneParticleShape { Square, Cube };

struct SceneParticle
{
    Graphics::Vec2 origin;
    Graphics::Vec2 destination;
    Graphics::Colour colour;
    int size;
    SceneParticleShape shape = SceneParticleShape::Square;

    void draw(double progress, double opacity = 1.0) const;
};

class SharedSceneHelpers : public Scene
{
public:
    explicit SharedSceneHelpers(const char* scene_title,
                                std::string_view entry_slug = {},
                                std::string_view exit_slug = {});

    void enter(const SceneContext& context) override;
    void leave() override;
    SceneOutput update(const SceneInput& input) override;
    double transition_duration(SceneTransitionPhase phase) const override;
    void render_transition(SceneTransitionPhase phase, double progress) override;

protected:
    using ButtonClick = void (*)(const SceneContext&);

    enum class ButtonState
    {
        Idle,
        Hovered,
        Pressed
    };

    void add_button(const char* label, UiRect bounds,
                    std::optional<SceneId> destination = std::nullopt,
                    SceneAction action = SceneAction::None,
                    ButtonClick on_click = nullptr);
    void draw_buttons() const;
    virtual void draw_button(const char* label, const UiRect& bounds, ButtonState state) const;
    void draw_transition_overlay(SceneTransitionPhase phase, double progress) const;
    static void draw_workspace_frame(UiRect bounds, double time, Graphics::Colour surface,
                                     std::optional<UiRect> connected_button = std::nullopt);

    const char* scene_title() const { return title; }
    const SceneContext& scene_context() const { return context; }

private:
    enum class TransitionEffect
    {
        None,
        FadeBlack
    };

    static TransitionEffect transition_effect(std::string_view slug);
    TransitionEffect transition_effect(SceneTransitionPhase phase) const;

    struct ButtonDefinition
    {
        const char* label;
        UiRect bounds;
        std::optional<SceneId> destination;
        SceneAction action;
        ButtonClick on_click;
    };

    const char* title;
    TransitionEffect entry_effect;
    TransitionEffect exit_effect;
    std::vector<ButtonDefinition> buttons;
    SceneContext context;
    int hovered_button_index = -1;
    int pressed_button_index = -1;
    bool mouse_down = false;
};

} // namespace Rogu
