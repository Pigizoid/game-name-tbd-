#pragma once

#include "shared_scene_helpers.h"

namespace Rogu {

enum class CraftInventory { Resources, Pets, Trinkets };

class CraftScene final : public SharedSceneHelpers
{
public:
    CraftScene();
    void enter(const SceneContext& context) override;
    SceneOutput update(const SceneInput& input) override;
    void render() override;

private:
    using DragItem = std::variant<ResourceLocation, PetLocation, TrinketLocation>;
    void draw_button(const char* label, const UiRect& bounds, ButtonState state) const override;

    int mouse_x = -1;
    int mouse_y = -1;
    int press_x = 0;
    int press_y = 0;
    double border_time = 0.0;
    CraftInventory inventory = CraftInventory::Resources;
    std::size_t inventory_page = 0;
    std::optional<std::size_t> focused_pet;
    double zoom = 0.0;
    bool opening_pet = false;
    std::optional<DragItem> held_item;
    bool dragging = false;
};

} // namespace Rogu
