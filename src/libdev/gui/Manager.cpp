// #include <windows.h>
#include <algorithm>
#include <optional>

// #include "ctl/Algorithm.hpp"
#include "ctl/List.hpp"
#include "device/EventQueue.hpp"
#include "gui/Manager.hpp"
#include "gui/Displayable.hpp"
#include "gui/Event.hpp"
#include "gui/GuiPainter.hpp"
#include "render/Device.hpp"
#include "render/Display.hpp"

#ifndef PRODUCTION
#include "world4d/Scene/SceneManager.hpp"
#include "world4d/Manager.hpp"
#endif

//////////////////////////////////////////////////////////////////////

GuiManager& GuiManager::instance()
{
    static GuiManager instance_;
    return instance_;
}

//////////////////////////////////////////////////////////////////////

static constexpr DevEventQueue::ScanCode ScanCodes[] {
    Device::KeyCode::UP_ARROW_PAD,
    Device::KeyCode::DOWN_ARROW_PAD,
    Device::KeyCode::LEFT_ARROW_PAD,
    Device::KeyCode::RIGHT_ARROW_PAD,
    Device::KeyCode::ENTER_PAD,
    Device::KeyCode::INSERT_PAD,
    Device::KeyCode::DELETE_PAD,
    Device::KeyCode::HOME_PAD,
    Device::KeyCode::END_PAD,
    Device::KeyCode::PAGE_UP_PAD,
    Device::KeyCode::PAGE_DOWN_PAD,
    Device::KeyCode::FIVE_PAD,
    Device::KeyCode::ASTERISK_PAD,
    Device::KeyCode::FORWARD_SLASH_PAD,
    Device::KeyCode::PLUS_PAD,
    Device::KeyCode::MINUS_PAD,
    Device::KeyCode::PAD_0,
    Device::KeyCode::PAD_1,
    Device::KeyCode::PAD_2,
    Device::KeyCode::PAD_3,
    Device::KeyCode::PAD_4,
    Device::KeyCode::PAD_5,
    Device::KeyCode::PAD_6,
    Device::KeyCode::PAD_7,
    Device::KeyCode::PAD_8,
    Device::KeyCode::PAD_9,
    Device::KeyCode::FORWARD_SLASH,
    Device::KeyCode::SCROLL_LOCK,
    Device::KeyCode::BREAK,
    Device::KeyCode::RIGHT_CONTROL,
    Device::KeyCode::LEFT_CONTROL,
    Device::KeyCode::UP_ARROW,
    Device::KeyCode::DOWN_ARROW,
    Device::KeyCode::LEFT_ARROW,
    Device::KeyCode::RIGHT_ARROW,
    Device::KeyCode::INSERT,
    Device::KeyCode::DELETE,
    Device::KeyCode::HOME,
    Device::KeyCode::END,
    Device::KeyCode::PAGE_UP,
    Device::KeyCode::PAGE_DOWN,
    Device::KeyCode::ESCAPE,
    Device::KeyCode::ENTER,
    Device::KeyCode::SPACE,
    Device::KeyCode::BACK_SPACE,
    Device::KeyCode::TAB,
    Device::KeyCode::GRAVE,
    Device::KeyCode::LEFT_SHIFT,
    Device::KeyCode::RIGHT_SHIFT,
    Device::KeyCode::CAPS_LOCK,
    Device::KeyCode::NUM_LOCK,
    Device::KeyCode::F1,
    Device::KeyCode::F2,
    Device::KeyCode::F3,
    Device::KeyCode::F4,
    Device::KeyCode::F5,
    Device::KeyCode::F6,
    Device::KeyCode::F7,
    Device::KeyCode::F8,
    Device::KeyCode::F9,
    Device::KeyCode::F10,
    Device::KeyCode::F11,
    Device::KeyCode::F12,
    Device::KeyCode::KEY_A,
    Device::KeyCode::KEY_B,
    Device::KeyCode::KEY_C,
    Device::KeyCode::KEY_D,
    Device::KeyCode::KEY_E,
    Device::KeyCode::KEY_F,
    Device::KeyCode::KEY_G,
    Device::KeyCode::KEY_H,
    Device::KeyCode::KEY_I,
    Device::KeyCode::KEY_J,
    Device::KeyCode::KEY_K,
    Device::KeyCode::KEY_L,
    Device::KeyCode::KEY_M,
    Device::KeyCode::KEY_N,
    Device::KeyCode::KEY_O,
    Device::KeyCode::KEY_P,
    Device::KeyCode::KEY_Q,
    Device::KeyCode::KEY_R,
    Device::KeyCode::KEY_S,
    Device::KeyCode::KEY_T,
    Device::KeyCode::KEY_U,
    Device::KeyCode::KEY_V,
    Device::KeyCode::KEY_W,
    Device::KeyCode::KEY_X,
    Device::KeyCode::KEY_Y,
    Device::KeyCode::KEY_Z,
    Device::KeyCode::KEY_0,
    Device::KeyCode::KEY_1,
    Device::KeyCode::KEY_2,
    Device::KeyCode::KEY_3,
    Device::KeyCode::KEY_4,
    Device::KeyCode::KEY_5,
    Device::KeyCode::KEY_6,
    Device::KeyCode::KEY_7,
    Device::KeyCode::KEY_8,
    Device::KeyCode::KEY_9,
    Device::KeyCode::MOUSE_LEFT,
    Device::KeyCode::MOUSE_RIGHT,
    Device::KeyCode::MOUSE_MIDDLE,
    Device::KeyCode::MOUSE_EXTRA1,
    Device::KeyCode::MOUSE_EXTRA2,
    Device::KeyCode::MOUSE_EXTRA3,
    Device::KeyCode::MOUSE_EXTRA4,
    Device::KeyCode::MOUSE_EXTRA5,
    Device::KeyCode::MOUSE_EXTRA6,
    Device::KeyCode::MOUSE_EXTRA7,
    Device::KeyCode::MOUSE_EXTRA8,
};

//////////////////////////////////////////////////////////////////////

GuiManager::GuiManager()
{
    for (DevEventQueue::ScanCode code : ScanCodes)
    {
        DevEventQueue::instance().queueEvents(code);
    }

    // Event Queue is explicity told to handle mouse wheel scrolling events
    DevEventQueue::instance().queueEvents(Device::KeyCode::MOUSE_MIDDLE, DevButtonEvent::SCROLL_UP);
    DevEventQueue::instance().queueEvents(Device::KeyCode::MOUSE_MIDDLE, DevButtonEvent::SCROLL_DOWN);
}

GuiManager::~GuiManager() = default;

//////////////////////////////////////////////////////////////////////

bool GuiManager::hasRoot() const
{
    return pRoot_ != nullptr;
}

const GuiRoot& GuiManager::root() const
{
    PRE(hasRoot());

    return *pRoot_;
}

GuiRoot& GuiManager::root()
{
    PRE(hasRoot());

    return *pRoot_;
}

//////////////////////////////////////////////////////////////////////

namespace
{

bool isInSubtree(const GuiDisplayable* displayable, const GuiDisplayable* subtree)
{
    for (const GuiDisplayable* ancestor = displayable; ancestor; ancestor = ancestor->parent())
    {
        if (ancestor == subtree)
            return true;
    }
    return false;
}

} // namespace

void GuiManager::keyboardFocus(GuiDisplayable* pNewKeyboardFocus)
{
    PRE(pNewKeyboardFocus != nullptr);
    pKeyboardFocus_ = pNewKeyboardFocus;
}

void GuiManager::setFocusScope(GuiDisplayable& scope)
{
    pFocusScope_ = &scope;
}

void GuiManager::setModalFocusScope(GuiDisplayable& scope)
{
    PRE(pModalFocusScope_ == nullptr);
    pModalFocusScope_ = &scope;

    GuiDisplayable* initial = nullptr;
    for (GuiDisplayable* control : focusChain_)
    {
        if (isInSubtree(control, &scope) && control->isEnabled() && control->isFocusEnabled())
        {
            if (!initial || control->isDefaultControl())
                initial = control;
        }
    }

    if (initial)
        setFocus(initial);
}

GuiDisplayable* GuiManager::activeModalScope() const
{
    return isInSubtree(pModalFocusScope_, pRoot_) ? pModalFocusScope_ : nullptr;
}

GuiDisplayable* GuiManager::focusScopeFor(GuiDisplayable* displayable) const
{
    if (isInSubtree(displayable, pModalFocusScope_))
        return pModalFocusScope_;
    if (isInSubtree(displayable, pFocusScope_))
        return pFocusScope_;

    while (displayable->parent())
        displayable = displayable->parent();
    return displayable;
}

bool GuiManager::isFocusInScope(const GuiDisplayable& displayable) const
{
    if (const GuiDisplayable* modal = activeModalScope())
        return isInSubtree(&displayable, modal);
    if (isInSubtree(pFocusScope_, pRoot_))
        return isInSubtree(&displayable, pFocusScope_);
    return !pRoot_ || isInSubtree(&displayable, pRoot_);
}

bool GuiManager::canTakeFocus(const GuiDisplayable* pDisplayable) const
{
    return std::ranges::find(focusChain_, pDisplayable) != focusChain_.end()
        && isFocusInScope(*pDisplayable) && pDisplayable->isEnabled() && pDisplayable->isFocusEnabled();
}

void GuiManager::setFocus(GuiDisplayable* pDisplayable)
{
    PRE(pDisplayable != nullptr);
    GuiDisplayable* scope = focusScopeFor(pDisplayable);

    for (GuiDisplayable* control : focusChain_)
    {
        if (control != pDisplayable && control->hasFocusSet() && focusScopeFor(control) == scope)
            control->hasFocus(false);
    }

    if (!pDisplayable->hasFocusSet())
        pDisplayable->hasFocus(true);
}

void GuiManager::addToFocusChain(GuiDisplayable* pDisplayable)
{
    GuiDisplayable* scope = focusScopeFor(pDisplayable);
    const bool hasFocus = std::ranges::any_of(focusChain_, [this, scope](GuiDisplayable* control) {
        return control->hasFocusSet() && focusScopeFor(control) == scope;
    });
    focusChain_.push_back(pDisplayable);
    if (!hasFocus)
        pDisplayable->hasFocus(true);
}

void GuiManager::removeFromFocusChain(GuiDisplayable* pDisplayable)
{
    std::erase(focusChain_, pDisplayable);
}

void GuiManager::update()
{
    if (hasRoot())
        processEvents();

    if (hasRoot())
    {
        updateMouseFocus();
        root().update();
    }
}

void GuiManager::display()
{
    if (hasRoot())
    {
        root().display();
    }

    // Reset 4x rendering. Only needed for first frame after a mode change
    GuiDisplayable::useFourTimesRender() = false;
}

//////////////////////////////////////////////////////////////////////

// static
Gui::ButtonState buttonState(DevButtonEvent::Action a)
{
    return (a == DevButtonEvent::PRESS) ? Gui::PRESSED : Gui::RELEASED;
}

// static
Gui::ButtonState buttonState(bool isPressed)
{
    return isPressed ? Gui::PRESSED : Gui::RELEASED;
}

//////////////////////////////////////////////////////////////////////

GuiEventBase::ModifierKeys pollModifierKeys()
{
    GuiEventBase::ModifierKeys result = 0;

    if (DevKeyboard::instance().shiftPressed())
        result |= GuiEventBase::SHIFT;
    if (DevKeyboard::instance().ctrlPressed())
        result |= GuiEventBase::CTRL;
    if (DevKeyboard::instance().altPressed())
        result |= GuiEventBase::ALT;

    return result;
}

GuiMouseEvent pollMouse()
{
    Gui::ButtonState left = buttonState(DevMouse::instance().leftButton());
    Gui::ButtonState right = buttonState(DevMouse::instance().rightButton());

    ASSERT(left != DevMouse::NO_CHANGE, "logic error");
    ASSERT(right != DevMouse::NO_CHANGE, "logic error");

    Gui::Coord c(DevMouse::instance().position().x, DevMouse::instance().position().y);
    return GuiMouseEvent(c, left, right, pollModifierKeys());
}

//////////////////////////////////////////////////////////////////////

Gui::Vec unaryMinus(const Gui::Coord& c)
{
    return Gui::Vec(-c.x(), -c.y());
}

void GuiManager::changeRoot(GuiRoot* pNewRoot)
{
    pMouseFocus_ = nullptr;
    pWheelTarget_ = nullptr;

    pRoot_ = pNewRoot;

    GuiDisplayable::useFourTimesRender() = true;
}

void GuiManager::updateMouseFocus()
{
    GuiMouseEvent me = pollMouse();

    GuiDisplayable* pFocus = nullptr;
    const Gui::Coord& p = me.coord();

    // Note : This probably isn't that safe if we end up with multiple devices.
    RenDisplay* pDisplay = RenDevice::current()->display();
    // If there is a mouse cursor on screen then find out what it's pointing at
    if (pDisplay->currentCursor() != nullptr)
    {
        GuiDisplayable* modal = activeModalScope();
        pFocus = (modal ? modal : pRoot_)->innermostContainingCheckProcessesMouseEvents(p);
    }

    ASSERT(implies(pFocus, pFocus->processesMouseEvents()), "logic error");

#ifndef PRODUCTION
    // ##NA include for useful debug info. Tells you what the mouse is pointing at
    if (getenv("cb_mouseover") && pFocus)
        W4dManager::instance().sceneManager()->out()
            << "Mouse is over " << pFocus->description() << " : " << pFocus << " " << pFocus->relativeCoord()
            << " processesMouseEvents " << pFocus->processesMouseEvents() << std::endl;
// ##NA
#endif

    bool focusChanged = pFocus != pMouseFocus_;
    if (focusChanged)
    {
        if (pMouseFocus_ != nullptr)
        {
            GuiMouseEvent meTmp = me;
            meTmp.translate(unaryMinus(pMouseFocus_->absoluteCoord()));
            pMouseFocus_->doHandleMouseExitEvent(meTmp);
        }

        if (pFocus)
        {
            pMouseFocus_ = pFocus;
            me.translate(unaryMinus(pMouseFocus_->absoluteCoord()));
            pMouseFocus_->doHandleMouseEnterEvent(me);
        }
        else
        {
            pMouseFocus_ = nullptr;
        }
    }
    else
    {
        if (pMouseFocus_ != nullptr)
        {
            me.translate(unaryMinus(pMouseFocus_->absoluteCoord()));
            pMouseFocus_->doHandleContainsMouseEvent(me);
        }
    }
}

bool GuiManager::dispatchMouseWheelEvent(const GuiMouseEvent& event)
{
    GuiDisplayable* boundary = activeModalScope();
    if (!boundary)
        boundary = pRoot_;
    if (!boundary || event.scrollDirection() == Gui::ScrollState::NO_SCROLL)
        return false;

    pWheelTarget_ = boundary->innermostContainingCheckProcessesMouseEvents(event.coord());
    while (pWheelTarget_)
    {
        GuiMouseEvent local = event;
        local.translate(unaryMinus(pWheelTarget_->absoluteCoord()));
        pWheelTarget_->doHandleMouseScrollEvent(&local);
        if (local.isAccepted())
        {
            pWheelTarget_ = nullptr;
            return true;
        }

        if (!pWheelTarget_ || pWheelTarget_ == boundary || !isInSubtree(pWheelTarget_, boundary))
            break;
        pWheelTarget_ = pWheelTarget_->parent();
    }

    pWheelTarget_ = nullptr;
    return false;
}

void GuiManager::processMouseEvent(const GuiMouseEvent& event)
{
    if (!hasRoot())
        return;

    if (event.scrollDirection() != Gui::ScrollState::NO_SCROLL)
    {
        if (RenDevice::current()->display()->currentCursor() != nullptr)
            dispatchMouseWheelEvent(event);
        return;
    }

    GuiDisplayable* modal = activeModalScope();
    if (!modal && event.rightButton() != Gui::NO_CHANGE)
    {
        GuiMouseEvent local = event;
        local.translate(unaryMinus(root().absoluteCoord()));
        if (root().doHandleRightClickEvent(local))
            return;
    }

    if (pMouseFocus_ && isInSubtree(pMouseFocus_, modal ? modal : pRoot_))
    {
        GuiMouseEvent local = event;
        local.translate(unaryMinus(pMouseFocus_->absoluteCoord()));
        pMouseFocus_->doHandleMouseClickEvent(local);
    }
}

//////////////////////////////////////////////////////////////////////

GuiEventBase::ModifierKeys modifierKeys(const DevButtonEvent& be)
{
    GuiEventBase::ModifierKeys result = 0;
    if (be.wasShiftPressed())
        result |= GuiEventBase::SHIFT;
    if (be.wasCtrlPressed())
        result |= GuiEventBase::CTRL;
    if (be.wasAltPressed())
        result |= GuiEventBase::ALT;

    return result;
}

//////////////////////////////////////////////////////////////////////

void GuiManager::processEvents()
{
    while (! DevEventQueue::instance().isEmpty())
    {
        DevButtonEvent be = DevEventQueue::instance().oldestEvent();
        GuiEventBase::ModifierKeys mKeys = modifierKeys(be);

        if (be.scanCode() == Device::KeyCode::MOUSE_LEFT)
        {
            GuiMouseEvent e(be.cursorCoords(), buttonState(be.action()), Gui::NO_CHANGE, mKeys);
            processMouseEvent(e);
        }
        else if (be.scanCode() == Device::KeyCode::MOUSE_RIGHT)
        {
            GuiMouseEvent e(be.cursorCoords(), Gui::NO_CHANGE, buttonState(be.action()), mKeys);
            processMouseEvent(e);
        }
        else if (be.scanCode() == Device::KeyCode::MOUSE_MIDDLE)
        {
            GuiMouseEvent e(be.cursorCoords(), Gui::NO_CHANGE, Gui::NO_CHANGE, getScrollDirection(be.action()), mKeys);
            processMouseEvent(e);
        }
        else if (be.isKeyEvent())
        {
            dispatchKeyEvent(GuiKeyEvent(be.scanCode(), buttonState(be.action()), mKeys, be));
        }
        else if (be.isCharEvent())
        {
            dispatchCharEvent(be);
        }
    }
}

bool GuiManager::dispatchKeyEvent(const GuiKeyEvent& event)
{
    GuiRoot* root = pRoot_;
    if (!root)
        return false;

    if (root->doHandleShortcutKeyEvent(event) || root != pRoot_)
        return true;

    GuiDisplayable* modal = activeModalScope();
    GuiDisplayable* scope = modal;
    if (!scope && isInSubtree(pFocusScope_, root))
        scope = pFocusScope_;

    if (scope)
    {
        if (navigateFocus(event, *scope))
        {
            if (pRoot_ == root)
                root->didHandleFocusNavigation();
            return true;
        }
        if (pRoot_ != root || activeModalScope() != modal)
            return true;
    }

    GuiDisplayable* receiver = modal ? modal : pKeyboardFocus_;
    if (isInSubtree(receiver, root) && receiver->doHandleKeyEvent(event))
        return true;

    if (pRoot_ == root && activeModalScope() == modal)
    {
        GuiDisplayable* text = activeCharFocus();
        if (text && text != receiver && text->doHandleKeyEvent(event))
            return true;
    }
    return modal != nullptr;
}

bool GuiManager::dispatchCharEvent(const GuiCharEvent& event)
{
    GuiDisplayable* text = activeCharFocus();
    return text && text->doHandleCharEvent(event);
}

bool GuiManager::navigateFocus(const GuiKeyEvent& event, const GuiDisplayable& scope)
{
    if (event.state() != Gui::PRESSED)
        return false;

    using NavKey = GuiDisplayable::NavKey;
    using Device::KeyCode;
    std::optional<NavKey> navKey;
    switch (event.key())
    {
        case KeyCode::TAB:
            navKey = event.isShiftPressed() ? NavKey::TAB_BACKWARD : NavKey::TAB_FOWARD;
            break;
        case KeyCode::LEFT_ARROW:
        case KeyCode::RIGHT_ARROW:
            if (GuiDisplayable* text = activeCharFocus(); text && text != pRoot_)
                return false;
            navKey = event.key() == KeyCode::LEFT_ARROW ? NavKey::LEFT_ARROW : NavKey::RIGHT_ARROW;
            break;
        case KeyCode::UP_ARROW:
            navKey = NavKey::UP_ARROW;
            break;
        case KeyCode::DOWN_ARROW:
            navKey = NavKey::DOWN_ARROW;
            break;
        case KeyCode::ENTER:
        case KeyCode::ESCAPE:
            break;
        default:
            return false;
    }

    GuiDisplayable* current = nullptr;
    GuiDisplayable* first = nullptr;
    GuiDisplayable* last = nullptr;
    GuiDisplayable* previous = nullptr;
    GuiDisplayable* next = nullptr;
    GuiDisplayable* action = nullptr;
    for (GuiDisplayable* control : focusChain_)
    {
        if (!isInSubtree(control, &scope))
            continue;

        if (control->isFocusControl())
        {
            current = control;
            previous = last;
        }

        if (!control->isEnabled() || !control->isFocusEnabled())
            continue;

        if (!first)
            first = control;
        if (current && current != control && !next)
            next = control;
        last = control;

        if (event.key() == KeyCode::ESCAPE ? control->isEscapeControl() : control->isDefaultControl())
            action = control;
    }

    if (!navKey)
    {
        if (event.key() == KeyCode::ENTER && canTakeFocus(current) && current->executeControl())
            return true;
        return action && (event.key() == KeyCode::ESCAPE || action != current)
            && canTakeFocus(action) && action->executeControl();
    }

    if (!first)
        return false;

    GuiDisplayable* target = nullptr;
    if (canTakeFocus(current) && current->doHandleNavigationKey(*navKey, &target))
    {
        if (!target)
            return true;
        if (canTakeFocus(target))
        {
            setFocus(target);
            return true;
        }
    }

    const bool backward = *navKey == NavKey::TAB_BACKWARD || *navKey == NavKey::UP_ARROW
        || *navKey == NavKey::LEFT_ARROW;
    GuiDisplayable* fallback = backward ? (previous ? previous : last) : (next ? next : first);
    if (canTakeFocus(fallback))
        setFocus(fallback);
    return true;
}

// static
inline Gui::ScrollState GuiManager::getScrollDirection(DevButtonEvent::Action act)
{
    switch (act)
    {
        case DevButtonEvent::SCROLL_UP:
            return Gui::ScrollState::SCROLL_UP;

        case DevButtonEvent::SCROLL_DOWN:
            return Gui::ScrollState::SCROLL_DOWN;

        case DevButtonEvent::PRESS:
        case DevButtonEvent::RELEASE:
        default:
            return Gui::ScrollState::NO_SCROLL;
    }
}

//////////////////////////////////////////////////////////////////////

const GuiColourScheme& GuiManager::colourScheme() const
{
    return colourScheme_;
}

//////////////////////////////////////////////////////////////////////

GuiColourScheme::GuiColourScheme()
    : mainBack_(Gui::LIGHTGREY())
    , mainInk_(Gui::BLACK())
    , borderBack_(Gui::LIGHTGREY())
    , borderLo_(Gui::DARKGREY())
    , borderHi_(Gui::WHITE())
    , headingBack_(Gui::BLUE())
    , headingInk_(Gui::WHITE())
    , buttonBack_(Gui::LIGHTGREY())
    , buttonInk_(Gui::BLACK())
    , buttonLo_(Gui::DARKGREY())
    , buttonHi_(Gui::WHITE())
    , buttonDefault_(Gui::BLACK())
{
    // Intentionally Empty
}

//////////////////////////////////////////////////////////////////////

const GuiColourScheme& GuiColourScheme::defaultScheme()
{
    static GuiColourScheme default_;
    return default_;
}

//////////////////////////////////////////////////////////////////////

const Gui::Colour& GuiColourScheme::mainBack() const
{
    return mainBack_;
}
const Gui::Colour& GuiColourScheme::mainInk() const
{
    return mainInk_;
}
const Gui::Colour& GuiColourScheme::borderBack() const
{
    return borderBack_;
}
const Gui::Colour& GuiColourScheme::borderLo() const
{
    return borderLo_;
}
const Gui::Colour& GuiColourScheme::borderHi() const
{
    return borderHi_;
}
const Gui::Colour& GuiColourScheme::headingBack() const
{
    return headingBack_;
}
const Gui::Colour& GuiColourScheme::headingInk() const
{
    return headingInk_;
}
const Gui::Colour& GuiColourScheme::buttonBack() const
{
    return buttonBack_;
}
const Gui::Colour& GuiColourScheme::buttonInk() const
{
    return buttonInk_;
}
const Gui::Colour& GuiColourScheme::buttonLo() const
{
    return buttonLo_;
}
const Gui::Colour& GuiColourScheme::buttonHi() const
{
    return buttonHi_;
}
const Gui::Colour& GuiColourScheme::buttonDefault() const
{
    return buttonDefault_;
}

//////////////////////////////////////////////////////////////////////

void GuiManager::isBeingDeleted(GuiDisplayable* pDisplayable)
{
    if (pDisplayable == pRoot_)
        changeRoot(nullptr);
    if (pDisplayable == pMouseFocus_)
        pMouseFocus_ = nullptr;
    if (pDisplayable == pWheelTarget_)
        pWheelTarget_ = nullptr;
    if (pDisplayable == pKeyboardFocus_)
        pKeyboardFocus_ = nullptr;
    if (pDisplayable == pCharacterFocus_)
        pCharacterFocus_ = nullptr;
    if (pDisplayable == pCharacterFocusOverride_)
        pCharacterFocusOverride_ = nullptr;
    if (pDisplayable == pModalCharacterFocus_)
        pModalCharacterFocus_ = nullptr;
    if (pDisplayable == pFocusScope_)
        pFocusScope_ = nullptr;
    if (pDisplayable == pModalFocusScope_)
    {
        pModalFocusScope_ = nullptr;
        pModalCharacterFocus_ = nullptr;
    }
}

GuiDisplayable* GuiManager::activeCharFocus() const
{
    if (isInSubtree(pCharacterFocusOverride_, pRoot_))
        return pCharacterFocusOverride_;

    if (const GuiDisplayable* modal = activeModalScope())
        return isInSubtree(pModalCharacterFocus_, modal) ? pModalCharacterFocus_ : nullptr;
    if (pCharacterFocus_ == pRoot_)
        return pCharacterFocus_;

    const GuiDisplayable* scope = isInSubtree(pFocusScope_, pRoot_) ? pFocusScope_ : pRoot_;
    return isInSubtree(pCharacterFocus_, scope) ? pCharacterFocus_ : nullptr;
}

bool GuiManager::charFocusExists() const
{
    return activeCharFocus() != nullptr;
}

GuiDisplayable& GuiManager::charFocus()
{
    PRE(charFocusExists());
    return *activeCharFocus();
}

void GuiManager::charFocus(GuiDisplayable* pNewCharFocus)
{
    PRE(pNewCharFocus != nullptr);

    if (pNewCharFocus == pCharacterFocusOverride_)
        return;

    if (isInSubtree(pNewCharFocus, pModalFocusScope_))
        pModalCharacterFocus_ = pNewCharFocus;
    else
        pCharacterFocus_ = pNewCharFocus;
}

void GuiManager::removeCharFocus()
{
    if (activeModalScope())
        pModalCharacterFocus_ = nullptr;
    else
        pCharacterFocus_ = nullptr;
}

void GuiManager::setCharFocusOverride(GuiDisplayable& displayable)
{
    pCharacterFocusOverride_ = &displayable;
}

void GuiManager::clearCharFocusOverride(const GuiDisplayable& displayable)
{
    if (pCharacterFocusOverride_ == &displayable)
        pCharacterFocusOverride_ = nullptr;
}
