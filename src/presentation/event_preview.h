#pragma once

#include "../game/types.h"
#include "../../rogu_graphics.h"
#include "event_prop_art.h"

namespace Rogu {

class ContentRegistry;

class EventPreview
{
public:
    void show(std::optional<EventId> event, const ContentRegistry* content, const std::vector<ResourceId>& inventory,
              const std::vector<ResourceId>& stored_resources = {});
    void update(double delta_time);
    void render(int width, int height) const;

private:
    struct ScrapPiece
    {
        Graphics::InstanceId instance;
        Graphics::Transform rest;
    };

    struct FilingCabinet
    {
        std::array<Graphics::InstanceId, EventPropArt::FilingDrawerCount> drawers{};
        std::size_t moving_drawer = 0;
        double start = 0.0;
        double duration = 0.0;
    };

    void update_campfire();
    void update_filing_cabinets();
    void update_quarry_pets();

    std::optional<EventId> active;
    Graphics::RenderList scene;
    std::array<Graphics::InstanceId, 2> floating_resources{};
    Graphics::InstanceId shutter{};
    Graphics::InstanceId peeking_pet{};
    Graphics::InstanceId trail_sign{};
    std::array<Graphics::InstanceId, 16> burrow_dust{};
    std::array<Graphics::InstanceId, 3> den_pets{};
    std::array<std::size_t, 3> den_trips{};
    std::array<Graphics::InstanceId, 6> quarry_pets{};
    std::array<Graphics::InstanceId, 5> flames{};
    std::array<Graphics::InstanceId, 24> embers{};
    std::array<FilingCabinet, 5> filing_cabinets{};
    std::vector<ScrapPiece> scrap;
    std::vector<Graphics::Mesh> pet_meshes;
    double time = 0.0;
    std::size_t falling_piece = 0;
    std::size_t peek_cycle = 0;
    std::size_t peek_kennel = 0;
};

} // namespace Rogu
