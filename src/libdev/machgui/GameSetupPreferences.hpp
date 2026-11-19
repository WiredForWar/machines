#pragma once

#include "machgui/GameSetup.hpp"

namespace MachGui
{

SkirmishLaunch loadSkirmishDefaults();
void saveSkirmishDefaults(const SkirmishLaunch& setup);

MultiplayerSettings loadMultiplayerDefaults();
void saveMultiplayerDefaults(const MultiplayerSettings& settings);

} // namespace MachGui
