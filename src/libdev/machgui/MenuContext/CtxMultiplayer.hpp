/*
 * C T X M U L T I . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiCtxMultiplayer

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_CTXMULTI_HPP
#define _MACHGUI_CTXMULTI_HPP

#include "machgui/GameMenuContext.hpp"

class MachGuiSingleLineEditBox;

namespace MachGui
{
class DialogHost;
class LobbySetup;
}

class MachGuiCtxMultiplayer : public MachGui::GameMenuContext
// Canonical form revoked
{
public:
    MachGuiCtxMultiplayer(
        GuiRoot* pMenuRoot,
        MachGui::MenuNavigation& navigation,
        MachGui::DialogHost& dialogs,
        MachGui::LobbySetup& lobby);
    ~MachGuiCtxMultiplayer() override;

    void update() override;

    void CLASS_INVARIANT;

private:
    std::string enteredPlayerName() const;
    void connect();
    void cancel();

    friend std::ostream& operator<<(std::ostream& o, const MachGuiCtxMultiplayer& t);

    MachGuiCtxMultiplayer(const MachGuiCtxMultiplayer&) = delete;
    MachGuiCtxMultiplayer& operator=(const MachGuiCtxMultiplayer&) = delete;

    MachGuiSingleLineEditBox* pSingleLineEditBox_;
    MachGui::DialogHost& dialogs_;
    MachGui::LobbySetup& lobby_;
};

#endif

/* End CTXMULTI.HPP *************************************************/
