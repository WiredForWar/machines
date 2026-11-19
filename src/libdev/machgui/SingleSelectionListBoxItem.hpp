/*
 * S S L I S T I T . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiSingleSelectionListBoxItem

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_SSLISTIT_HPP
#define _MACHGUI_SSLISTIT_HPP

#include "base/base.hpp"
#include "gui/Root.hpp"
#include "gui/SingleSelectionListBoxItem.hpp"

#include <functional>

// GuiBmpFont is a using alias for Ren::BmpFont, declared in gui/gui.hpp
class MachGuiStartupScreens;
class MachGuiSingleSelectionListBox;

class MachGuiSingleSelectionListBoxItem : public GuiSingleSelectionListBoxItem
// Canonical form revoked
{
public:
    using SelectionCallback = std::function<void()>;

    // TODO: Find a suitable abstraction for getting handle to game state ("startupData" lol) so MGSS dependency can be
    // removed
    MachGuiSingleSelectionListBoxItem(
        MachGuiStartupScreens* pStartupScreens,
        MachGuiSingleSelectionListBox* pParentListBox,
        size_t width,
        const std::string& text);

    ~MachGuiSingleSelectionListBoxItem() override;

    void CLASS_INVARIANT;

    static size_t reqHeight();

    bool isHighlighted() const;
    const std::string& text() const;
    void setSelectedCallback(SelectionCallback callback);
    void setUnselectedCallback(SelectionCallback callback);

    // Override the normal selection action when the mouse or keyboard chooses a row.
    void setActivationHandler(SelectionCallback handler);
    void activate();

protected:
    // This variant utilized by MachGuiDropDownListBoxItem to initialize it. Hence, pMyListBox_ is null
    // TODO: Find a suitable abstraction for getting handle to game state ("startupData" lol) so MGSS dependency can be
    // removed
    MachGuiSingleSelectionListBoxItem(
        MachGuiStartupScreens* pStartupScreens,
        GuiSingleSelectionListBox* pParentListBox,
        size_t width,
        const std::string& text);

    void select() override;
    void unselect() override;

    static GuiBmpFont getFont();
    static GuiBmpFont getUnderlineFont();
    static GuiBmpFont getHighlightFont();

    void doDisplay() override;

    // TODO: Eliminate this. Subclasses in declared in ctxjoin.cpp and ctxmulti.cpp use this to join & name the MP game.
    DECL_DEPRECATED MachGuiStartupScreens* startupScreens();
    MachGuiSingleSelectionListBox* myListBox();

    void doHandleMouseEnterEvent(const GuiMouseEvent& rel) override;
    void doHandleMouseExitEvent(const GuiMouseEvent& rel) override;
    void doHandleMouseClickEvent(const GuiMouseEvent& rel) override;

private:
    friend std::ostream& operator<<(std::ostream& o, const MachGuiSingleSelectionListBoxItem& t);

    MachGuiSingleSelectionListBoxItem(const MachGuiSingleSelectionListBoxItem&) = delete;
    MachGuiSingleSelectionListBoxItem& operator=(const MachGuiSingleSelectionListBoxItem&) = delete;

    std::string text_;
    SelectionCallback selectedCallback_{};
    SelectionCallback unselectedCallback_{};
    SelectionCallback activationHandler_{};
    bool highlighted_;
    // TODO: Eliminate this. Subclasses in declared in ctxjoin.cpp and ctxmulti.cpp use this to join & name the MP game.
    DECL_DEPRECATED MachGuiStartupScreens* pStartupScreens_;
    MachGuiSingleSelectionListBox* pMyListBox_;

    // A GuiRoot such as MachGuiStartupScreens
    GuiRoot* pRootParent_;
};

#endif

/* End SSLISTIT.HPP *************************************************/
