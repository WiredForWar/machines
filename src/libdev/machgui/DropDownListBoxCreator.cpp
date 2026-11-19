/*
 * D R O P D W N C . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/DropDownListBoxCreator.hpp"
#include "machgui/DropDownPlacement.hpp"
#include "machgui/gui.hpp"
#include "machgui/StartupScreens.hpp"
#include "machgui/SingleSelectionListBoxItem.hpp"
#include "machgui/ui/MenuStyle.hpp"
#include "gui/Font.hpp"
#include "gui/GuiPainter.hpp"
#include "gui/Event.hpp"

#include <utility>

MachGuiDropDownListBoxCreator::MachGuiDropDownListBoxCreator(
    GuiDisplayable* pParent,
    MachGuiStartupScreens* pStartupScreens,
    int width,
    bool whiteFont,
    bool border)
    : MachGuiDropDownListBoxCreator(pParent, pStartupScreens, Gui::Coord{}, width, whiteFont, border)
{
}

MachGuiDropDownListBoxCreator::MachGuiDropDownListBoxCreator(
    GuiDisplayable* pParent,
    MachGuiStartupScreens* pStartupScreens,
    const Gui::Coord& relCoord,
    int width,
    bool whiteFont,
    bool border)
    : GuiDisplayable(pParent, Gui::Box(relCoord, width, reqHeight(border)))
    , pStartupScreens_(pStartupScreens)
    , whiteFont_(whiteFont)
    , popupWhiteFont_(whiteFont)
    , border_(border)
{
    setAcceptsFocus(true);

    TEST_INVARIANT;
}

MachGuiDropDownListBoxCreator::~MachGuiDropDownListBoxCreator()
{
    TEST_INVARIANT;
}

void MachGuiDropDownListBoxCreator::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiDropDownListBoxCreator& t)
{

    o << "MachGuiDropDownListBoxCreator " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiDropDownListBoxCreator " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

std::string MachGuiDropDownListBoxCreator::currentText() const
{
    if (currentIndex_ < 0 || static_cast<size_t>(currentIndex_) >= strings_.size())
    {
        return {};
    }

    return strings_.at(static_cast<size_t>(currentIndex_));
}

void MachGuiDropDownListBoxCreator::setCurrentText(const std::string& newText)
{
    setCurrentIndex(findTextIndex(newText));
}

int MachGuiDropDownListBoxCreator::findTextIndex(const std::string& text) const
{
    for (size_t i = 0; i < strings_.size(); ++i)
    {
        if (strings_.at(i) == text)
            return static_cast<int>(i);
    }
    return -1;
}

void MachGuiDropDownListBoxCreator::activateText(const std::string& text)
{
    setCurrentIndex(findTextIndex(text), true);
}

int MachGuiDropDownListBoxCreator::currentIndex() const
{
    return currentIndex_;
}

void MachGuiDropDownListBoxCreator::setCurrentIndex(int index)
{
    setCurrentIndex(index, false);
}

void MachGuiDropDownListBoxCreator::setCurrentIndex(int index, bool activated)
{
    const bool indexChanged = currentIndex_ != index;
    if (indexChanged)
    {
        currentIndex_ = index;
        changed();
    }

    if (notifyOnActivation_ ? activated : indexChanged)
    {
        // Keep a copy: the callback can destroy this object.
        if (auto callback = selectionCallback_)
            callback();
    }
}

void MachGuiDropDownListBoxCreator::setAvailText(const GuiStrings& availText)
{
    strings_ = availText;

    if (!strings_.empty())
    {
        setCurrentIndex(0);
    }
    else
    {
        setCurrentIndex(-1);
    }
}

// static
size_t MachGuiDropDownListBoxCreator::reqHeight(bool border)
{
    const size_t scale = MachGui::menuScaleFactor();

    // Room either side of the capitals, with the border outside it. Measured from the
    // capitals and not from the height of a line, because a line keeps room above it
    // for the few glyphs that reach higher than a capital, and a box built around the
    // line rather than around what is drawn in it is short of that much at the bottom.
    //
    // Only a drop down that draws a border keeps the room for one. The capitals sit in
    // the middle of whatever height this comes to, so room kept for a border that is
    // never drawn is a gap above the capitals that nothing beside them has.
    const size_t padding = 2 * scale;
    const size_t borderThickness = border ? 1 * scale : 0;

    return getFont().capHeight() + 2 * (padding + borderThickness);
}

Gui::Size MachGuiDropDownListBoxCreator::sizeHint() const
{
    // As wide as it was made, since only whoever placed it knows what it lines up
    // with, and as tall as its own content asks for.
    return Gui::Size(width(), reqHeight(border_));
}

// virtual
void MachGuiDropDownListBoxCreator::doHandleMouseEnterEvent(const GuiMouseEvent& /*rel*/)
{
    if (!isEnabled())
        return;

    hovered_ = true;
    changed();
}

// virtual
void MachGuiDropDownListBoxCreator::doHandleMouseExitEvent(const GuiMouseEvent& /*rel*/)
{
    hovered_ = false;
    changed();
}

// virtual
void MachGuiDropDownListBoxCreator::doHandleMouseClickEvent(const GuiMouseEvent& rel)
{
    if (!isEnabled() || strings_.empty() || rel.leftButton() != Gui::RELEASED)
        return;

    const int itemHeight = static_cast<int>(MachGuiSingleSelectionListBoxItem::reqHeight());
    // The items are drawn overlapping by the one pixel their borders share, which is
    // a pixel of the art and so grows with it. Left at one, the list stretched by a
    // pixel an item and every item after the first sat low in its row.
    const int itemSpacing = itemHeight - 1 * static_cast<int>(MachGui::menuScaleFactor());

    // The list becomes a child of the menu root, so it has to be placed, and kept,
    // in that root's own space.
    const Gui::Coord rootOrigin = pStartupScreens_->absoluteCoord();
    const Gui::Box anchor(
        Gui::Coord(
            absoluteBoundary().minCorner().x() - rootOrigin.x(),
            absoluteBoundary().minCorner().y() - rootOrigin.y()),
        width(),
        height());
    const Gui::Box bounds(0, 0, pStartupScreens_->width(), pStartupScreens_->height());

    // A list too long for the space shows as much of itself as fits, and the rest is
    // reached by scrolling.
    const MachGui::DropDownPlacement placement
        = MachGui::dropDownPlacement(anchor, bounds, itemHeight, itemSpacing, strings_.size());

    if (placement.visibleItems == 0)
        return;

    // Make sure that selected string appears first in list
    ctl_vector<std::string> orderedStrings;
    orderedStrings.push_back(currentText());

    for (auto iter = strings_.begin(); iter != strings_.end(); ++iter)
    {
        // Ignore current selection, do not add into list again.
        if (strcasecmp((*iter).c_str(), orderedStrings.front().c_str()) != 0)
        {
            orderedStrings.push_back((*iter));
        }
    }

    createDropDownList(pStartupScreens_, placement.box, 1000, itemSpacing, 1, width(), orderedStrings, this);
}

// virtual
void MachGuiDropDownListBoxCreator::doDisplay()
{
    int offset = 0;
    if (border_)
    {
        offset = 1 * MachGui::menuScaleFactor();
    }
    int offset2 = 2 * offset;

    // The text sits on the line the box gives it, so that a label beside the box is
    // on the same one however much taller or shorter than its text the box is.
    Gui::Coord textPos(
        absoluteBoundary().minCorner().x() + 1 * MachGui::menuScaleFactor() + offset,
        absoluteBoundary().minCorner().y() + Gui::textTopIn(height(), getFont()));

    // The highlight covers the whole box. Where there is a border it is drawn over the
    // highlight afterwards, leaving it filling the room inside; where there is none
    // there is nothing to cover it and it fills the box. Drawn a scaled pixel short it
    // came out right only when a border made up the difference, and a borderless drop
    // down was left highlighted a pixel short under its text.

    if (!isEnabled())
    {
        GuiPainter::instance()
            .drawText(currentText(), Ren::Point(textPos.x(), textPos.y()), getDisabledFont(), width() - offset2);
    }
    else if (hovered_)
    {
        if (isFocusControl())
        {
            GuiPainter::instance().blit(
                MachGui::longYellowGlowBmp(),
                Gui::Box(0, 0, width(), height()),
                absoluteBoundary().minCorner());
        }
        else
        {
            GuiPainter::instance().blit(
                MachGui::longGlowBmp(),
                Gui::Box(0, 0, width(), height()),
                absoluteBoundary().minCorner());
        }
        GuiPainter::instance().drawText(currentText(), Ren::Point(textPos.x(), textPos.y()), getHighlightFont(), width() - offset2);
    }
    else
    {
        if (isFocusControl())
        {
            GuiPainter::instance().blit(
                MachGui::longYellowGlowBmp(),
                Gui::Box(0, 0, width(), height()),
                absoluteBoundary().minCorner());

            GuiPainter::instance().drawText(currentText(), Ren::Point(textPos.x(), textPos.y()), getHighlightFont(), width() - offset2);
        }
        else
        {
            // Draw list box item text
            if (whiteFont_)
            {
                GuiPainter::instance().drawText(currentText(), Ren::Point(textPos.x(), textPos.y()), getWhiteFont(), width() - offset2);
            }
            else
            {
                GuiPainter::instance().drawText(currentText(), Ren::Point(textPos.x(), textPos.y()), getFont(), width() - offset2);
            }
        }
    }

    if (border_)
    {
        GuiPainter::instance().hollowRectangle(
            absoluteBoundary(),
            MachGui::DARKSANDY(),
            1 * MachGui::menuScaleFactor());
    }
}

MachGuiDropDownListBox* MachGuiDropDownListBoxCreator::createDropDownList(
    MachGuiStartupScreens* pParent,
    const Gui::Box& box,
    size_t horizontalSpacing,
    size_t verticalSpacing,
    size_t scrollInc,
    size_t itemWidth,
    const ctl_vector<std::string>& itemText,
    MachGuiDropDownListBoxCreator*)
{
    auto* pPopup = new MachGuiDropDownListBox(
        pParent, box, horizontalSpacing, verticalSpacing, scrollInc, itemWidth, itemText, popupWhiteFont_);
    pPopup->setSelectedCallback([this](const std::string& text) { activateText(text); });
    return pPopup;
}

// static
GuiBmpFont MachGuiDropDownListBoxCreator::getFont()
{
    GuiBmpFont bmpFont = Gui::getFont(MachGui::Menu::smallFontLight());

    return bmpFont;
}

// static
GuiBmpFont MachGuiDropDownListBoxCreator::getWhiteFont()
{
    GuiBmpFont bmpFont = Gui::getFont(MachGui::Menu::smallFontWhite());

    return bmpFont;
}

// static
GuiBmpFont MachGuiDropDownListBoxCreator::getHighlightFont()
{
    GuiBmpFont bmpFont = Gui::getFont(MachGui::Menu::smallFontDark());

    return bmpFont;
}

// static
GuiBmpFont MachGuiDropDownListBoxCreator::getDisabledFont()
{
    // Dark against the backdrop, so the text reads as out of reach.
    GuiBmpFont bmpFont = Gui::getFont(MachGui::Menu::smallFontWhite());

    return bmpFont;
}

MachGuiDropDownList::MachGuiDropDownList(
    MachGuiStartupScreens* pParent,
    const Gui::Box& box,
    size_t horizontalSpacing,
    size_t verticalSpacing,
    size_t scrollInc,
    size_t itemWidth,
    const ctl_vector<std::string>& itemText,
    MachGuiDropDownListBoxCreator* pCreator)
    : MachGuiDropDownListBox(pParent, box, horizontalSpacing, verticalSpacing, scrollInc, itemWidth, itemText)
    , pCreator_(pCreator)
{
}

MachGuiDropDownList::MachGuiDropDownList(
    MachGuiStartupScreens* pParent,
    const Gui::Box& box,
    size_t horizontalSpacing,
    size_t verticalSpacing,
    size_t scrollInc,
    size_t itemWidth,
    const ctl_vector<std::string>& itemText,
    MachGuiDropDownListBoxCreator* pCreator,
    bool whiteFont)
    : MachGuiDropDownListBox(
        pParent,
        box,
        horizontalSpacing,
        verticalSpacing,
        scrollInc,
        itemWidth,
        itemText,
        whiteFont)
    , pCreator_(pCreator)
{
}

// virtual
void MachGuiDropDownList::itemSelected(const std::string& text)
{
    pCreator_->setCurrentText(text);

    MachGuiDropDownListBox::itemSelected(text);
}

// virtual
bool MachGuiDropDownListBoxCreator::doHandleNavigationKey(NavKey navKey, GuiDisplayable**)
{
    bool retValue = false;

    if (navKey == GuiDisplayable::NavKey::UP_ARROW)
    {
        std::string previousItem;
        std::string currentItem;
        bool itemSelected = false;

        // Find item before one selected
        for (GuiStrings::iterator i = strings_.begin(); i != strings_.end() && ! itemSelected; ++i)
        {
            previousItem = currentItem;

            currentItem = *i;

            itemSelected = currentItem == currentText();
        }

        // Didn't find previous item (first item was selected or there isn't any items to select)
        if (previousItem == "" && strings_.size() >= 1)
        {
            previousItem = strings_.back();
        }

        // Select the new item
        if (previousItem != "")
        {
            activateText(previousItem);
            retValue = true;
        }
    }
    else if (navKey == GuiDisplayable::NavKey::DOWN_ARROW)
    {
        std::string nextItem;
        bool itemSelected = false;

        // Find item after one selected
        GuiStrings::iterator i = strings_.begin();

        for (/*empty*/; i != strings_.end() && ! itemSelected; ++i)
        {
            itemSelected = (*i) == currentText();
        }

        // Found selected item, no select one after it...
        if (itemSelected)
        {
            if (i != strings_.end())
            {
                activateText(*i);
            }
            else
            {
                activateText(strings_.front());
            }

            retValue = true;
        }
    }

    return retValue;
}

// virtual
void MachGuiDropDownListBoxCreator::hasFocus(bool newValue)
{
    GuiDisplayable::hasFocus(newValue);

    changed();
}

void MachGuiDropDownListBoxCreator::setCurrentIndexChangedCallback(Callback callback)
{
    selectionCallback_ = std::move(callback);
    notifyOnActivation_ = false;
}

void MachGuiDropDownListBoxCreator::setActivatedCallback(Callback callback)
{
    selectionCallback_ = std::move(callback);
    notifyOnActivation_ = true;
}

void MachGuiDropDownListBoxCreator::setPopupWhiteFont(bool whiteFont)
{
    popupWhiteFont_ = whiteFont;
}

/* End DROPDWNC.CPP *************************************************/
