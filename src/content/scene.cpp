#include "scene.h"

namespace Rogu {

SceneDefinition SceneLoader::load_scene(const std::string& id) const
{
    // File-backed parsing will replace this test definition. Keeping the
    // loader boundary now means the rest of the game does not care where
    // authored content comes from.
    SceneDefinition definition;
    definition.id = id;
    definition.type = SceneType::Event;
    return definition;
}

SceneInstance SceneLoader::instantiate(const SceneDefinition& definition) const
{
    SceneInstance instance;
    instance.definition = &definition;
    return instance;
}

} // namespace Rogu
