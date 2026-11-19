/*
 * C T X J O I N . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiCtxJoin

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_CTXJOIN_HPP
#define _MACHGUI_CTXJOIN_HPP

#include "machgui/GameMenuContext.hpp"

class MachGuiEditBoxListBoxItem;
class MachGuiSingleSelectionListBox;
class MachGuiNetworkProtocolMode;
class MachGuiMenuButton;
class NetSessionInfo;

namespace MachGui
{
class DialogHost;
class PopupHost;
class LobbySetup;
}

class MachGuiCtxJoin : public MachGui::GameMenuContext
// Canonical form revoked
{
public:
    MachGuiCtxJoin(
        GuiRoot* pMenuRoot,
        MachGui::MenuNavigation& navigation,
        MachGui::DialogHost& dialogs,
        MachGui::PopupHost& popups,
        MachGui::LobbySetup& lobby);
    ~MachGuiCtxJoin() override;



    void update() override;

    void changeFocus();

    void CLASS_INVARIANT;

protected:
    void showGames();
    std::size_t numGamesInList() const;

    bool validNetworkSettings(bool isHost);

    void addNewGameListItem();
    void onNewGameNameTextChanged();
    void onGamesListSelectionChanged();

private:
    void prepareLobby();
    void createGame();
    void joinGame();

    friend std::ostream& operator<<(std::ostream& o, const MachGuiCtxJoin& t);

    MachGuiCtxJoin(const MachGuiCtxJoin&) = delete;
    MachGuiCtxJoin& operator=(const MachGuiCtxJoin&) = delete;

    // Data members...
    MachGuiSingleSelectionListBox* pGamesList_;
    MachGuiEditBoxListBoxItem* pNewGameName_{};
    MachGuiNetworkProtocolMode* pNetworkProtocol_{};
    bool editingGameName_{};
    MachGuiMenuButton* pJoinBtn_;
    MachGuiMenuButton* pCreateBtn_;
    MachGuiMenuButton* pShowGamesBtn_;
    MachGui::DialogHost& dialogs_;
    MachGui::LobbySetup& lobby_;
};

#endif

/* End CTXJOIN.HPP **************************************************/
