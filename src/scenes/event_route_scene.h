#pragma once

#include "shared_scene_helpers.h"
#include "../presentation/event_preview.h"

namespace Rogu {

class EventRouteScene final : public SharedSceneHelpers
{
public:
    EventRouteScene();
    void enter(const SceneContext& context) override;
    SceneOutput update(const SceneInput& input) override;
    void render() override;

private:
    EventPreview preview;
    std::array<double, EventOffers{}.size()> offer_opacity{};
    int hovered = -1;
    int pressed = -1;
};

} // namespace Rogu
