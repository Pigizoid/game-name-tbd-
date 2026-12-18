#pragma once

#include "../game/types.h"
#include "../../rogu_graphics.h"
#include "event_prop_art.h"

namespace Rogu {

class ContentRegistry;
struct GameState;

class EventPreview
{
public:
    void show(std::optional<EventId> event, const ContentRegistry* content, const GameState* state = nullptr,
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

    struct BookPage
    {
        Graphics::Mesh left;
        Graphics::Mesh right;
    };

    void update_campfire();
    void update_filing_cabinets();
    void update_quarry_pets();
    void update_book();

    std::optional<EventId> active;
    Graphics::RenderList scene;
    std::array<Graphics::InstanceId, 2> floating_resources{};
    Graphics::InstanceId shutter{};
    Graphics::InstanceId peeking_pet{};
    Graphics::InstanceId trail_sign{};
    Graphics::InstanceId watch_tower_moon{};
    std::array<Graphics::InstanceId, 3> dealer_silhouettes{};
    Graphics::InstanceId banner_cloth{};
    std::array<Graphics::InstanceId, 10> musket_dust{};
    Graphics::InstanceId library_book{};
    Graphics::InstanceId spare_ghost{};
    std::array<Graphics::InstanceId, 18> spare_trail{};
    std::array<std::array<Graphics::InstanceId, 8>, 6> kiln_sparks{};
    std::array<Graphics::InstanceId, 3> clock_hands{};
    Graphics::Mesh ritual_circle;
    std::array<Graphics::InstanceId, 24> ritual_motes{};
    std::vector<BookPage> book_pages;
    Graphics::InstanceId book_left{};
    Graphics::InstanceId book_right{};
    Graphics::InstanceId book_turning_leaf{};
    std::size_t book_page = 0;
    std::size_t book_previous_page = 0;
    std::size_t book_turn_count = 0;
    std::array<Graphics::InstanceId, 3> mine_glows{};
    std::array<Graphics::InstanceId, 26> cemetery_motes{};
    Graphics::InstanceId shopkeeper{};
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
