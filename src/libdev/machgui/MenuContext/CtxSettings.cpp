/*
 * C T X S E T N G . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/MenuContext/CtxSettings.hpp"

#include "machgui/DropDownListBoxCreator.hpp"
#include "machgui/SingleSelectionListBox.hpp"
#include "machgui/SingleSelectionListBoxItem.hpp"
#include "machgui/StartupData.hpp"
#include "machgui/StartupScreens.hpp"
#include "machgui/db/Database.hpp"
#include "machgui/db/DbPlanet.hpp"
#include "machgui/db/DbScenario.hpp"
#include "machgui/db/DbSystem.hpp"
#include "machgui/db/DbTextData.hpp"
#include "machgui/gui.hpp"
#include "machgui/internal/strings.hpp"
#include "machgui/menus_helper.hpp"
#include "machgui/ui/MenuButton.hpp"
#include "machgui/ui/ScrollableText.hpp"
#include "machgui/ui/SettingsLayout.hpp"
#include "machgui/ui/TitledPanel.hpp"
#include "machgui/ui/VerticalScrollBar.hpp"

#include "machlog/Messaging/Network.hpp"

#include "gui/Container.hpp"
#include "gui/Manager.hpp"
#include "gui/ResolvedUiString.hpp"

#include "network/Network.hpp"
#include "network/Session.hpp"

#include <memory>

//////////////////////////////////////////////////////////////////////////////////////////////

class MachGuiMPMapSizeListBoxItem : public MachGuiSingleSelectionListBoxItem
// Canonical form revoked
{
public:
    MachGuiMPMapSizeListBoxItem(
        MachGuiStartupScreens* pStartupScreens,
        MachGuiSingleSelectionListBox* pListBox,
        size_t width,
        MachGuiDbSystem& system,
        MachGuiCtxSettings* pSettingsCtx)
        : MachGuiSingleSelectionListBoxItem(pStartupScreens, pListBox, width, system.menuString())
        , system_(system)
        , pSettingsCtx_(pSettingsCtx)
    {
    }

    ~MachGuiMPMapSizeListBoxItem() override { }

protected:
    void select() override
    {
        MachGuiSingleSelectionListBoxItem::select();

        pSettingsCtx_->updateTerrainTypeList(system_);
    }

private:
    MachGuiMPMapSizeListBoxItem(const MachGuiMPMapSizeListBoxItem&);
    MachGuiMPMapSizeListBoxItem& operator=(const MachGuiMPMapSizeListBoxItem&);

    // Data members...
    MachGuiDbSystem& system_;
    MachGuiCtxSettings* pSettingsCtx_;
};

//////////////////////////////////////////////////////////////////////////////////////////////

class MachGuiMPTerrainTypeListBoxItem : public MachGuiSingleSelectionListBoxItem
// Canonical form revoked
{
public:
    MachGuiMPTerrainTypeListBoxItem(
        MachGuiStartupScreens* pStartupScreens,
        MachGuiSingleSelectionListBox* pListBox,
        size_t width,
        MachGuiDbPlanet& planet,
        MachGuiCtxSettings* pSettingsCtx)
        : MachGuiSingleSelectionListBoxItem(pStartupScreens, pListBox, width, planet.menuString())
        , planet_(planet)
        , pSettingsCtx_(pSettingsCtx)
    {
    }

    ~MachGuiMPTerrainTypeListBoxItem() override { }

protected:
    void select() override
    {
        MachGuiSingleSelectionListBoxItem::select();

        pSettingsCtx_->updateScenarioList(planet_);
    }

private:
    MachGuiMPTerrainTypeListBoxItem(const MachGuiMPTerrainTypeListBoxItem&);
    MachGuiMPTerrainTypeListBoxItem& operator=(const MachGuiMPTerrainTypeListBoxItem&);

    // Data members...
    MachGuiDbPlanet& planet_;
    MachGuiCtxSettings* pSettingsCtx_;
};

//////////////////////////////////////////////////////////////////////////////////////////////

class MachGuiMPScenarioListBoxItem : public MachGuiSingleSelectionListBoxItem
// Canonical form revoked
{
public:
    MachGuiMPScenarioListBoxItem(
        MachGuiStartupScreens* pStartupScreens,
        MachGuiSingleSelectionListBox* pListBox,
        size_t width,
        MachGuiDbScenario& scenario,
        MachGuiCtxSettings* pSettingsCtx)
        : MachGuiSingleSelectionListBoxItem(pStartupScreens, pListBox, width, scenario.menuString())
        , scenario_(scenario)
        , pSettingsCtx_(pSettingsCtx)
    {
    }

    ~MachGuiMPScenarioListBoxItem() override { }

protected:
    void select() override
    {
        MachGuiSingleSelectionListBoxItem::select();

        pSettingsCtx_->updateSelectedScenario(scenario_);
    }

private:
    MachGuiMPScenarioListBoxItem(const MachGuiMPScenarioListBoxItem&);
    MachGuiMPScenarioListBoxItem& operator=(const MachGuiMPScenarioListBoxItem&);

    // Data members...
    MachGuiDbScenario& scenario_;
    MachGuiCtxSettings* pSettingsCtx_;
};

//////////////////////////////////////////////////////////////////////////////////////////////
MachGuiCtxSettings::MachGuiCtxSettings(MachGuiStartupScreens* pStartupScreens)
    : MachGui::GameMenuContext("sp", pStartupScreens)
{
    // Regular menu buttons...
    MachGuiMenuButton* pOKBtn = new MachGuiMenuButton(
        pStartupScreens,
        pStartupScreens,
        Gui::Box(302, 420, 444, 451) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_OK,
        MachGui::ButtonEvent::OK);
    MachGuiMenuButton* pCancelBtn = new MachGuiMenuButton(
        pStartupScreens,
        pStartupScreens,
        Gui::Box(472, 420, 607, 451) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_CANCEL,
        MachGui::ButtonEvent::EXIT);

    pCancelBtn->escapeControl(true);
    pOKBtn->defaultControl(true);

    // Disable OK button if we are not the host
    if (! pStartupScreens_->startupData()->isHost())
    {
        pOKBtn->setEnabled(false);
        GuiManager::instance().setFocus(pCancelBtn);
    }

    // Scenario description
    pScenarioDesc_
        = new MachGuiScrollableText(pStartupScreens, Gui::Box(353, 288, 576, 384) * MachGui::menuScaleFactor());
    MachGuiVerticalScrollBar::createWholeBar(
        pStartupScreens,
        Gui::Coord(576, 288) * MachGui::menuScaleFactor(),
        96 * MachGui::menuScaleFactor(),
        pScenarioDesc_);

    using MachGui::Menu::addTitledSelectionList;
    pMapSizeList_ = addTitledSelectionList(pStartupScreens, Gui::Box(61, 15, 266, 84), IDS_MENULB_MAPSIZE);
    pTerrainTypeList_ = addTitledSelectionList(pStartupScreens, Gui::Box(61, 127, 266, 280), IDS_MENULB_TERRAINTYPE);
    pScenarioList_ = addTitledSelectionList(pStartupScreens, Gui::Box(61, 305, 266, 457), IDS_MENULB_SCENARIO);
    auto* pSettings = MachGui::Menu::addTitledPanel(pStartupScreens, Gui::Box(369, 19, 601, 205), IDS_MENULB_SETTINGS);

    updateMapSizeList();
    initSettings(*pSettings);

    TEST_INVARIANT;
}

MachGuiCtxSettings::~MachGuiCtxSettings()
{
    TEST_INVARIANT;
}

void MachGuiCtxSettings::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiCtxSettings& t)
{

    o << "MachGuiCtxSettings " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiCtxSettings " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

// virtual
void MachGuiCtxSettings::update()
{
    animations_.update();
}

void MachGuiCtxSettings::updateMapSizeList()
{
    bool firstItem = true;

    MachGuiMPMapSizeListBoxItem* pSelectItem = nullptr;

    // for ( MachGuiDatabase::TerrainSize loop = MachGuiDatabase::SMALL; loop <= MachGuiDatabase::LARGE; ++loop )
    for (MachGuiDatabase::TerrainSize loop = MachGuiDatabase::SMALL; loop <= MachGuiDatabase::LARGE;
         loop = static_cast<MachGuiDatabase::TerrainSize>(static_cast<uint>(loop) + 1))
    {
        MachGuiDbSystem& system = MachGuiDatabase::instance().multiPlayerSystem(loop);

        MachGuiMPMapSizeListBoxItem* pItem = new MachGuiMPMapSizeListBoxItem(
            pStartupScreens_,
            pMapSizeList_,
            pMapSizeList_->width(),
            system,
            this);
        // Select first item in list or previously selected item
        if (firstItem)
        {
            firstItem = false;
            pSelectItem = pItem;
        }
        else if (&system == &pStartupScreens_->startupData()->scenario()->planet().system())
        {
            pSelectItem = pItem;
        }
    }

    pSelectItem->selectThisItem();

    pMapSizeList_->childrenUpdated();
}

void MachGuiCtxSettings::updateTerrainTypeList(MachGuiDbSystem& system)
{
    // Delete all items from list
    pTerrainTypeList_->deleteAllItems();

    // Insert new items into list
    uint numPlanets = system.nPlanets();
    bool firstItem = true;
    MachGuiMPTerrainTypeListBoxItem* pSelectItem = nullptr;

    for (uint loop = 0; loop < numPlanets; ++loop)
    {
        MachGuiDbPlanet& planet = system.planet(loop);

        MachGuiMPTerrainTypeListBoxItem* pItem = new MachGuiMPTerrainTypeListBoxItem(
            pStartupScreens_,
            pTerrainTypeList_,
            pTerrainTypeList_->width(),
            planet,
            this);
        // Select first item in list or previously selected item
        if (firstItem)
        {
            firstItem = false;
            pSelectItem = pItem;
        }
        else if (&planet == &pStartupScreens_->startupData()->scenario()->planet())
        {
            pSelectItem = pItem;
        }
    }

    pSelectItem->selectThisItem();

    pTerrainTypeList_->childrenUpdated();
}

void MachGuiCtxSettings::updateScenarioList(MachGuiDbPlanet& planet)
{
    // Delete all items from list
    pScenarioList_->deleteAllItems();

    // Insert new items into list
    uint numScenarios = planet.nScenarios();
    bool firstItem = true;
    MachGuiMPScenarioListBoxItem* pSelectItem = nullptr;

    for (uint loop = 0; loop < numScenarios; ++loop)
    {
        MachGuiDbScenario& scenario = planet.scenario(loop);

        MachGuiMPScenarioListBoxItem* pItem = new MachGuiMPScenarioListBoxItem(
            pStartupScreens_,
            pScenarioList_,
            pScenarioList_->width(),
            scenario,
            this);
        // Select first item in list or previously selected item
        if (firstItem)
        {
            firstItem = false;
            pSelectItem = pItem;
        }
        else if (&scenario == pStartupScreens_->startupData()->scenario())
        {
            pSelectItem = pItem;
        }
    }

    pSelectItem->selectThisItem();

    pScenarioList_->childrenUpdated();
}

void MachGuiCtxSettings::updateSelectedScenario(MachGuiDbScenario& scenario)
{
    pSelectedScenario_ = &scenario;
    pScenarioDesc_->setText(scenario.textData().campaignText());
}

// virtual
bool MachGuiCtxSettings::okayToSwitchContext()
{
    if (pStartupScreens_->lastButtonEvent() == MachGui::ButtonEvent::OK)
    {
        ASSERT(pStartupScreens_->startupData()->isHost(), "Only host should be able to change multiplayer settings");

        // Set scenario and settings before we send a message to all the players.
        pStartupScreens_->startupData()->scenario(pSelectedScenario_);
        pStartupScreens_->startupData()->fogOfWar(pFogOfWarSelector_->currentText());
        pStartupScreens_->startupData()->resources(pResourcesSelector_->currentText());
        pStartupScreens_->startupData()->startingResources(pStartingResourcesSelector_->currentText());
        pStartupScreens_->startupData()->startingPosition(pStartingPosSelector_->currentText());
        pStartupScreens_->startupData()->victoryCondition(pVictorySelector_->currentText());
        pStartupScreens_->startupData()->numPlayers(pSelectedScenario_->maxPlayers());
        pStartupScreens_->startupData()->techLevel(pTechLevelSelector_->currentText());
        pStartupScreens_->startupData()->superWeapons(pSuperWeaponsSelector_->currentText());
        pStartupScreens_->startupData()->broadcastAlliances(pAlliancesSelector_->currentText());
        pStartupScreens_->startupData()->disableFirstPerson(pDisableFirstPersonSelector_->currentText());

        // Based on the maximum number of players allowed in this multiplayer game update the
        // player slots to "open" or "unavailable".
        for (int loop = 0; loop < 4; ++loop)
        {
            if (loop < pSelectedScenario_->maxPlayers())
            {
                if (pStartupScreens_->startupData()->players()[loop].status_
                    == MachGuiStartupData::PlayerInfo::UNAVAILABLE)
                {
                    pStartupScreens_->startupData()->players()[loop].setPlayerName(MachGui::openText());
                }
            }
            else
            {
                pStartupScreens_->startupData()->players()[loop].setPlayerName(MachGui::unavailableText());
            }
        }
        // Updates clients
        pStartupScreens_->startupData()->sendUpdatePlayersMessage();
        pStartupScreens_->startupData()->sendUpdateGameSettingsMessage();
    }

    return true;
}

void MachGuiCtxSettings::initSettings(GuiContainer& settings)
{
    std::unique_ptr<MachGui::Menu::SettingsLayout> pGrid =
        std::make_unique<MachGui::Menu::SettingsLayout>(settings, *pStartupScreens_);

    const MachGuiStartupData& data = *pStartupScreens_->startupData();
    pFogOfWarSelector_ = pGrid->addSetting(IDS_MENU_FOGOFWAR, {IDS_MENU_ON, IDS_MENU_OFF}, data.fogOfWarStr());
    pResourcesSelector_ = pGrid->addSetting(
        IDS_MENU_RESOURCES, {IDS_MENU_HIGH, IDS_MENU_MEDIUM, IDS_MENU_LOW}, data.resourcesStr());
    pStartingResourcesSelector_ = pGrid->addSetting(
        IDS_MENU_STARTINGRESOURCES,
        {
            IDS_MENU_DEFAULT,
            IDS_MENU_RESOURCESLEVEL1,
            IDS_MENU_RESOURCESLEVEL2,
            IDS_MENU_RESOURCESLEVEL3,
            IDS_MENU_RESOURCESLEVEL4,
            IDS_MENU_RESOURCESLEVEL5,
        },
        data.startingResourcesStr());
    pStartingPosSelector_ = pGrid->addSetting(
        IDS_MENU_STARTPOS, {IDS_MENU_STARTFIXED, IDS_MENU_STARTRANDOM}, data.startingPositionStr());
    pVictorySelector_ = pGrid->addSetting(
        IDS_MENU_VICTORYCONDITION,
        {
            IDS_MENU_DEFAULT,
            IDS_MENU_VICTORYTANNIHILATION,
            IDS_MENU_VICTORYDESTROYPOD,
            IDS_MENU_VICTORYTIMED5,
            IDS_MENU_VICTORYTIMED10,
            IDS_MENU_VICTORYTIMED15,
            IDS_MENU_VICTORYTIMED30,
            IDS_MENU_VICTORYTIMED45,
            IDS_MENU_VICTORYTIMED60,
            IDS_MENU_VICTORYTIMED90,
            IDS_MENU_VICTORYTIMED120,
            IDS_MENU_VICTORYTIMED180,
        },
        data.victoryConditionStr());
    pTechLevelSelector_ = pGrid->addSetting(
        IDS_MENU_STARTINGTECHLEVEL,
        {
            IDS_MENU_DEFAULT,
            IDS_MENU_TECHLEVELLOW,
            IDS_MENU_TECHLEVELMED,
            IDS_MENU_TECHLEVELHIGH,
        },
        data.techLevelStr());
    pSuperWeaponsSelector_ = pGrid->addSetting(
        IDS_MENU_SUPERWEAPONS, {IDS_MENU_ON, IDS_MENU_OFF}, data.superWeaponsStr());
    pAlliancesSelector_ = pGrid->addSetting(
        IDS_MENU_BROADCAST_ALLIANCE, {IDS_MENU_ON, IDS_MENU_OFF}, data.broadcastAlliancesStr());
    pDisableFirstPersonSelector_ = pGrid->addSetting(
        IDS_MENU_DISABLE_FIRST_PERSON, {IDS_MENU_ON, IDS_MENU_OFF}, data.disableFirstPersonStr());

    settings.setLayout(std::move(pGrid));
}

/* End CTXSETNG.CPP ***************************************************/
