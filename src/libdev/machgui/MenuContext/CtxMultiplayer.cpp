/*
 * C T X M U L T I . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/MenuContext/CtxMultiplayer.hpp"

#include "machgui/SingleLineEditBox.hpp"
#include "machgui/SingleSelectionListBox.hpp"
#include "machgui/SingleSelectionListBoxItem.hpp"
#include "machgui/Network/ConnectionType.hpp"
#include "machgui/Network/LobbyConnection.hpp"
#include "machgui/Network/LobbySetup.hpp"
#include "machgui/StartupScreens.hpp"
#include "machgui/gui.hpp"
#include "machgui/internal/strings.hpp"
#include "machgui/ui/MenuButton.hpp"
#include "machgui/ui/MenuStyle.hpp"
#include "machgui/ui/TitledPanel.hpp"

#include "gui/Manager.hpp"
#include "gui/ResourceString.hpp"

#include "base/Diag.hpp"
#include "network/Network.hpp"
#include "network/Session.hpp"
#include "render/Font.hpp"

//////////////////////////////////////////////////////////////////////////////////////////////
MachGuiCtxMultiplayer::MachGuiCtxMultiplayer(MachGuiStartupScreens* pStartupScreens)
    : MachGui::GameMenuContext("sb", pStartupScreens)
{
    new MachGuiMenuButton(
        pStartupScreens,
        Gui::Box(56, 407, 246, 449) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_OK,
        [this] { connect(); });
    MachGuiMenuButton* pExitBtn = new MachGuiMenuButton(
        pStartupScreens,
        Gui::Box(311, 407, 502, 449) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_CANCEL,
        [this] { cancel(); });
    pExitBtn->escapeControl(true);
    setKeyActions([this] { connect(); }, [this] { cancel(); });
    const Ren::Font& font = MachGui::Menu::font();
    pSingleLineEditBox_ = new MachGuiSingleLineEditBox(
        pStartupScreens,
        Gui::Box(
            Gui::Coord(106, 34) * MachGui::menuScaleFactor(),
            Gui::Size(338 * MachGui::menuScaleFactor(), font.height())),
        font,
        MachGui::Menu::menuLightTextOptions());
    pSingleLineEditBox_->maxChars(MAX_PLAYERNAME_LEN);

    if (pStartupScreens_->lobbySetup()->playerName() == "")
    {
        GuiResourceString enterName(IDS_MENU_ENTERNAME);
        pSingleLineEditBox_->setText(enterName.asString());
        pSingleLineEditBox_->clearTextOnNextChar(true);
    }
    else
    {
        pSingleLineEditBox_->setText(pStartupScreens_->lobbySetup()->playerName());
    }

    GuiManager::instance().charFocus(pSingleLineEditBox_);

    auto* pListBox = MachGui::Menu::addTitledSelectionList(
        pStartupScreens,
        Gui::Box(62, 123, 475, 287),
        IDS_MENULB_CONNECTIONTYPE,
        { .headingGap = 1 });

    MachGuiSingleSelectionListBoxItem* pSelectedItem = nullptr;
    for (ConnectionType type : AllConnectionTypes)
    {
        auto* pItem = new MachGuiSingleSelectionListBoxItem(
            pListBox, pListBox->width(), toDisplayString(type));
        pItem->setSelectedCallback([pStartupScreens, type] {
            MachGui::setLobbyConnectionType(type);
        });
        if (type == MachGui::lobbyConnectionType())
            pSelectedItem = pItem;
    }

    if (pSelectedItem)
        pSelectedItem->selectThisItem();

    pListBox->childrenUpdated();

    TEST_INVARIANT;
}

MachGuiCtxMultiplayer::~MachGuiCtxMultiplayer()
{
    TEST_INVARIANT;

    GuiManager::instance().charFocus(pStartupScreens_);
}

// virtual
std::string MachGuiCtxMultiplayer::enteredPlayerName() const
{
    std::string playerName = pSingleLineEditBox_->text();
    playerName.erase(0, playerName.find_first_not_of(' '));
    return playerName;
}

void MachGuiCtxMultiplayer::connect()
{
    const std::string playerName = enteredPlayerName();

    if (playerName.empty()|| // No name entered
        pSingleLineEditBox_->clearTextOnNextChar())
    {
        pStartupScreens_->dialogs().notice(IDS_MENUMSG_ENTERNAME);

        return;
    } // stricmp
    else if (
        strcasecmp(pSingleLineEditBox_->text().c_str(), MachGui::openText().c_str()) == 0
        || // Invalid name ( open/closed/computer reserved )
        strcasecmp(pSingleLineEditBox_->text().c_str(), MachGui::closedText().c_str()) == 0
        || strcasecmp(pSingleLineEditBox_->text().c_str(), MachGui::computerText().c_str()) == 0
        || strcasecmp(pSingleLineEditBox_->text().c_str(), MachGui::unavailableText().c_str()) == 0)
    {
        pStartupScreens_->dialogs().notice(IDS_MENUMSG_INVALIDNAME);

        return;
    }
    else if (!MachGui::lobbyConnectionType().has_value()) // No connection type specified
    {
        pStartupScreens_->dialogs().notice(IDS_MENUMSG_CONNECTIONTYPE);

        return;
    }
    else if (NetNetwork::instance().currentStatus() == NetNetwork::NETNET_CONNECTIONERROR)
    {
        uint errorId;

        switch (NetNetwork::instance().currentProtocol())
        {
            case NetNetwork::NetworkProtocol::MODEM:
                errorId = IDS_MENUMSG_NOMODEM;
                break;
            case NetNetwork::NetworkProtocol::IPX:
                errorId = IDS_MENUMSG_NOIPX;
                break;
            case NetNetwork::NetworkProtocol::TCPIP:
                errorId = IDS_MENUMSG_NOTCPIP;
                break;
            case NetNetwork::NetworkProtocol::SERIAL:
                errorId = IDS_MENUMSG_NOSERIAL;
                break;
            default:
                errorId = IDS_MENUMSG_NETUNDEFINEDERROR;
                break;
        }
        pStartupScreens_->dialogs().notice(errorId);

        return;
    }

    pStartupScreens_->lobbySetup()->playerName(playerName);
    navigate(MachGui::CTX_JOIN);
}

void MachGuiCtxMultiplayer::cancel()
{
    const std::string playerName = enteredPlayerName();
    if (!playerName.empty() && !pSingleLineEditBox_->clearTextOnNextChar())
        pStartupScreens_->lobbySetup()->playerName(playerName);
    navigate(MachGui::CTX_MAINMENU);
}

// virtual
void MachGuiCtxMultiplayer::update()
{
    pSingleLineEditBox_->update();
    animations_.update();
}

void MachGuiCtxMultiplayer::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiCtxMultiplayer& t)
{

    o << "MachGuiCtxMultiplayer " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiCtxMultiplayer " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

/* End CTXMULTI.CPP *************************************************/
