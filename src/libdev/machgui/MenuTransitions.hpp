#pragma once

#include "machgui/MenuContext/MenuScreen.hpp"

#include "device/Key.hpp"

#include <optional>

namespace MachGui::MenuTransitions
{

struct KeyTransition
{
    MenuScreen destination{};
    bool playClick{};
};

std::optional<KeyTransition> forKey(MenuScreen context, Device::KeyCode key);
std::optional<MenuScreen> afterTimeout(
    MenuScreen context, double elapsed, bool animationFinished, bool skipIntro);

} // namespace MachGui::MenuTransitions
