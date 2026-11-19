#include "GameMenuContext.hpp"

#include "machgui/StartupScreens.hpp"
#include "machgui/gui.hpp"
#include "machgui/internal/SoundManager.hpp"

#include "gui/Event.hpp"
#include "system/PathName.hpp"

namespace MachGui
{

GameMenuContext::GameMenuContext(std::string name, MachGuiStartupScreens* pStartupScreens, LoadAnimations load)
    : MachGuiStartupScreenContext(pStartupScreens)
    , name_(name)
{
    if (load == LoadAnimations::Yes)
        animations_.init(pStartupScreens, SysPathName("gui/menu/" + name + "_anims.anm"), MachGui::menuScaleFactor());

    changeBackdrop("gui/menu/" + name + ".bmp");

    pStartupScreens->cursorOn(true);
    pStartupScreens->desiredCdTrack(MachGuiStartupScreens::MENU_MUSIC);
}

void GameMenuContext::navigate(MenuScreen screen, bool animate)
{
    pStartupScreens_->navigateTo(screen, animate);
}

GameMenuContext::Action GameMenuContext::open(MenuScreen screen, bool animate)
{
    return [this, screen, animate] { navigate(screen, animate); };
}

void GameMenuContext::setKeyActions(Action accept, Action cancel)
{
    accept_ = std::move(accept);
    cancel_ = std::move(cancel);
}

bool GameMenuContext::runAction(Action action)
{
    if (!action)
        return false;

    MachGuiSoundManager::instance().playSound("gui/sounds/click.wav");
    action();
    return true;
}

bool GameMenuContext::runCancelAction()
{
    return runAction(cancel_);
}

bool GameMenuContext::doHandleKeyEvent(const GuiKeyEvent& event)
{
    if (event.state() == Gui::PRESSED)
    {
        if (event.key() == Device::KeyCode::ESCAPE)
            return runCancelAction();
        if (event.key() == Device::KeyCode::ENTER)
            return runAction(accept_);
    }
    return false;
}

} // namespace MachGui
