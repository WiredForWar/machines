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
    // Get default for menu transitions (on/off)
    transitionFlicsOn_ = SysRegistry::instance().queryIntegerValue("Options\\transitions", "on", true);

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

bool MachGuiStartupData::transitionFlicsOn() const
{
    return transitionFlicsOn_;
}

void MachGuiStartupData::transitionFlicsOn(bool flicOn)
{
    transitionFlicsOn_ = flicOn;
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

void MachGuiStartupData::resources(const std::string& str)
{
    GuiResourceString highStr(IDS_MENU_HIGH);
    GuiResourceString mediumStr(IDS_MENU_MEDIUM);
    GuiResourceString lowStr(IDS_MENU_LOW);

    if (strcasecmp(highStr.asString().c_str(), str.c_str()) == 0)
    {
        resources(MachLog::RES_HIGH);
    }
    else if (strcasecmp(mediumStr.asString().c_str(), str.c_str()) == 0)
    {
        resources(MachLog::RES_MEDIUM);
    }
    else if (strcasecmp(lowStr.asString().c_str(), str.c_str()) == 0)
    {
        resources(MachLog::RES_LOW);
    }
    else
    {
        ASSERT_INFO(str);
        ASSERT(false, "MachGuiStartupData::resources passed invalid string");
    }
}

MachLog::ResourcesAvailable MachGuiStartupData::resources() const
{
    return multiplayerSession_.gameSettings().resources_;
}

std::string MachGuiStartupData::resourcesStr() const
{
    GuiResourceString highStr(IDS_MENU_HIGH);
    GuiResourceString mediumStr(IDS_MENU_MEDIUM);
    GuiResourceString lowStr(IDS_MENU_LOW);

    switch (resources())
    {
        case MachLog::RES_HIGH:
            return highStr.asString();
        case MachLog::RES_MEDIUM:
            return mediumStr.asString();
        case MachLog::RES_LOW:
            return lowStr.asString();
            DEFAULT_ASSERT_BAD_CASE(resources());
    }

    return "bad";
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::fogOfWar(bool fog)
{
    GameSettings settings = multiplayerSession_.gameSettings();
    settings.fogOfWar_ = fog;
    multiplayerSession_.setGameSettings(settings);
}

void MachGuiStartupData::fogOfWar(const std::string& str)
{
    GuiResourceString onStr(IDS_MENU_ON);
    GuiResourceString offStr(IDS_MENU_OFF);

    if (strcasecmp(onStr.asString().c_str(), str.c_str()) == 0)
    {
        fogOfWar(true);
    }
    else if (strcasecmp(offStr.asString().c_str(), str.c_str()) == 0)
    {
        fogOfWar(false);
    }
    else
    {
        ASSERT_INFO(str);
        ASSERT(false, "MachGuiStartupData::fogOfWar passed invalid string");
    }
}

bool MachGuiStartupData::fogOfWar() const
{
    return multiplayerSession_.gameSettings().fogOfWar_;
}

std::string MachGuiStartupData::fogOfWarStr() const
{
    GuiResourceString onStr(IDS_MENU_ON);
    GuiResourceString offStr(IDS_MENU_OFF);

    if (fogOfWar())
    {
        return onStr.asString();
    }

    return offStr.asString();
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::superWeapons(bool enabled)
{
    GameSettings settings = multiplayerSession_.gameSettings();
    settings.superWeapons_ = enabled;
    multiplayerSession_.setGameSettings(settings);
}

void MachGuiStartupData::superWeapons(const std::string& str)
{
    GuiResourceString onStr(IDS_MENU_ON);
    GuiResourceString offStr(IDS_MENU_OFF);

    if (strcasecmp(onStr.asString().c_str(), str.c_str()) == 0)
    {
        superWeapons(true);
    }
    else if (strcasecmp(offStr.asString().c_str(), str.c_str()) == 0)
    {
        superWeapons(false);
    }
    else
    {
        ASSERT_INFO(str);
        ASSERT(false, "MachGuiStartupData::superWeapons passed invalid string");
    }
}

bool MachGuiStartupData::superWeapons() const
{
    return multiplayerSession_.gameSettings().superWeapons_;
}

std::string MachGuiStartupData::superWeaponsStr() const
{
    GuiResourceString onStr(IDS_MENU_ON);
    GuiResourceString offStr(IDS_MENU_OFF);

    if (superWeapons())
    {
        return onStr.asString();
    }

    return offStr.asString();
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::startingResources(MachLog::StartingResources startRes)
{
    GameSettings settings = multiplayerSession_.gameSettings();
    settings.startingResources_ = startRes;
    multiplayerSession_.setGameSettings(settings);
}

void MachGuiStartupData::startingResources(const std::string& str)
{
    GuiResourceString defaultStr(IDS_MENU_DEFAULT);
    GuiResourceString level1Str(IDS_MENU_RESOURCESLEVEL1);
    GuiResourceString level2Str(IDS_MENU_RESOURCESLEVEL2);
    GuiResourceString level3Str(IDS_MENU_RESOURCESLEVEL3);
    GuiResourceString level4Str(IDS_MENU_RESOURCESLEVEL4);
    GuiResourceString level5Str(IDS_MENU_RESOURCESLEVEL5);

    if (strcasecmp(defaultStr.asString().c_str(), str.c_str()) == 0)
    {
        startingResources(MachLog::STARTING_RESOURCES_DEFAULT);
    }
    else if (strcasecmp(level1Str.asString().c_str(), str.c_str()) == 0)
    {
        startingResources(MachLog::STARTING_RESOURCES_RES_LOW);
    }
    else if (strcasecmp(level2Str.asString().c_str(), str.c_str()) == 0)
    {
        startingResources(MachLog::STARTING_RESOURCES_MEDIUM);
    }
    else if (strcasecmp(level3Str.asString().c_str(), str.c_str()) == 0)
    {
        startingResources(MachLog::STARTING_RESOURCES_HIGH);
    }
    else if (strcasecmp(level4Str.asString().c_str(), str.c_str()) == 0)
    {
        startingResources(MachLog::STARTING_RESOURCES_VERY_HIGH);
    }
    else if (strcasecmp(level5Str.asString().c_str(), str.c_str()) == 0)
    {
        startingResources(MachLog::STARTING_RESOURCES_SUPER_HIGH);
    }
    else
    {
        ASSERT_INFO(str);
        ASSERT(false, "MachGuiStartupData::startingResources passed invalid string");
    }
}

MachLog::StartingResources MachGuiStartupData::startingResources() const
{
    return multiplayerSession_.gameSettings().startingResources_;
}

std::string MachGuiStartupData::startingResourcesStr() const
{
    switch (startingResources())
    {
        case MachLog::STARTING_RESOURCES_DEFAULT:
            {
                GuiResourceString resStr(IDS_MENU_DEFAULT);
                return resStr.asString();
            }
        case MachLog::STARTING_RESOURCES_RES_LOW:
            {
                GuiResourceString resStr(IDS_MENU_RESOURCESLEVEL1);
                return resStr.asString();
            }
        case MachLog::STARTING_RESOURCES_MEDIUM:
            {
                GuiResourceString resStr(IDS_MENU_RESOURCESLEVEL2);
                return resStr.asString();
            }
        case MachLog::STARTING_RESOURCES_HIGH:
            {
                GuiResourceString resStr(IDS_MENU_RESOURCESLEVEL3);
                return resStr.asString();
            }
        case MachLog::STARTING_RESOURCES_VERY_HIGH:
            {
                GuiResourceString resStr(IDS_MENU_RESOURCESLEVEL4);
                return resStr.asString();
            }
        case MachLog::STARTING_RESOURCES_SUPER_HIGH:
            {
                GuiResourceString resStr(IDS_MENU_RESOURCESLEVEL5);
                return resStr.asString();
            }
            DEFAULT_ASSERT_BAD_CASE(startingResources());
    }

    return "bad";
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::startingPosition(MachLog::RandomStarts sp)
{
    GameSettings settings = multiplayerSession_.gameSettings();
    settings.startingPosition_ = sp;
    multiplayerSession_.setGameSettings(settings);
}

void MachGuiStartupData::startingPosition(const std::string& str)
{
    GuiResourceString fixedStr(IDS_MENU_STARTFIXED);
    GuiResourceString randomStr(IDS_MENU_STARTRANDOM);

    if (strcasecmp(fixedStr.asString().c_str(), str.c_str()) == 0)
    {
        startingPosition(MachLog::FIXED_START_LOCATIONS);
    }
    else if (strcasecmp(randomStr.asString().c_str(), str.c_str()) == 0)
    {
        startingPosition(MachLog::RANDOM_START_LOCATIONS);
    }
    else
    {
        ASSERT_INFO(str);
        ASSERT(false, "MachGuiStartupData::startingPosition passed invalid string");
    }
}

MachLog::RandomStarts MachGuiStartupData::startingPosition() const
{
    return multiplayerSession_.gameSettings().startingPosition_;
}

std::string MachGuiStartupData::startingPositionStr() const
{
    switch (startingPosition())
    {
        case MachLog::FIXED_START_LOCATIONS:
            {
                GuiResourceString resStr(IDS_MENU_STARTFIXED);
                return resStr.asString();
            }
        case MachLog::RANDOM_START_LOCATIONS:
            {
                GuiResourceString resStr(IDS_MENU_STARTRANDOM);
                return resStr.asString();
            }
            DEFAULT_ASSERT_BAD_CASE(startingPosition());
    }

    return "bad";
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::victoryCondition(VictoryCondition vc)
{
    GameSettings settings = multiplayerSession_.gameSettings();
    settings.victoryCondition_ = vc;
    multiplayerSession_.setGameSettings(settings);
}

void MachGuiStartupData::victoryCondition(const std::string& str)
{
    GuiResourceString defaultStr(IDS_MENU_DEFAULT);
    GuiResourceString taStr(IDS_MENU_VICTORYTANNIHILATION);
    GuiResourceString podStr(IDS_MENU_VICTORYDESTROYPOD);
    GuiResourceString timed5Str(IDS_MENU_VICTORYTIMED5);
    GuiResourceString timed10Str(IDS_MENU_VICTORYTIMED10);
    GuiResourceString timed15Str(IDS_MENU_VICTORYTIMED15);
    GuiResourceString timed30Str(IDS_MENU_VICTORYTIMED30);
    GuiResourceString timed45Str(IDS_MENU_VICTORYTIMED45);
    GuiResourceString timed60Str(IDS_MENU_VICTORYTIMED60);
    GuiResourceString timed90Str(IDS_MENU_VICTORYTIMED90);
    GuiResourceString timed120Str(IDS_MENU_VICTORYTIMED120);
    GuiResourceString timed180Str(IDS_MENU_VICTORYTIMED180);

    if (strcasecmp(defaultStr.asString().c_str(), str.c_str()) == 0)
    {
        victoryCondition(VC_DEFAULT);
    }
    else if (strcasecmp(taStr.asString().c_str(), str.c_str()) == 0)
    {
        victoryCondition(VC_TOTALANNIHILATION);
    }
    else if (strcasecmp(podStr.asString().c_str(), str.c_str()) == 0)
    {
        victoryCondition(VC_DESTROYPOD);
    }
    else if (strcasecmp(timed5Str.asString().c_str(), str.c_str()) == 0)
    {
        victoryCondition(VC_TIMED5);
    }
    else if (strcasecmp(timed10Str.asString().c_str(), str.c_str()) == 0)
    {
        victoryCondition(VC_TIMED10);
    }
    else if (strcasecmp(timed15Str.asString().c_str(), str.c_str()) == 0)
    {
        victoryCondition(VC_TIMED15);
    }
    else if (strcasecmp(timed30Str.asString().c_str(), str.c_str()) == 0)
    {
        victoryCondition(VC_TIMED30);
    }
    else if (strcasecmp(timed45Str.asString().c_str(), str.c_str()) == 0)
    {
        victoryCondition(VC_TIMED45);
    }
    else if (strcasecmp(timed60Str.asString().c_str(), str.c_str()) == 0)
    {
        victoryCondition(VC_TIMED60);
    }
    else if (strcasecmp(timed90Str.asString().c_str(), str.c_str()) == 0)
    {
        victoryCondition(VC_TIMED90);
    }
    else if (strcasecmp(timed120Str.asString().c_str(), str.c_str()) == 0)
    {
        victoryCondition(VC_TIMED120);
    }
    else if (strcasecmp(timed180Str.asString().c_str(), str.c_str()) == 0)
    {
        victoryCondition(VC_TIMED180);
    }
    else
    {
        ASSERT_INFO(str);
        ASSERT(false, "MachGuiStartupData::victoryCondition passed invalid string");
    }
}

MachGuiStartupData::VictoryCondition MachGuiStartupData::victoryCondition() const
{
    return multiplayerSession_.gameSettings().victoryCondition_;
}

std::string MachGuiStartupData::victoryConditionStr() const
{
    switch (victoryCondition())
    {
        case VC_DEFAULT:
            {
                GuiResourceString resStr(IDS_MENU_DEFAULT);
                return resStr.asString();
            }
        case VC_TOTALANNIHILATION:
            {
                GuiResourceString resStr(IDS_MENU_VICTORYTANNIHILATION);
                return resStr.asString();
            }
        case VC_DESTROYPOD:
            {
                GuiResourceString resStr(IDS_MENU_VICTORYDESTROYPOD);
                return resStr.asString();
            }
        case VC_TIMED5:
            {
                GuiResourceString resStr(IDS_MENU_VICTORYTIMED5);
                return resStr.asString();
            }
        case VC_TIMED10:
            {
                GuiResourceString resStr(IDS_MENU_VICTORYTIMED10);
                return resStr.asString();
            }
        case VC_TIMED15:
            {
                GuiResourceString resStr(IDS_MENU_VICTORYTIMED15);
                return resStr.asString();
            }
        case VC_TIMED30:
            {
                GuiResourceString resStr(IDS_MENU_VICTORYTIMED30);
                return resStr.asString();
            }
        case VC_TIMED45:
            {
                GuiResourceString resStr(IDS_MENU_VICTORYTIMED45);
                return resStr.asString();
            }
        case VC_TIMED60:
            {
                GuiResourceString resStr(IDS_MENU_VICTORYTIMED60);
                return resStr.asString();
            }
        case VC_TIMED90:
            {
                GuiResourceString resStr(IDS_MENU_VICTORYTIMED90);
                return resStr.asString();
            }
        case VC_TIMED120:
            {
                GuiResourceString resStr(IDS_MENU_VICTORYTIMED120);
                return resStr.asString();
            }
        case VC_TIMED180:
            {
                GuiResourceString resStr(IDS_MENU_VICTORYTIMED180);
                return resStr.asString();
            }
            DEFAULT_ASSERT_BAD_CASE(victoryCondition());
    }

    return "bad";
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::numPlayers(int numPlayers)
{
    PRE(numPlayers >= 2 && numPlayers <= 4);

    GameSettings settings = multiplayerSession_.gameSettings();
    settings.numPlayers_ = numPlayers;
    multiplayerSession_.setGameSettings(settings);
}

void MachGuiStartupData::numPlayers(const std::string& str)
{
    GuiResourceString two(IDS_MENU_NUMPLAYERS2);
    GuiResourceString three(IDS_MENU_NUMPLAYERS3);
    GuiResourceString four(IDS_MENU_NUMPLAYERS4);

    if (strcasecmp(two.asString().c_str(), str.c_str()) == 0)
    {
        numPlayers(2);
    }
    else if (strcasecmp(three.asString().c_str(), str.c_str()) == 0)
    {
        numPlayers(3);
    }
    else if (strcasecmp(four.asString().c_str(), str.c_str()) == 0)
    {
        numPlayers(4);
    }
    else
    {
        ASSERT_INFO(str);
        ASSERT(false, "MachGuiStartupData::numPlayers passed invalid string");
    }
}

int MachGuiStartupData::numPlayers() const
{
    return multiplayerSession_.gameSettings().numPlayers_;
}

std::string MachGuiStartupData::numPlayersStr() const
{
    switch (numPlayers())
    {
        case 2:
            {
                GuiResourceString resStr(IDS_MENU_NUMPLAYERS2);
                return resStr.asString();
            }
        case 3:
            {
                GuiResourceString resStr(IDS_MENU_NUMPLAYERS3);
                return resStr.asString();
            }
        case 4:
            {
                GuiResourceString resStr(IDS_MENU_NUMPLAYERS4);
                return resStr.asString();
            }
            DEFAULT_ASSERT_BAD_CASE(numPlayers());
    }

    return "bad";
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::techLevel(MachLog::TechnologyLevel tl)
{
    GameSettings settings = multiplayerSession_.gameSettings();
    settings.techLevel_ = tl;
    multiplayerSession_.setGameSettings(settings);
}

void MachGuiStartupData::techLevel(const std::string& str)
{
    GuiResourceString defaultStr(IDS_MENU_DEFAULT);
    GuiResourceString lowStr(IDS_MENU_TECHLEVELLOW);
    GuiResourceString mediumStr(IDS_MENU_TECHLEVELMED);
    GuiResourceString highStr(IDS_MENU_TECHLEVELHIGH);

    if (strcasecmp(defaultStr.asString().c_str(), str.c_str()) == 0)
    {
        techLevel(MachLog::TECH_LEVEL_DEFAULT);
    }
    else if (strcasecmp(lowStr.asString().c_str(), str.c_str()) == 0)
    {
        techLevel(MachLog::TECH_LEVEL_LOW);
    }
    else if (strcasecmp(mediumStr.asString().c_str(), str.c_str()) == 0)
    {
        techLevel(MachLog::TECH_LEVEL_MEDIUM);
    }
    else if (strcasecmp(highStr.asString().c_str(), str.c_str()) == 0)
    {
        techLevel(MachLog::TECH_LEVEL_HIGH);
    }
    else
    {
        ASSERT_INFO(str);
        ASSERT(false, "MachGuiStartupData::techLevel passed invalid string");
    }
}

MachLog::TechnologyLevel MachGuiStartupData::techLevel() const
{
    return multiplayerSession_.gameSettings().techLevel_;
}

std::string MachGuiStartupData::techLevelStr() const
{
    switch (techLevel())
    {
        case MachLog::TECH_LEVEL_DEFAULT:
            {
                GuiResourceString resStr(IDS_MENU_DEFAULT);
                return resStr.asString();
            }
        case MachLog::TECH_LEVEL_LOW:
            {
                GuiResourceString resStr(IDS_MENU_TECHLEVELLOW);
                return resStr.asString();
            }
        case MachLog::TECH_LEVEL_MEDIUM:
            {
                GuiResourceString resStr(IDS_MENU_TECHLEVELMED);
                return resStr.asString();
            }
        case MachLog::TECH_LEVEL_HIGH:
            {
                GuiResourceString resStr(IDS_MENU_TECHLEVELHIGH);
                return resStr.asString();
            }
            DEFAULT_ASSERT_BAD_CASE(techLevel());
    }

    return "bad";
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::playerRace(MachPhys::Race race)
{
    playerRace_ = race;

    // Store value in registry so it is the same the next time Machines is run
    SysRegistry::instance().setIntegerValue("Game Settings\\Player Race", "Value", playerRace_);
}

void MachGuiStartupData::playerRace(const std::string& str)
{
    for (MachPhys::Race race : MachPhys::AllRaces)
    {
        if (strcasecmp(GuiResourceString(raceStringId(race)).asString().c_str(), str.c_str()) == 0)
        {
            playerRace(race);
            return;
        }
    }

    ASSERT_INFO(str);
    ASSERT(false, "MachGuiStartupData::playerRace passed invalid string");
}

MachPhys::Race MachGuiStartupData::playerRace() const
{
    return playerRace_;
}

std::string MachGuiStartupData::playerRaceStr() const
{
    return GuiResourceString(raceStringId(playerRace())).asString();
}

// static
uint MachGuiStartupData::raceStringId(MachPhys::Race race)
{
    PRE(race < MachPhys::N_RACES);

    static const uint stringIds[MachPhys::N_RACES] = {
        IDS_MENU_PLAYERCOLOURRED,
        IDS_MENU_PLAYERCOLOURBLUE,
        IDS_MENU_PLAYERCOLOURGREEN,
        IDS_MENU_PLAYERCOLOURYELLOW,
    };

    return stringIds[race];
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

void MachGuiStartupData::broadcastAlliances(const std::string& str)
{
    GuiResourceString onStr(IDS_MENU_ON);
    GuiResourceString offStr(IDS_MENU_OFF);

    if (strcasecmp(onStr.asString().c_str(), str.c_str()) == 0)
    {
        broadcastAlliances(true);
    }
    else if (strcasecmp(offStr.asString().c_str(), str.c_str()) == 0)
    {
        broadcastAlliances(false);
    }
    else
    {
        ASSERT_INFO(str);
        ASSERT(false, "MachGuiStartupData::broadcastAlliances passed invalid string");
    }
}

bool MachGuiStartupData::broadcastAlliances() const
{
    return multiplayerSession_.gameSettings().broadcastAlliances_;
}

std::string MachGuiStartupData::broadcastAlliancesStr() const
{
    GuiResourceString onStr(IDS_MENU_ON);
    GuiResourceString offStr(IDS_MENU_OFF);

    if (broadcastAlliances())
    {
        return onStr.asString();
    }

    return offStr.asString();
}

///////////////////////////////////////////////////////////////////////////////////////////////

void MachGuiStartupData::disableFirstPerson(bool newValue)
{
    GameSettings settings = multiplayerSession_.gameSettings();
    settings.disableFirstPerson_ = newValue;
    multiplayerSession_.setGameSettings(settings);
}

void MachGuiStartupData::disableFirstPerson(const std::string& str)
{
    GuiResourceString onStr(IDS_MENU_ON);
    GuiResourceString offStr(IDS_MENU_OFF);

    if (strcasecmp(onStr.asString().c_str(), str.c_str()) == 0)
    {
        disableFirstPerson(true);
    }
    else if (strcasecmp(offStr.asString().c_str(), str.c_str()) == 0)
    {
        disableFirstPerson(false);
    }
    else
    {
        ASSERT_INFO(str);
        ASSERT(false, "MachGuiStartupData::disableFirstPerson passed invalid string");
    }
}

bool MachGuiStartupData::disableFirstPerson() const
{
    return multiplayerSession_.gameSettings().disableFirstPerson_;
}

std::string MachGuiStartupData::disableFirstPersonStr() const
{
    GuiResourceString onStr(IDS_MENU_ON);
    GuiResourceString offStr(IDS_MENU_OFF);

    if (disableFirstPerson())
    {
        return onStr.asString();
    }

    return offStr.asString();
}

///////////////////////////////////////////////////////////////////////////////////////////////

/* End STRTDATA.CPP *************************************************/
