/*
 * C T X J O I N . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/MenuContext/CtxJoin.hpp"

#include "machgui/EditBoxListBoxItem.hpp"
#include "machgui/MessageBroker.hpp"
#include "machgui/Network/IPXNetworkMode.hpp"
#include "machgui/Network/InternetNetworkMode.hpp"
#include "machgui/Network/ModemNetworkMode.hpp"
#include "machgui/Network/NetworkProtocolMode.hpp"
#include "machgui/Network/SerialNetworkMode.hpp"
#include "machgui/SingleSelectionListBox.hpp"
#include "machgui/SingleSelectionListBoxItem.hpp"
#include "machgui/Network/LobbySetup.hpp"
#include "machgui/StartupScreens.hpp"
#include "machgui/db/Database.hpp"
#include "machgui/db/DbPlanet.hpp"
#include "machgui/db/DbScenario.hpp"
#include "machgui/db/DbSystem.hpp"
#include "machgui/gui.hpp"
#include "machgui/internal/strings.hpp"
#include "machgui/ui/MenuButton.hpp"
#include "machgui/ui/TitledPanel.hpp"

#include "gui/Manager.hpp"
#include "gui/ResourceString.hpp"
#include "gui/ResolvedUiString.hpp"

#include "base/Diag.hpp"
#include "machlog/Messaging/Network.hpp"
#include "network/Network.hpp"

#include "MachinesVersion.hpp"

//////////////////////////////////////////////////////////////////////////////////////////////

MachGuiCtxJoin::MachGuiCtxJoin(MachGuiStartupScreens* pStartupScreens)
    : MachGui::GameMenuContext("sc", pStartupScreens)
{
    pJoinBtn_ = new MachGuiMenuButton(
        pStartupScreens,
        Gui::Box(414, 51, 605, 93) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_JOIN,
        [this] { joinGame(); });
    pCreateBtn_ = new MachGuiMenuButton(
        pStartupScreens,
        Gui::Box(414, 157, 605, 200) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_CREATE,
        [this] { createGame(); });
    pShowGamesBtn_ = new MachGuiMenuButton(
        pStartupScreens,
        Gui::Box(414, 251, 605, 293) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_SHOWGAMES,
        [this] { showGames(); });
    MachGuiMenuButton* pCancelBtn = new MachGuiMenuButton(
        pStartupScreens,
        Gui::Box(414, 348, 605, 390) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_CANCEL,
        open(MachGui::CTX_MULTIPLAYER));

    pCancelBtn->escapeControl(true);
    setKeyActions({}, open(MachGui::CTX_MULTIPLAYER));
    pShowGamesBtn_->defaultControl(true);

    using ScrollBar = MachGui::Menu::TitledSelectionListOptions::ScrollBar;
    pGamesList_ = MachGui::Menu::addTitledSelectionList(
        pStartupScreens,
        Gui::Box(48, 56, 262, 300),
        IDS_MENULB_GAMES,
        { .scrollBar = ScrollBar::BESIDE_PANEL, .headingPadding = 1 });

    pGamesList_->setSelectionChangedCallback([this](GuiSingleSelectionListBox* pBox) {
        ASSERT(pBox == pGamesList_, "");
        onGamesListSelectionChanged();
    });

    // Clear join game info.
    pStartupScreens->lobbySetup()->resetData();
    addNewGameListItem();

    MachLogNetwork::instance().resetSession();
    // Query network to find which protocol has been selected
    NetNetwork::NetworkProtocol protocol = NetNetwork::instance().currentProtocol();

    switch (protocol)
    {
        case NetNetwork::NetworkProtocol::UDP:
            pNetworkProtocol_ = new MachGuiInternetNetworkMode(pStartupScreens, pStartupScreens->dialogs());
            break;
        case NetNetwork::NetworkProtocol::IPX:
            pNetworkProtocol_ = new MachGuiIPXNetworkMode(pStartupScreens, pStartupScreens->dialogs());
            break;
        case NetNetwork::NetworkProtocol::TCPIP:
            pNetworkProtocol_ = new MachGuiInternetNetworkMode(pStartupScreens, pStartupScreens->dialogs());
            break;
        case NetNetwork::NetworkProtocol::MODEM:
            pNetworkProtocol_ = new MachGuiModemNetworkMode(pStartupScreens, pStartupScreens->dialogs(), pStartupScreens->popups());
            break;
        case NetNetwork::NetworkProtocol::SERIAL:
            pNetworkProtocol_ = new MachGuiSerialNetworkMode(pStartupScreens, pStartupScreens->dialogs(), pStartupScreens->popups());
            break;
        default:
            ASSERT(false, "Network protocol not currently supported by GUI");
    }

    TEST_INVARIANT;
}

MachGuiCtxJoin::~MachGuiCtxJoin()
{
    TEST_INVARIANT;

    GuiManager::instance().charFocus(pStartupScreens_);
}

void MachGuiCtxJoin::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiCtxJoin& t)
{

    o << "MachGuiCtxJoin " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiCtxJoin " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

void MachGuiCtxJoin::showGames()
{
    PRE(pNetworkProtocol_->connectionSetNoRecord());

    bool isHost = false;

    if (validNetworkSettings(isHost))
    {
        // Display PleaseWait
        // if ( NetNetwork::instance().currentProtocol() != NetNetwork::IPX )
        //{
        // GuiBitmap loadingBmp = Gui::bitmap( "gui/menu/pleaseWait.bmp" );
        // loadingBmp.enableColourKeying();
        // GuiBitmap frontBuffer = W4dManager::instance().sceneManager()->pDevice()->frontSurface();
        // frontBuffer.simpleBlit( loadingBmp, Ren::Rect( 0,0,loadingBmp.width(),loadingBmp.height() ) );
        //}

        // Clear games list box
        pGamesList_->deleteAllItems();
        addNewGameListItem();

        // Update network status
        NETWORK_STREAM("MachGuiCtxJoin::showGames() calling update to get most uptodate session list\n");
        NetNetwork::instance().refreshSessions();
    }
}

std::size_t MachGuiCtxJoin::numGamesInList() const
{
    // The list should always have at least the 'new game' item (which we exclude here)
    PRE(pGamesList_->numListItems() > 0);
    return pGamesList_->numListItems() - 1;
}

void MachGuiCtxJoin::addNewGameListItem()
{
    const int itemWidth = pGamesList_->width();
    // Setup edit box for new game name to be entered into...
    GuiResourceString enterName(IDS_MENU_ENTERGAMENAME);
    pNewGameName_ = new MachGuiEditBoxListBoxItem(pGamesList_, itemWidth, enterName.asString());
    pNewGameName_->maxChars(30);
    pNewGameName_->setInputTextChangedCallback([this]() { onNewGameNameTextChanged(); });
    pGamesList_->childrenUpdated();
}

void MachGuiCtxJoin::onNewGameNameTextChanged()
{
    pStartupScreens_->lobbySetup()->newGameName(pNewGameName_->inputText());
}

void MachGuiCtxJoin::onGamesListSelectionChanged()
{
    if (pGamesList_->currentItem() == pNewGameName_)
    {
        editingGameName_ = true;
    }
    else
    {
        if (editingGameName_)
        {
            pStartupScreens_->lobbySetup()->newGameName(pNewGameName_->inputText());

            changeFocus();
            editingGameName_ = false;
        }

        if (pGamesList_->currentItem())
        {
            std::optional<std::size_t> currentIndex = pGamesList_->getCurrentItemIndex();
            if (currentIndex.value_or(0) > 0)
            {
                std::size_t sessionIndex = currentIndex.value() - 1;
                const NetNetwork::Sessions& sessions = NetNetwork::instance().sessions();
                ASSERT(sessionIndex < sessions.size(), "Invalid game session list item");
                if (sessionIndex < sessions.size())
                {
                    const NetSessionInfo& info = sessions.at(sessionIndex);

                    NetNetwork::instance().setIPAddress(info.address);
                    pNetworkProtocol_->readNetworkDetails();
                }
            }
        }
    }

    // Update buttons
    bool newGameSelected = pGamesList_->currentItem() == pNewGameName_;
    bool anotherSessionSelected = !newGameSelected && pGamesList_->currentItem();

    pCreateBtn_->defaultControl(newGameSelected);
    pJoinBtn_->defaultControl(anotherSessionSelected);
    pShowGamesBtn_->defaultControl(!newGameSelected && !anotherSessionSelected);

    if(pCreateBtn_->hasFocusSet() || pJoinBtn_->hasFocusSet() || pShowGamesBtn_->hasFocusSet())
    {
        pCreateBtn_->hasFocus(pCreateBtn_->isDefaultControl());
        pJoinBtn_->hasFocus(pJoinBtn_->isDefaultControl());
        pShowGamesBtn_->hasFocus(pShowGamesBtn_->isDefaultControl());
    }
}

// virtual
void MachGuiCtxJoin::prepareLobby()
{
    // Initialise multiplayer settings ( assumes at least 1 planet and 1 scenario in Small map size ).
    MachGuiDbSystem& system = MachGuiDatabase::instance().multiPlayerSystem(MachGuiDatabase::SMALL);
    MachGuiDbPlanet& planet = system.planet(0);
    MachGuiDbScenario& scenario = planet.scenario(0);
    pStartupScreens_->lobbySetup()->scenario(&scenario);
    pStartupScreens_->multiplayerSession().setPlayerCapacity(scenario.maxPlayers(), true);
}

void MachGuiCtxJoin::createGame()
{
    prepareLobby();
    MachGui::LobbySetup& lobby = *pStartupScreens_->lobbySetup();
    if (lobby.newGameName().empty())
    {
        pStartupScreens_->dialogs().notice(IDS_MENUMSG_ENTERGAMENAME);
        return;
    }
    if (!validNetworkSettings(true))
        return;

    MachLogNetwork::instance().hostSession(lobby.newGameName(), lobby.playerName());
    if (NetNetwork::currentStatus() != NetNetwork::NETNET_OK)
    {
        pStartupScreens_->dialogs().notice(MachGui::convertNetworkError(NetNetwork::currentStatus()));
        NetNetwork::instance().resetStatus();
        return;
    }

    lobby.resetData();
    pStartupScreens_->multiplayerSession().hostGame(true);
    navigate(MachGui::CTX_IMREADY);
}

void MachGuiCtxJoin::joinGame()
{
    prepareLobby();
    const std::string ipAddress = NetNetwork::instance().IPAddress();
    if (ipAddress.empty())
    {
        pStartupScreens_->dialogs().notice(IDS_MENUMSG_SELECTGAMETOJOIN);
        return;
    }

    MachGui::LobbySetup& lobby = *pStartupScreens_->lobbySetup();
    MachLogNetwork::instance().beginJoinSession(ipAddress, lobby.playerName());
    lobby.resetData();
    pStartupScreens_->multiplayerSession().hostGame(false);
    navigate(MachGui::CTX_IMREADY);
}

// virtual
void MachGuiCtxJoin::update()
{
    // Get caret to flash in edit box.
    pNewGameName_->update();
    animations_.update();
    pNetworkProtocol_->updateGUI();
    NetNetwork::instance().update();

    const NetNetwork::Sessions& sessions = NetNetwork::instance().sessions();
    if (numGamesInList() != sessions.size())
    {
        const int itemWidth = pGamesList_->width();
        for (std::size_t sessionIndex = numGamesInList(); sessionIndex < sessions.size(); ++sessionIndex)
        {
            new MachGuiSingleSelectionListBoxItem(
                pGamesList_,
                itemWidth,
                sessions.at(sessionIndex).serverName);
            NETWORK_STREAM("  item added.\n");
        }
        pGamesList_->childrenUpdated();
    }
}

void MachGuiCtxJoin::changeFocus()
{
    pNetworkProtocol_->charFocus();
}

bool MachGuiCtxJoin::validNetworkSettings(bool isHost)
{
    // If network details are not valid, the class handling the protocol will display
    // the appropriate dialog box
    if (! pNetworkProtocol_->validNetworkDetails(isHost))
    {
        return false;
    }
    else
    {
        // Set network protocol settings to be the ones from the GUI
        pNetworkProtocol_->setNetworkDetails();
    }
    // Test for successful network connection
    if (! pNetworkProtocol_->connectionSet())
    {
        return false;
    }
    return true;
}
