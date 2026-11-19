/*
 * D R O P D O W N . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiDropDownListBox

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_DROPDOWN_HPP
#define _MACHGUI_DROPDOWN_HPP

#include "base/base.hpp"
#include "ctl/Vector.hpp"
#include "machgui/SingleSelectionListBoxItem.hpp"
#include "machgui/SingleSelectionListBox.hpp"
#include "machgui/AutoDeleteDisplayable.hpp"

#include <functional>

class MachGuiDropDownListBoxItem;

class MachGuiDropDownListBox
    : public GuiSingleSelectionListBox
    , public MachGuiAutoDeleteDisplayable
{
public:
    using ChoiceCallback = std::function<void(const std::string&)>;
    using CloseCallback = std::function<void()>;

    MachGuiDropDownListBox(
        MachGuiStartupScreens* pParent,
        const Gui::Box& box,
        size_t horizontalSpacing,
        size_t verticalSpacing,
        size_t scrollInc,
        size_t itemWidth,
        const ctl_vector<std::string>& itemText,
        bool whiteFont = false);

    ~MachGuiDropDownListBox() override;

    bool containsMousePointer() override;
    void update() override;
    void setSelectedCallback(ChoiceCallback callback);
    void setClosedCallback(CloseCallback callback);

protected:
    void doDisplay() override;
    virtual void itemSelected(const std::string& text);

    virtual MachGuiDropDownListBoxItem* createListBoxItem(
        MachGuiStartupScreens* pStartupScreens,
        MachGuiDropDownListBox* pListBox,
        size_t width,
        const std::string& text,
        bool whiteFont);

private:
    friend class MachGuiDropDownListBoxItem;
    friend std::ostream& operator<<(std::ostream& o, const MachGuiDropDownListBox& t);
    void CLASS_INVARIANT;

    // Data members...
    ctl_vector<std::string> itemText_;
    size_t itemWidth_;
    double timeInterval_;
    double timeStart_;
    size_t nextItem_;
    bool whiteFont_;
    ChoiceCallback selectedCallback_{};
    CloseCallback closedCallback_{};
};

class MachGuiDropDownListBoxItem : public MachGuiSingleSelectionListBoxItem
{
public:
    MachGuiDropDownListBoxItem(
        MachGuiStartupScreens* pStartupScreens,
        MachGuiDropDownListBox* pListBox,
        size_t width,
        const std::string& text,
        bool whiteFont);

protected:
    void doDisplay() override;

    void select() override;

    void doHandleMouseClickEvent(const GuiMouseEvent& rel) override;

    static GuiBmpFont getWhiteFont();

private:
    // Data members...
    MachGuiDropDownListBox* pListBox_;
    bool whiteFont_;
};

#endif

/* End DROPDOWN.HPP *************************************************/
