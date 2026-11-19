#pragma once

#include "machgui/MenuContext/MenuScreen.hpp"

namespace MachGui
{

class MenuNavigation
{
public:
    virtual ~MenuNavigation() = default;

    virtual MenuScreen currentContext() const = 0;
    virtual void navigateTo(MenuScreen destination, bool animate) = 0;
};

} // namespace MachGui
