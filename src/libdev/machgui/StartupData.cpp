/*
 * S T R T D A T A . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/StartupData.hpp"

#include "base/Diag.hpp"
#include "system/Registry.hpp"
#include "machgui/gui.hpp"
#include "machgui/ChatWindow.hpp"
#include "machgui/db/Database.hpp"
#include "machgui/db/DbSystem.hpp"
#include "machgui/db/DbPlanet.hpp"
#include "machgui/db/DbScenario.hpp"
#include "machlog/GameSession.hpp"
#include "machlog/Messaging/Network.hpp"
#include "machgui/Network/NetworkVariables.hpp"
#include "afx/resource.hpp"
#include "machgui/internal/strings.hpp"
#include "gui/ResourceString.hpp"
#include "mathex/Random.hpp"

#include <climits>

////////////////////////////////////////////////////////////////////////////////////////////////////////

std::string MachGui::lobbyPlayerDisplayName(const MultiplayerSession::PlayerInfo& player)
{
    std::string retVal;

    using enum MultiplayerSession::PlayerInfo::Status;

    switch (player.status_)
    {
        case OPEN:
            retVal = MachGui::openText();
            break;
        case CLOSED:
            retVal = MachGui::closedText();
            break;
        case COMPUTER:
            retVal = MachGui::computerText();
            break;
        case UNAVAILABLE:
            retVal = MachGui::unavailableText();
            break;
        case HUMAN:
            retVal = player.playerName_;
            break;
            DEFAULT_ASSERT_BAD_CASE(player.status_);
    }

    DEBUG_STREAM(DIAG_NEIL, "MultiplayerSession::PlayerInfo::getDisplayName " << retVal << std::endl);

    return retVal;
}

namespace
{

MachGuiStartupData::GameSettings loadGameSettings()
{
    MachGuiStartupData::GameSettings settings{};
    settings.playerRace_ = MachPhys::RED;
    // Read game settings from registry (or default to initial values) game settings from registry (or default to initial values)
    settings.resources_ = (MachLog::ResourcesAvailable)SysRegistry::instance().queryIntegerValue(
        "Game Settings\\Resources",
        "Value",
        MachLog::RES_HIGH);

    settings.startingResources_ = static_cast<MachLog::StartingResources>(SysRegistry::instance().queryIntegerValue(
        "Game Settings\\Starting Resources",
        "Value",
        MachLog::STARTING_RESOURCES_DEFAULT));

    settings.startingPosition_ = (MachLog::RandomStarts)SysRegistry::instance().queryIntegerValue(
        "Game Settings\\Starting Positions",
        "Value",
        MachLog::RANDOM_START_LOCATIONS);

    settings.victoryCondition_ = static_cast<MachGuiStartupData::VictoryCondition>(
        SysRegistry ::instance().queryIntegerValue("Game Settings\\Victory Condition", "Value", MachGuiStartupData::VC_DEFAULT));

    settings.techLevel_ = static_cast<MachLog::TechnologyLevel>(
        SysRegistry::instance().queryIntegerValue("Game Settings\\Tech Level", "Value", MachLog::TECH_LEVEL_DEFAULT));

    settings.fogOfWar_ = SysRegistry::instance().queryBooleanValue("Game Settings\\Fog Of War", "Value", true);

    settings.broadcastAlliances_
        = SysRegistry::instance().queryBooleanValue("Game Settings\\Broadcast Alliances", "Value", false);

    settings.disableFirstPerson_
        = SysRegistry::instance().queryBooleanValue("Game Settings\\Disable First Person", "Value", false);

    settings.superWeapons_ = SysRegistry::instance().queryBooleanValue("Game Settings\\Super Weapons", "Value", true);

    settings.numPlayers_ = 4;

    MexBasicRandom rng = MexBasicRandom::constructSeededFromTime();
    settings.randomStartsSeed_ = mexRandomInt(&rng, 0, 20000);
    return settings;
}

void saveGameSettings(const MachGuiStartupData::GameSettings& settings)
{
    SysRegistry::instance().setIntegerValue("Game Settings\\Resources", "Value", settings.resources_);
    SysRegistry::instance().setIntegerValue("Game Settings\\Starting Resources", "Value", settings.startingResources_);
    SysRegistry::instance().setIntegerValue("Game Settings\\Starting Positions", "Value", settings.startingPosition_);
    SysRegistry::instance().setIntegerValue("Game Settings\\Victory Condition", "Value", settings.victoryCondition_);
    SysRegistry::instance().setIntegerValue("Game Settings\\Tech Level", "Value", settings.techLevel_);
    SysRegistry::instance().setIntegerValue("Game Settings\\Fog Of War", "Value", settings.fogOfWar_);
    SysRegistry::instance().setIntegerValue("Game Settings\\Broadcast Alliances", "Value", settings.broadcastAlliances_);
    SysRegistry::instance().setIntegerValue("Game Settings\\Disable First Person", "Value", settings.disableFirstPerson_);
    SysRegistry::instance().setIntegerValue("Game Settings\\Super Weapons", "Value", settings.superWeapons_);
}

int makeMachineNumber()
{
    MexBasicRandom rng = MexBasicRandom::constructSeededFromTime();
    return mexRandomInt(&rng, std::numeric_limits<int>::min(), std::numeric_limits<int>::max());
}

} // namespace

/////////////////////////////////////////////////////////////////////////////////////////////////////////

MachGuiStartupData::MachGuiStartupData()
    : pScenario_(nullptr)
    , multiplayerSession_(Config::netPlayerName.get(), makeMachineNumber(), loadGameSettings())
    , playerRace_(MachPhys::RED)
{
    NETWORK_STREAM("MachGuiStartupData::MachGuiStartupData " << static_cast<const void*>(this) << std::endl);
    // Get default player race for skirmish games
    playerRace_ = MachPhys::toRace(
                SysRegistry::instance().queryIntegerValue("Game Settings\\Player Race", "Value", MachPhys::RED))
            .value_or(MachPhys::RED);

    newGameName_ = SysRegistry::instance().queryStringValue("Misc", "New Game Name");
    lastConnectionType_ = Config::netSelectedProtocol.get();

    TEST_INVARIANT;
}

MachGuiStartupData::~MachGuiStartupData()
{
    TEST_INVARIANT;
    saveGameSettings(multiplayerSession_.gameSettings());
    NETWORK_STREAM("MachGuiStartupData::~MachGuiStartupData " << static_cast<const void*>(this) << std::endl);
}

void MachGuiStartupData::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiStartupData& t)
{

    o << "MachGuiStartupData " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiStartupData " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

const std::string& MachGuiStartupData::playerName() const
{
    return multiplayerSession_.playerName();
}

void MachGuiStartupData::playerName(const std::string& playerName)
{
    multiplayerSession_.playerName(playerName);

    Config::netPlayerName.set(playerName);
}

void MachGuiStartupData::scenario(MachGuiDbScenario* pScenario)
{
    pScenario_ = pScenario;
    // Set the current scenario in the database
    MachGuiDatabase::instance().currentScenario(pScenario);
}

MachGuiDbScenario* MachGuiStartupData::scenario()
{
    return pScenario_;
}

std::optional<ConnectionType> MachGuiStartupData::connectionType() const
{
    using NetworkProtocol = NetNetwork::NetworkProtocol;
    if (const auto desired = MachLogNetwork::instance().desiredProtocol())
    {
        switch(desired.value())
        {
        case NetworkProtocol::UDP:
            return ConnectionType::LAN;
        default:
            return std::nullopt;
        }
    }
    return lastConnectionType_;
}

void MachGuiStartupData::setConnectionType(ConnectionType ct)
{
    MachLogGameSession::instance().end();

    bool success{};
    switch(ct)
    {
    case ConnectionType::LAN:
        success = MachLogNetwork::instance().setDesiredProtocol(NetNetwork::NetworkProtocol::UDP);
        break;
    }

    lastConnectionType_ = ct;
    Config::netSelectedProtocol.set(ct);

    ASSERT(success, "failed to set protocol");
}

void MachGuiStartupData::resolveLobbyScenario()
{
    ASSERT_INFO(gameSettings()->mapSizeId_);
    ASSERT_INFO(gameSettings()->terrainTypeId_);
    ASSERT_INFO(gameSettings()->scenarioId_);

    bool found = false;

    // Based on the ids that have just been passed across the network find out which
    // scenario these are linked to.
    for (MachGuiDatabase::TerrainSize loop = MachGuiDatabase::SMALL; loop <= MachGuiDatabase::LARGE && ! found;
         loop = static_cast<MachGuiDatabase::TerrainSize>(static_cast<uint>(loop) + 1))
    {
        // Find system...
        MachGuiDbSystem& system = MachGuiDatabase::instance().multiPlayerSystem(loop);

        if (system.menuStringId() == gameSettings()->mapSizeId_)
        {
            // Find planet...
            uint numPlanets = system.nPlanets();

            for (uint loop = 0; loop < numPlanets && ! found; ++loop)
            {
                MachGuiDbPlanet& planet = system.planet(loop);

                if (planet.menuStringId() == gameSettings()->terrainTypeId_)
                {
                    // Find scenario...
                    uint numScenarios = planet.nScenarios();

                    for (uint loop = 0; loop < numScenarios && ! found; ++loop)
                    {
                        MachGuiDbScenario& scenario = planet.scenario(loop);

                        if (scenario.menuStringId() == gameSettings()->scenarioId_)
                        {
                            this->scenario(&scenario);
                            found = true;
                        }
                    }
                }
            }
        }
    }

    ASSERT(found, "network passed settings that are not valid");
}

MachGui::MultiplayerSession& MachGuiStartupData::multiplayerSession()
{
    return multiplayerSession_;
}

void MachGuiStartupData::resetData()
{
    multiplayerSession_.resetLobby();
    MachGuiChatWindow::clearAllText();
}

const std::string& MachGuiStartupData::newGameName() const
{
    return newGameName_;
}

void MachGuiStartupData::newGameName(const std::string& gameName)
{
    newGameName_ = gameName;

    // Store new game name in registry so that it persists between different instances of the game
    SysRegistry::instance().setStringValue("Misc", "New Game Name", newGameName_);
}

const MachGuiStartupData::GameSettings* MachGuiStartupData::gameSettings() const
{
    return &multiplayerSession_.gameSettings();
}

void MachGuiStartupData::prepareLobbySettings()
{
    PRE(multiplayerSession_.isHost());

    MachGuiDbScenario& currScenario = *scenario();

    GameSettings settings = multiplayerSession_.gameSettings();
    settings.scenarioId_ = currScenario.menuStringId();
    settings.terrainTypeId_ = currScenario.planet().menuStringId();
    settings.mapSizeId_ = currScenario.planet().system().menuStringId();
    // every time we send this rerandomize the value - this will ensure that we get no repition on a restart
    // as we know at least one new updateGameSettings message will be sent. (In fact several will be).

    MexBasicRandom rng = MexBasicRandom::constructSeededFromTime();

    settings.randomStartsSeed_ = mexRandomInt(&rng, 0, 20000);

    multiplayerSession_.setGameSettings(settings);
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::resources(MachLog::ResourcesAvailable res)
{
    GameSettings settings = multiplayerSession_.gameSettings();
    settings.resources_ = res;
    multiplayerSession_.setGameSettings(settings);
}

MachLog::ResourcesAvailable MachGuiStartupData::resources() const
{
    return multiplayerSession_.gameSettings().resources_;
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::fogOfWar(bool fog)
{
    GameSettings settings = multiplayerSession_.gameSettings();
    settings.fogOfWar_ = fog;
    multiplayerSession_.setGameSettings(settings);
}

bool MachGuiStartupData::fogOfWar() const
{
    return multiplayerSession_.gameSettings().fogOfWar_;
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::superWeapons(bool enabled)
{
    GameSettings settings = multiplayerSession_.gameSettings();
    settings.superWeapons_ = enabled;
    multiplayerSession_.setGameSettings(settings);
}

bool MachGuiStartupData::superWeapons() const
{
    return multiplayerSession_.gameSettings().superWeapons_;
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::startingResources(MachLog::StartingResources startRes)
{
    GameSettings settings = multiplayerSession_.gameSettings();
    settings.startingResources_ = startRes;
    multiplayerSession_.setGameSettings(settings);
}

MachLog::StartingResources MachGuiStartupData::startingResources() const
{
    return multiplayerSession_.gameSettings().startingResources_;
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::startingPosition(MachLog::RandomStarts sp)
{
    GameSettings settings = multiplayerSession_.gameSettings();
    settings.startingPosition_ = sp;
    multiplayerSession_.setGameSettings(settings);
}

MachLog::RandomStarts MachGuiStartupData::startingPosition() const
{
    return multiplayerSession_.gameSettings().startingPosition_;
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::victoryCondition(VictoryCondition vc)
{
    GameSettings settings = multiplayerSession_.gameSettings();
    settings.victoryCondition_ = vc;
    multiplayerSession_.setGameSettings(settings);
}

MachGuiStartupData::VictoryCondition MachGuiStartupData::victoryCondition() const
{
    return multiplayerSession_.gameSettings().victoryCondition_;
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::numPlayers(int numPlayers)
{
    PRE(numPlayers >= 2 && numPlayers <= 4);

    GameSettings settings = multiplayerSession_.gameSettings();
    settings.numPlayers_ = numPlayers;
    multiplayerSession_.setGameSettings(settings);
}

int MachGuiStartupData::numPlayers() const
{
    return multiplayerSession_.gameSettings().numPlayers_;
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::techLevel(MachLog::TechnologyLevel tl)
{
    GameSettings settings = multiplayerSession_.gameSettings();
    settings.techLevel_ = tl;
    multiplayerSession_.setGameSettings(settings);
}

MachLog::TechnologyLevel MachGuiStartupData::techLevel() const
{
    return multiplayerSession_.gameSettings().techLevel_;
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::playerRace(MachPhys::Race race)
{
    playerRace_ = race;

    // Store value in registry so it is the same the next time Machines is run
    SysRegistry::instance().setIntegerValue("Game Settings\\Player Race", "Value", playerRace_);
}

MachPhys::Race MachGuiStartupData::playerRace() const
{
    return playerRace_;
}

int MachGuiStartupData::randomStartSeed() const
{
    return multiplayerSession_.gameSettings().randomStartsSeed_;
}

std::ostream& MachGui::operator<<(std::ostream& out, const MultiplayerSession::PlayerInfo& player)
{
    return out << "name " << player.playerName_
               << ", race " << player.race_
               << ", status " << +player.status_
               << ", ready " << player.ready_
               << ", host " << player.host_;
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::broadcastAlliances(bool newValue)
{
    GameSettings settings = multiplayerSession_.gameSettings();
    settings.broadcastAlliances_ = newValue;
    multiplayerSession_.setGameSettings(settings);
}

bool MachGuiStartupData::broadcastAlliances() const
{
    return multiplayerSession_.gameSettings().broadcastAlliances_;
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::disableFirstPerson(bool newValue)
{
    GameSettings settings = multiplayerSession_.gameSettings();
    settings.disableFirstPerson_ = newValue;
    multiplayerSession_.setGameSettings(settings);
}

bool MachGuiStartupData::disableFirstPerson() const
{
    return multiplayerSession_.gameSettings().disableFirstPerson_;
}

///////////////////////////////////////////////////////////////////////////////////////////////

/* End STRTDATA.CPP *************************************************/
