/*
 * M D E M M O D E . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiModemNetworkMode

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_MDEMMODE_HPP
#define _MACHGUI_MDEMMODE_HPP

#include "base/base.hpp"
#include "machgui/Network/NetworkProtocolMode.hpp"

class MachGuiDropDownListBoxCreator;
class MachGuiSingleLineEditBox;

class GuiDisplayable;

class MachGuiModemNetworkMode : public MachGuiNetworkProtocolMode
// Canonical form revoked
{
public:
    MachGuiModemNetworkMode(GuiDisplayable*, MachGui::DialogHost& dialogs, MachGui::PopupHost& popups);
    ~MachGuiModemNetworkMode() override;

    void CLASS_INVARIANT;

    void setNetworkDetails() override;

    void updateGUI() override;

    bool validNetworkDetails(bool isHost) override;

protected:
    void readNetworkDetails() override;

private:
    MachGui::PopupHost& popups_;

    // void previousTransition();

    friend std::ostream& operator<<(std::ostream& o, const MachGuiModemNetworkMode& t);

    MachGuiModemNetworkMode(const MachGuiModemNetworkMode&) = delete;
    MachGuiModemNetworkMode& operator=(const MachGuiModemNetworkMode&) = delete;

    // friend class MachGuiModemOkResponder;

    MachGuiDropDownListBoxCreator* pModemSelector_{};
    MachGuiSingleLineEditBox* pTelNoEntryBox_{};
};

#endif

/* End MDEMMODE.HPP *************************************************/
