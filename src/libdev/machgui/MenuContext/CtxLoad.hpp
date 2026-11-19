/*
 * C T X L O A D . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiCtxLoad

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_CTXLOAD_HPP
#define _MACHGUI_CTXLOAD_HPP

#include "machgui/GameMenuContext.hpp"

class MachGuiDbSavedGame;
class MachGuiSingleSelectionListBox;
class MachGuiMenuButton;

namespace MachGui
{
class DialogHost;
}

class MachGuiCtxLoad : public MachGui::GameMenuContext
// Canonical form revoked
{
public:
    MachGuiCtxLoad(
        GuiRoot* pMenuRoot,
        MachGui::MenuNavigation& navigation,
        MachGui::DialogHost& dialogs,
        std::function<void(MachGuiDbSavedGame&)> load);
    ~MachGuiCtxLoad() override;

    void CLASS_INVARIANT;

    void update() override;



protected:
    void updateSaveGameList();

private:
    void loadSelection();
    void confirmDelete();

    friend std::ostream& operator<<(std::ostream& o, const MachGuiCtxLoad& t);

    MachGuiCtxLoad(const MachGuiCtxLoad&) = delete;
    MachGuiCtxLoad& operator=(const MachGuiCtxLoad&) = delete;

    void deleteSavedGame();

    // Data members...
    MachGuiSingleSelectionListBox* pSaveGameList_;
    MachGuiDbSavedGame* pSelectedSaveGame_;
    MachGuiMenuButton* pDeleteBtn_;
    MachGuiMenuButton* pOkBtn_;
    MachGui::DialogHost& dialogs_;
    std::function<void(MachGuiDbSavedGame&)> load_;
};

#endif

/* End CTXLOAD.HPP **************************************************/
