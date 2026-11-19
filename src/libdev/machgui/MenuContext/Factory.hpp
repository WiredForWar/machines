#pragma once

#include "machgui/StartupScreens.hpp"

#include <memory>

namespace MachGui
{

std::unique_ptr<GameMenuContext> makeMenuContext(MachGuiStartupScreens& screens, MachGuiStartupScreens::Context context);

} // namespace MachGui
