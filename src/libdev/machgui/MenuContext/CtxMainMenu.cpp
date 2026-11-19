/*
 * C T X M M E N U . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/MenuContext/CtxMainMenu.hpp"

#include "machgui/ui/DialogHost.hpp"
#include "gui/Root.hpp"

#include "machgui/gui.hpp"
#include "machgui/ui/MenuButton.hpp"
#include "machgui/ui/MenuStyle.hpp"
#include "machgui/ui/MenuText.hpp"
#include "machgui/Animation.hpp"
#include "machgui/internal/strings.hpp"
#include "gui/Font.hpp"
#include "system/PathName.hpp"

MachGuiCtxMainMenu::MachGuiCtxMainMenu(
    GuiRoot* pMenuRoot,
    MachGui::MenuNavigation& navigation,
    MachGui::DialogHost& dialogs)
    : MachGui::GameMenuContext("sa", pMenuRoot, navigation)
    , dialogs_(dialogs)
{
    // Access all menu fonts to make sure they are loaded ready for other context to use. This will
    // stop annoying pauses as other context access and use fonts for the first time.
    Gui::getFont(MachGui::Menu::smallFontDark());
    Gui::getFont(MachGui::Menu::smallFontLight());
    Gui::getFont(MachGui::Menu::smallFontWhite());

#ifdef DEMO
    new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(368, 40, 527, 75) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_CAMPAIGN,
        open(MachGui::CTX_SCENARIO));
    new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(368, 130, 527, 165) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_MULTIPLAYER,
        open(MachGui::CTX_MULTIPLAYER));
    new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(368, 217, 527, 252) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_SKIRMISH,
        open(MachGui::CTX_SKIRMISH));
    new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(368, 297, 527, 332) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_OPTIONS,
        open(MachGui::CTX_OPTIONS));
    MachGuiMenuButton* pExitBtn = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(117, 410, 275, 445) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_EXIT,
        [this] { confirmQuit(); });

#else
    new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(368, 40, 527, 75) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_SINGLEPLAYER,
        open(MachGui::CTX_SINGLEPLAYER));
    new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(368, 130, 527, 165) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_MULTIPLAYER,
        open(MachGui::CTX_MULTIPLAYER));
    new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(368, 217, 527, 252) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_OPTIONS,
        open(MachGui::CTX_OPTIONS));
    MachGuiMenuButton* pExitBtn = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(368, 297, 527, 332) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_EXIT,
        [this] { confirmQuit(); });

#endif

    // Create exit button, responds to escape...
    pExitBtn->escapeControl(true);
    setKeyActions({}, [this] { confirmQuit(); });

    new MachGuiMenuText(
        pMenuRoot,
        Gui::Box(97, 32, 243, 122) * MachGui::menuScaleFactor(),
        IDS_MENU_MAINMENU,
        MachGui::Menu::font(),
        MachGui::Menu::menuLightTextOptions());

    TEST_INVARIANT;
}

MachGuiCtxMainMenu::~MachGuiCtxMainMenu()
{
    TEST_INVARIANT;
}

void MachGuiCtxMainMenu::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiCtxMainMenu& t)
{

    o << "MachGuiCtxMainMenu " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiCtxMainMenu " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

void MachGuiCtxMainMenu::update()
{
    if (quit_)
    {
#ifdef DEMO
        navigate(MachGui::CTX_SPLASH1);
#else
        navigate(MachGui::CTX_FINISH);
#endif
    }
    else
    {
        animations_.update();
    }
}

// virtual
void MachGuiCtxMainMenu::confirmQuit()
{
    dialogs_.confirm(
        IDS_MENUMSG_QUIT,
        {.onOk = [this] {
            quit_ = true;
            return true;
        }},
        true);
}

/* End CTXMMENU.CPP *************************************************/
