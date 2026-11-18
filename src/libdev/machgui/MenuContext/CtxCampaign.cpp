/*
 * C T X C A M P . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/MenuContext/CtxCampaign.hpp"

#include "machgui/EditBoxListBoxItem.hpp"
#include "machgui/MessageBoxResponder.hpp"
#include "machgui/SingleSelectionListBox.hpp"
#include "machgui/StartupData.hpp"
#include "machgui/StartupScreens.hpp"
#include "machgui/db/Database.hpp"
#include "machgui/db/DbPlayer.hpp"
#include "machgui/db/DbPlayerScenario.hpp"
#include "machgui/db/DbSavedGame.hpp"
#include "machgui/db/DbScenario.hpp"
#include "machgui/gui.hpp"
#include "machgui/internal/strings.hpp"
#include "machgui/ui/MenuButton.hpp"
#include "machgui/ui/MenuStyle.hpp"
#include "machgui/ui/MenuText.hpp"

#include "gui/Container.hpp"
#include "gui/Font.hpp"
#include "gui/Layout.hpp"
#include "gui/ResourceString.hpp"
#include "gui/gui.hpp"

#include "render/Font.hpp"

#include "base/Diag.hpp"
#include "ctl/Vector.hpp"
#include "system/Registry.hpp"

#include <memory>

#include <stdio.h>
#include <stdlib.h>

//////////////////////////////////////////////////////////////////////////////////////////////

class MachGuiPlayerListBoxItem : public MachGuiSingleSelectionListBoxItem
// Canonical form revoked
{
public:
    MachGuiPlayerListBoxItem(
        MachGuiStartupScreens* pStartupScreens,
        MachGuiSingleSelectionListBox* pListBox,
        size_t width,
        MachGuiDbPlayer& player,
        MachGuiCtxCampaign* pCampaignCtx)
        : MachGuiSingleSelectionListBoxItem(pStartupScreens, pListBox, width, player.name())
        , player_(player)
        , pCampaignCtx_(pCampaignCtx)
    {
        // Select this list box item if it was the last one selected
        if (player.name() == SysRegistry::instance().queryStringValue("Misc", "Current Player Name"))
        {
            selectThisItem();
        }
    }

    ~MachGuiPlayerListBoxItem() override { }

    void CLASS_INVARIANT;

protected:
    void select() override
    {
        MachGuiSingleSelectionListBoxItem::select();

        pCampaignCtx_->selectedPlayer(&player_);
        MachGuiDatabase::instance().currentPlayer(&player_);

        // Store the fact that this item was just selected
        SysRegistry::instance().setStringValue("Misc", "Current Player Name", player_.name());
    }

    void unselect() override
    {
        MachGuiSingleSelectionListBoxItem::unselect();

        pCampaignCtx_->clearSelectedPlayer();
    }

private:
    MachGuiPlayerListBoxItem(const MachGuiPlayerListBoxItem&);
    MachGuiPlayerListBoxItem& operator=(const MachGuiPlayerListBoxItem&);

    // Data members...
    MachGuiDbPlayer& player_;
    MachGuiCtxCampaign* pCampaignCtx_;
};

//////////////////////////////////////////////////////////////////////////////////////////////

class MachGuiPlayerDeleteMessageBoxResponder : public MachGuiMessageBoxResponder
{
public:
    MachGuiPlayerDeleteMessageBoxResponder(MachGuiCtxCampaign* pCampaignCtx)
        : pCampaignCtx_(pCampaignCtx)
    {
    }

    bool okPressed() override
    {
        pCampaignCtx_->deletePlayer();
        return true;
    }

private:
    MachGuiCtxCampaign* pCampaignCtx_;
};

//////////////////////////////////////////////////////////////////////////////////////////////

MachGuiCtxCampaign::MachGuiCtxCampaign(MachGuiStartupScreens* pStartupScreens)
    : MachGui::GameMenuContext("sm", pStartupScreens)
    , pSelectedPlayer_(nullptr)
{
    const int PLAYERS_LB_MINX = 84 * MachGui::menuScaleFactor();
    const int PLAYERS_LB_MINY = 93 * MachGui::menuScaleFactor();
    const int PLAYERS_LB_MAXX = 237 * MachGui::menuScaleFactor();
    const int PLAYERS_LB_MAXY = 378 * MachGui::menuScaleFactor();
    const int CURRENTSTATUS_MINX = 378 * MachGui::menuScaleFactor();
    const int CURRENTSTATUS_MINY = 225 * MachGui::menuScaleFactor();
    const int CURRENTSTATUS_MAXX = 532 * MachGui::menuScaleFactor();
    const int CURRENTSTATUS_MAXY = 376 * MachGui::menuScaleFactor();

    MachGuiMenuButton* pOkBtn = new MachGuiMenuButton(
        pStartupScreens,
        pStartupScreens,
        Gui::Box(83, 408, 255, 445) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_OK,
        MachGui::ButtonEvent::OK);
    MachGuiMenuButton* pCancelBtn = new MachGuiMenuButton(
        pStartupScreens,
        pStartupScreens,
        Gui::Box(327, 408, 497, 445) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_CANCEL,
        MachGui::ButtonEvent::EXIT);
    new MachGuiMenuButton(
        pStartupScreens,
        pStartupScreens,
        Gui::Box(376, 40, 546, 77) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_NEW,
        MachGui::ButtonEvent::NEW);
    new MachGuiMenuButton(
        pStartupScreens,
        pStartupScreens,
        Gui::Box(376, 134, 546, 172) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_DELETE,
        MachGui::ButtonEvent::DELETE);

    pCancelBtn->escapeControl(true);
    pOkBtn->defaultControl(true);

    // Display list box heading
    GuiResourceString players(IDS_MENULB_PLAYERS);
    const Ren::Font& font = MachGui::Menu::font();
    MachGuiMenuText* pPlayersText = new MachGuiMenuText(
        pStartupScreens,
        Gui::Box(
            PLAYERS_LB_MINX,
            PLAYERS_LB_MINY,
            PLAYERS_LB_MAXX,
            PLAYERS_LB_MINY + font.height() + 2 * MachGui::menuScaleFactor()),
        IDS_MENULB_PLAYERS,
        MachGui::Menu::font(),
        MachGui::Menu::menuLightTextOptions(),
        Gui::AlignLeft);

    // Display current status heading
    GuiResourceString status(IDS_MENU_PLAYERSTATUS);
    MachGuiMenuText* pCurrentStatusHeading = new MachGuiMenuText(
        pStartupScreens,
        Gui::Box(
            CURRENTSTATUS_MINX,
            CURRENTSTATUS_MINY,
            CURRENTSTATUS_MAXX,
            CURRENTSTATUS_MINY + font.height() + 2 * MachGui::menuScaleFactor()),
        IDS_MENU_PLAYERSTATUS,
        MachGui::Menu::font(),
        MachGui::Menu::menuLightTextOptions(),
        Gui::AlignLeft);

    // Create players list box
    pPlayersList_ = new MachGuiSingleSelectionListBox(
        pStartupScreens,
        Gui::Box(
            PLAYERS_LB_MINX,
            pPlayersText->absoluteBoundary().maxCorner().y() - getBackdropTopLeft().first,
            PLAYERS_LB_MAXX,
            PLAYERS_LB_MAXY),
        1000,
        MachGuiSingleSelectionListBoxItem::reqHeight(),
        1);
    updatePlayersList();

    TEST_INVARIANT;
}

MachGuiCtxCampaign::~MachGuiCtxCampaign()
{
    TEST_INVARIANT;
}

void MachGuiCtxCampaign::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiCtxCampaign& t)
{

    o << "MachGuiCtxCampaign " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiCtxCampaign " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

// virtual
void MachGuiCtxCampaign::update()
{
    animations_.update();
    pNewPlayerName_->update();
}

void MachGuiCtxCampaign::updatePlayersList()
{
    const int PLAYERS_LB_MINX = 84 * MachGui::menuScaleFactor();
    const int PLAYERS_LB_MINY = 93 * MachGui::menuScaleFactor();
    const int PLAYERS_LB_MAXX = 237 * MachGui::menuScaleFactor();
    const int PLAYERS_LB_MAXY = 378 * MachGui::menuScaleFactor();

    pPlayersList_->deleteAllItems();
    pSelectedPlayer_ = nullptr;

    // Create special [new player name] entry in list box.
    ResolvedUiString newPlayerNameStr(IDS_MENU_NEWPLAYERNAME);
    pNewPlayerName_ = new MachGuiEditBoxListBoxItem(
        pStartupScreens_,
        pPlayersList_,
        PLAYERS_LB_MAXX - PLAYERS_LB_MINX,
        newPlayerNameStr);
    pNewPlayerName_->maxChars(MAX_PLAYERNAME_LEN);

    // Add previously created players into list box.
    uint numPlayers = MachGuiDatabase::instance().nPlayers();

    for (uint loop = 0; loop < numPlayers; ++loop)
    {
        MachGuiDbPlayer& player = MachGuiDatabase::instance().player(loop);
        new 
            MachGuiPlayerListBoxItem(pStartupScreens_, pPlayersList_, PLAYERS_LB_MAXX - PLAYERS_LB_MINX, player, this);
    }

    // Get list to redraw.
    pPlayersList_->childrenUpdated();

    displayCurrentStatus();
}

// virtual
bool MachGuiCtxCampaign::okayToSwitchContext()
{
    if (pStartupScreens_->lastButtonEvent() == MachGui::ButtonEvent::OK)
    {
        // Create new player...
        if (pNewPlayerName_->isSelected())
        {
            if (pNewPlayerName_->inputText() != "")
            {
                // Store the name of the last selected player in the registry
                SysRegistry::instance().setStringValue("Misc", "Current Player Name", pNewPlayerName_->inputText());

                MachGuiDbPlayer& newPlayer = MachGuiDatabase::instance().addPlayer(pNewPlayerName_->inputText());
                MachGuiDatabase::instance().currentPlayer(&newPlayer);
                MachGuiDatabase::instance().writeDatabase();

                return true;
            }
            else
            {
                pStartupScreens_->displayMsgBox(IDS_MENUMSG_ENTERPLAYERNAME);
                return false;
            }
        }
        else // Select previously created player...
        {
            if (! pSelectedPlayer_)
            {
                pStartupScreens_->displayMsgBox(IDS_MENUMSG_ENTERPLAYERNAME);
                return false;
            }
        }
    }
    else if (pStartupScreens_->lastButtonEvent() == MachGui::ButtonEvent::EXIT)
    {
        MachGuiDatabase::instance().clearCurrentPlayer();
    }

    return true;
}

void MachGuiCtxCampaign::selectedPlayer(MachGuiDbPlayer* pPlayer)
{
    pSelectedPlayer_ = pPlayer;
    displayCurrentStatus();
}

void MachGuiCtxCampaign::clearSelectedPlayer()
{
    pSelectedPlayer_ = nullptr;
    displayCurrentStatus();
}

// virtual
void MachGuiCtxCampaign::buttonEvent(MachGui::ButtonEvent be)
{
    if (be == MachGui::ButtonEvent::NEW)
    {
        pNewPlayerName_->selectThisItem();
        pStartupScreens_->displayMsgBox(IDS_MENUMSG_NEWPLAYERNAME);
    }
    else if (be == MachGui::ButtonEvent::DELETE)
    {
        if (pSelectedPlayer_)
        {
            // Confirm deletion. Display players name in delete msg.
            GuiStrings strings;
            strings.push_back(pSelectedPlayer_->name());
            pStartupScreens_->displayMsgBox(
                IDS_MENUMSG_DELETEPLAYER,
                new MachGuiPlayerDeleteMessageBoxResponder(this),
                strings);
        }
        else
        {
            if (pNewPlayerName_->isSelected())
            {
                // Reset new player name
                pNewPlayerName_->setInputText({});
            }
        }
    }
}

void MachGuiCtxCampaign::deletePlayer()
{
    PRE(pSelectedPlayer_);

    // Delete player
    MachGuiDatabase::instance().removePlayer(pSelectedPlayer_);

    // Construct a list of saved games with no player attached
    typedef ctl_vector<MachGuiDbSavedGame*> SavedGames;
    SavedGames savedGamesWithNoPlayer;
    savedGamesWithNoPlayer.reserve(64);

    uint numSavedGames = MachGuiDatabase::instance().nSavedGames();

    for (uint loop = 0; loop < numSavedGames; ++loop)
    {
        MachGuiDbSavedGame& savedGame = MachGuiDatabase::instance().savedGame(loop);
        if (savedGame.isCampaignGame() && ! savedGame.hasPlayer())
            savedGamesWithNoPlayer.push_back(&savedGame);
    }

    // Now delete these saved games.
    // Note this 2-stage process is necessary, otherwise we will be modifying a collection
    // whilst iterating through it.
    for (uint loop = 0; loop < savedGamesWithNoPlayer.size(); ++loop)
    {
        MachGuiDbSavedGame* pSavedGame = savedGamesWithNoPlayer[loop];
        remove(pSavedGame->externalFileName().c_str());
        MachGuiDatabase::instance().removeSavedGame(pSavedGame);
    }

    // Update persistent version of database
    MachGuiDatabase::instance().writeDatabase();
    updatePlayersList();
}

void MachGuiCtxCampaign::displayCurrentStatus()
{
    delete pStatusPanel_;
    pStatusPanel_ = nullptr;
    pStartupScreens_->changed();

    // Only display information if a player has been selected
    if (pSelectedPlayer_)
    {
        // Default text
        std::string lastScenarioStr(GuiResourceString(IDS_MENU_STATUSNOTPLAYED).asString());
        std::string lastScoreStr("0");
        std::string numScenariosPlayed("0");
        std::string totalScore("0");

        if (pSelectedPlayer_->nPlayerScenarios() != 0)
        {
            MachGuiDbPlayerScenario& lastScenario = pSelectedPlayer_->mostRecentPlayerScenario();

            // Info about last scenario played
            lastScenarioStr = lastScenario.scenario().menuString();

            char buffer[255];

            //          lastScoreStr = itoa( lastScenario.lastScore(), buffer, 10 );
            snprintf(buffer, sizeof(buffer), "%d", lastScenario.lastScore());
            lastScoreStr = buffer;
            //          numScenariosPlayed = itoa( pSelectedPlayer_->nPlayerScenarios(), buffer, 10 );
            snprintf(buffer, sizeof(buffer), "%d", pSelectedPlayer_->nPlayerScenarios());
            numScenariosPlayed = buffer;

            // Total all the scores for scenarios played
            int nTotalScore = 0;
            for (int loop = 0; loop < pSelectedPlayer_->nPlayerScenarios(); ++loop)
            {
                nTotalScore += pSelectedPlayer_->playerScenario(loop).lastScore();
            }
            snprintf(buffer, sizeof(buffer), "%d", nTotalScore);
            totalScore = buffer;
            //          totalScore = itoa( nTotalScore, buffer, 10 );
        }

        const int scale = MachGui::menuScaleFactor();
        pStatusPanel_ = new GuiContainer(
            pStartupScreens_, Gui::Box(378, 260, 532, 376) * scale);
        const int fontHeight = Gui::getFont(MachGui::Menu::smallFontLight()).height();

        std::unique_ptr<GuiGridLayout> pRows = std::make_unique<GuiGridLayout>();
        pRows->setColumnMinimumWidth(0, pStatusPanel_->width());

        auto addText = [&](const ResolvedUiString& text, const std::string& font, int height)
        {
            const std::size_t row = pRows->rowCount();
            pRows->setRowMinimumHeight(row, height);
            pRows->add(
                new MachGuiMenuText(
                    pStatusPanel_,
                    Gui::Box(Gui::Coord{}, Gui::Size(pStatusPanel_->width(), height)),
                    text,
                    font,
                    Gui::AlignLeft),
                row, 0);
        };

        auto addStatus = [&](Gui::StringId label, const std::string& value, int height)
        {
            addText(label, MachGui::Menu::smallFontLight(), fontHeight);
            pRows->setRowMinimumHeight(pRows->rowCount(), 2 * scale);
            addText(value, MachGui::Menu::smallFontWhite(), height);
        };

        addStatus(IDS_MENU_STATUSSCENARIO, lastScenarioStr, 2 * fontHeight + scale);
        pRows->setRowMinimumHeight(pRows->rowCount(), 4 * scale);
        addStatus(IDS_MENU_STATUSSCORE, lastScoreStr, fontHeight);
        pRows->setRowMinimumHeight(pRows->rowCount(), 6 * scale);
        addStatus(IDS_MENU_STATUSNUMSCENARIOS, numScenariosPlayed, fontHeight);
        pRows->setRowMinimumHeight(pRows->rowCount(), 6 * scale);
        addStatus(IDS_MENU_STATUSTOTALSCORE, totalScore, fontHeight);

        pStatusPanel_->setLayout(std::move(pRows));
    }
}

/* End CTXCAMP.CPP **************************************************/
