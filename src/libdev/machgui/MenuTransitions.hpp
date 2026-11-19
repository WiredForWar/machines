#pragma once

#include "machgui/StartupScreens.hpp"

#include <optional>

namespace MachGui::MenuTransitions
{

struct Transition
{
    MachGuiStartupScreens::Context destination{};
    bool animate{};
};

struct KeyTransition
{
    Transition transition{};
    // Animation skips do not simulate a menu button.
    std::optional<ButtonEvent> buttonEvent{};
};

std::optional<Transition> forButton(MachGuiStartupScreens::Context context, ButtonEvent event);
std::optional<KeyTransition> forKey(MachGuiStartupScreens::Context context, Device::KeyCode key);
std::optional<MachGuiStartupScreens::Context> afterTimeout(
    MachGuiStartupScreens::Context context, double elapsed, bool animationFinished, bool skipIntro);

} // namespace MachGui::MenuTransitions
