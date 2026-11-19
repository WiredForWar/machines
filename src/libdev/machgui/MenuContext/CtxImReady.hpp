/*
 * C T X R E A D Y . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiCtxImReady

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_CTXREADY_HPP
#define _MACHGUI_CTXREADY_HPP

#include "machgui/GameMenuContext.hpp"
#include "machgui/Network/MultiplayerSession.hpp"

class MachGuiChatWindow;
class MachGuiSingleLineEditBox;
class GuiContainer;
class GuiSimpleScrollableList;
class MachGuiPlayerListItem;
class MachGuiMenuButton;
class MachGuiImReadyButton;

class DevTimer;

namespace MachGui
{
class LobbySetup;
}

class MachGuiMessageBroker;
namespace MachGui
{
class DialogHost;
class PopupHost;
}

class MachGuiCtxImReady : public MachGui::GameMenuContext
// Canonical form revoked
{
public:
    MachGuiCtxImReady(
        GuiRoot* pMenuRoot,
        MachGui::MenuNavigation& navigation,
        MachGui::LobbySetup& lobby,
        MachGuiMessageBroker& broker,
        MachGui::DialogHost& dialogs,
        MachGui::PopupHost& popups,
        Action finishLobby,
        std::function<bool()> hostLost);
    ~MachGuiCtxImReady() override;

    bool doHandleKeyEvent(const GuiKeyEvent&) override;

    void update() override;

    void createPlayerList();
    void updatePlayerList();

    void updateGameSettings();

    void CLASS_INVARIANT;

protected:
    void updateStartAndReadyButtons();
    void displaySystemMessages();



    MachGui::LobbySetup& lobbySetup();
    MachGui::MultiplayerSession& session();

private:
    void cancelLobby();
    void startGame();
    void toggleReady();
    void sendChat();

    friend std::ostream& operator<<(std::ostream& o, const MachGuiCtxImReady& t);

    MachGuiCtxImReady(const MachGuiCtxImReady&) = delete;
    MachGuiCtxImReady& operator=(const MachGuiCtxImReady&) = delete;

    void sendCancelMessage();

    MachGuiChatWindow* pChatWindow_;
    MachGuiSingleLineEditBox* pSingleLineEditBox_;
    GuiSimpleScrollableList* pPlayerList_;
    MachGuiPlayerListItem* pPlayerListItem_[4];
    MachGuiImReadyButton* pImReadyButton_;
    MachGuiMenuButton* pStartButton_;
    MachGuiMenuButton* pSettingsButton_;
    GuiContainer* pReadOnlySettings_{};
    DevTimer* pCreationTimer_;
    DevTimer* pHasCDTransmissionTimer_;
    std::shared_ptr<const MachGui::MultiplayerSession::LobbyObserver> lobbyObserver_{};
    bool cancelInProgress_{};
    bool joinCompleted_{};
    bool joinFailed_{};
    MachGui::LobbySetup& lobby_;
    MachGuiMessageBroker& broker_;
    MachGui::DialogHost& dialogs_;
    MachGui::PopupHost& popups_;
    Action finishLobby_;
    std::function<bool()> hostLost_;
};

#endif

/* End CTXREADY.HPP *************************************************/
