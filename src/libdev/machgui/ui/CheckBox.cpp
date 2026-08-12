/*
 * C H C K B O X . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/ui/CheckBox.hpp"

#include "gui/gui.hpp"
#include "system/PathName.hpp"
#include "gui/Event.hpp"
#include "gui/GuiPainter.hpp"
#include "machgui/gui.hpp"
#include "machgui/ui/MenuStyle.hpp"

static constexpr MexSize2d IndicatorSize = MexSize2d(12, 11);

MachGuiCheckBox::MachGuiCheckBox(
    GuiDisplayable* pParent,
    const Gui::Box& box,
    const ResolvedUiString& label)
    : GuiDisplayable(
        pParent,
        box)
    , label_(label)
    , font_(Gui::getFont(MachGui::Menu::smallFontLight()))
    , checkBmp_(MachGui::getScaledImage("gui/menu/check.bmp", MachGui::menuScaleFactor()))
    , uncheckBmp_(MachGui::getScaledImage("gui/menu/uncheck.bmp", MachGui::menuScaleFactor()))
    , checkFocusBmp_(MachGui::getScaledImage("gui/menu/checkf.bmp", MachGui::menuScaleFactor()))
    , uncheckFocusBmp_(MachGui::getScaledImage("gui/menu/uncheckf.bmp", MachGui::menuScaleFactor()))
    , checkHighlightBmp_(MachGui::getScaledImage("gui/menu/checkh.bmp", MachGui::menuScaleFactor()))
    , uncheckHighlightBmp_(MachGui::getScaledImage("gui/menu/uncheckh.bmp", MachGui::menuScaleFactor()))
{
    setAcceptsFocus(true);

    checkBmp_.enableColourKeying();
    uncheckBmp_.enableColourKeying();
    checkFocusBmp_.enableColourKeying();
    uncheckFocusBmp_.enableColourKeying();
    checkHighlightBmp_.enableColourKeying();
    uncheckHighlightBmp_.enableColourKeying();

    updateTextPosition();

    TEST_INVARIANT;
}

void MachGuiCheckBox::updateTextPosition()
{
    // The indicator sits in the corner, and the label ends a gap short of it, so both
    // of them follow the right hand edge wherever it goes.
    constexpr int spacing{8};

    textPos_ = Gui::Coord(
        width() - (IndicatorSize.width() + spacing) * MachGui::menuScaleFactor() - font_.horizontalAdvance(label_),
        font_.height() > height() ? 0 : Gui::textTopIn(height(), font_));
}

void MachGuiCheckBox::doResized()
{
    updateTextPosition();
}

MachGuiCheckBox::~MachGuiCheckBox()
{
    TEST_INVARIANT;
}

void MachGuiCheckBox::setChecked(bool isChecked)
{
    isChecked_ = isChecked;

    // Keep a copy: the callback can destroy this object.
    Callback callback = callback_;
    if (callback)
    {
        callback(this);
    }
}

void MachGuiCheckBox::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

// virtual
void MachGuiCheckBox::doDisplay()
{
    const auto ScaledSize = IndicatorSize * MachGui::menuScaleFactor();
    Gui::Coord indicatorPosition(
        absoluteBoundary().bottomRight()
        - Gui::Vec(ScaledSize.width(), ScaledSize.height() + 1 * Gui::uiScaleFactor()));

    {
        Gui::Coord pos = absoluteBoundary().topLeft() + textPos_;
        GuiPainter::instance().drawText(label_, Ren::Point(pos.x(), pos.y()), font_, font_.horizontalAdvance(label_));
    }

    if (isChecked_)
    {
        if (isFocusControl())
        {
            GuiPainter::instance().blit(checkFocusBmp_, indicatorPosition);
        }
        else if (isHighlighted_)
        {
            GuiPainter::instance().blit(checkHighlightBmp_, indicatorPosition);
        }
        else
        {
            GuiPainter::instance().blit(checkBmp_, indicatorPosition);
        }
    }
    else
    {
        if (isFocusControl())
        {
            GuiPainter::instance().blit(uncheckFocusBmp_, indicatorPosition);
        }
        else if (isHighlighted_)
        {
            GuiPainter::instance().blit(uncheckHighlightBmp_, indicatorPosition);
        }
        else
        {
            GuiPainter::instance().blit(uncheckBmp_, indicatorPosition);
        }
    }
}

// virtual
void MachGuiCheckBox::doHandleMouseClickEvent(const GuiMouseEvent& event)
{
    if (!hitButton(event.coord()))
        return;

    if (event.leftButton() == Gui::PRESSED)
    {
        setChecked(!isChecked_);
        changed();
    }
}

std::ostream& operator<<(std::ostream& o, const MachGuiCheckBox& t)
{

    o << "MachGuiCheckBox " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiCheckBox " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

// virtual
bool MachGuiCheckBox::executeControl()
{
    setChecked(!isChecked_);
    changed();

    return true;
}

// virtual
void MachGuiCheckBox::hasFocus(bool newValue)
{
    GuiDisplayable::hasFocus(newValue);

    changed();
}

Gui::Size MachGuiCheckBox::sizeHint() const
{
    // The label, the gap after it and the indicator. A check box given more room than
    // this keeps the indicator against its right hand edge and the label beside it.
    constexpr int spacing{8};
    const int chrome = (IndicatorSize.width() + spacing) * MachGui::menuScaleFactor();

    return Gui::Size(font_.horizontalAdvance(label_) + chrome, implicitHeight());
}

int MachGuiCheckBox::implicitHeight()
{
    return IndicatorSize.height() * MachGui::menuScaleFactor();
}

// virtual
void MachGuiCheckBox::doHandleMouseEnterEvent(const GuiMouseEvent& event)
{
    if (!hitButton(event.coord()))
        return;

    isHighlighted_ = true;
    changed();
}

void MachGuiCheckBox::doHandleContainsMouseEvent(const GuiMouseEvent& event)
{
    isHighlighted_ = hitButton(event.coord());
    changed();
}

// virtual
void MachGuiCheckBox::doHandleMouseExitEvent(const GuiMouseEvent& event)
{
    isHighlighted_ = false;

    changed();
}

bool MachGuiCheckBox::hitButton(Gui::Coord relCoord) const
{
    return relCoord.x() >= textPos_.x();
}

/* End CHCKBOX.CPP **************************************************/
