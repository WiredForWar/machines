/*
 * C T X C A M P . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiCtxCampaign

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_CTXCAMP_HPP
#define _MACHGUI_CTXCAMP_HPP

#include "machgui/GameMenuContext.hpp"

class MachGuiSingleSelectionListBox;
class MachGuiEditBoxListBoxItem;
class MachGuiDbPlayer;
class GuiContainer;

namespace MachGui
{
class DialogHost;
}

class MachGuiCtxCampaign : public MachGui::GameMenuContext
// Canonical form revoked
{
public:
    MachGuiCtxCampaign(
        GuiRoot* pMenuRoot,
        MachGui::MenuNavigation& navigation,
        MachGui::DialogHost& dialogs);
    ~MachGuiCtxCampaign() override;

    void CLASS_INVARIANT;

    void update() override;



protected:
    void updatePlayersList();

private:
    bool selectPlayer();
    void continueToScenario();
    void cancel();
    void createPlayer();
    void confirmDelete();

    friend std::ostream& operator<<(std::ostream& o, const MachGuiCtxCampaign& t);

    MachGuiCtxCampaign(const MachGuiCtxCampaign&) = delete;
    MachGuiCtxCampaign& operator=(const MachGuiCtxCampaign&) = delete;

    void deletePlayer();
    void displayCurrentStatus();
    // Data members...
    MachGuiSingleSelectionListBox* pPlayersList_;
    MachGuiEditBoxListBoxItem* pNewPlayerName_;
    MachGuiDbPlayer* pSelectedPlayer_;
    GuiContainer* pStatusPanel_{};
    MachGui::DialogHost& dialogs_;
};

#endif

/* End CTXCAMP.HPP **************************************************/
