#pragma once

#include "machgui/MenuContext/ButtonEvent.hpp"
#include "machgui/MenuContext/MenuScreen.hpp"

#include "device/Key.hpp"

#include <optional>

namespace MachGui::MenuTransitions
{

struct Transition
{
    MenuScreen destination{};
    bool animate{};
};

struct KeyTransition
{
    Transition transition{};
    // Animation skips do not simulate a menu button.
    std::optional<ButtonEvent> buttonEvent{};
};

std::optional<Transition> forButton(MenuScreen context, ButtonEvent event);
std::optional<KeyTransition> forKey(MenuScreen context, Device::KeyCode key);
std::optional<MenuScreen> afterTimeout(
    MenuScreen context, double elapsed, bool animationFinished, bool skipIntro);

} // namespace MachGui::MenuTransitions
