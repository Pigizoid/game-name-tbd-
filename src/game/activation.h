#pragma once

#include "types.h"

#include <deque>

namespace Rogu {

enum class ActivationCause
{
    Direct,
    Event,
    Chain
};

struct Activation
{
    PetId pet = 0;
    GridPosition tile;
    ActivationCause cause = ActivationCause::Direct;
    std::optional<ResourceId> trigger;
    std::size_t trigger_socket = 0;
};

class ActivationQueue
{
public:
    void push(Activation activation);
    bool empty() const;
    std::size_t size() const;
    const std::deque<Activation>& entries() const { return pending; }
    Activation pop();
    void clear();

private:
    std::deque<Activation> pending;
};

} // namespace Rogu
