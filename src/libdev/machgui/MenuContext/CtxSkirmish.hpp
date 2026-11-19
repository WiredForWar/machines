/*
 * C T X S K I R M . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiCtxInSkirmish

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_CTXSKIRM_HPP
#define _MACHGUI_CTXSKIRM_HPP

#include "machgui/GameMenuContext.hpp"
#include "machgui/GameSetup.hpp"

class MachGuiScrollableText;
class MachGuiSingleSelectionListBox;
class MachGuiDbSystem;
class MachGuiDbPlanet;
class MachGuiDbScenario;
class GuiContainer;
class MachGuiDropDownListBoxCreator;

namespace MachGui
{
class PopupHost;
}

class MachGuiCtxSkirmish : public MachGui::GameMenuContext
// Canonical form revoked
{
public:
    MachGuiCtxSkirmish(
        GuiRoot* pMenuRoot,
        MachGui::MenuNavigation& navigation,
        MachGui::PopupHost& popups,
        std::function<void(const MachGui::SkirmishLaunch&)> applySetup);
    ~MachGuiCtxSkirmish() override;

    void CLASS_INVARIANT;

    void update() override;

    void updateTerrainTypeList(MachGuiDbSystem&);
    void updateScenarioList(MachGuiDbPlanet&);
    void updateSelectedScenario(MachGuiDbScenario&);

    void leavingMenu() override;

protected:
    void updateMaxPlayersList(MachGuiDbScenario&);

private:
    friend std::ostream& operator<<(std::ostream& o, const MachGuiCtxSkirmish& t);

    MachGuiCtxSkirmish(const MachGuiCtxSkirmish&) = delete;
    MachGuiCtxSkirmish& operator=(const MachGuiCtxSkirmish&) = delete;

    void updateMapSizeList();
    void initSettings(GuiContainer& settings);
    static int& chosenNumPlayers();

    // Data members...
    MachGui::SkirmishLaunch draft_{};
    MachGuiScrollableText* pScenarioDesc_;
    MachGuiSingleSelectionListBox* pMapSizeList_;
    MachGuiSingleSelectionListBox* pTerrainTypeList_;
    MachGuiSingleSelectionListBox* pScenarioList_;
    MachGuiDropDownListBoxCreator* pNumPlayersSelector_{};
    MachGui::PopupHost& popups_;
    std::function<void(const MachGui::SkirmishLaunch&)> applySetup_;
};

#endif

/* End CTXSKIRM.HPP *************************************************/
