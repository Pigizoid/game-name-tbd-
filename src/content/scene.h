#pragma once

#include "../game/types.h"

#include <string>
#include <vector>

namespace Rogu {

enum class SceneType
{
    Craft,
    Event,
    Battle,
    Loot,
    Well
};

struct SceneDefinition
{
    std::string id;
    SceneType type = SceneType::Event;
    std::vector<ResourceId> available_resources;
};

struct SceneInstance
{
    const SceneDefinition* definition = nullptr;
    bool complete = false;
};

class SceneLoader
{
public:
    SceneDefinition load_scene(const std::string& id) const;
    SceneInstance instantiate(const SceneDefinition& definition) const;
};

} // namespace Rogu
