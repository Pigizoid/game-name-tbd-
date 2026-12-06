#include "activation.h"

#include <cassert>

namespace Rogu {

void ActivationQueue::push(Activation activation)
{
    pending.push_back(activation);
}

bool ActivationQueue::empty() const
{
    return pending.empty();
}

std::size_t ActivationQueue::size() const
{
    return pending.size();
}

Activation ActivationQueue::pop()
{
    assert(!pending.empty());
    Activation activation = pending.front();
    pending.pop_front();
    return activation;
}

void ActivationQueue::clear()
{
    pending.clear();
}

} // namespace Rogu
