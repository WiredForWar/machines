/*
 * C T X S A V E . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/MenuContext/CtxSave.hpp"

#include "machgui/ui/DialogHost.hpp"
#include "gui/Root.hpp"

#include "machgui/EditBoxListBoxItem.hpp"
#include "machgui/InGameScreen.hpp"
#include "machgui/LoadSaveGameExtras.hpp"
#include "machgui/SaveGames.hpp"
#include "machgui/SingleSelectionListBox.hpp"
#include "machgui/SingleSelectionListBoxItem.hpp"
#include "machgui/db/Database.hpp"
#include "machgui/db/DbPlayer.hpp"
#include "machgui/db/DbSavedGame.hpp"
#include "machgui/gui.hpp"
#include "machgui/internal/strings.hpp"
#include "machgui/ui/MenuButton.hpp"
#include "machgui/ui/TitledPanel.hpp"

#include "gui/GuiPainter.hpp"
#include "gui/Manager.hpp"
#include "gui/ResourceString.hpp"

#include "machlog/Races.hpp"
#include "render/Device.hpp"
#include "render/Display.hpp"
#include "system/PathName.hpp"
#include "world4d/Manager.hpp"
#include "world4d/Scene/SceneManager.hpp"

#include "spdlog/spdlog.h"

#include <stdio.h>

MachGuiCtxSave::MachGuiCtxSave(
    GuiRoot* pMenuRoot,
    MachGui::MenuNavigation& navigation,
    MachGui::DialogHost& dialogs,
    MachInGameScreen& gameView,
    MachGui::GameType gameType)
    : MachGui::GameMenuContext("sh", pMenuRoot, navigation)
    , dialogs_(dialogs)
    , gameView_(gameView)
    , gameType_(gameType)
{
    // Standard buttons...
    pOkBtn_ = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(387, 111, 578, 154) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_OK,
        [this] { saveAndReturn(); });
    pDeleteBtn_ = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(387, 215, 578, 258) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_DELETE,
        [this] { confirmDelete(); });
    MachGuiMenuButton* pCancelBtn = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(387, 312, 578, 356) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_CANCEL,
        open(MachGui::CTX_INGAMEOP));

    pCancelBtn->escapeControl(true);
    pOkBtn_->defaultControl(true);
    setKeyActions([this] { saveAndReturn(); }, open(MachGui::CTX_INGAMEOP));

    using ScrollBar = MachGui::Menu::TitledSelectionListOptions::ScrollBar;
    pSaveGameList_ = MachGui::Menu::addTitledSelectionList(
        pMenuRoot,
        Gui::Box(98, 72, 312, 412),
        IDS_MENULB_SAVEGAME,
        { .scrollBar = ScrollBar::BESIDE_LIST,
          .scrollIncrement = static_cast<std::size_t>(MachGui::menuScaleFactor()) });

    updateSaveGameList();

    TEST_INVARIANT;
}

MachGuiCtxSave::~MachGuiCtxSave()
{
    TEST_INVARIANT;
}

void MachGuiCtxSave::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiCtxSave& t)
{

    o << "MachGuiCtxSave " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiCtxSave " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

// virtual
void MachGuiCtxSave::update()
{
    animations_.update();
    pNewSaveGameName_->update();
}

void MachGuiCtxSave::updateSaveGameList()
{
    clearSelectedSaveGame();
    pSaveGameList_->deleteAllItems();

    // Create special [new save game] entry in list box.
    const int itemWidth = pSaveGameList_->width();
    GuiResourceString newSaveGameStr(IDS_MENU_NEWSAVEGAME);
    pNewSaveGameName_ = new MachGuiEditBoxListBoxItem(
        pSaveGameList_,
        itemWidth,
        newSaveGameStr.asString());
    pNewSaveGameName_->maxChars(25);

    // Add previously saved games into list box.
    uint numSavedGames = MachGuiDatabase::instance().nSavedGames();

    for (uint loop = 0; loop < numSavedGames; ++loop)
    {
        MachGuiDbSavedGame& savedGame = MachGuiDatabase::instance().savedGame(loop);
        std::string label = savedGame.userFileName();
        if (savedGame.hasPlayer())
            label += " (" + savedGame.player().name() + ')';

        auto* pItem = new MachGuiSingleSelectionListBoxItem(pSaveGameList_, itemWidth, label);
        pItem->setEnabled(
            !savedGame.hasPlayer() || !MachGuiDatabase::instance().hasCurrentPlayer()
            || &savedGame.player() == &MachGuiDatabase::instance().currentPlayer());
        pItem->setSelectedCallback([this, &savedGame] {
            pSelectedSaveGame_ = &savedGame;
            pDeleteBtn_->setEnabled(true);
        });
        pItem->setUnselectedCallback([this] { clearSelectedSaveGame(); });
    }

    // Get list to redraw.
    pSaveGameList_->childrenUpdated();
}

// virtual
bool MachGuiCtxSave::saveSelection()
{
    // Create new save game...
    if (pNewSaveGameName_->isSelected())
    {
        if (pNewSaveGameName_->inputText() != "")
        {
            // Check for unique saved game name
            bool uniqueSaveGameName = true;
            uint numSavedGames = MachGuiDatabase::instance().nSavedGames();

            for (uint loop = 0; loop < numSavedGames; ++loop)
            {
                MachGuiDbSavedGame& savedGame = MachGuiDatabase::instance().savedGame(loop);
                if (strcasecmp(savedGame.userFileName().c_str(), pNewSaveGameName_->inputText().c_str()) == 0)
                {
                    uniqueSaveGameName = false;
                }
            }

            if (uniqueSaveGameName)
            {
                // Save the game, the name is unique so we can save it...
                bool saveSuccess = saveGame(pNewSaveGameName_->inputText());

                if (! saveSuccess)
                {
                    // Display error message, game failed to save...
                    dialogs_.notice(IDS_MENUMSG_SAVEFAIL);
                }

                return saveSuccess;
            }
            else
            {
                // Display error message, name is not unique...
                dialogs_.notice(IDS_MENUMSG_SAVEDGAMENAMEEXISTS);
                return false;
            }
        }
        else
        {
            dialogs_.notice(IDS_MENUMSG_ENTERSAVEGAMENAME);
            return false;
        }
    }
    else // Select previously saved game ( save over )...
    {
        if (! pSelectedSaveGame_)
        {
            dialogs_.notice(IDS_MENUMSG_ENTERSAVEGAMENAME);
            return false;
        }
        else
        {
            std::string saveDisplayName = pSelectedSaveGame_->userFileName();
            deleteSavedGame();
            saveGame(saveDisplayName);
            return true;
        }
    }
}

void MachGuiCtxSave::saveAndReturn()
{
    if (saveSelection())
        navigate(MachGui::CTX_INGAMEOP);
}

// virtual
void MachGuiCtxSave::confirmDelete()
{
    if (pSelectedSaveGame_)
    {
        dialogs_.confirm(
            IDS_MENUMSG_DELETESAVEDGAME,
            {.onOk = [this] {
                deleteSavedGame();
                return true;
            }});
    }
}

void MachGuiCtxSave::clearSelectedSaveGame()
{
    // Disable delete button, shift focus if necessary
    pSelectedSaveGame_ = nullptr;
    if (pDeleteBtn_->hasFocusSet())
    {
        GuiManager::instance().setFocus(pOkBtn_);
    }

    pDeleteBtn_->setEnabled(false);
}

void MachGuiCtxSave::deleteSavedGame()
{
    PRE(pSelectedSaveGame_);

    remove(pSelectedSaveGame_->externalFileName().c_str());
    MachGuiDatabase::instance().removeSavedGame(pSelectedSaveGame_);
    MachGuiDatabase::instance().writeDatabase();
    updateSaveGameList();
}

bool MachGuiCtxSave::saveGame(const std::string& saveDisplayName)
{
    // Display saving bmp
    GuiBitmap savingBmp = Gui::requestScaledImage("gui/menu/saving.bmp", MachGui::menuScaleFactor());
    savingBmp.enableColourKeying();
    GuiBitmap frontBuffer = W4dManager::instance().sceneManager()->pDevice()->frontSurface();
    const auto& topLeft = getBackdropTopLeft();
    const Gui::Coord coord(topLeft.second, topLeft.first);
    if (savingBmp.requestedSize().isNull())
    {
        GuiPainter::instance().blit(savingBmp, coord);
    }
    else
    {
        Gui::Size backgroundSize(savingBmp.requestedSize().width, savingBmp.requestedSize().height);
        GuiPainter::instance().stretch(savingBmp, Gui::Box(coord, backgroundSize));
    }
    RenDevice::current()->flushCommandBuffer();
    W4dManager::instance().sceneManager()->pDevice()->display()->flipBuffers();
    MachGui::prepareSaveGameDirectory();

    const SysPathName savePathName = MachGui::nextSaveGamePath();

    // Save game...
    MachGuiLoadSaveGameExtras lsgExtras(&gameView_);

    spdlog::info("Saving the game state to file {}", savePathName.c_str());
    bool saveSuccess = MachLogRaces::instance().saveGame(savePathName, &lsgExtras);

    if (saveSuccess)
    {
        // Store reference to save file in database file...
        MachGuiDbSavedGame* pNewSaveGame = new 
            MachGuiDbSavedGame(saveDisplayName, savePathName.c_str(), &MachGuiDatabase::instance().currentScenario());

        if (MachGuiDatabase::instance().hasCurrentPlayer())
        {
            pNewSaveGame->player(&MachGuiDatabase::instance().currentPlayer());
        }

        if (gameType_ == MachGui::CAMPAIGNGAME)
        {
            pNewSaveGame->isCampaignGame(true);
        }

        MachGuiDatabase::instance().addSavedGame(pNewSaveGame);
        MachGuiDatabase::instance().writeDatabase();
    }

    return saveSuccess;
}

/* End CTXSAVE.CPP **************************************************/
