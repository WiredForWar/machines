/*
 * C T X S K I R M . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/MenuContext/CtxSkirmish.hpp"

#include "machgui/MenuContext/GameRuleChoices.hpp"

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
    , draft_(pStartupScreens->multiplayerSession().gameSettings())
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
    animations_.update();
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
            pMapSizeList_, pMapSizeList_->width(), markedName(system.menuString(), systemCompleted(system)));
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
            pTerrainTypeList_, pTerrainTypeList_->width(), markedName(planet.menuString(), planetCompleted(planet)));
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
            pScenarioList_, pScenarioList_->width(), markedName(scenario.menuString(), scenario.hasBeenWon()));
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

    draft_.playerRace_ = pStartupScreens_->startupData()->playerRace();
    using namespace MachGui::Menu;
    pGrid->addSetting(IDS_MENU_FOGOFWAR, OnOff, draft_.fogOfWar_);
    pGrid->addSetting(IDS_MENU_RESOURCES, Resources, draft_.resources_);
    pGrid->addSetting(IDS_MENU_STARTINGRESOURCES, StartingResources, draft_.startingResources_);
    pGrid->addSetting(IDS_MENU_STARTPOS, StartPositions, draft_.startingPosition_);
    pGrid->addSetting(IDS_MENU_VICTORYCONDITION, Victory, draft_.victoryCondition_);
    pGrid->addSetting(IDS_MENU_STARTINGTECHLEVEL, TechLevel, draft_.techLevel_);
    pGrid->addSetting(IDS_MENU_SUPERWEAPONS, OnOff, draft_.superWeapons_);
    pGrid->addSetting(IDS_MENU_PLAYERCOLOUR, PlayerColours, draft_.playerRace_);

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
    draft_.numPlayers_ = pNumPlayersSelector_->currentIndex() + 2;
    pStartupScreens_->startupData()->playerRace(draft_.playerRace_);
    draft_.playerRace_ = pStartupScreens_->multiplayerSession().gameSettings().playerRace_;
    pStartupScreens_->multiplayerSession().setGameSettings(draft_);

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

// virtual
void MachGuiCtxSkirmish::buttonEvent(MachGui::ButtonEvent buttonEvent)
{
    if (buttonEvent == MachGui::ButtonEvent::DUMMY_OK)
    {
        pStartupScreens_->buttonAction(MachGui::ButtonEvent::OK);
    }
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
