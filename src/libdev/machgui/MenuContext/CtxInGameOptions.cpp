/*
 * C T X I N G A M . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/MenuContext/CtxInGameOptions.hpp"

#include "machgui/ui/DialogHost.hpp"
#include "gui/Root.hpp"

#include "machgui/gui.hpp"
#include "network/Network.hpp"
#include "machlog/Messaging/Network.hpp"
#include "system/PathName.hpp"
#include "machgui/ui/MenuButton.hpp"
#include "machgui/db/Database.hpp"
#include "machgui/internal/strings.hpp"

#include "machlog/GameSession.hpp"
#include "world4d/Sound/SoundManager.hpp"

MachGuiCtxInGameOptions::MachGuiCtxInGameOptions(
    GuiRoot* pMenuRoot,
    MachGui::MenuNavigation& navigation,
    MachGui::DialogHost& dialogs,
    MachGui::GameType gameType,
    MachGui::GameMenuActions gameActions)
    : MachGui::GameMenuContext("se", pMenuRoot, navigation)
    , dialogs_(dialogs)
    , gameType_(gameType)
    , gameActions_(std::move(gameActions))
{
    // Setup all the buttons on this screen.
    MachGuiMenuButton* pContinueBtn = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(90, 72, 281, 115) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_CONTINUE,
        open(MachGui::CTX_BACKTOGAME, false));
    MachGuiMenuButton* pBriefingBtn = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(90, 178, 281, 222) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_BRIEFING,
        open(MachGui::CTX_IGBRIEFING));
    MachGuiMenuButton* pRestartBtn = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(90, 282, 281, 326) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_RESTART,
        [this] { gameActions_.restart(); });
    MachGuiMenuButton* pHotkeysBtn = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(90, 377, 281, 420) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_HOTKEYS,
        open(MachGui::CTX_HOTKEYS));
    MachGuiMenuButton* pOptionsBtn = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(344, 72, 536, 114) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_OPTIONS,
        open(MachGui::CTX_IGOPTIONS));
    MachGuiMenuButton* pSaveBtn = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(344, 178, 536, 221) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_SAVEGAME,
        open(MachGui::CTX_SAVE));
    MachGuiMenuButton* pLoadBtn = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(344, 282, 536, 325) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_LOADGAME,
        open(MachGui::CTX_IGLOAD));
    MachGuiMenuButton* pExitBtn = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(344, 377, 536, 419) * MachGui::menuScaleFactor(),
        NetNetwork::instance().isLobbiedGame() ? IDS_MENUBTN_EXIT_TO_ZONE : IDS_MENUBTN_EXITGAME,
        [this] { leaveGame(); });

#ifdef DEMO
    setKeyActions(open(MachGui::CTX_BACKTOGAME, false), [this] { leaveGame(); });
#else
    setKeyActions(open(MachGui::CTX_BACKTOGAME, false));
#endif

    // Setup nav overrides
    pContinueBtn->setRightNavControl(pOptionsBtn);
    pContinueBtn->setLeftNavControl(pOptionsBtn);
    pContinueBtn->setUpNavControl(pHotkeysBtn);
    pContinueBtn->setDownNavControl(pBriefingBtn);

    pBriefingBtn->setRightNavControl(pSaveBtn);
    pBriefingBtn->setLeftNavControl(pSaveBtn);
    pBriefingBtn->setUpNavControl(pContinueBtn);
    pBriefingBtn->setDownNavControl(pRestartBtn);

    pRestartBtn->setRightNavControl(pLoadBtn);
    pRestartBtn->setLeftNavControl(pLoadBtn);
    pRestartBtn->setUpNavControl(pBriefingBtn);
    pRestartBtn->setDownNavControl(pHotkeysBtn);

    pHotkeysBtn->setRightNavControl(pExitBtn);
    pHotkeysBtn->setLeftNavControl(pExitBtn);
    pHotkeysBtn->setUpNavControl(pRestartBtn);
    pHotkeysBtn->setDownNavControl(pContinueBtn);

    pOptionsBtn->setRightNavControl(pContinueBtn);
    pOptionsBtn->setLeftNavControl(pContinueBtn);
    pOptionsBtn->setUpNavControl(pExitBtn);
    pOptionsBtn->setDownNavControl(pSaveBtn);

    pSaveBtn->setRightNavControl(pBriefingBtn);
    pSaveBtn->setLeftNavControl(pBriefingBtn);
    pSaveBtn->setUpNavControl(pOptionsBtn);
    pSaveBtn->setDownNavControl(pLoadBtn);

    pLoadBtn->setRightNavControl(pRestartBtn);
    pLoadBtn->setLeftNavControl(pRestartBtn);
    pLoadBtn->setUpNavControl(pSaveBtn);
    pLoadBtn->setDownNavControl(pExitBtn);

    pExitBtn->setRightNavControl(pHotkeysBtn);
    pExitBtn->setLeftNavControl(pHotkeysBtn);
    pExitBtn->setUpNavControl(pLoadBtn);
    pExitBtn->setDownNavControl(pOptionsBtn);

    // Disable buttons that don't make sense in particular game modes
#ifdef DEMO
    pLoadBtn->setEnabled(false);
    pSaveBtn->setEnabled(false);
    pHotkeysBtn->setEnabled(false);
#endif
    if (gameType_ == MachGui::MULTIGAME)
    {
        pBriefingBtn->setEnabled(false);
        pRestartBtn->setEnabled(false);
        pSaveBtn->setEnabled(false);
        pLoadBtn->setEnabled(false);
    }
    else if (gameType_ == MachGui::SKIRMISHGAME)
    {
        pBriefingBtn->setEnabled(false);
    }

    if (!MachGuiDatabase::instance().hasCurrentScenario())
        pSaveBtn->setEnabled(false);

    TEST_INVARIANT;
}

MachGuiCtxInGameOptions::~MachGuiCtxInGameOptions()
{
    TEST_INVARIANT;
}

void MachGuiCtxInGameOptions::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiCtxInGameOptions& t)
{

    o << "MachGuiCtxInGameOptions " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiCtxInGameOptions " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

// virtual
void MachGuiCtxInGameOptions::update()
{
    animations_.update();
}

// virtual
void MachGuiCtxInGameOptions::leaveGame()
{
    const MachGui::GameType type = gameType_;
    if (NetNetwork::instance().isLobbiedGame())
    {
        dialogs_.confirm(
            IDS_MENUMSG_QUIT,
            {.onOk = [this] {
                gameActions_.unload();
                W4dSoundManager::instance().unloadAll();
                MachLogGameSession::instance().end();
                return true;
            }},
            true);
        return;
    }

    gameActions_.unload();
    W4dSoundManager::instance().unloadAll();
    // if we got into this screen via a lobby session then we need to terminate correctly at this point.

    switch (type)
    {
        case MachGui::CAMPAIGNGAME:
            navigate(MachGui::CTX_SCENARIO);
            break;
        case MachGui::SKIRMISHGAME:
            navigate(MachGui::CTX_SKIRMISH);
            break;
        case MachGui::MULTIGAME:
            navigate(MachGui::CTX_JOIN);
            break;
        case MachGui::NOGAME:
            break;
    }
}

/* End CTXINGAM.CPP *************************************************/
