#pragma once

#include <functional>

namespace MachGui
{

struct GameMenuActions
{
    std::function<void()> unload;
    std::function<void()> restart;
};

} // namespace MachGui
