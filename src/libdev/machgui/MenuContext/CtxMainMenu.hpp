/*
 * C T X M M E N U . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiCtxMainMenu

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_CTXMMENU_HPP
#define _MACHGUI_CTXMMENU_HPP

#include "machgui/GameMenuContext.hpp"

namespace MachGui
{
class DialogHost;
}

class MachGuiCtxMainMenu : public MachGui::GameMenuContext
// Canonical form revoked
{
public:
    MachGuiCtxMainMenu(
        GuiRoot* pMenuRoot,
        MachGui::MenuNavigation& navigation,
        MachGui::DialogHost& dialogs);
    ~MachGuiCtxMainMenu() override;

    void CLASS_INVARIANT;

    void update() override;


private:
    void confirmQuit();

    friend std::ostream& operator<<(std::ostream& o, const MachGuiCtxMainMenu& t);

    MachGuiCtxMainMenu(const MachGuiCtxMainMenu&) = delete;
    MachGuiCtxMainMenu& operator=(const MachGuiCtxMainMenu&) = delete;

    // Data members...
    bool quit_{};
    MachGui::DialogHost& dialogs_;
};

#endif

/* End CTXMMENU.HPP *************************************************/
