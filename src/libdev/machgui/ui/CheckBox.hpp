/*
 * C H C K B O X . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiCheckBox

    Check box class.
*/

#pragma once

#include "gui/Displayable.hpp"
#include "gui/Font.hpp"
#include "gui/ResolvedUiString.hpp"

class MachGuiStartupScreens;

class MachGuiCheckBox
    : public GuiDisplayable
// Canonical form revoked
{
public:
    using Callback = std::function<void(MachGuiCheckBox*)>;

    // Takes the room the label, the gap after it and the indicator need. Whatever
    // places it says where it goes, and a check box given more room than this keeps
    // the indicator against its right hand edge.
    MachGuiCheckBox(GuiDisplayable* pParent, const ResolvedUiString& label);
    ~MachGuiCheckBox() override;

    // Check/uncheck box
    void setChecked(bool isChecked);

    // Determine if isChecked
    bool isChecked() const { return isChecked_; }

    void setCallback(Callback callback) { callback_ = callback; }

    void CLASS_INVARIANT;

    bool executeControl() override;
    void hasFocus(bool) override;

    static int implicitHeight();

    Gui::Size sizeHint() const override;

protected:
    void doDisplay() override;
    void doResized() override;
    void doHandleMouseClickEvent(const GuiMouseEvent& event) override;
    void doHandleMouseEnterEvent(const GuiMouseEvent& event) override;
    void doHandleContainsMouseEvent(const GuiMouseEvent& event) override;
    void doHandleMouseExitEvent(const GuiMouseEvent& event) override;
    bool hitButton(Gui::Coord relCoord) const;

private:
    friend std::ostream& operator<<(std::ostream& o, const MachGuiCheckBox& t);

    MachGuiCheckBox(const MachGuiCheckBox&) = delete;
    MachGuiCheckBox& operator=(const MachGuiCheckBox&) = delete;

    std::string label_;
    // The label ends a gap short of the indicator, both of them measured from the
    // right hand edge, so this follows the width.
    void updateTextPosition();

    Gui::Coord textPos_{};
    bool isChecked_{};
    bool isHighlighted_{};
    Callback callback_;
    GuiBmpFont font_;
    GuiBitmap checkBmp_;
    GuiBitmap uncheckBmp_;
    GuiBitmap checkFocusBmp_;
    GuiBitmap uncheckFocusBmp_;
    GuiBitmap checkHighlightBmp_;
    GuiBitmap uncheckHighlightBmp_;
};
