#include "machgui/GameMenuContext.hpp"

#include "machgui/gui.hpp"
#include "machgui/internal/SoundManager.hpp"
#include "machgui/menus_helper.hpp"

#include "gui/Event.hpp"
#include "gui/Root.hpp"

#include "system/PathName.hpp"

namespace MachGui
{

GameMenuContext::GameMenuContext(std::string name, GuiRoot* root, MenuNavigation& navigation, LoadAnimations load)
    : pMenuRoot_(root)
    , navigation_(navigation)
{
    if (load == LoadAnimations::Yes)
        animations_.init(root, SysPathName("gui/menu/" + name + "_anims.anm"), MachGui::menuScaleFactor());

    changeBackdrop("gui/menu/" + name + ".bmp");
}

void GameMenuContext::update()
{
}

void GameMenuContext::leavingMenu()
{
}

MenuScreen GameMenuContext::currentMenu() const
{
    return navigation_.currentContext();
}

std::pair<int, int> GameMenuContext::getBackdropTopLeft()
{
    GuiRoot* root = pMenuRoot_;

    auto backdrop = root->getSharedBitmaps()->getNamedBitmap("backdrop");
    const auto backdropSize = backdrop->requestedSize().isNull() ? backdrop->size() : backdrop->requestedSize();
    using namespace machgui::helper::menus;
    // If the backdrop is the screen size, this would be the true top-left.
    int top = y_from_screen_bottom(backdropSize.height, 2);
    int left = x_from_screen_left(backdropSize.width, 2);

    return std::make_pair(top, left);
}

void GameMenuContext::changeBackdrop(const std::string& newBackdrop)
{
    GuiRoot* root = pMenuRoot_;

    root->getSharedBitmaps()->createUpdateNamedBitmap("backdrop", newBackdrop, MachGui::menuScaleFactor());

    const auto& topLeft = getBackdropTopLeft();
    root->absoluteCoord(Gui::Coord(topLeft.second, topLeft.first));

    root->changed();
}

void GameMenuContext::navigate(MenuScreen screen, bool animate)
{
    navigation_.navigateTo(screen, animate);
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
