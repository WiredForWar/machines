/*
 * C T X S I N G L . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/MenuContext/CtxSinglePlayer.hpp"

#include "machgui/gui.hpp"
#include "machgui/ui/MenuButton.hpp"
#include "machgui/ui/MenuStyle.hpp"
#include "machgui/ui/MenuText.hpp"
#include "machgui/StartupScreens.hpp"
#include "machgui/internal/strings.hpp"

MachGuiCtxSinglePlayer::MachGuiCtxSinglePlayer(MachGuiStartupScreens* pStartupScreens)
    : MachGui::GameMenuContext("si", pStartupScreens)
{
    using enum MachGuiStartupScreens::Context;

    new MachGuiMenuButton(
        pStartupScreens,
        Gui::Box(401, 62, 588, 105) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_CAMPAIGN,
        [pStartupScreens] { pStartupScreens->navigateTo(CTX_CAMPAIGN, true); });
    new MachGuiMenuButton(
        pStartupScreens,
        Gui::Box(401, 169, 588, 211) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_SKIRMISH,
        [pStartupScreens] { pStartupScreens->navigateTo(CTX_SKIRMISH, true); });
    new MachGuiMenuButton(
        pStartupScreens,
        Gui::Box(401, 272, 588, 314) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_LOADGAME,
        [pStartupScreens] { pStartupScreens->navigateTo(CTX_LOAD, true); });
    MachGuiMenuButton* pCancelBtn = new MachGuiMenuButton(
        pStartupScreens,
        Gui::Box(401, 370, 588, 412) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_CANCEL,
        [pStartupScreens] { pStartupScreens->navigateTo(CTX_MAINMENU, true); });
    new MachGuiMenuText(
        pStartupScreens,
        Gui::Box(82, 292, 262, 399) * MachGui::menuScaleFactor(),
        IDS_MENU_SINGLEPLAYER,
        MachGui::Menu::font(),
        MachGui::Menu::menuLightTextOptions());
    pCancelBtn->escapeControl(true);

    TEST_INVARIANT;
}

MachGuiCtxSinglePlayer::~MachGuiCtxSinglePlayer()
{
    TEST_INVARIANT;
}

void MachGuiCtxSinglePlayer::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiCtxSinglePlayer& t)
{

    o << "MachGuiCtxSinglePlayer " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiCtxSinglePlayer " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

// virtual
void MachGuiCtxSinglePlayer::update()
{
    animations_.update();
}

/* End CTXSINGL.CPP *************************************************/
