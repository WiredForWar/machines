/*
 * M S G B O X . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/MessageBox.hpp"

#include "machgui/gui.hpp"
#include "machgui/internal/strings.hpp"
#include "machgui/menus_helper.hpp"
#include "machgui/ui/MenuButton.hpp"
#include "machgui/ui/MenuStyle.hpp"
#include "machgui/ui/MenuText.hpp"

#include "gui/GuiPainter.hpp"
#include "gui/Event.hpp"
#include "gui/Root.hpp"

MachGuiMessageBox::MachGuiMessageBox(
    GuiRoot& parent, const std::string& text, MBType type, const Response& respond)
    : GuiDisplayable(&parent, Gui::Box(0, 0, 640, 480) * MachGui::menuScaleFactor(), GuiDisplayable::LAYER5)
    , mbType_(type)
    , parent_(parent)
    , respond_(respond)
{
    animations_.init(this, animationFile(type), MachGui::menuScaleFactor());
    new MachGuiMenuText(
        this,
        Gui::Box(203, 157, 484, 293) * MachGui::menuScaleFactor(),
        text,
        MachGui::Menu::font(),
        MachGui::Menu::menuLightTextOptions(),
        Gui::AlignLeft);

    displayButtons();
    changed();
    useFastSecondDisplay(false);
}

// virtual
void MachGuiMessageBox::doDisplay()
{
    auto backdrop = parent_.getSharedBitmaps()->getNamedBitmap("backdrop");
    const auto backdropSize = backdrop->requestedSize().isNull() ? backdrop->size() : backdrop->requestedSize();
    using namespace machgui::helper::menus;
    // If the backdrop is the screen size, this would be the true top-left.
    int menuTop = y_from_screen_bottom(backdropSize.height, 2);
    int menuLeft = x_from_screen_left(backdropSize.width, 2);

    const GuiBitmap& boxBitmap = image();
    if (boxBitmap.isNull())
        return;

    GuiPainter::instance().blitInRequestedSize(
        boxBitmap,
        Gui::Coord(menuLeft, menuTop));
}

void MachGuiMessageBox::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiMessageBox& t)
{

    o << "MachGuiMessageBox " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiMessageBox " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

void MachGuiMessageBox::update()
{
    animations_.update();
}

void MachGuiMessageBox::displayButtons()
{
    const auto scale = MachGui::menuScaleFactor();
    const Gui::Box right(348, 324, 491, 355);
    const Gui::Box left(175, 324, 319, 355);

    if (mbType_ != MBOK)
    {
        auto* cancel = new MachGuiMenuButton(
            this, right * scale, mbType_ == MBYESNO ? IDS_MENUBTN_NO : IDS_MENUBTN_CANCEL,
            [respond = respond_] { respond(false); });
        cancel->escapeControl(true);
    }

    auto* ok = new MachGuiMenuButton(
        this, (mbType_ == MBOK ? right : left) * scale, mbType_ == MBYESNO ? IDS_MENUBTN_YES : IDS_MENUBTN_OK,
        [respond = respond_] { respond(true); });
    ok->defaultControl(true);
}

bool MachGuiMessageBox::doHandleKeyEvent(const GuiKeyEvent& event)
{
    if (event.state() != Gui::PRESSED)
        return false;

    const GuiKey key = event.key();
    if (key != Device::KeyCode::ESCAPE && key != Device::KeyCode::ENTER)
        return false;

    const Response respond = respond_;
    respond(key == Device::KeyCode::ENTER);
    return true;
}

const GuiBitmap& MachGuiMessageBox::image() const
{
    if (mbType_ == MBOKCANCEL || mbType_ == MBYESNO)
        return MachGui::okCancelMsgBoxBmp();

    return MachGui::okMsgBoxBmp();
}

// static
SysPathName MachGuiMessageBox::animationFile(MBType mbType)
{
    if (mbType == MBOKCANCEL || mbType == MBYESNO)
        return SysPathName("gui/menu/mb_anim2.anm");

    return SysPathName("gui/menu/mb_anims.anm");
}
/* End MSGBOX.CPP ***************************************************/
