/*
 * C T X S T A T S . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/MenuContext/CtxStatistics.hpp"

#include "machgui/GeneralStatistics.hpp"
#include "machgui/Network/LobbySetup.hpp"
#include "machgui/StartupScreens.hpp"
#include "machgui/Statistics.hpp"
#include "machgui/StatisticsDisplay.hpp"
#include "machgui/db/Database.hpp"
#include "machgui/db/DbPlayer.hpp"
#include "machgui/gui.hpp"
#include "machgui/internal/PlayerNameList.hpp"
#include "machgui/internal/PlayerScore.hpp"
#include "machgui/internal/SoundManager.hpp"
#include "machgui/internal/strings.hpp"
#include "machgui/ui/MenuButton.hpp"
#include "machgui/ui/MenuStyle.hpp"
#include "machgui/ui/MenuText.hpp"

#include "gui/Container.hpp"
#include "gui/Font.hpp"
#include "gui/Layout.hpp"
#include "gui/ResourceString.hpp"

#include "ani/AniSmacker.hpp"
#include "ani/AniSmackerRegular.hpp"
#include "device/Time.hpp"
#include "machlog/Races.hpp"
#include "machlog/Score.hpp"
#include "machphys/machphys.hpp"
#include "render/Font.hpp"
#include "system/PathName.hpp"

#include <memory>

MachGuiCtxStatistics::MachGuiCtxStatistics(MachGuiStartupScreens* pStartupScreens)
    : MachGui::GameMenuContext("sq", pStartupScreens, LoadAnimations::No)
    , delayBarsGrowth_(2)
{
    using enum MachGui::MenuScreen;
    const MachGui::MenuScreen screen = pStartupScreens->currentContext();
    const MachGui::MenuScreen debriefScreen = screen == CTX_CASTATISTICS ? CTX_CADEBRIEFING
        : screen == CTX_SKSTATISTICS ? CTX_SKDEBRIEFING : CTX_MPDEBRIEFING;
    MachGuiMenuButton* pOkBtn = new MachGuiMenuButton(
        pStartupScreens,
        Gui::Box(425, 406, 576, 439) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_OK,
        open(debriefScreen));
    pOkBtn->escapeControl(true);
    setKeyActions(open(debriefScreen), open(debriefScreen));

    changeBackdrop("gui/menu/sq.bmp");

    pStartupScreens->cursorOn(true);
    pStartupScreens->desiredCdTrack(MachGuiStartupScreens::MENU_MUSIC);

    SysPathName statAnim("flics/gui/statist.smk");

    if (statAnim.existsAsFile())
    {
        // Construct a smacker player
        const auto& topLeft = getBackdropTopLeft();
        const Gui::Coord animationCoord = Gui::Coord(55, 142) * MachGui::menuScaleFactor();
        AniSmacker* pSmackerAnimation
            = new AniSmackerRegular(statAnim, animationCoord.x() + topLeft.second, animationCoord.y() + topLeft.first);
        pSmackerAnimation->setScaleFactor(MachGui::menuScaleFactor());
        pStartupScreens->addSmackerAnimation(pSmackerAnimation);
    }

    // Heading texts
    GuiBmpFont font = Gui::getFont(SysPathName(MachGui::Menu::smallFontWhite()));
    GuiResourceString generalHeading(IDS_MENU_STSGENERAL);

    new MachGuiMenuText(
        pStartupScreens,
        Gui::Box(
            Gui::Coord(196, 41) * MachGui::menuScaleFactor(),
            font.horizontalAdvance(generalHeading.asString()),
            font.height() + 2),
        IDS_MENU_STSGENERAL,
        MachGui::Menu::smallFontWhite(),
        Gui::AlignLeft);

    GuiResourceString BARHeading(IDS_MENU_STSBAR);

    new MachGuiMenuText(
        pStartupScreens,
        Gui::Box(
            Gui::Coord(196, 132) * MachGui::menuScaleFactor(),
            font.horizontalAdvance(BARHeading.asString()),
            font.height() + 2),
        IDS_MENU_STSBAR,
        MachGui::Menu::smallFontWhite(),
        Gui::AlignLeft);

    GuiResourceString killsHeading(IDS_MENU_STSKILLS);

    new MachGuiMenuText(
        pStartupScreens,
        Gui::Box(
            Gui::Coord(196, 232) * MachGui::menuScaleFactor(),
            font.horizontalAdvance(killsHeading.asString()),
            font.height() + 2),
        IDS_MENU_STSKILLS,
        MachGui::Menu::smallFontWhite(),
        Gui::AlignLeft);

    const Ren::Font& largeFont = MachGui::Menu::font();

    GuiResourceString statsHeading(IDS_MENU_STATISTICS);

    new MachGuiMenuText(
        pStartupScreens,
        Gui::Box(
            Gui::Coord(53, 31) * MachGui::menuScaleFactor(),
            largeFont.horizontalAdvance(statsHeading.asString(), MachGui::Menu::menuLightTextOptions()),
            largeFont.height()),
        IDS_MENU_STATISTICS,
        largeFont,
        MachGui::Menu::menuLightTextOptions(),
        Gui::AlignLeft);

    // Get handle to score object for each race
    MachLogRaces::instance().removeNotDisplayedScores();
    const MachLogScore& redScore = MachLogRaces::instance().score(MachPhys::RED);
    const MachLogScore& blueScore = MachLogRaces::instance().score(MachPhys::BLUE);
    const MachLogScore& greenScore = MachLogRaces::instance().score(MachPhys::GREEN);
    const MachLogScore& yellowScore = MachLogRaces::instance().score(MachPhys::YELLOW);

    // Determine type of game
    const MachGuiStartupScreens::Context context = pStartupScreens->currentContext();
    std::string redName, blueName, greenName, yellowName;
    redName = blueName = greenName = yellowName = GuiResourceString(IDS_MENU_STSNA).asString();

    MachPhys::Race playerRace;
    std::string playerName;

    if ((context == MachGuiStartupScreens::CTX_CASTATISTICS) || (context == MachGuiStartupScreens::CTX_SKSTATISTICS))
    {
        playerRace = MachLogRaces::instance().playerRace();
        if (context == MachGuiStartupScreens::CTX_CASTATISTICS)
        {
            playerName = MachGuiDatabase::instance().currentPlayer().name();
        }
        else
        {
            playerName = GuiResourceString(IDS_MENU_STSPLAYER).asString();
        }

        for (MachPhys::Race currentRace : MachPhys::AllRaces)
        {
            // Display string 'Computer' for every player in the game who is not user controlled
            if (MachLogRaces::instance().raceInGame(currentRace)
                && (currentRace != MachLogRaces::instance().playerRace())
                && MachLogRaces::instance().score(currentRace).scoreShouldBeDisplayed())
            {
                std::string computerString = GuiResourceString(IDS_MENU_STSCOMPUTER).asString();

                switch (currentRace)
                {
                    case MachPhys::RED:
                        redName = computerString;
                        break;
                    case MachPhys::BLUE:
                        blueName = computerString;
                        break;
                    case MachPhys::GREEN:
                        greenName = computerString;
                        break;
                    case MachPhys::YELLOW:
                        yellowName = computerString;
                        break;
                    case MachPhys::N_RACES:
                    case MachPhys::NORACE:
                        // Invalid
                        break;
                }
            }
        }
        switch (playerRace)
        {
            // Assign player to appropriate colour
            case MachPhys::RED:
                redName = playerName;
                break;
            case MachPhys::BLUE:
                blueName = playerName;
                break;
            case MachPhys::GREEN:
                greenName = playerName;
                break;
            case MachPhys::YELLOW:
                yellowName = playerName;
                break;
            case MachPhys::N_RACES:
            case MachPhys::NORACE:
                // Invalid
                break;
        }
    }
    else // Multi player mode
    {
        const MachGui::MultiplayerSession::PlayerInfo* playerInfo = pStartupScreens->multiplayerSession().players().data();
        for (uint i = 0; i < 4; ++i)
        {
            std::string* name = nullptr;
            switch (playerInfo[i].race_)
            {
                case MachPhys::RED:
                    name = &redName;
                    break;
                case MachPhys::BLUE:
                    name = &blueName;
                    break;
                case MachPhys::GREEN:
                    name = &greenName;
                    break;
                case MachPhys::YELLOW:
                    name = &yellowName;
                    break;
                case MachPhys::N_RACES:
                case MachPhys::NORACE:
                    // Invalid
                    break;
            }

            // A slot with no column of its own -- unassigned, or a race this table
            // cannot show -- has nowhere to write its name.
            if (!name)
                continue;

            if (playerInfo[i].status_ == MachGui::MultiplayerSession::PlayerInfo::HUMAN
                || playerInfo[i].status_ == MachGui::MultiplayerSession::PlayerInfo::CONNECTION_LOST)
            {
                *name = playerInfo[i].playerName_;
            }
            else if (MachLogRaces::instance().raceInGame(
                         playerInfo[i].race_)) // race in game but not player therefore computer
            {
                *name = GuiResourceString(IDS_MENU_STSCOMPUTER).asString();
            }
        }
    }
    const auto scale = MachGui::menuScaleFactor();
    constexpr int firstRowY = 50;
    auto* pTable = new GuiContainer(pStartupScreens, Gui::Box(196, firstRowY, 577, 399) * scale);
    auto pGrid = std::make_unique<GuiGridLayout>();

    // A tile spans its interior and both borders. Its neighbors use the same
    // border column, so their outlines overlap by one scaled pixel.
    constexpr std::size_t tileColumns = 5;
    for (std::size_t column = 0; column <= tileColumns * 2; ++column)
        pGrid->setColumnMinimumWidth(column, (column % 2 == 0 ? 1 : 75) * scale);

    pGrid->setRowMinimumHeight(1, 14 * scale);
    pGrid->setRowMinimumHeight(3, 23 * scale);
    pGrid->setRowMinimumHeight(5, 4 * scale);

    const auto placeTile = [&](GuiDisplayable* pTile, std::size_t row, std::size_t column) {
        pGrid->add(pTile, row * 2, column * 2, 1, 3);
    };
    const auto addStatistic = [&](std::size_t row, std::size_t column, const auto&... args) {
        auto* pTile = new MachGuiGeneralStatistics(pTable, args...);
        placeTile(pTile, row, column);
        statistics_.push_back(pTile);
        return pTile;
    };

    // General statistics
    addStatistic(0, 0, IDS_MENU_MACHINEKILLS, MachPhys::N_RACES)->setStatistics(
        redScore.otherMachinesDestroyed(),
        blueScore.otherMachinesDestroyed(),
        greenScore.otherMachinesDestroyed(),
        yellowScore.otherMachinesDestroyed());
    // Construction Kills
    addStatistic(0, 1, IDS_MENU_CONSTRUCTKILLS, MachPhys::N_RACES)->setStatistics(
        redScore.otherConstructionsDestroyed(),
        blueScore.otherConstructionsDestroyed(),
        greenScore.otherConstructionsDestroyed(),
        yellowScore.otherConstructionsDestroyed());
    // Machine Losses
    addStatistic(0, 2, IDS_MENU_MACHINELOSSES, MachPhys::N_RACES)->setStatistics(
        redScore.myMachinesDestroyed(),
        blueScore.myMachinesDestroyed(),
        greenScore.myMachinesDestroyed(),
        yellowScore.myMachinesDestroyed());
    // Construction Losses
    addStatistic(0, 3, IDS_MENU_CONSTRUCTLOSSES, MachPhys::N_RACES)->setStatistics(
        redScore.myConstructionsDestroyed(),
        blueScore.myConstructionsDestroyed(),
        greenScore.myConstructionsDestroyed(),
        yellowScore.myConstructionsDestroyed());
    // BMUs Mined
    addStatistic(0, 4, IDS_MENU_BMUSMINED, MachPhys::N_RACES)->setStatistics(
        redScore.BMUsMined(), blueScore.BMUsMined(), greenScore.BMUsMined(), yellowScore.BMUsMined());

    // Building and Research
    // Machines Built
    addStatistic(1, 0, IDS_MENU_MACHINESBUILT, MachPhys::N_RACES)->setStatistics(
        redScore.machinesBuilt(),
        blueScore.machinesBuilt(),
        greenScore.machinesBuilt(),
        yellowScore.machinesBuilt());
    // Military Machines Built
    addStatistic(1, 1, IDS_MENU_MLTMACHINESBUILT, MachPhys::N_RACES)->setStatistics(
        redScore.militaryMachinesBuilt(),
        blueScore.militaryMachinesBuilt(),
        greenScore.militaryMachinesBuilt(),
        yellowScore.militaryMachinesBuilt());
    // Constructions Built
    addStatistic(1, 2, IDS_MENU_CONSTRUCTSBUILT, MachPhys::N_RACES)->setStatistics(
        redScore.constructionsBuilt(),
        blueScore.constructionsBuilt(),
        greenScore.constructionsBuilt(),
        yellowScore.constructionsBuilt());
    // Items Researched
    addStatistic(1, 3, IDS_MENU_ITEMSRESEARCHED, MachPhys::N_RACES)->setStatistics(
        redScore.itemsResearched(),
        blueScore.itemsResearched(),
        greenScore.itemsResearched(),
        yellowScore.itemsResearched());
    // Research Points
    addStatistic(1, 4, IDS_MENU_RESEARCHPOINTS, MachPhys::N_RACES)->setStatistics(
        redScore.totalResearchCost(),
        blueScore.totalResearchCost(),
        greenScore.totalResearchCost(),
        yellowScore.totalResearchCost());
    //
    // Kills
    //
    // Player name list
    MachGuiPlayerNameList* names1 = new MachGuiPlayerNameList(
        pTable,
        Gui::Coord{},
        MachGui::Menu::smallFontLight(),
        IDS_MENU_STSTPLAYER);
    names1->names(redName, blueName, greenName, yellowName);
    placeTile(names1, 2, 0);
    // Destroyed Machines belonging to player 1
    addStatistic(2, 1, IDS_MENU_DESTROYEDMACH, MachPhys::RED, redName)->setStatistics(
        redScore.raceMachinesDestroyed(MachPhys::RED),
        blueScore.raceMachinesDestroyed(MachPhys::RED),
        greenScore.raceMachinesDestroyed(MachPhys::RED),
        yellowScore.raceMachinesDestroyed(MachPhys::RED));
    // Destroyed Machines belonging to player 2
    addStatistic(2, 2, IDS_MENU_DESTROYEDMACH, MachPhys::BLUE, blueName)->setStatistics(
        redScore.raceMachinesDestroyed(MachPhys::BLUE),
        blueScore.raceMachinesDestroyed(MachPhys::BLUE),
        greenScore.raceMachinesDestroyed(MachPhys::BLUE),
        yellowScore.raceMachinesDestroyed(MachPhys::BLUE));
    // Destroyed Machines belonging to player 3
    addStatistic(2, 3, IDS_MENU_DESTROYEDMACH, MachPhys::GREEN, greenName)->setStatistics(
        redScore.raceMachinesDestroyed(MachPhys::GREEN),
        blueScore.raceMachinesDestroyed(MachPhys::GREEN),
        greenScore.raceMachinesDestroyed(MachPhys::GREEN),
        yellowScore.raceMachinesDestroyed(MachPhys::GREEN));
    // Destroyed Machines belonging to player 4
    addStatistic(2, 4, IDS_MENU_DESTROYEDMACH, MachPhys::YELLOW, yellowName)->setStatistics(
        redScore.raceMachinesDestroyed(MachPhys::YELLOW),
        blueScore.raceMachinesDestroyed(MachPhys::YELLOW),
        greenScore.raceMachinesDestroyed(MachPhys::YELLOW),
        yellowScore.raceMachinesDestroyed(MachPhys::YELLOW));
    // Player name list
    MachGuiPlayerNameList* names2 = new MachGuiPlayerNameList(
        pTable,
        Gui::Coord{},
        MachGui::Menu::smallFontLight(),
        IDS_MENU_STSTPLAYER);
    names2->names(redName, blueName, greenName, yellowName);
    placeTile(names2, 3, 0);
    // Destroyed constructions belonging to player 1
    addStatistic(3, 1, IDS_MENU_DESTROYEDCONST, MachPhys::RED, redName)->setStatistics(
        redScore.raceConstructionsDestroyed(MachPhys::RED),
        blueScore.raceConstructionsDestroyed(MachPhys::RED),
        greenScore.raceConstructionsDestroyed(MachPhys::RED),
        yellowScore.raceConstructionsDestroyed(MachPhys::RED));
    // Destroyed constructions belonging to player 2
    addStatistic(3, 2, IDS_MENU_DESTROYEDCONST, MachPhys::BLUE, blueName)->setStatistics(
        redScore.raceConstructionsDestroyed(MachPhys::BLUE),
        blueScore.raceConstructionsDestroyed(MachPhys::BLUE),
        greenScore.raceConstructionsDestroyed(MachPhys::BLUE),
        yellowScore.raceConstructionsDestroyed(MachPhys::BLUE));
    // Destroyed constructions belonging to player 3
    addStatistic(3, 3, IDS_MENU_DESTROYEDCONST, MachPhys::GREEN, greenName)->setStatistics(
        redScore.raceConstructionsDestroyed(MachPhys::GREEN),
        blueScore.raceConstructionsDestroyed(MachPhys::GREEN),
        greenScore.raceConstructionsDestroyed(MachPhys::GREEN),
        yellowScore.raceConstructionsDestroyed(MachPhys::GREEN));
    // Destroyed constructions belonging to player 4
    addStatistic(3, 4, IDS_MENU_DESTROYEDCONST, MachPhys::YELLOW, yellowName)->setStatistics(
        redScore.raceConstructionsDestroyed(MachPhys::YELLOW),
        blueScore.raceConstructionsDestroyed(MachPhys::YELLOW),
        greenScore.raceConstructionsDestroyed(MachPhys::YELLOW),
        yellowScore.raceConstructionsDestroyed(MachPhys::YELLOW));
    pTable->setLayout(std::move(pGrid));

    // Overall Scores
    MachGuiPlayerScore* names3 = new MachGuiPlayerScore(pStartupScreens, Gui::Coord(53, firstRowY) * scale);
    names3->names(redName, blueName, greenName, yellowName);
    statistics_.push_back(names3);
    names3->setStatistics(
        redScore.grossScore(),
        blueScore.grossScore(),
        greenScore.grossScore(),
        yellowScore.grossScore());

    // Set starting time to coordinate stat display updates
    MachGuiStatisticsDisplay::setStartTime(DevTime::instance().time());

    TEST_INVARIANT;
}

MachGuiCtxStatistics::~MachGuiCtxStatistics()
{
    TEST_INVARIANT;
}

// virtual
void MachGuiCtxStatistics::update()
{
    if (delayBarsGrowth_ == 2)
    {
        // Set starting time to coordinate stat display updates
        MachGuiStatisticsDisplay::setStartTime(DevTime::instance().time());
        --delayBarsGrowth_;
    }
    else if (delayBarsGrowth_ == 1)
    {
        // Set starting time to coordinate stat display updates
        MachGuiStatisticsDisplay::setStartTime(DevTime::instance().time());
        MachGuiSoundManager::instance().playSound("gui/sounds/stats.wav");
        --delayBarsGrowth_;
    }

    // Set new time for stats displays to calculate amount of each bar to display
    MachGuiStatisticsDisplay::setTime(DevTime::instance().time());

    for (Statistics::iterator i = statistics_.begin(); i != statistics_.end(); i++)
    {
        (*i)->update();
    }
}

void MachGuiCtxStatistics::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiCtxStatistics& t)
{

    o << "MachGuiCtxStatistics " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiCtxStatistics " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

/* End CTXSTATS.CPP *************************************************/
