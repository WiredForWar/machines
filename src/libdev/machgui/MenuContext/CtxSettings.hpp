/*
 * C T X S E T N G . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiCtxSettings

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_CTXSETNG_HPP
#define _MACHGUI_CTXSETNG_HPP

#include "machgui/GameMenuContext.hpp"
#include "machgui/Network/MultiplayerSession.hpp"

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
class LobbySetup;
}

class MachGuiCtxSettings : public MachGui::GameMenuContext
// Canonical form revoked
{
public:
    MachGuiCtxSettings(
        GuiRoot* pMenuRoot,
        MachGui::MenuNavigation& navigation,
        MachGui::PopupHost& popups,
        MachGui::LobbySetup& lobby);
    ~MachGuiCtxSettings() override;

    void CLASS_INVARIANT;

    void update() override;

    void updateTerrainTypeList(MachGuiDbSystem&);
    void updateScenarioList(MachGuiDbPlanet&);
    void updateSelectedScenario(MachGuiDbScenario&);


private:
    void applySettings();

    friend std::ostream& operator<<(std::ostream& o, const MachGuiCtxSettings& t);

    MachGuiCtxSettings(const MachGuiCtxSettings&) = delete;
    MachGuiCtxSettings& operator=(const MachGuiCtxSettings&) = delete;

    void updateMapSizeList();
    void initSettings(GuiContainer& settings);

    // Data members...
    MachGui::MultiplayerSession::GameSettings draft_{};
    MachGuiScrollableText* pScenarioDesc_;
    MachGuiSingleSelectionListBox* pMapSizeList_;
    MachGuiSingleSelectionListBox* pTerrainTypeList_;
    MachGuiSingleSelectionListBox* pScenarioList_;
    MachGuiDbScenario* pSelectedScenario_;
    MachGui::PopupHost& popups_;
    MachGui::LobbySetup& lobby_;
};

#endif

/* End CTXSETNG.HPP *************************************************/
