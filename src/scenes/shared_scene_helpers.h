#pragma once

#include "../presentation/scene.h"

#include <optional>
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

class SharedSceneHelpers : public Scene
{
public:
    explicit SharedSceneHelpers(const char* scene_title);

    void enter(const SceneContext& context) override;
    void leave() override;
    SceneOutput update(const SceneInput& input) override;

protected:
    using ButtonClick = void (*)(const SceneContext&);

    void add_button(const char* label, UiRect bounds,
                    std::optional<SceneId> destination = std::nullopt,
                    SceneAction action = SceneAction::None,
                    ButtonClick on_click = nullptr);
    void draw_buttons() const;

    const char* scene_title() const { return title; }

private:
    struct ButtonDefinition
    {
        const char* label;
        UiRect bounds;
        std::optional<SceneId> destination;
        SceneAction action;
        ButtonClick on_click;
    };

    const char* title;
    std::vector<ButtonDefinition> buttons;
    SceneContext context;
    int hovered_button_index = -1;
    int pressed_button_index = -1;
    bool mouse_down = false;
};

} // namespace Rogu
