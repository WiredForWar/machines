#pragma once

#include "machgui/MenuContext/MenuScreen.hpp"

#include <memory>

class MachGuiStartupScreens;

namespace MachGui
{

class GameMenuContext;

std::unique_ptr<GameMenuContext> makeMenuContext(MachGuiStartupScreens& screens, MenuScreen context);

} // namespace MachGui
