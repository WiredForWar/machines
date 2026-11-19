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

#include "gui/SingleSelectionListBoxItem.hpp"
#include "gui/gui.hpp"

#include <functional>

class MachGuiSingleSelectionListBox;

class MachGuiSingleSelectionListBoxItem : public GuiSingleSelectionListBoxItem
// Canonical form revoked
{
public:
    using SelectionCallback = std::function<void()>;

    MachGuiSingleSelectionListBoxItem(
        MachGuiSingleSelectionListBox* pParentListBox,
        std::size_t width,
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
    MachGuiSingleSelectionListBoxItem(
        GuiSingleSelectionListBox* pParentListBox,
        std::size_t width,
        const std::string& text);

    void select() override;
    void unselect() override;

    static GuiBmpFont getFont();
    static GuiBmpFont getUnderlineFont();
    static GuiBmpFont getHighlightFont();

    void doDisplay() override;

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
    bool highlighted_{};
    MachGuiSingleSelectionListBox* pMyListBox_{};
};

#endif

/* End SSLISTIT.HPP *************************************************/
