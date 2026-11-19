#pragma once

#include "machgui/StartupScreenContext.hpp"

#include "machgui/Animation.hpp"
#include "machgui/MenuContext/MenuScreen.hpp"

#include <functional>

namespace MachGui
{

class GameMenuContext : public MachGuiStartupScreenContext
{
protected:
    enum class LoadAnimations
    {
        Yes,
        No
    };

public:
    using Action = std::function<void()>;

    bool doHandleKeyEvent(const GuiKeyEvent& event) override;
    bool runCancelAction();

    explicit GameMenuContext(
        std::string name,
        MachGuiStartupScreens* pStartupScreens,
        LoadAnimations load = LoadAnimations::Yes);

protected:
#ifdef DEMO
    static constexpr bool animateMenuChanges = false;
#else
    static constexpr bool animateMenuChanges = true;
#endif

    void navigate(MenuScreen screen, bool animate = animateMenuChanges);
    Action open(MenuScreen screen, bool animate = animateMenuChanges);
    void setKeyActions(Action accept, Action cancel = {});

    MachGuiAnimations animations_;
    std::string name_;

private:
    static bool runAction(Action action);

    Action accept_{};
    Action cancel_{};
};

} // namespace MachGui
