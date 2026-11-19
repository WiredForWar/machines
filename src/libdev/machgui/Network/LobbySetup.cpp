/*
 * S T R T D A T A . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/Network/LobbySetup.hpp"

#include "machgui/GameSetupPreferences.hpp"

#include "base/Diag.hpp"
#include "system/Registry.hpp"
#include "machgui/gui.hpp"
#include "machgui/ChatWindow.hpp"
#include "machgui/db/Database.hpp"
#include "machgui/db/DbSystem.hpp"
#include "machgui/db/DbPlanet.hpp"
#include "machgui/db/DbScenario.hpp"
#include "machgui/Network/NetworkVariables.hpp"
#include "mathex/Random.hpp"

#include <limits>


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

int makeMachineNumber()
{
    MexBasicRandom rng = MexBasicRandom::constructSeededFromTime();
    return mexRandomInt(&rng, std::numeric_limits<int>::min(), std::numeric_limits<int>::max());
}

} // namespace


MachGui::LobbySetup::LobbySetup()
    : multiplayerSession_(Config::netPlayerName.get(), makeMachineNumber(), loadMultiplayerDefaults())
    , newGameName_(SysRegistry::instance().queryStringValue("Misc", "New Game Name"))
{
}

const std::string& MachGui::LobbySetup::playerName() const
{
    return multiplayerSession_.playerName();
}

void MachGui::LobbySetup::playerName(const std::string& playerName)
{
    multiplayerSession_.playerName(playerName);

    Config::netPlayerName.set(playerName);
}

void MachGui::LobbySetup::scenario(MachGuiDbScenario* pScenario)
{
    pScenario_ = pScenario;
}

MachGuiDbScenario* MachGui::LobbySetup::scenario() const
{
    return pScenario_;
}

void MachGui::LobbySetup::resolveLobbyScenario()
{
    const MultiplayerSettings& settings = multiplayerSession_.gameSettings();
    ASSERT_INFO(settings.mapSizeId_);
    ASSERT_INFO(settings.terrainTypeId_);
    ASSERT_INFO(settings.scenarioId_);

    bool found = false;

    // Based on the ids that have just been passed across the network find out which
    // scenario these are linked to.
    for (MachGuiDatabase::TerrainSize loop = MachGuiDatabase::SMALL; loop <= MachGuiDatabase::LARGE && ! found;
         loop = static_cast<MachGuiDatabase::TerrainSize>(static_cast<uint>(loop) + 1))
    {
        // Find system...
        MachGuiDbSystem& system = MachGuiDatabase::instance().multiPlayerSystem(loop);

        if (system.menuStringId() == settings.mapSizeId_)
        {
            // Find planet...
            uint numPlanets = system.nPlanets();

            for (uint loop = 0; loop < numPlanets && ! found; ++loop)
            {
                MachGuiDbPlanet& planet = system.planet(loop);

                if (planet.menuStringId() == settings.terrainTypeId_)
                {
                    // Find scenario...
                    uint numScenarios = planet.nScenarios();

                    for (uint loop = 0; loop < numScenarios && ! found; ++loop)
                    {
                        MachGuiDbScenario& scenario = planet.scenario(loop);

                        if (scenario.menuStringId() == settings.scenarioId_)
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

MachGui::MultiplayerSession& MachGui::LobbySetup::multiplayerSession()
{
    return multiplayerSession_;
}

void MachGui::LobbySetup::resetData()
{
    multiplayerSession_.resetLobby();
    MachGuiChatWindow::clearAllText();
}

const std::string& MachGui::LobbySetup::newGameName() const
{
    return newGameName_;
}

void MachGui::LobbySetup::newGameName(const std::string& gameName)
{
    newGameName_ = gameName;

    // Store new game name in registry so that it persists between different instances of the game
    SysRegistry::instance().setStringValue("Misc", "New Game Name", newGameName_);
}

void MachGui::LobbySetup::prepareLobbySettings()
{
    PRE(multiplayerSession_.isHost());

    MachGuiDbScenario& currScenario = *scenario();

    MultiplayerSettings settings = multiplayerSession_.gameSettings();
    settings.scenarioId_ = currScenario.menuStringId();
    settings.terrainTypeId_ = currScenario.planet().menuStringId();
    settings.mapSizeId_ = currScenario.planet().system().menuStringId();
    // every time we send this rerandomize the value - this will ensure that we get no repition on a restart
    // as we know at least one new updateGameSettings message will be sent. (In fact several will be).

    MexBasicRandom rng = MexBasicRandom::constructSeededFromTime();

    settings.randomStartsSeed_ = mexRandomInt(&rng, 0, 20000);

    multiplayerSession_.setGameSettings(settings);
}


std::ostream& MachGui::operator<<(std::ostream& out, const MultiplayerSession::PlayerInfo& player)
{
    return out << "name " << player.playerName_
               << ", race " << player.race_
               << ", status " << +player.status_
               << ", ready " << player.ready_
               << ", host " << player.host_;
}
