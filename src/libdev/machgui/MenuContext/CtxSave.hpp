/*
 * C T X S A V E . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiCtxSave

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_CTXSAVE_HPP
#define _MACHGUI_CTXSAVE_HPP

#include "machgui/GameMenuContext.hpp"
#include "machgui/GameType.hpp"

class MachGuiSingleSelectionListBox;
class MachGuiEditBoxListBoxItem;
class MachGuiDbSavedGame;
class MachGuiMenuButton;

class MachInGameScreen;
namespace MachGui
{
class DialogHost;
}

class MachGuiCtxSave : public MachGui::GameMenuContext
// Canonical form revoked
{
public:
    MachGuiCtxSave(
        GuiRoot* pMenuRoot,
        MachGui::MenuNavigation& navigation,
        MachGui::DialogHost& dialogs,
        MachInGameScreen& gameView,
        MachGui::GameType gameType);
    ~MachGuiCtxSave() override;

    void CLASS_INVARIANT;

    void update() override;



protected:
    void updateSaveGameList();

    bool saveGame(const std::string& saveDisplayName);

private:
    bool saveSelection();
    void saveAndReturn();
    void confirmDelete();

    friend std::ostream& operator<<(std::ostream& o, const MachGuiCtxSave& t);

    MachGuiCtxSave(const MachGuiCtxSave&) = delete;
    MachGuiCtxSave& operator=(const MachGuiCtxSave&) = delete;

    void deleteSavedGame();
    void clearSelectedSaveGame();

    // Data members...
    MachGuiSingleSelectionListBox* pSaveGameList_;
    MachGuiEditBoxListBoxItem* pNewSaveGameName_;
    MachGuiDbSavedGame* pSelectedSaveGame_{};
    MachGuiMenuButton* pDeleteBtn_;
    MachGuiMenuButton* pOkBtn_;
    MachGui::DialogHost& dialogs_;
    MachInGameScreen& gameView_;
    MachGui::GameType gameType_;
};

#endif

/* End CTXSAVE.HPP **************************************************/
