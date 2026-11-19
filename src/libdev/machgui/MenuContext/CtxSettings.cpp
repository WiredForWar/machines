/*
 * C T X S E T N G . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/MenuContext/CtxSettings.hpp"

#include "machgui/GameSetupPreferences.hpp"
#include "machgui/MenuContext/GameRuleChoices.hpp"

#include "machgui/DropDownListBoxCreator.hpp"
#include "machgui/SingleSelectionListBox.hpp"
#include "machgui/SingleSelectionListBoxItem.hpp"
#include "machgui/Network/LobbySetup.hpp"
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

#include "machlog/Messaging/Network.hpp"

#include "gui/Container.hpp"
#include "gui/Manager.hpp"
#include "gui/ResolvedUiString.hpp"

#include "network/Network.hpp"
#include "network/Session.hpp"

#include <memory>

//////////////////////////////////////////////////////////////////////////////////////////////

MachGuiCtxSettings::MachGuiCtxSettings(MachGuiStartupScreens* pStartupScreens)
    : MachGui::GameMenuContext("sp", pStartupScreens)
    , draft_(pStartupScreens->multiplayerSession().gameSettings())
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
    if (! pStartupScreens_->multiplayerSession().isHost())
    {
        pOKBtn->setEnabled(false);
        GuiManager::instance().setFocus(pCancelBtn);
    }

    // Scenario description
    pScenarioDesc_ = MachGuiScrollableText::createWithScrollBar(
        pStartupScreens, Gui::Box(353, 288, 576, 384), {});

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

    MachGuiSingleSelectionListBoxItem* pSelectItem = nullptr;

    // for ( MachGuiDatabase::TerrainSize loop = MachGuiDatabase::SMALL; loop <= MachGuiDatabase::LARGE; ++loop )
    for (MachGuiDatabase::TerrainSize loop = MachGuiDatabase::SMALL; loop <= MachGuiDatabase::LARGE;
         loop = static_cast<MachGuiDatabase::TerrainSize>(static_cast<uint>(loop) + 1))
    {
        MachGuiDbSystem& system = MachGuiDatabase::instance().multiPlayerSystem(loop);

        auto* pItem = new MachGuiSingleSelectionListBoxItem(
            pMapSizeList_, pMapSizeList_->width(), system.menuString());
        pItem->setSelectedCallback([this, &system] { updateTerrainTypeList(system); });
        // Select first item in list or previously selected item
        if (firstItem)
        {
            firstItem = false;
            pSelectItem = pItem;
        }
        else if (&system == &pStartupScreens_->lobbySetup()->scenario()->planet().system())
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
    MachGuiSingleSelectionListBoxItem* pSelectItem = nullptr;

    for (uint loop = 0; loop < numPlanets; ++loop)
    {
        MachGuiDbPlanet& planet = system.planet(loop);

        auto* pItem = new MachGuiSingleSelectionListBoxItem(
            pTerrainTypeList_, pTerrainTypeList_->width(), planet.menuString());
        pItem->setSelectedCallback([this, &planet] { updateScenarioList(planet); });
        // Select first item in list or previously selected item
        if (firstItem)
        {
            firstItem = false;
            pSelectItem = pItem;
        }
        else if (&planet == &pStartupScreens_->lobbySetup()->scenario()->planet())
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
    MachGuiSingleSelectionListBoxItem* pSelectItem = nullptr;

    for (uint loop = 0; loop < numScenarios; ++loop)
    {
        MachGuiDbScenario& scenario = planet.scenario(loop);

        auto* pItem = new MachGuiSingleSelectionListBoxItem(
            pScenarioList_, pScenarioList_->width(), scenario.menuString());
        pItem->setSelectedCallback([this, &scenario] { updateSelectedScenario(scenario); });
        // Select first item in list or previously selected item
        if (firstItem)
        {
            firstItem = false;
            pSelectItem = pItem;
        }
        else if (&scenario == pStartupScreens_->lobbySetup()->scenario())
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
        ASSERT(pStartupScreens_->multiplayerSession().isHost(), "Only host should be able to change multiplayer settings");

        // Set scenario and settings before we send a message to all the players.
        pStartupScreens_->lobbySetup()->scenario(pSelectedScenario_);
        draft_.numPlayers_ = pSelectedScenario_->maxPlayers();
        MachGui::MultiplayerSession& session = pStartupScreens_->multiplayerSession();
        session.setGameSettings(draft_);
        MachGui::saveMultiplayerDefaults(draft_);
        session.setPlayerCapacity(pSelectedScenario_->maxPlayers(), false);
        session.sendUpdatePlayersMessage();
        session.sendUpdateGameSettingsMessage();
    }

    return true;
}

void MachGuiCtxSettings::initSettings(GuiContainer& settings)
{
    std::unique_ptr<MachGui::Menu::SettingsLayout> pGrid =
        std::make_unique<MachGui::Menu::SettingsLayout>(settings, pStartupScreens_->popups());

    using namespace MachGui::Menu;
    pGrid->addSetting(IDS_MENU_FOGOFWAR, OnOff, draft_.fogOfWar_);
    pGrid->addSetting(IDS_MENU_RESOURCES, Resources, draft_.resources_);
    pGrid->addSetting(IDS_MENU_STARTINGRESOURCES, StartingResources, draft_.startingResources_);
    pGrid->addSetting(IDS_MENU_STARTPOS, StartPositions, draft_.startingPosition_);
    pGrid->addSetting(IDS_MENU_VICTORYCONDITION, Victory, draft_.victoryCondition_);
    pGrid->addSetting(IDS_MENU_STARTINGTECHLEVEL, TechLevel, draft_.techLevel_);
    pGrid->addSetting(IDS_MENU_SUPERWEAPONS, OnOff, draft_.superWeapons_);
    pGrid->addSetting(IDS_MENU_BROADCAST_ALLIANCE, OnOff, draft_.broadcastAlliances_);
    pGrid->addSetting(IDS_MENU_DISABLE_FIRST_PERSON, OnOff, draft_.disableFirstPerson_);

    settings.setLayout(std::move(pGrid));
}

/* End CTXSETNG.CPP ***************************************************/
