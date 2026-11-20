/*
 * M A N A G E R . H P P
 * (c) Charybdis Limited, 1997. All Rights Reserved.
 */

#ifndef _GUI_MANAGER_HPP
#define _GUI_MANAGER_HPP

#include "gui/Event.hpp"
#include "gui/Root.hpp"

#include <vector>

//////////////////////////////////////////////////////////////////////
class GuiDisplayable;

template <class T> class ctl_list;

class GuiColourScheme
{
public:
    static const GuiColourScheme& defaultScheme();

    ///////////////////////////////

    const Gui::Colour& mainBack() const;
    const Gui::Colour& mainInk() const;

    const Gui::Colour& borderBack() const;
    const Gui::Colour& borderLo() const;
    const Gui::Colour& borderHi() const;

    const Gui::Colour& headingBack() const;
    const Gui::Colour& headingInk() const;

    const Gui::Colour& buttonBack() const;
    const Gui::Colour& buttonInk() const;
    const Gui::Colour& buttonLo() const;
    const Gui::Colour& buttonHi() const;
    const Gui::Colour& buttonDefault() const;

    ///////////////////////////////

private:
    GuiColourScheme();

    Gui::Colour mainBack_;
    Gui::Colour mainInk_;
    Gui::Colour borderBack_;
    Gui::Colour borderLo_;
    Gui::Colour borderHi_;

    Gui::Colour headingBack_;
    Gui::Colour headingInk_;

    Gui::Colour buttonBack_;
    Gui::Colour buttonInk_;
    Gui::Colour buttonLo_;
    Gui::Colour buttonHi_;
    Gui::Colour buttonDefault_;
};

//////////////////////////////////////////////////////////////////////

class GuiManager
// Singleton
{
public:
    static GuiManager& instance();
    ~GuiManager();

    const GuiColourScheme& colourScheme() const;

    // Get GuiDisplayables to respond to keyboard and mouse events. As a result of this
    // a GuiDisplayable may indicate that it needs redrawing.
    void update();

    // Redraw any GuiDisplayables modified during the update phase.
    void display();

    bool hasRoot() const;

    const GuiRoot& root() const;
    // PRE( hasRoot() );

    void changeRoot(GuiRoot* pNewRoot);

    void keyboardFocus(GuiDisplayable* pNewKeyboardFocus);

    bool charFocusExists() const;
    GuiDisplayable& charFocus();
    void charFocus(GuiDisplayable* pNewCharFocus);
    void removeCharFocus();

    // An overlay can receive text input ahead of the current scope.
    void setCharFocusOverride(GuiDisplayable& displayable);
    void clearCharFocusOverride(const GuiDisplayable& displayable);

    // Register the subtree that owns keyboard navigation for its root.
    void setFocusScope(GuiDisplayable& scope);

    // The modal subtree receives input until it is destroyed. The containing
    // scope retains its navigation and text focus while the modal is active.
    void setModalFocusScope(GuiDisplayable& scope);

    // Dispatch device events independently of polling. Mouse coordinates are absolute.
    bool dispatchKeyEvent(const GuiKeyEvent& event);
    bool dispatchCharEvent(const GuiCharEvent& event);
    bool dispatchMouseWheelEvent(const GuiMouseEvent& event);

    // True while the keys may be given to pDisplayable. Navigation asks this
    // rather than each displayable answering for itself, so that being disabled
    // means the same thing everywhere.
    //
    // Being disabled keeps the keys away, and nothing else: a disabled
    // displayable is still handed the mouse, still occupies its boundary, and
    // still draws. Declining to act on what arrives is its own business.
    bool canTakeFocus(const GuiDisplayable* pDisplayable) const;
    // PRE( pDisplayable != nullptr );

    // Select a navigation control within its own scope.
    void setFocus(GuiDisplayable* pDisplayable);
    // PRE( pDisplayable != nullptr );
    // POST( pDisplayable->hasFocusSet() );

private:
    GuiManager(const GuiManager&) = delete;
    bool operator==(const GuiManager&) const = delete;
    GuiManager& operator=(const GuiManager&) = delete;

    // Called by the framework when pDisplayable is being destructed
    void isBeingDeleted(GuiDisplayable* pDisplayable);

    GuiRoot& root();
    // PRE( hasRoot() );

    GuiManager();

    void processEvents();
    void processMouseEvent(const GuiMouseEvent&);
    void updateMouseFocus();
    bool navigateFocus(const GuiKeyEvent& event, const GuiDisplayable& scope);
    GuiDisplayable* activeModalScope() const;
    GuiDisplayable* activeCharFocus() const;
    GuiDisplayable* focusScopeFor(GuiDisplayable* displayable) const;
    bool isFocusInScope(const GuiDisplayable& displayable) const;

    static Gui::ScrollState getScrollDirection(DevButtonEvent::Action act);

    static constexpr int N_BUFFERS = 2;

    void addToFocusChain(GuiDisplayable* pDisplayable);
    void removeFromFocusChain(GuiDisplayable* pDisplayable);

    // Data members
    GuiColourScheme colourScheme_ = GuiColourScheme::defaultScheme();
    GuiRoot* pRoot_{};
    GuiDisplayable* pMouseFocus_{};
    GuiDisplayable* pKeyboardFocus_{};
    GuiDisplayable* pCharacterFocus_{};
    GuiDisplayable* pCharacterFocusOverride_{};
    GuiDisplayable* pModalCharacterFocus_{};
    GuiDisplayable* pFocusScope_{};
    GuiDisplayable* pModalFocusScope_{};
    GuiDisplayable* pWheelTarget_{};
    std::vector<GuiDisplayable*> focusChain_{};

    friend class GuiDisplayable;
    friend void GuiRoot::becomeRoot();
};

//////////////////////////////////////////////////////////////////////

#endif // #ifndef _GUI_MANAGER_HPP

/* End MANAGER.HPP **************************************************/
