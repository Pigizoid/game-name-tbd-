#pragma once

#include "../content/content_registry.h"
#include "../game/game_state.h"
#include "../../rogu_graphics.h"

#include <array>
#include <functional>
#include <map>
#include <memory>
#include <optional>

namespace Rogu {

enum class SceneId
{
    Title,
    CharacterSelect,
    Craft,
    BattleRouteSelection,
    EventRouteSelection,
    Battle,
    Loot,
    Event,
    Well,
    GameOver,
    Victory,
    Unlocks,
    Pause,
    TestCube
};

enum class SceneKey
{
    W, A, S, D, Z, X, U, H, J, K, Y, I, P, Escape,
    Count
};

struct SceneInput
{
    double delta_time = 0.0;
    int mouse_x = 0;
    int mouse_y = 0;
    bool left_mouse_pressed = false;
    bool left_mouse_down = false;
    bool left_mouse_released = false;
    std::array<bool, static_cast<std::size_t>(SceneKey::Count)> keys_down{};

    bool key_down(SceneKey key) const
    {
        return keys_down[static_cast<std::size_t>(key)];
    }
};

enum class SceneAction
{
    None,
    PlayRequested,
    SettingsRequested,
    BackRequested,
    QuitRequested
};

enum class SceneTransitionPolicy
{
    Recreate,
    Preserve
};

enum class SceneTransitionPhase
{
    Entry,
    Exit
};

struct SceneOutput
{
    SceneAction action = SceneAction::None;
    std::optional<SceneId> next_scene;
    SceneTransitionPolicy transition_policy = SceneTransitionPolicy::Recreate;
};

struct SceneContext
{
    GameState* game_state = nullptr;
    ContentRegistry* content = nullptr;
};

class Scene
{
public:
    virtual ~Scene() = default;

    virtual void enter(const SceneContext& context) = 0;
    virtual void leave() = 0;
    virtual SceneOutput update(const SceneInput& input) = 0;
    virtual void render() = 0;
    virtual double transition_duration(SceneTransitionPhase) const { return 0.0; }
    virtual void render_transition(SceneTransitionPhase, double) { render(); }
};

class SceneManager
{
public:
    using Factory = std::function<std::unique_ptr<Scene>()>;

    void register_scene(SceneId id, Factory factory);
    void start(SceneId id, const SceneContext& context);
    SceneOutput update(const SceneInput& input);
    void apply(const SceneOutput& output);
    void render();

private:
    struct Transition
    {
        SceneTransitionPhase phase;
        double duration;
        std::optional<SceneId> destination;
        double elapsed = 0.0;
    };

    void begin_transition(SceneTransitionPhase phase,
                          std::optional<SceneId> destination = std::nullopt);
    void switch_to(SceneId id, SceneTransitionPolicy policy);
    bool pause_enabled(SceneId id) const;

    SceneContext context;
    std::map<SceneId, Factory> factories;
    std::map<SceneId, std::unique_ptr<Scene>> preserved_scenes;
    std::unique_ptr<Scene> active_scene;
    std::optional<SceneId> active_id;
    std::optional<SceneId> paused_scene_id;
    std::optional<Transition> transition;
    bool pause_key_was_down = false;
};

} // namespace Rogu
