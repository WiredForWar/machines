/*
 * C T X I N G A M . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiCtxInGameOptions

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_CTXINGAM_HPP
#define _MACHGUI_CTXINGAM_HPP

#include "machgui/GameMenuContext.hpp"
#include "machgui/GameType.hpp"
#include "machgui/MenuContext/GameActions.hpp"

namespace MachGui
{
class DialogHost;
}

class MachGuiCtxInGameOptions : public MachGui::GameMenuContext
// Canonical form revoked
{
public:
    MachGuiCtxInGameOptions(
        GuiRoot* pMenuRoot,
        MachGui::MenuNavigation& navigation,
        MachGui::DialogHost& dialogs,
        MachGui::GameType gameType,
        MachGui::GameMenuActions gameActions);
    ~MachGuiCtxInGameOptions() override;

    void CLASS_INVARIANT;

    void update() override;



private:
    void leaveGame();

    friend std::ostream& operator<<(std::ostream& o, const MachGuiCtxInGameOptions& t);

    MachGuiCtxInGameOptions(const MachGuiCtxInGameOptions&) = delete;
    MachGuiCtxInGameOptions& operator=(const MachGuiCtxInGameOptions&) = delete;
    MachGui::DialogHost& dialogs_;
    MachGui::GameType gameType_;
    MachGui::GameMenuActions gameActions_;
};

#endif

/* End CTXINGAM.HPP *************************************************/
