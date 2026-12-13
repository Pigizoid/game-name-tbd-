#include "scene.h"

#include <algorithm>
#include <stdexcept>

namespace Rogu {

void SceneManager::register_scene(SceneId id, Factory factory)
{
    factories[id] = std::move(factory);
}

void SceneManager::start(SceneId id, const SceneContext& scene_context)
{
    context = scene_context;
    transition.reset();
    switch_to(id, SceneTransitionPolicy::Recreate);
}

SceneOutput SceneManager::update(const SceneInput& input)
{
    if (!active_scene) {
        return {SceneAction::QuitRequested, std::nullopt,
                SceneTransitionPolicy::Recreate};
    }

    const bool pause_pressed = input.key_down(SceneKey::P) && !pause_key_was_down;
    pause_key_was_down = input.key_down(SceneKey::P);
    if (transition) {
        if (transition->elapsed < transition->duration) {
            transition->elapsed += input.delta_time;
        } else {
            const auto destination = transition->destination;
            transition.reset();
            if (destination) {
                switch_to(*destination, SceneTransitionPolicy::Recreate);
            }
        }
        return {};
    }

    if (pause_pressed && active_id == SceneId::Pause &&
        paused_scene_id.has_value()) {
        return {SceneAction::BackRequested, std::nullopt,
                SceneTransitionPolicy::Preserve};
    }
    if (pause_pressed && active_id.has_value() &&
        *active_id != SceneId::Pause && pause_enabled(*active_id)) {
        paused_scene_id = active_id;
        switch_to(SceneId::Pause, SceneTransitionPolicy::Preserve);
        return {};
    }

    return active_scene->update(input);
}

void SceneManager::apply(const SceneOutput& output)
{
    if (transition || output.action == SceneAction::QuitRequested) {
        return;
    }

    if (active_id == SceneId::Pause && output.action == SceneAction::BackRequested &&
        paused_scene_id.has_value()) {
        const SceneId resume_scene = *paused_scene_id;
        paused_scene_id.reset();
        switch_to(resume_scene, SceneTransitionPolicy::Preserve);
        return;
    }

    if (output.next_scene && output.next_scene != active_id) {
        if (output.transition_policy == SceneTransitionPolicy::Recreate) {
            begin_transition(SceneTransitionPhase::Exit, output.next_scene);
            if (transition) {
                return;
            }
        }
        switch_to(*output.next_scene, output.transition_policy);
    }
}

void SceneManager::render()
{
    if (transition) {
        const double progress = std::clamp(transition->elapsed / transition->duration, 0.0, 1.0);
        active_scene->render_transition(transition->phase, progress);
    } else if (active_scene) {
        active_scene->render();
    }
}

void SceneManager::begin_transition(SceneTransitionPhase phase, std::optional<SceneId> destination)
{
    const double duration = active_scene->transition_duration(phase);
    if (duration > 0.0) {
        transition = Transition{phase, duration, destination};
    }
}

void SceneManager::switch_to(SceneId id, SceneTransitionPolicy policy)
{
    if (active_id == id && active_scene) {
        return;
    }

    if (active_scene) {
        active_scene->leave();
        if (policy == SceneTransitionPolicy::Preserve && active_id.has_value()) {
            preserved_scenes[*active_id] = std::move(active_scene);
        } else {
            active_scene.reset();
        }
    }

    auto preserved = preserved_scenes.find(id);
    if (policy == SceneTransitionPolicy::Preserve && preserved != preserved_scenes.end()) {
        active_scene = std::move(preserved->second);
        preserved_scenes.erase(preserved);
    } else {
        const auto factory = factories.find(id);
        if (factory == factories.end()) {
            throw std::runtime_error("Scene has no registered factory");
        }
        active_scene = factory->second();
    }

    active_id = id;
    active_scene->enter(context);
    if (policy == SceneTransitionPolicy::Recreate) {
        begin_transition(SceneTransitionPhase::Entry);
    }
}

bool SceneManager::pause_enabled(SceneId id) const
{
    return id != SceneId::Title &&
           id != SceneId::CharacterSelect &&
           id != SceneId::Unlocks &&
           id != SceneId::GameOver &&
           id != SceneId::Victory &&
           id != SceneId::TestCube;
}

} // namespace Rogu
