/*
 * C T X L O A D . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/MenuContext/CtxLoad.hpp"

#include "machgui/MessageBoxResponder.hpp"
#include "machgui/SingleSelectionListBox.hpp"
#include "machgui/SingleSelectionListBoxItem.hpp"
#include "machgui/StartupScreens.hpp"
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

//////////////////////////////////////////////////////////////////////////////////////////////

class MachGuiLoadGameDeleteMessageBoxResponder : public MachGuiMessageBoxResponder
{
public:
    MachGuiLoadGameDeleteMessageBoxResponder(MachGuiCtxLoad* pLoadCtx)
        : pLoadCtx_(pLoadCtx)
    {
    }

    bool okPressed() override
    {
        pLoadCtx_->deleteSavedGame();
        return true;
    }

private:
    MachGuiCtxLoad* pLoadCtx_;
};

//////////////////////////////////////////////////////////////////////////////////////////////

MachGuiCtxLoad::MachGuiCtxLoad(MachGuiStartupScreens* pStartupScreens)
    : MachGui::GameMenuContext("sg", pStartupScreens)
{
    // Standard buttons...
    pOkBtn_ = new MachGuiMenuButton(
        pStartupScreens,
        pStartupScreens,
        Gui::Box(364, 127, 555, 170) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_OK,
        MachGui::ButtonEvent::DUMMY_OK);
    pDeleteBtn_ = new MachGuiMenuButton(
        pStartupScreens,
        pStartupScreens,
        Gui::Box(364, 230, 555, 274) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_DELETE,
        MachGui::ButtonEvent::DELETE);
    MachGuiMenuButton* pCancelBtn = new MachGuiMenuButton(
        pStartupScreens,
        pStartupScreens,
        Gui::Box(364, 328, 555, 371) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_CANCEL,
        MachGui::ButtonEvent::EXIT);

    pCancelBtn->escapeControl(true);
    pOkBtn_->defaultControl(true);

    using ScrollBar = MachGui::Menu::TitledSelectionListOptions::ScrollBar;
    pSaveGameList_ = MachGui::Menu::addTitledSelectionList(
        pStartupScreens,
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
    if (autoLoadGame_)
    {
        pStartupScreens_->buttonAction(MachGui::ButtonEvent::OK);
    }
    else
    {
        animations_.update();
    }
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
            pStartupScreens_, pSaveGameList_, pSaveGameList_->width(), label);
        pItem->setSelectedCallback([this, pSavedGame = &savedGame] {
            pSelectedSaveGame_ = pSavedGame;
            pDeleteBtn_->setEnabled(true);
        });
    }

    // Get list to redraw.
    pSaveGameList_->childrenUpdated();
}

// virtual
bool MachGuiCtxLoad::okayToSwitchContext()
{
    if (pStartupScreens_->lastButtonEvent() == MachGui::ButtonEvent::OK)
    {
        // Unload game if one is currently being played.
        pStartupScreens_->unloadGame();

        // Load game
        pStartupScreens_->loadSavedGame(pSelectedSaveGame_);
    }

    return true;
}

///////////////////////////////////////////////////////////////////////////////////////////

class MachGuiLoadMessageBoxResponder : public MachGuiMessageBoxResponder
{
public:
    MachGuiLoadMessageBoxResponder(MachGuiCtxLoad* pLoadCtx)
        : pLoadCtx_(pLoadCtx)
    {
    }

    bool okPressed() override
    {
        pLoadCtx_->autoLoadGame();
        return true;
    }

private:
    MachGuiCtxLoad* pLoadCtx_;
};

///////////////////////////////////////////////////////////////////////////////////////////

// virtual
void MachGuiCtxLoad::buttonEvent(MachGui::ButtonEvent be)
{
    if (be == MachGui::ButtonEvent::DELETE)
    {
        if (pSelectedSaveGame_)
        {
            // Check that current player created this game and can therefore delete it.
            if (MachGuiDatabase::instance().hasCurrentPlayer() && pSelectedSaveGame_->hasPlayer()
                && &pSelectedSaveGame_->player() != &MachGuiDatabase::instance().currentPlayer())
            {
                GuiStrings strings;
                strings.push_back(MachGuiDatabase::instance().currentPlayer().name());
                pStartupScreens_->displayMsgBox(IDS_MENUMSG_SAVEDGAMENOTPLAYERS, strings);
            }
            else
            {
                pStartupScreens_->displayMsgBox(
                    IDS_MENUMSG_DELETESAVEDGAME,
                    new MachGuiLoadGameDeleteMessageBoxResponder(this));
            }
        }
    }
    else if (be == MachGui::ButtonEvent::DUMMY_OK)
    {
        if (!pSelectedSaveGame_)
        {
            pStartupScreens_->displayMsgBox(IDS_MENUMSG_SELECTSAVEDGAME);
        }
        else
        {
            pStartupScreens_->buttonAction(MachGui::ButtonEvent::OK);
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

void MachGuiCtxLoad::autoLoadGame()
{
    autoLoadGame_ = true;
}

/* End CTXLOAD.CPP **************************************************/
