/*
 * D R O P D W N C . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiDropDownListBoxCreator

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_DROPDWNC_HPP
#define _MACHGUI_DROPDWNC_HPP

#include "base/base.hpp"
#include "ctl/Vector.hpp"
#include "gui/Displayable.hpp"
#include "gui/ResourceString.hpp"
#include "gui/Root.hpp"
#include "machgui/DropDownListBox.hpp"

#include <functional>

class MachGuiStartupScreens;
// GuiBmpFont is a using alias for Ren::BmpFont, declared in gui/gui.hpp

class MachGuiDropDownListBoxCreator
    : public GuiDisplayable
// Canonical form revoked
{
public:
    using Callback = std::function<void()>;

    // TODO: Eliminate entirely MachGuiStartupScreens from these constructors. The list is
    // placed against it and parented to it; the root would do for both.
    // How tall it is follows from the text it shows. Given no corner, whatever places
    // it says where it goes.
    MachGuiDropDownListBoxCreator(
        GuiDisplayable* pParent,
        MachGuiStartupScreens*,
        int width,
        bool whiteFont = false,
        bool border = false);
    MachGuiDropDownListBoxCreator(
        GuiDisplayable* pParent,
        MachGuiStartupScreens*,
        const Gui::Coord& relCoord,
        int width,
        bool whiteFont,
        bool border);
    ~MachGuiDropDownListBoxCreator() override;

    void CLASS_INVARIANT;

    std::string currentText() const;
    void setCurrentText(const std::string&);

    // Which entry is selected, or -1 when none is. Whatever the entries stand for
    // is the caller's to keep, in the order the text was given in.
    int currentIndex() const;
    void setCurrentIndex(int index);

    void setAvailText(const GuiStrings& availText);

    // Get minimum height required for the gui item.
    // A drop down that draws a border needs the room for it; one that does not draw
    // one would sit its text a border lower than the rest of its row if it kept it.
    static size_t reqHeight(bool border);

    Gui::Size sizeHint() const override;

    bool doHandleNavigationKey(NavKey, GuiDisplayable**) override;
    void hasFocus(bool) override;

    // Set the callback to run on index changes or only on a user's choice.
    // Each setter replaces the previous callback.
    void setCurrentIndexChangedCallback(Callback callback);
    void setActivatedCallback(Callback callback);
    void setPopupWhiteFont(bool whiteFont);

protected:
    static GuiBmpFont getFont();
    static GuiBmpFont getWhiteFont();
    static GuiBmpFont getHighlightFont();
    static GuiBmpFont getDisabledFont();

    void doHandleMouseEnterEvent(const GuiMouseEvent& rel) override;
    void doHandleMouseExitEvent(const GuiMouseEvent& rel) override;
    void doHandleMouseClickEvent(const GuiMouseEvent& rel) override;

    void doDisplay() override;

    virtual MachGuiDropDownListBox* createDropDownList(
        MachGuiStartupScreens* pParent,
        const Gui::Box& box,
        size_t horizontalSpacing,
        size_t verticalSpacing,
        size_t scrollInc,
        size_t itemWidth,
        const ctl_vector<std::string>& itemText,
        MachGuiDropDownListBoxCreator*);

private:
    friend std::ostream& operator<<(std::ostream& o, const MachGuiDropDownListBoxCreator& t);

    MachGuiDropDownListBoxCreator(const MachGuiDropDownListBoxCreator&) = delete;
    MachGuiDropDownListBoxCreator& operator=(const MachGuiDropDownListBoxCreator&) = delete;

    int findTextIndex(const std::string& text) const;
    void activateText(const std::string& text);
    void setCurrentIndex(int index, bool activated);

    Callback selectionCallback_{};
    bool notifyOnActivation_{};

    // Data members...
    bool hovered_ = false;
    GuiStrings strings_;
    int currentIndex_{-1};
    // TODO: Remove this once the auto-delete displayables refactor is done...
    DECL_DEPRECATED MachGuiStartupScreens* pStartupScreens_;
    bool whiteFont_;
    bool popupWhiteFont_{};
    bool border_;
};

class MachGuiDropDownList : public MachGuiDropDownListBox
{
public:
    // TODO: Eliminate entirely MachGuiStartupScreens from these constructors. Auto-delete
    // is what it is still needed for.
    MachGuiDropDownList(
        MachGuiStartupScreens* pParent,
        const Gui::Box& box,
        size_t horizontalSpacing,
        size_t verticalSpacing,
        size_t scrollInc,
        size_t itemWidth,
        const ctl_vector<std::string>& itemText,
        MachGuiDropDownListBoxCreator*);

    MachGuiDropDownList(
        MachGuiStartupScreens* pParent,
        const Gui::Box& box,
        size_t horizontalSpacing,
        size_t verticalSpacing,
        size_t scrollInc,
        size_t itemWidth,
        const ctl_vector<std::string>& itemText,
        MachGuiDropDownListBoxCreator*,
        bool whiteFont);

    void itemSelected(const std::string& text) override;

private:
    MachGuiDropDownListBoxCreator* pCreator_;
};

#endif

/* End DROPDWNC.HPP *************************************************/
