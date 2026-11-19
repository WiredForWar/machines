#include "machgui/GameLauncher.hpp"

#include "machgui/DispositionChangeNotifiable.hpp"
#include "machgui/InGameChatMessages.hpp"
#include "machgui/InGameScreen.hpp"
#include "machgui/LoadSaveGameExtras.hpp"
#include "machgui/MessageBroker.hpp"
#include "machgui/ProgressIndicator.hpp"
#include "machgui/StartupData.hpp"
#include "machgui/db/Database.hpp"
#include "machgui/db/DatabaseHandler.hpp"
#include "machgui/db/DbSavedGame.hpp"
#include "machgui/db/DbScenario.hpp"

#include "gui/Manager.hpp"

#include "base/ConcurrentBlockAllocator.hpp"
#include "base/Diag.hpp"
#include "machlog/GameSession.hpp"
#include "machlog/Messaging/Network.hpp"
#include "machlog/Races.hpp"
#include "machlog/Stats.hpp"
#include "machlog/World/GameCreationData.hpp"
#include "mathex/Random.hpp"
#include "network/Network.hpp"
#include "phys/phys.hpp"
#include "render/Device.hpp"
#include "render/Display.hpp"
#include "sim/Manager.hpp"
#include "system/WindowsAPI.hpp"
#include "world4d/Scene/SceneManager.hpp"

#include <optional>

namespace MachGui
{

using enum MachGuiStartupScreens::GameType;

GameLauncher::GameLauncher(
    W4dSceneManager& sceneManager,
    MachInGameScreen& inGameScreen,
    MachGuiStartupData& startupData,
    MachGuiDispositionChangeNotifiable& dispositionNotifiable,
    MachGuiMessageBroker& messageBroker,
    RenCursor2d* pMenuCursor,
    MachGuiStartupScreens::GameType& gameType)
    : sceneManager_(sceneManager)
    , inGameScreen_(inGameScreen)
    , startupData_(startupData)
    , dispositionNotifiable_(dispositionNotifiable)
    , messageBroker_(messageBroker)
    , pMenuCursor_(pMenuCursor)
    , gameType_(gameType)
{
}

void GameLauncher::startCampaign(ProgressIndicator& progressIndicator)
{
    progressIndicator.report(10, 100);

    ASSERT(startupData_.scenario(), "no scenario has been selected for loading");

    // Clear the list of set flags in the database handler
    MachGuiDatabase::instance().handler().clearSetFlags();
    MachGuiDatabase::instance().currentScenario(startupData_.scenario());

    progressIndicator.report(12, 100);

    std::string planet = startupData_.scenario()->planetFile();
    std::string scenario = startupData_.scenario()->name() + ".scn";

    DEBUG_STREAM(DIAG_NEIL, "load planet " << planet << std::endl);
    DEBUG_STREAM(DIAG_NEIL, "load scenario " << scenario << std::endl);

    SimManager::instance().suspend();
    SimManager::instance().resetTime();

    progressIndicator.report(13, 100);

    progressIndicator.setLimits(0.13, 0.7);

    // Load the game
    MachLogRaces::instance().loadGame(&sceneManager_, planet, scenario, &progressIndicator);
    MachLogRaces::instance().registerDispositionChangeNotifiable(&dispositionNotifiable_);

    progressIndicator.setLimits(0.0, 1.0);

    progressIndicator.report(70, 100);

    inGameScreen_.loadGame(planet);

    progressIndicator.report(85, 100);

    // Campaign games should always start with FOW
    inGameScreen_.fogOfWarOn(true);

    GuiManager::instance().keyboardFocus(&inGameScreen_);

    sceneManager_.pDevice()->display()->useCursor(pMenuCursor_);

    gameType_ = CAMPAIGNGAME;

    progressIndicator.report(100, 100);

    inGameScreen_.becomeRoot();
    inGameScreen_.activate();
    MachLogGameSession::instance().begin();
    SimManager::instance().resume();

    // Touch all our own allocated memory to avoid thrashing after the game starts
    cbTouchAll();

    //  Give the AI a head start. This avoids chugging when we first get into the game
    for (size_t i = 0; i < 10; ++i)
        SimManager::instance().cycle();
}

void GameLauncher::startBarePlanet(ProgressIndicator& progressIndicator, const std::string& planet, MachPhys::Race race)
{
    SimManager::instance().suspend();
    SimManager::instance().resetTime();

    progressIndicator.report(10, 100);

    // Every race set up, one of them played from here, and no scenario to place
    // anything for any of them. The planet still comes up bare, since a race
    // with no scenario has nothing on the surface -- what the other three buy is
    // somewhere for a spawned machine to belong. Left undefined, they had no
    // controller and no ore, and spawning into one walked off the end of what
    // existed rather than reporting anything.
    MachLogGameCreationData gameData;
    MachLogGameCreationData::PlayersCreationData creationData;
    for (MachPhys::Race colour : MachPhys::AllRaces)
    {
        MachLogGameCreationData::PlayerCreationData pcd;
        pcd.type_ = colour == race ? MachLog::PC_LOCAL : MachLog::AI_LOCAL;
        pcd.colour_ = colour;
        creationData.push_back(pcd);
    }
    gameData.playersCreationData(creationData);

    progressIndicator.setLimits(0.1, 0.7);

    MachLogRaces::instance().loadGame(&sceneManager_, planet, std::string(), gameData, &progressIndicator);
    MachLogRaces::instance().registerDispositionChangeNotifiable(&dispositionNotifiable_);

    progressIndicator.setLimits(0.0, 1.0);
    progressIndicator.report(70, 100);

    inGameScreen_.loadGame(planet);

    // Nothing has been seen yet, so fog would hide the whole planet.
    inGameScreen_.fogOfWarOn(false);

    GuiManager::instance().keyboardFocus(&inGameScreen_);

    gameType_ = SKIRMISHGAME;

    progressIndicator.report(100, 100);

    sceneManager_.pDevice()->display()->useCursor(pMenuCursor_);

    inGameScreen_.becomeRoot();
    inGameScreen_.activate();
    MachLogGameSession::instance().begin();
    SimManager::instance().resume();

    POST(gameType_ == SKIRMISHGAME);
}

void GameLauncher::startSkirmish(ProgressIndicator& progressIndicator)
{
    ASSERT(startupData_.scenario(), "no scenario has been selected for loading");

    std::string planet = startupData_.scenario()->planetFile();
    std::string scenario = startupData_.scenario()->name() + ".scn";

    DEBUG_STREAM(DIAG_NEIL, "load planet " << planet << std::endl);
    DEBUG_STREAM(DIAG_NEIL, "load scenario " << scenario << std::endl);

    // Clear the list of set flags in the database handler
    MachGuiDatabase::instance().handler().clearSetFlags();
    MachGuiDatabase::instance().currentScenario(startupData_.scenario());

    SimManager::instance().suspend();
    SimManager::instance().resetTime();

    progressIndicator.report(10, 100);

    // Place user defined data in creation data arrays here
    MachLogGameCreationData gameData;

    gameData.randomStarts(startupData_.startingPosition());
    gameData.resourcesAvailable(startupData_.resources());
    gameData.startingResources(startupData_.startingResources());
    gameData.technologyLevel(startupData_.techLevel());
    gameData.superWeapons(startupData_.superWeapons());
    setVictoryCondition(gameData);

    // Setup info about players
    MachLogGameCreationData::PlayersCreationData creationData;

    progressIndicator.report(15, 100);

    // Initialise all player info to NOT_DEFINED
    for (MachPhys::Race i : MachPhys::AllRaces)
    {
        MachLogGameCreationData::PlayerCreationData pcd;
        pcd.type_ = MachLog::NOT_DEFINED;
        pcd.colour_ = i;
        creationData.push_back(pcd);
    }
    int numberOfAIRaces = startupData_.numPlayers() - 1;
    // Setup AI races and PC race
    if (gameData.randomStarts() == MachLog::RANDOM_START_LOCATIONS)
    {
        MexBasicRandom random(MexBasicRandom::constructSeededFromTime());
        int playerNewColour = mexRandomInt(&random, 0, 4);
        bool usedColour[MachPhys::N_RACES] = { false, false, false, false };
        creationData[playerNewColour].type_ = MachLog::PC_LOCAL;
        creationData[playerNewColour].colour_ = startupData_.playerRace();
        usedColour[startupData_.playerRace()] = true;
        while (numberOfAIRaces != 0)
        {
            int AIRace = mexRandomInt(&random, 0, 4);
            if (creationData[AIRace].type_ == MachLog::NOT_DEFINED)
            {
                --numberOfAIRaces;
                creationData[AIRace].type_ = MachLog::AI_LOCAL;
                int i = 0;
                while (usedColour[i])
                    ++i;
                creationData[AIRace].colour_ = (MachPhys::Race)i;
                usedColour[i] = true;
            }
        }
    }
    else
    {
        for (int i = 0; i < 4; ++i)
        {
            if ((MachPhys::Race)i == startupData_.playerRace())
            {
                creationData[i].type_ = MachLog::PC_LOCAL;
            }
            else if (numberOfAIRaces != 0)
            {
                --numberOfAIRaces;
                creationData[i].type_ = MachLog::AI_LOCAL;
            }
        }
    }
    gameData.playersCreationData(creationData);

    progressIndicator.report(20, 100);

    progressIndicator.setLimits(0.2, 0.7);

    // Load the game
    MachLogRaces::instance().loadGame(&sceneManager_, planet, scenario, gameData, &progressIndicator);
    MachLogRaces::instance().registerDispositionChangeNotifiable(&dispositionNotifiable_);

    progressIndicator.setLimits(0.0, 1.0);

    progressIndicator.report(70, 100);

    // Initialise inGameScreen ( i.e. load correct map ).
    inGameScreen_.loadGame(planet);

    progressIndicator.report(85, 100);

    // FOW is setable for skirmish games
    inGameScreen_.fogOfWarOn(startupData_.fogOfWar());

    GuiManager::instance().keyboardFocus(&inGameScreen_);

    //    sceneManager_.pDevice()->display()->useCursor( pMenuCursor_ );

    gameType_ = SKIRMISHGAME;

    progressIndicator.report(100, 100);

    sceneManager_.pDevice()->display()->useCursor(pMenuCursor_);

    inGameScreen_.becomeRoot();
    inGameScreen_.activate();
    MachLogGameSession::instance().begin();
    SimManager::instance().resume();

    // Touch all our own allocated memory to avoid thrashing after the game starts
    cbTouchAll();

    //  Give the AI a head start. This avoids chugging when we first get into the game
    for (size_t i = 0; i < 10; ++i)
        SimManager::instance().cycle();
}

void GameLauncher::startMultiplayer(ProgressIndicator& progressIndicator)
{
    startupData_.initMachLogNetwork();

    // Remove all chat messages from last multiplayer game
    MachGuiInGameChatMessages::instance().clearAllMessages();

    progressIndicator.report(5, 100);

    SimManager::instance().suspend();
    SimManager::instance().resetTime();

    std::string planet = startupData_.scenario()->planetFile();
    std::string scenario = startupData_.scenario()->name() + ".scn";

    // Clear the list of set flags in the database handler
    MachGuiDatabase::instance().handler().clearSetFlags();

    DEBUG_STREAM(DIAG_NETWORK, "MachLogRaces::instance().loadGame()" << std::endl);

    progressIndicator.report(10, 100);

    // Place user defined data in creation data arrays here
    MachLogGameCreationData gameData;

    gameData.randomStarts(startupData_.startingPosition());
    gameData.resourcesAvailable(startupData_.resources());
    gameData.startingResources(startupData_.startingResources());
    gameData.technologyLevel(startupData_.techLevel());
    gameData.superWeapons(startupData_.superWeapons());
    setVictoryCondition(gameData);

    // Setup info about players
    MachLogGameCreationData::PlayersCreationData creationData;

    for (MachPhys::Race i : MachPhys::AllRaces)
    {
        MachLogGameCreationData::PlayerCreationData pcd;
        pcd.type_ = MachLog::NOT_DEFINED;
        pcd.colour_ = i;
        creationData.push_back(pcd);
    }

    progressIndicator.report(12, 100);

    bool colourUsed[MachPhys::N_RACES] = { false, false, false, false };
    size_t numberOfPlayers = 0;
    for (int i = 0; i < 4; ++i)
    {
        MachGuiStartupData::PlayerInfo& playerInfo = startupData_.players()[i];
        HAL_STREAM("Setting up with player element " << playerInfo << std::endl);
        switch (playerInfo.status_)
        {
            case MachGuiStartupData::PlayerInfo::HUMAN:
                {
                    numberOfPlayers++;
                    if (MachLogNetwork::instance().localRace() == playerInfo.race_)
                    {
                        creationData[playerInfo.race_].type_ = MachLog::PC_LOCAL;
                        colourUsed[playerInfo.race_] = true;
                    }
                    else
                    {
                        creationData[playerInfo.race_].type_ = MachLog::PC_REMOTE;
                        colourUsed[playerInfo.race_] = true;
                    }
                }
                break;
            case MachGuiStartupData::PlayerInfo::COMPUTER:
                {
                    numberOfPlayers++;
                    if (MachLogNetwork::instance().isNodeLogicalHost())
                    {
                        creationData[playerInfo.race_].type_ = MachLog::AI_LOCAL;
                        colourUsed[playerInfo.race_] = true;
                    }
                    else
                    {
                        creationData[playerInfo.race_].type_ = MachLog::AI_REMOTE;
                        colourUsed[playerInfo.race_] = true;
                    }
                }
                break;
        }
    }

    NetNetwork::instance().messageThrottlingActive(true);
    NetNetwork::instance().autoAdjustMaxPacketsPerSecond(numberOfPlayers);

    progressIndicator.report(15, 100);

    // now we need to remark the colours of any unused ones.
    for (MachPhys::Race i : MachPhys::AllRaces)
    {
        if (creationData[i].type_ == MachLog::NOT_DEFINED)
        {
            // if the default colour for this element has been sued then we need to assign an unsed colour
            // so that MLScenario will cope correctly.
            if (colourUsed[creationData[i].colour_])
            {
                // find unsed colour
                for (MachPhys::Race j : MachPhys::AllRaces)
                    if (! colourUsed[j])
                    {
                        creationData[i].colour_ = j;
                        colourUsed[j] = true;
                        break;
                    }
            }
        }
    }

    progressIndicator.report(17, 100);

    // if the game requires random starting locations then we can simply rejig the colours here
    // the random seed will have been passed through from the host so that all the random numbers
    // will be the same on all nodes.
    if (gameData.randomStarts() == MachLog::RANDOM_START_LOCATIONS)
    {
        // create a backup of the original data
        MachLogGameCreationData::PlayersCreationData originalCreationData;
        for (int i = 0; i < 4; ++i)
            originalCreationData.push_back(creationData[i]);
        // seed the random number generator with the value from startup
        MexBasicRandom randomGen;
        randomGen.seed(startupData_.randomStartSeed());
        bool usedColour[4] = { false, false, false, false };
        // reassign the colours at random to give us random starting positions.
        for (int i = 0; i < 4; ++i)
        {
            int j = mexRandomInt(&randomGen, 0, 4);
            while (usedColour[j])
                j = mexRandomInt(&randomGen, 0, 4);
            originalCreationData[i].colour_ = (MachPhys::Race)j;
            usedColour[j] = true;
        }
        // reset the creation data array as all the values will be overwritten.
        for (int i = 0; i < 4; ++i)
            creationData[i].type_ = MachLog::NOT_DEFINED;
        // store back into cretionData array but swap index for colour as they are parsed the other way around.
        for (int i = 0; i < 4; ++i)
        {
            if (originalCreationData[i].type_ != MachLog::NOT_DEFINED)
            {
                creationData[originalCreationData[i].colour_].type_ = originalCreationData[i].type_;
                creationData[originalCreationData[i].colour_].colour_ = (MachPhys::Race)i;
            }
        }
    }

    gameData.playersCreationData(creationData);

    progressIndicator.report(20, 100);

    progressIndicator.setLimits(0.2, 0.5);

    // Load the game
    MachLogRaces::instance().loadGame(&sceneManager_, planet, scenario, gameData, &progressIndicator);
    MachLogRaces::instance().registerDispositionChangeNotifiable(&dispositionNotifiable_);

    progressIndicator.setLimits(0.0, 1.0);

    progressIndicator.report(50, 100);

    DEBUG_STREAM(DIAG_NETWORK, "inGameScreen_.loadGame()" << std::endl);

    // Initialise inGameScreen ( i.e. load correct map ).
    inGameScreen_.loadGame(planet);

    progressIndicator.report(60, 100);

    // FOW is setable for multiplayer games
    inGameScreen_.fogOfWarOn(startupData_.fogOfWar());
    // First person can be disabled in multiplayer games
    inGameScreen_.disableFirstPerson(startupData_.disableFirstPerson());

    GuiManager::instance().keyboardFocus(&inGameScreen_);

    DEBUG_STREAM(DIAG_NETWORK, "messageBroker().sendReadyMessage()" << std::endl);

    MachLogMessageBroker::instance().sendReadyMessage();
    SysWindowsAPI::peekMessage();
    SysWindowsAPI::sleep(100);

    progressIndicator.report(70, 100);

    float progress = 70;

    if (MachLogNetwork::instance().isNodeLogicalHost())
    {
        bool allOk = false;
        PhysAbsoluteTime startTime = Phys::time();
        PhysAbsoluteTime lastStartMessageTime = Phys::time();
        while (! allOk && (Phys::time() - startTime < MachLogRaces::instance().stats().connectionTime()))
        {
            bool checkAllOk = true;
            MachLogNetwork::instance().update();
            for (MachPhys::Race i : MachPhys::AllRaces)
                if (! MachLogNetwork::instance().ready(i))
                    checkAllOk = false;
            allOk = checkAllOk;
            if (checkAllOk)
            {
                DEBUG_STREAM(DIAG_NETWORK, "checkAllOk" << std::endl);

                SimManager::instance().resetTime();
                MachLogMessageBroker::instance().sendResyncTimeMessage();
                MachLogMessageBroker::instance().sendStartGameMessage();
            }
            else
            {
                SysWindowsAPI::peekMessage();
                SysWindowsAPI::sleep(100);
                DEBUG_STREAM(DIAG_NETWORK, "Looking for ready status: at " << Phys::time() << " ");
                for (MachPhys::Race i : MachPhys::AllRaces)
                    DEBUG_STREAM(DIAG_NETWORK, i << " ready " << MachLogNetwork::instance().ready(i) << " ");
                DEBUG_STREAM(DIAG_NETWORK, "\n");
                if (Phys::time() - lastStartMessageTime > 3.0)
                {
                    lastStartMessageTime = Phys::time();
                    messageBroker_.sendStartMessage();
                }

                // Update progress bar just to show something is happening
                progress += 0.2;
                if (progress > 90.0)
                    progress = 90.0;
                progressIndicator.report((int)progress, 100);
            }
        }
        SimManager::instance().resetTime();
        MachLogMessageBroker::instance().sendResyncTimeMessage();
        MachLogMessageBroker::instance().sendStartGameMessage();
        // Sleep to allow for lag
        SysWindowsAPI::sleep(500);
    }
    else
    {
        // if we aren't host then reissue the ready message every second
        SimManager::instance().suspend();
        // Following code ensures that the game starts at the same time for everyone...
        // Timeout and enter game after 60secs regardless of who is ready. This at least
        // gives the option of quitting the game if things have gone wrong without having to
        // kill the process.
        for (int i = 0; i < 60 && SimManager::instance().isSuspended(); ++i)
        {
            SysWindowsAPI::peekMessage();
            SysWindowsAPI::sleep(1000);
            MachLogMessageBroker::instance().sendReadyMessage();
            MachLogNetwork::instance().update();

            // Update progress bar just to show something is happening
            progress += 1.0;
            if (progress > 90.0)
                progress = 90.0;
            progressIndicator.report((int)progress, 100);
        }
    }

    progressIndicator.report(90, 100);

    sceneManager_.pDevice()->display()->useCursor(pMenuCursor_);

    gameType_ = MULTIGAME;

    progressIndicator.report(100, 100);

    DEBUG_STREAM(DIAG_NETWORK, "inGameScreen_.becomeRoot()" << std::endl);

    inGameScreen_.becomeRoot();
    inGameScreen_.activate();

    DEBUG_STREAM(DIAG_NETWORK, "SimManager::instance().resume()" << std::endl);

    MachLogGameSession::instance().begin();
    SimManager::instance().resume();

    // Touch all our own allocated memory to avoid thrashing after the game starts
    cbTouchAll();

    //  Give the AI a head start. This avoids chugging when we first get into the game
    for (size_t i = 0; i < 10; ++i)
        SimManager::instance().cycle();
}

void GameLauncher::loadSavedGame(MachGuiDbSavedGame& savedGame, ProgressIndicator& progressIndicator)
{
    // Store the current scenario
    startupData_.scenario(&savedGame.scenario());
    MachGuiDatabase::instance().currentScenario(&savedGame.scenario());

    // Clear the list of set flags in the database handler
    MachGuiDatabase::instance().handler().clearSetFlags();

    // Store current player
    if (savedGame.hasPlayer())
    {
        MachGuiDatabase::instance().currentPlayer(&savedGame.player());
    }
    else
    {
        MachGuiDatabase::instance().clearCurrentPlayer();
    }

    progressIndicator.report(10, 100);

    progressIndicator.setLimits(0.1, 1.0);

    // Extract the planet name
    const std::string& planetName = savedGame.scenario().planetFile();
    std::string scenarioFileName = savedGame.scenario().name() + ".scn";

    MachGuiLoadSaveGameExtras lsgExtras(&inGameScreen_);
    MachLogRaces::instance().loadSavedGame(
        &sceneManager_,
        planetName,
        scenarioFileName,
        savedGame.externalFileName(),
        &lsgExtras,
        &progressIndicator);

    MachLogRaces::instance().registerDispositionChangeNotifiable(&dispositionNotifiable_);

    if (savedGame.isCampaignGame())
    {
        gameType_ = CAMPAIGNGAME;
    }
    else
    {
        gameType_ = SKIRMISHGAME;
    }
}


void GameLauncher::unloadGame()
{
    MachLogRaces::instance().unregisterDispositionChangeNotifiable(&dispositionNotifiable_);

    // Clear any set flags in the database handler
    MachGuiDatabase::instance().handler().clearSetFlags();

    if (gameType_ != NOGAME)
    {
        if (gameType_ == MULTIGAME)
        {
            NetNetwork::instance().messageThrottlingActive(false);
            // Disconnect from network ( keep connectionType!! )
            const std::optional<ConnectionType> selectedConnectionType = startupData_.connectionType();
            MachLogGameSession::instance().end();
            ASSERT(selectedConnectionType.has_value(), "Invalid connection type");

            startupData_.setConnectionType(*selectedConnectionType);
        }

        inGameScreen_.unloadGame();

        MachLogRaces::instance().unloadGame();

        // Clear the current scenario in the database
        MachGuiDatabase::instance().currentScenario(nullptr);

        gameType_ = NOGAME;
    }

    POST(gameType_ == NOGAME);
}


void GameLauncher::setVictoryCondition(MachLogGameCreationData& gameData)
{
    switch (startupData_.victoryCondition())
    {
        case MachGuiStartupData::VC_DEFAULT:
            gameData.victoryCondition(MachLog::VICTORY_DEFAULT);
            break;
        case MachGuiStartupData::VC_TOTALANNIHILATION:
            gameData.victoryCondition(MachLog::VICTORY_ANNIHILATION);
            break;
        case MachGuiStartupData::VC_DESTROYPOD:
            gameData.victoryCondition(MachLog::VICTORY_POD);
            break;
        case MachGuiStartupData::VC_TIMED5:
            gameData.victoryCondition(MachLog::VICTORY_TIMER);
            gameData.timerTickAt(300);
            break;
        case MachGuiStartupData::VC_TIMED10:
            gameData.victoryCondition(MachLog::VICTORY_TIMER);
            gameData.timerTickAt(600);
            break;
        case MachGuiStartupData::VC_TIMED15:
            gameData.victoryCondition(MachLog::VICTORY_TIMER);
            gameData.timerTickAt(900);
            break;
        case MachGuiStartupData::VC_TIMED30:
            gameData.victoryCondition(MachLog::VICTORY_TIMER);
            gameData.timerTickAt(1800);
            break;
        case MachGuiStartupData::VC_TIMED45:
            gameData.victoryCondition(MachLog::VICTORY_TIMER);
            gameData.timerTickAt(2700);
            break;
        case MachGuiStartupData::VC_TIMED60:
            gameData.victoryCondition(MachLog::VICTORY_TIMER);
            gameData.timerTickAt(3600);
            break;
        case MachGuiStartupData::VC_TIMED90:
            gameData.victoryCondition(MachLog::VICTORY_TIMER);
            gameData.timerTickAt(5400);
            break;
        case MachGuiStartupData::VC_TIMED120:
            gameData.victoryCondition(MachLog::VICTORY_TIMER);
            gameData.timerTickAt(7200);
            break;
        case MachGuiStartupData::VC_TIMED180:
            gameData.victoryCondition(MachLog::VICTORY_TIMER);
            gameData.timerTickAt(10800);
            break;
    };
}


} // namespace MachGui
