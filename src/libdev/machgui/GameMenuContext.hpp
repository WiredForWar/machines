#pragma once

#include "machgui/Animation.hpp"
#include "machgui/MenuContext/Navigation.hpp"

#include <functional>
#include <string>
#include <utility>

class GuiKeyEvent;
class GuiRoot;

namespace MachGui
{

class GameMenuContext
{
protected:
    enum class LoadAnimations
    {
        Yes,
        No
    };

public:
    using Action = std::function<void()>;

    virtual ~GameMenuContext() = default;
    virtual void update();
    virtual void leavingMenu();
    virtual bool doHandleKeyEvent(const GuiKeyEvent& event);
    bool runCancelAction();

    explicit GameMenuContext(
        std::string name,
        GuiRoot* root,
        MenuNavigation& navigation,
        LoadAnimations load = LoadAnimations::Yes);
    GameMenuContext(const GameMenuContext&) = delete;
    GameMenuContext& operator=(const GameMenuContext&) = delete;

protected:
#ifdef DEMO
    static constexpr bool animateMenuChanges = false;
#else
    static constexpr bool animateMenuChanges = true;
#endif

    MenuScreen currentMenu() const;
    std::pair<int, int> getBackdropTopLeft();
    void changeBackdrop(const std::string& image);

    void navigate(MenuScreen screen, bool animate = animateMenuChanges);
    Action open(MenuScreen screen, bool animate = animateMenuChanges);
    void setKeyActions(Action accept, Action cancel = {});

    MachGuiAnimations animations_;
    GuiRoot* pMenuRoot_;

private:
    static bool runAction(Action action);

    MenuNavigation& navigation_;
    Action accept_{};
    Action cancel_{};
};

} // namespace MachGui
