/*
 * C T X S K I R M . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/MenuContext/CtxSkirmish.hpp"

#include "machgui/DropDownListBoxCreator.hpp"
#include "machgui/MessageBoxResponder.hpp"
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

#include "gui/Container.hpp"
#include "gui/ResourceString.hpp"

#include "system/Registry.hpp"

#include <algorithm>
#include <memory>

//////////////////////////////////////////////////////////////////////////////////////////////

namespace
{

bool planetCompleted(MachGuiDbPlanet& planet)
{
    for (uint index = 0; index != planet.nScenarios(); ++index)
    {
        if (!planet.scenario(index).hasBeenWon())
            return false;
    }
    return true;
}

bool systemCompleted(MachGuiDbSystem& system)
{
    for (uint index = 0; index != system.nPlanets(); ++index)
    {
        if (!planetCompleted(system.planet(index)))
            return false;
    }
    return true;
}

std::string markedName(const std::string& name, bool completed)
{
    return completed ? MachGui::wonSymbolText() + name : name;
}

} // namespace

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
    pScenarioDesc_ = MachGuiScrollableText::createWithScrollBar(
        pStartupScreens, Gui::Box(353, 288, 576, 385), { .bottomInset = 1 });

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
        auto* pItem = new MachGuiSingleSelectionListBoxItem(
            pStartupScreens_, pMapSizeList_, pMapSizeList_->width(), markedName(system.menuString(), systemCompleted(system)));
        pItem->setSelectedCallback([this, &system] { updateTerrainTypeList(system); });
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

        auto* pItem = new MachGuiSingleSelectionListBoxItem(
            pStartupScreens_, pTerrainTypeList_, pTerrainTypeList_->width(), markedName(planet.menuString(), planetCompleted(planet)));
        pItem->setSelectedCallback([this, &planet] { updateScenarioList(planet); });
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

        auto* pItem = new MachGuiSingleSelectionListBoxItem(
            pStartupScreens_, pScenarioList_, pScenarioList_->width(), markedName(scenario.menuString(), scenario.hasBeenWon()));
        pItem->setSelectedCallback([this, &scenario] { updateSelectedScenario(scenario); });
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

    pNumPlayersSelector_ = new MachGuiDropDownListBoxCreator(
        &settings, pStartupScreens_, pGrid->columnWidth(), true);
    pNumPlayersSelector_->setPopupWhiteFont(false);
    pNumPlayersSelector_->setActivatedCallback([this] {
        const int index = pNumPlayersSelector_->currentIndex();
        if (index >= 0)
        {
            chosenNumPlayers() = index + 2;
            SysRegistry::instance().setIntegerValue("Game Settings\\Num Players", "Value", chosenNumPlayers());
        }
    });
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
