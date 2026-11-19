/*
 * C T X L O A D . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/MenuContext/CtxLoad.hpp"

#include "machgui/ui/DialogHost.hpp"
#include "gui/Root.hpp"

#include "machgui/SingleSelectionListBox.hpp"
#include "machgui/SingleSelectionListBoxItem.hpp"
#include "machgui/db/Database.hpp"
#include "machgui/db/DbPlayer.hpp"
#include "machgui/db/DbSavedGame.hpp"
#include "machgui/gui.hpp"
#include "machgui/internal/strings.hpp"
#include "machgui/ui/MenuButton.hpp"
#include "machgui/ui/TitledPanel.hpp"

#include "gui/Manager.hpp"
#include "gui/ResolvedUiString.hpp"

#include "system/PathName.hpp"

#include <stdio.h>

MachGuiCtxLoad::MachGuiCtxLoad(
    GuiRoot* pMenuRoot,
    MachGui::MenuNavigation& navigation,
    MachGui::DialogHost& dialogs,
    std::function<void(MachGuiDbSavedGame&)> load)
    : MachGui::GameMenuContext("sg", pMenuRoot, navigation)
    , dialogs_(dialogs)
    , load_(std::move(load))
{
    // Standard buttons...
    const MachGui::MenuScreen cancelScreen = currentMenu() == MachGui::CTX_IGLOAD
        ? MachGui::CTX_INGAMEOP : MachGui::CTX_SINGLEPLAYER;
    pOkBtn_ = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(364, 127, 555, 170) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_OK,
        [this] { loadSelection(); });
    pDeleteBtn_ = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(364, 230, 555, 274) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_DELETE,
        [this] { confirmDelete(); });
    MachGuiMenuButton* pCancelBtn = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(364, 328, 555, 371) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_CANCEL,
        open(cancelScreen));

    pCancelBtn->escapeControl(true);
    pOkBtn_->defaultControl(true);
    setKeyActions([this] { loadSelection(); }, open(cancelScreen));

    using ScrollBar = MachGui::Menu::TitledSelectionListOptions::ScrollBar;
    pSaveGameList_ = MachGui::Menu::addTitledSelectionList(
        pMenuRoot,
        Gui::Box(75, 88, 291, 429),
        IDS_MENULB_LOADGAME,
        { .scrollBar = ScrollBar::BESIDE_LIST });

    updateSaveGameList();

    TEST_INVARIANT;
}

MachGuiCtxLoad::~MachGuiCtxLoad()
{
    TEST_INVARIANT;
}

void MachGuiCtxLoad::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiCtxLoad& t)
{

    o << "MachGuiCtxLoad " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiCtxLoad " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

// virtual
void MachGuiCtxLoad::update()
{
    animations_.update();
}

void MachGuiCtxLoad::updateSaveGameList()
{
    // Disable delete button, shift focus if necessary
    if (pDeleteBtn_->hasFocusSet())
    {
        GuiManager::instance().setFocus(pOkBtn_);
    }
    pDeleteBtn_->setEnabled(false);

    pSelectedSaveGame_ = nullptr;
    pSaveGameList_->deleteAllItems();

    // Add previously saved games into list box.
    uint numSavedGames = MachGuiDatabase::instance().nSavedGames();

    for (uint loop = 0; loop < numSavedGames; ++loop)
    {
        MachGuiDbSavedGame& savedGame = MachGuiDatabase::instance().savedGame(loop);
        std::string label = savedGame.userFileName();
        if (savedGame.hasPlayer())
            label += " (" + savedGame.player().name() + ')';

        auto* pItem = new MachGuiSingleSelectionListBoxItem(
            pSaveGameList_, pSaveGameList_->width(), label);
        pItem->setSelectedCallback([this, pSavedGame = &savedGame] {
            pSelectedSaveGame_ = pSavedGame;
            pDeleteBtn_->setEnabled(true);
        });
    }

    // Get list to redraw.
    pSaveGameList_->childrenUpdated();
}

// virtual
void MachGuiCtxLoad::loadSelection()
{
    if (!pSelectedSaveGame_)
    {
        dialogs_.notice(IDS_MENUMSG_SELECTSAVEDGAME);
        return;
    }

    load_(*pSelectedSaveGame_);
    navigate(MachGui::CTX_BACKTOGAME, false);
}

// virtual
void MachGuiCtxLoad::confirmDelete()
{
    if (pSelectedSaveGame_)
    {
        // Check that current player created this game and can therefore delete it.
        if (MachGuiDatabase::instance().hasCurrentPlayer() && pSelectedSaveGame_->hasPlayer()
            && &pSelectedSaveGame_->player() != &MachGuiDatabase::instance().currentPlayer())
        {
            GuiStrings strings;
            strings.push_back(MachGuiDatabase::instance().currentPlayer().name());
            dialogs_.notice(IDS_MENUMSG_SAVEDGAMENOTPLAYERS, strings);
        }
        else
        {
            dialogs_.confirm(
                IDS_MENUMSG_DELETESAVEDGAME,
                {.onOk = [this] {
                    deleteSavedGame();
                    return true;
                }});
        }
    }
}

void MachGuiCtxLoad::deleteSavedGame()
{
    PRE(pSelectedSaveGame_);

    remove(pSelectedSaveGame_->externalFileName().c_str());
    MachGuiDatabase::instance().removeSavedGame(pSelectedSaveGame_);
    MachGuiDatabase::instance().writeDatabase();
    updateSaveGameList();
}

/* End CTXLOAD.CPP **************************************************/
