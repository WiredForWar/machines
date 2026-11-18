/*
 * C T X S K I R M . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/MenuContext/CtxSkirmish.hpp"

#include "machgui/DropDownListBoxCreator.hpp"
#include "machgui/MessageBoxResponder.hpp"
#include "machgui/NumPlayersDropDownListBoxCreator.hpp"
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
#include "machgui/ui/MenuButton.hpp"
#include "machgui/ui/ScrollableText.hpp"
#include "machgui/ui/SettingsLayout.hpp"
#include "machgui/ui/TitledPanel.hpp"
#include "machgui/ui/VerticalScrollBar.hpp"

#include "gui/Container.hpp"
#include "gui/ResourceString.hpp"

#include "system/Registry.hpp"

#include <algorithm>
#include <memory>

//////////////////////////////////////////////////////////////////////////////////////////////

class MachGuiTerrainTypeListBoxItem : public MachGuiSingleSelectionListBoxItem
// Canonical form revoked
{
public:
    MachGuiTerrainTypeListBoxItem(
        MachGuiStartupScreens* pStartupScreens,
        MachGuiSingleSelectionListBox* pListBox,
        size_t width,
        MachGuiDbPlanet& planet,
        MachGuiCtxSkirmish* pSkirmishCtx)
        : MachGuiSingleSelectionListBoxItem(pStartupScreens, pListBox, width, displayString(planet))
        , planet_(planet)
        , pSkirmishCtx_(pSkirmishCtx)
    {
    }

    ~MachGuiTerrainTypeListBoxItem() override { }

    static bool allScenariosCompleted(MachGuiDbPlanet& planet)
    {
        // Work out if all the scenarios on this planet have been played and won
        // Iterate through scenarios
        uint numScenarios = planet.nScenarios();

        bool allComplete = true;

        for (uint loop = 0; loop < numScenarios && allComplete; ++loop)
        {
            MachGuiDbScenario& scenario = planet.scenario(loop);

            allComplete = scenario.hasBeenWon();
        }

        return allComplete;
    }

protected:
    void select() override
    {
        MachGuiSingleSelectionListBoxItem::select();

        pSkirmishCtx_->updateScenarioList(planet_);
    }

    static std::string displayString(MachGuiDbPlanet& planet)
    {
        std::string retValue;

        if (allScenariosCompleted(planet))
        {
            retValue = MachGui::wonSymbolText();
        }

        retValue += planet.menuString();

        return retValue;
    }

private:
    MachGuiTerrainTypeListBoxItem(const MachGuiTerrainTypeListBoxItem&);
    MachGuiTerrainTypeListBoxItem& operator=(const MachGuiTerrainTypeListBoxItem&);

    // Data members...
    MachGuiDbPlanet& planet_;
    MachGuiCtxSkirmish* pSkirmishCtx_;
};

//////////////////////////////////////////////////////////////////////////////////////////////

class MachGuiMapSizeListBoxItem : public MachGuiSingleSelectionListBoxItem
// Canonical form revoked
{
public:
    MachGuiMapSizeListBoxItem(
        MachGuiStartupScreens* pStartupScreens,
        MachGuiSingleSelectionListBox* pListBox,
        size_t width,
        MachGuiDbSystem& system,
        MachGuiCtxSkirmish* pSkirmishCtx)
        : MachGuiSingleSelectionListBoxItem(pStartupScreens, pListBox, width, displayString(system))
        , system_(system)
        , pSkirmishCtx_(pSkirmishCtx)
    {
    }

    ~MachGuiMapSizeListBoxItem() override { }

protected:
    void select() override
    {
        MachGuiSingleSelectionListBoxItem::select();

        pSkirmishCtx_->updateTerrainTypeList(system_);
    }

    static std::string displayString(MachGuiDbSystem& system)
    {
        std::string retValue;

        if (allPlanetsCompleted(system))
        {
            retValue = MachGui::wonSymbolText();
        }

        retValue += system.menuString();

        return retValue;
    }

    // Work out if all the planets in this system have been played and won
    static bool allPlanetsCompleted(MachGuiDbSystem& system)
    {
        uint numPlanets = system.nPlanets();

        bool allComplete = true;

        for (uint loop = 0; loop < numPlanets && allComplete; ++loop)
        {
            MachGuiDbPlanet& planet = system.planet(loop);

            allComplete = MachGuiTerrainTypeListBoxItem::allScenariosCompleted(planet);
        }

        return allComplete;
    }

private:
    MachGuiMapSizeListBoxItem(const MachGuiMapSizeListBoxItem&);
    MachGuiMapSizeListBoxItem& operator=(const MachGuiMapSizeListBoxItem&);

    // Data members...
    MachGuiDbSystem& system_;
    MachGuiCtxSkirmish* pSkirmishCtx_;
};

//////////////////////////////////////////////////////////////////////////////////////////////

class MachGuiSkirmScenarioListBoxItem : public MachGuiSingleSelectionListBoxItem
// Canonical form revoked
{
public:
    MachGuiSkirmScenarioListBoxItem(
        MachGuiStartupScreens* pStartupScreens,
        MachGuiSingleSelectionListBox* pListBox,
        size_t width,
        MachGuiDbScenario& scenario,
        MachGuiCtxSkirmish* pSkirmishCtx)
        : MachGuiSingleSelectionListBoxItem(pStartupScreens, pListBox, width, displayString(scenario))
        , scenario_(scenario)
        , pSkirmishCtx_(pSkirmishCtx)
    {
    }

    ~MachGuiSkirmScenarioListBoxItem() override { }

protected:
    void select() override
    {
        MachGuiSingleSelectionListBoxItem::select();

        pSkirmishCtx_->updateSelectedScenario(scenario_);
    }

    static std::string displayString(MachGuiDbScenario& scenario)
    {
        std::string retValue;

        if (scenario.hasBeenWon())
        {
            retValue = MachGui::wonSymbolText();
        }

        retValue += scenario.menuString();

        return retValue;
    }

private:
    MachGuiSkirmScenarioListBoxItem(const MachGuiSkirmScenarioListBoxItem&);
    MachGuiSkirmScenarioListBoxItem& operator=(const MachGuiSkirmScenarioListBoxItem&);

    // Data members...
    MachGuiDbScenario& scenario_;
    MachGuiCtxSkirmish* pSkirmishCtx_;
};

//////////////////////////////////////////////////////////////////////////////////////////////
MachGuiCtxSkirmish::MachGuiCtxSkirmish(MachGuiStartupScreens* pStartupScreens)
    : MachGui::GameMenuContext("sn", pStartupScreens)
    , autoLoadGame_(false)
{
    // Regular menu buttons...
    MachGuiMenuButton* pOkBtn = new MachGuiMenuButton(
        pStartupScreens,
        pStartupScreens,
        Gui::Box(302, 420, 444, 451) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_OK,
        MachGui::ButtonEvent::DUMMY_OK);
    MachGuiMenuButton* pCancelBtn = new MachGuiMenuButton(
        pStartupScreens,
        pStartupScreens,
        Gui::Box(472, 420, 607, 451) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_CANCEL,
        MachGui::ButtonEvent::EXIT);

    pCancelBtn->escapeControl(true);
    pOkBtn->defaultControl(true);

    // Scenario description
    pScenarioDesc_
        = new MachGuiScrollableText(pStartupScreens, Gui::Box(353, 288, 576, 385) * MachGui::menuScaleFactor());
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

    initSettings(*pSettings);
    updateMapSizeList();

    TEST_INVARIANT;
}

MachGuiCtxSkirmish::~MachGuiCtxSkirmish()
{
    TEST_INVARIANT;
}

void MachGuiCtxSkirmish::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiCtxSkirmish& t)
{

    o << "MachGuiCtxSkirmish " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiCtxSkirmish " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

// virtual
void MachGuiCtxSkirmish::update()
{
    if (autoLoadGame_)
    {
        pStartupScreens_->buttonAction(MachGui::ButtonEvent::OK);
    }
    else
    {
        animations_.update();
    }
}

void MachGuiCtxSkirmish::updateMapSizeList()
{
    bool firstItem = true;
    // There will be no CUSTOM skirmishSystem if there is no customscen.dat file
    const MachGuiDatabase::TerrainSize maxMapSize
        = MachGuiDatabase::doCustomScenariosExist() ? MachGuiDatabase::CUSTOM : MachGuiDatabase::LARGE;

    for (MachGuiDatabase::TerrainSize loop = MachGuiDatabase::SMALL; loop <= maxMapSize;
         loop = static_cast<MachGuiDatabase::TerrainSize>(static_cast<uint>(loop) + 1))
    {
        MachGuiDbSystem& system = MachGuiDatabase::instance().skirmishSystem(loop);

        if (! system.nPlanets()) // skip user custom scenarios if empty
            continue;
        MachGuiMapSizeListBoxItem* pItem = new MachGuiMapSizeListBoxItem(
            pStartupScreens_,
            pMapSizeList_,
            pMapSizeList_->width(),
            system,
            this);
        // Select first item in list
        if (firstItem)
        {
            firstItem = false;
            pItem->selectThisItem();
        }
    }

    pMapSizeList_->childrenUpdated();
}

void MachGuiCtxSkirmish::updateTerrainTypeList(MachGuiDbSystem& system)
{
    // Delete all items from list
    pTerrainTypeList_->deleteAllItems();

    // Insert new items into list
    uint numPlanets = system.nPlanets();
    bool firstItem = true;

    for (uint loop = 0; loop < numPlanets; ++loop)
    {
        MachGuiDbPlanet& planet = system.planet(loop);

        MachGuiTerrainTypeListBoxItem* pItem = new MachGuiTerrainTypeListBoxItem(
            pStartupScreens_,
            pTerrainTypeList_,
            pTerrainTypeList_->width(),
            planet,
            this);
        // Select first item in list
        if (firstItem)
        {
            firstItem = false;
            pItem->selectThisItem();
        }
    }

    pTerrainTypeList_->childrenUpdated();
}

void MachGuiCtxSkirmish::updateScenarioList(MachGuiDbPlanet& planet)
{
    // Delete all items from list
    pScenarioList_->deleteAllItems();

    // Insert new items into list
    uint numScenarios = planet.nScenarios();
    bool firstItem = true;

    for (uint loop = 0; loop < numScenarios; ++loop)
    {
        MachGuiDbScenario& scenario = planet.scenario(loop);

        MachGuiSkirmScenarioListBoxItem* pItem = new MachGuiSkirmScenarioListBoxItem(
            pStartupScreens_,
            pScenarioList_,
            pScenarioList_->width(),
            scenario,
            this);
        // Select first item in list
        if (firstItem)
        {
            firstItem = false;
            pItem->selectThisItem();
        }
    }

    pScenarioList_->childrenUpdated();
}

void MachGuiCtxSkirmish::updateSelectedScenario(MachGuiDbScenario& scenario)
{
    pStartupScreens_->startupData()->scenario(&scenario);
    pScenarioDesc_->setText(scenario.textData().campaignText());
    updateMaxPlayersList(scenario);
}

void MachGuiCtxSkirmish::initSettings(GuiContainer& settings)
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
    pSuperWeaponsSelector_ = pGrid->addSetting(IDS_MENU_SUPERWEAPONS, {IDS_MENU_ON, IDS_MENU_OFF}, data.superWeaponsStr());
    pColourSelector_ = pGrid->addSetting(
        IDS_MENU_PLAYERCOLOUR,
        {
            IDS_MENU_PLAYERCOLOURRED,
            IDS_MENU_PLAYERCOLOURGREEN,
            IDS_MENU_PLAYERCOLOURBLUE,
            IDS_MENU_PLAYERCOLOURYELLOW,
        },
        data.playerRaceStr());

    pNumPlayersSelector_ = new MachGuiNumPlayersDropDownListBoxCreator(
        &settings, pStartupScreens_, pGrid->columnWidth(), true);
    pGrid->addSetting(IDS_MENU_NUMPLAYERS, *pNumPlayersSelector_);
    settings.setLayout(std::move(pGrid));
}

// virtual
bool MachGuiCtxSkirmish::okayToSwitchContext()
{
    // Update settings...
    pStartupScreens_->startupData()->resources(pResourcesSelector_->currentText());
    pStartupScreens_->startupData()->fogOfWar(pFogOfWarSelector_->currentText());
    pStartupScreens_->startupData()->resources(pResourcesSelector_->currentText());
    pStartupScreens_->startupData()->startingResources(pStartingResourcesSelector_->currentText());
    pStartupScreens_->startupData()->startingPosition(pStartingPosSelector_->currentText());
    pStartupScreens_->startupData()->victoryCondition(pVictorySelector_->currentText());
    pStartupScreens_->startupData()->numPlayers(pNumPlayersSelector_->currentText());
    pStartupScreens_->startupData()->techLevel(pTechLevelSelector_->currentText());
    pStartupScreens_->startupData()->superWeapons(pSuperWeaponsSelector_->currentText());
    pStartupScreens_->startupData()->playerRace(pColourSelector_->currentText());

    return true;
}

void MachGuiCtxSkirmish::updateMaxPlayersList(MachGuiDbScenario& scenario)
{
    constexpr Gui::StringId choices[] = {IDS_MENU_NUMPLAYERS2, IDS_MENU_NUMPLAYERS3, IDS_MENU_NUMPLAYERS4};
    const int maxPlayers = static_cast<int>(std::clamp(scenario.maxPlayers(), 2u, 4u));

    GuiStrings strings;
    for (int players = 2; players <= maxPlayers; ++players)
        strings.push_back(GuiResourceString(choices[players - 2]).asString());

    pNumPlayersSelector_->setAvailText(strings);

    const int chosen = chosenNumPlayers();
    pNumPlayersSelector_->setCurrentIndex(chosen >= 2 && chosen <= maxPlayers ? chosen - 2 : maxPlayers - 2);
}

///////////////////////////////////////////////////////////////////////////////////////////

class MachGuiStartSkirmishMessageBoxResponder : public MachGuiMessageBoxResponder
{
public:
    MachGuiStartSkirmishMessageBoxResponder(MachGuiCtxSkirmish* pSkirmishCtx)
        : pSkirmishCtx_(pSkirmishCtx)
    {
    }

    bool okPressed() override
    {
        pSkirmishCtx_->autoLoadGame();
        return true;
    }

private:
    MachGuiCtxSkirmish* pSkirmishCtx_;
};

///////////////////////////////////////////////////////////////////////////////////////////

// virtual
void MachGuiCtxSkirmish::buttonEvent(MachGui::ButtonEvent buttonEvent)
{
    if (buttonEvent == MachGui::ButtonEvent::DUMMY_OK)
    {
        pStartupScreens_->buttonAction(MachGui::ButtonEvent::OK);
    }
}

void MachGuiCtxSkirmish::autoLoadGame()
{
    autoLoadGame_ = true;
}

// static
int& MachGuiCtxSkirmish::chosenNumPlayers()
{
    static int chosenNumPlayersVal = SysRegistry::instance().queryIntegerValue("Game Settings\\Num Players", "Value");

    if (chosenNumPlayersVal == 0)
    {
        chosenNumPlayersVal = 4;
    }

    return chosenNumPlayersVal;
}

/* End CTXSKIRM.CPP *************************************************/
