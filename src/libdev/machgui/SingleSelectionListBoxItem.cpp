/*
 * S S L I S T I T . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/SingleSelectionListBoxItem.hpp"

#include "machgui/SingleSelectionListBox.hpp"
#include "machgui/StartupScreens.hpp"
#include "machgui/gui.hpp"
#include "machgui/internal/SoundManager.hpp"
#include "machgui/ui/MenuStyle.hpp"

#include "gui/Event.hpp"
#include "gui/Font.hpp"
#include "gui/GuiPainter.hpp"

#include <utility>

MachGuiSingleSelectionListBoxItem::MachGuiSingleSelectionListBoxItem(
    MachGuiStartupScreens* pStartupScreens,
    MachGuiSingleSelectionListBox* pParentListBox,
    size_t width,
    const std::string& text)
    : GuiSingleSelectionListBoxItem(pParentListBox, width, reqHeight())
    , text_(text)
    , highlighted_(false)
    , pStartupScreens_(pStartupScreens)
    , pMyListBox_(pParentListBox)
{
    pMyListBox_->addListItem(this);

    pRootParent_ = static_cast<GuiRoot*>(pParentListBox->findRoot(this));

    TEST_INVARIANT;
}

// This variant utilized by MachGuiDropDownListBoxItem to initialize it. Hence, pMyListBox_ is null.
MachGuiSingleSelectionListBoxItem::MachGuiSingleSelectionListBoxItem(
    MachGuiStartupScreens* pStartupScreens,
    GuiSingleSelectionListBox* pParentListBox,
    size_t width,
    const std::string& text)
    : GuiSingleSelectionListBoxItem(pParentListBox, width, reqHeight())
    , text_(text)
    , highlighted_(false)
    , pStartupScreens_(pStartupScreens)
    , pMyListBox_(nullptr)
{
    pRootParent_ = static_cast<GuiRoot*>(pParentListBox->findRoot(this));

    TEST_INVARIANT;
}

MachGuiSingleSelectionListBoxItem::~MachGuiSingleSelectionListBoxItem()
{
    TEST_INVARIANT;

    if (pMyListBox_)
        pMyListBox_->removeListItem(this);
}

void MachGuiSingleSelectionListBoxItem::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiSingleSelectionListBoxItem& t)
{

    o << "MachGuiSingleSelectionListBoxItem "
      << reinterpret_cast<void*>(const_cast<MachGuiSingleSelectionListBoxItem*>(&t)) << " start" << std::endl;
    o << "MachGuiSingleSelectionListBoxItem "
      << reinterpret_cast<void*>(const_cast<MachGuiSingleSelectionListBoxItem*>(&t)) << " end" << std::endl;

    return o;
}

// static
size_t MachGuiSingleSelectionListBoxItem::reqHeight()
{
    size_t myReqHeight = getFont().height();

    myReqHeight += 5 * MachGui::menuScaleFactor();

    return myReqHeight;
}

// static
GuiBmpFont MachGuiSingleSelectionListBoxItem::getFont()
{
    GuiBmpFont bmpFont = Gui::getFont(MachGui::Menu::smallFontLight());

    return bmpFont;
}

// static
GuiBmpFont MachGuiSingleSelectionListBoxItem::getHighlightFont()
{
    GuiBmpFont bmpFont = Gui::getFont(MachGui::Menu::smallFontDark());

    return bmpFont;
}

// static
GuiBmpFont MachGuiSingleSelectionListBoxItem::getUnderlineFont()
{
    GuiBmpFont bmpFont = Gui::getFont(MachGui::Menu::smallFontDark());

    bmpFont.underline(true);

    return bmpFont;
}

// virtual
void MachGuiSingleSelectionListBoxItem::select()
{
    // Play select sound
    MachGuiSoundManager::instance().playSound("gui/sounds/listclik.wav");

    changed();

    // Keep a copy: the callback can destroy this item and its list.
    if (auto callback = selectedCallback_)
        callback();
}

void MachGuiSingleSelectionListBoxItem::setSelectedCallback(SelectionCallback callback)
{
    selectedCallback_ = std::move(callback);
}

void MachGuiSingleSelectionListBoxItem::setUnselectedCallback(SelectionCallback callback)
{
    unselectedCallback_ = std::move(callback);
}

void MachGuiSingleSelectionListBoxItem::setActivationHandler(SelectionCallback handler)
{
    activationHandler_ = std::move(handler);
}

void MachGuiSingleSelectionListBoxItem::activate()
{
    if (auto handler = activationHandler_)
        handler();
    else
        selectThisItem();
}

// virtual
void MachGuiSingleSelectionListBoxItem::unselect()
{
    changed();

    if (auto callback = unselectedCallback_)
        callback();
}

// virtual
void MachGuiSingleSelectionListBoxItem::doDisplay()
{
    GuiBmpFont textFont = isSelected() ? getUnderlineFont() : (isHighlighted() ? getHighlightFont() : getFont());

    // An item stands one scaled pixel short of its own height, since it shares that
    // pixel with the item below it, and the highlight is drawn to that shorter figure.
    // The capitals sit in the middle of it, which is not a whole number of scaled
    // pixels down: it is one and a half of them, so it has to be worked out rather
    // than written down.
    const int itemHeight = static_cast<int>(height()) - 1 * static_cast<int>(Gui::uiScaleFactor());

    const Gui::Coord textPos(
        absoluteBoundary().minCorner().x() + 1 * Gui::uiScaleFactor(),
        absoluteBoundary().minCorner().y() + Gui::textTopIn(itemHeight, textFont));

    if (isSelected() || isHighlighted())
    {
        const Gui::Box itemBox(0, 0, width(), itemHeight);

        if (pMyListBox_ && pMyListBox_->isFocusControl())
        {
            GuiPainter::instance().blit(MachGui::longYellowGlowBmp(), itemBox, absoluteBoundary().minCorner());
        }
        else
        {
            GuiPainter::instance().blit(MachGui::longGlowBmp(), itemBox, absoluteBoundary().minCorner());
        }
    }

    GuiPainter::instance().drawText(text_, Ren::Point(textPos.x(), textPos.y()), textFont, static_cast<int>(width()));
}

bool MachGuiSingleSelectionListBoxItem::isHighlighted() const
{
    return isEnabled() && highlighted_;
}

// virtual
void MachGuiSingleSelectionListBoxItem::doHandleMouseEnterEvent(const GuiMouseEvent& /*rel*/)
{
    if (!isEnabled())
        return;

    // Play enter sound
    MachGuiSoundManager::instance().playSound("gui/sounds/listhigh.wav");

    highlighted_ = true;

    if (!isSelected())
        changed();
}

// virtual
void MachGuiSingleSelectionListBoxItem::doHandleMouseExitEvent(const GuiMouseEvent& /*rel*/)
{
    highlighted_ = false;

    if (!isSelected())
        changed();
}

void MachGuiSingleSelectionListBoxItem::doHandleMouseClickEvent(const GuiMouseEvent& rel)
{
    if (isEnabled() && rel.leftButton() == Gui::PRESSED)
        activate();
}

const std::string& MachGuiSingleSelectionListBoxItem::text() const
{
    return text_;
}

MachGuiStartupScreens* MachGuiSingleSelectionListBoxItem::startupScreens()
{
    return pStartupScreens_;
}

MachGuiSingleSelectionListBox* MachGuiSingleSelectionListBoxItem::myListBox()
{
    return pMyListBox_;
}

/* End SSLISTIT.CPP *************************************************/
