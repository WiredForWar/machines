/*
 * S T R T D A T A . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiStartupData

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_STRTDATA_HPP
#define _MACHGUI_STRTDATA_HPP

#include "base/base.hpp"
#include "machgui/Network/MultiplayerSession.hpp"
#include "machphys/machphys.hpp"
#include "machgui/Network/ConnectionType.hpp"
#include "machlog/World/MachLog.hpp"
#include "network/Network.hpp"

#include <optional>

class StartupInfo;
class MachGuiDbScenario;

#define MAX_GAMENAME_LEN 30
#define MAX_SCENARIONAME_LEN 20
#define MAX_PLANETNAME_LEN 20
#define MAX_SAVEGAMENAME_LEN 25

class MachGuiStartupData
// Canonical form revoked
{
public:
    using VictoryCondition = MachGui::MultiplayerSession::VictoryCondition;
    using enum VictoryCondition;
    using GameSettings = MachGui::MultiplayerSession::GameSettings;
    using PlayerInfo = MachGui::MultiplayerSession::PlayerInfo;
    enum InitialiseConnection : uint8
    {
        INITIALISE_CONNECTION,
        DO_NOT_INITIALISE_CONNECTION
    };

    MachGuiStartupData();
    ~MachGuiStartupData();

    void CLASS_INVARIANT;

    // Name of player using this computer in multiplayer game
    const std::string& playerName() const;
    void playerName(const std::string&);

    // Set/Get the scenario that will be played.
    MachGuiDbScenario* scenario();
    void scenario(MachGuiDbScenario*);

    std::optional<ConnectionType> connectionType() const;
    void setConnectionType(ConnectionType connectionType);

    void resetData();

    // Name of new game if one is created
    const std::string& newGameName() const;
    void newGameName(const std::string& gameName);

    MachGui::MultiplayerSession& multiplayerSession();
    void resolveLobbyScenario();
    void prepareLobbySettings();

    const GameSettings* gameSettings() const;

    // Get/set number of resources ( high, normal, low ).
    void resources(MachLog::ResourcesAvailable);
    MachLog::ResourcesAvailable resources() const;

    // Get/set number of starting resources.
    void startingResources(MachLog::StartingResources);
    MachLog::StartingResources startingResources() const;

    // Get/set broadcast alliances on/off for multi player games.
    void broadcastAlliances(bool);
    bool broadcastAlliances() const;

    // Get/set 1st person on/off for multi player games.
    void disableFirstPerson(bool);
    bool disableFirstPerson() const;

    // Get/set fogOfWar on/off for skirmish and multi player games.
    void fogOfWar(bool);
    bool fogOfWar() const;

    // Get/set whether the ion cannon and the nuclear missile exist at all in a
    // skirmish or multi player game. With them off, neither can be researched,
    // built or placed by a scenario.
    void superWeapons(bool);
    bool superWeapons() const;

    // Get/set starting position ( fixed/random ).
    void startingPosition(MachLog::RandomStarts);
    MachLog::RandomStarts startingPosition() const;

    // Get/set victory condition for a multiplayer/skirmish game.
    void victoryCondition(VictoryCondition);
    VictoryCondition victoryCondition() const;

    // Get/set number of players for a multiplayer/skirmish game.
    void numPlayers(int);
    // PRE( numPlayers >= 2 and numPlayers <= 4 );
    int numPlayers() const;

    // Get/set tech level for a multiplayer/skirmish game.
    void techLevel(MachLog::TechnologyLevel);
    MachLog::TechnologyLevel techLevel() const;

    // Get/set player race for a skirmish game.
    void playerRace(MachPhys::Race);
    MachPhys::Race playerRace() const;

    // get the random starts seed such that all nodes on the network are looking at the same thing.
    int randomStartSeed() const;

private:
    friend std::ostream& operator<<(std::ostream& o, const MachGuiStartupData& t);

    MachGuiStartupData(const MachGuiStartupData&) = delete;
    MachGuiStartupData& operator=(const MachGuiStartupData&) = delete;

    MachGuiDbScenario* pScenario_;
    MachGui::MultiplayerSession multiplayerSession_;
    std::string newGameName_;
    MachPhys::Race playerRace_;
    std::optional<ConnectionType> lastConnectionType_;
};

namespace MachGui
{

std::ostream& operator<<(std::ostream& out, const MultiplayerSession::PlayerInfo& player);
std::string lobbyPlayerDisplayName(const MultiplayerSession::PlayerInfo& player);

} // namespace MachGui

#endif

/* End STRTDATA.HPP *************************************************/
