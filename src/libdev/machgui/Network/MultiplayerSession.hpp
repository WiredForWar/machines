#pragma once

#include "machgui/Network/MessageLimits.hpp"

#include "machlog/World/MachLog.hpp"
#include "machphys/machphys.hpp"

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace MachGui
{

class MultiplayerSession
{
public:
    enum VictoryCondition : uint8
    {
        VC_DEFAULT,
        VC_TOTALANNIHILATION,
        VC_DESTROYPOD,
        VC_TIMED5,
        VC_TIMED10,
        VC_TIMED15,
        VC_TIMED30,
        VC_TIMED45,
        VC_TIMED60,
        VC_TIMED90,
        VC_TIMED120,
        VC_TIMED180
    };

    struct PlayerInfo
    {
        enum Status : uint8
        {
            COMPUTER,
            OPEN,
            CLOSED,
            HUMAN,
            UNAVAILABLE,
            CONNECTION_LOST
        };

        char playerName_[MAX_PLAYERNAME_LEN + 1]{};
        MachPhys::Race race_{MachPhys::NORACE};
        Status status_{OPEN};
        bool ready_{};
        bool host_{};
        bool hasMachinesCD_{};
    };

    struct GameSettings
    {
        uint mapSizeId_;
        uint terrainTypeId_;
        uint scenarioId_;
        MachLog::ResourcesAvailable resources_;
        bool fogOfWar_;
        MachLog::StartingResources startingResources_;
        MachLog::RandomStarts startingPosition_;
        VictoryCondition victoryCondition_;
        int numPlayers_;
        MachPhys::Race playerRace_;
        MachLog::TechnologyLevel techLevel_;
        uint32_t randomStartsSeed_;
        bool broadcastAlliances_;
        bool disableFirstPerson_;
        bool superWeapons_{};
    };

    using Roster = std::array<PlayerInfo, 4>;

    enum class LobbyChange { Players, RebuildPlayers, Settings };
    enum class LobbyNotice { WaitingForPlayers, PlayerJoined, PlayerLeft, HostCancelled, ExcludedFromStart };
    enum class StartResult { Accepted, Excluded };

    struct Events
    {
        std::function<void(LobbyNotice, const std::string&)> lobbyNotice{};
        std::function<void(StartResult)> start{};
        std::function<void(const std::string&, const std::string&)> nameChanged{};
        std::function<void()> settingsReceived{};
        std::function<void()> prepareSettings{};
        std::function<bool()> canReceiveStart{};
        std::function<void(const std::string&)> lobbyChat{};
        std::function<void(const std::string&)> gameChat{};
        std::function<void(const std::string&)> playerDefeated{};
    };

    struct Transport
    {
        std::function<void()> sendPlayers{};
        std::function<void()> sendSettings{};
        std::function<void(const std::string&, int)> sendNameChange{};
    };

    using LobbyObserver = std::function<void(LobbyChange)>;

    MultiplayerSession(std::string playerName, int uniqueMachineNumber, GameSettings initialSettings);
    MultiplayerSession(const MultiplayerSession&) = delete;
    MultiplayerSession& operator=(const MultiplayerSession&) = delete;

    void setTransport(Transport transport);
    void setEvents(Events events);
    // The active lobby view keeps this subscription alive for its lifetime.
    std::shared_ptr<const LobbyObserver> observeLobby(LobbyObserver observer);

    const std::string& playerName() const;
    void playerName(const std::string& playerName);
    int uniqueMachineNumber() const;
    void resetLobby();
    void hostGame(bool host);
    bool isHost() const;
    std::string getHostName() const;
    const std::vector<std::string>& availablePlayers() const;
    const Roster& players() const;
    const GameSettings& gameSettings() const;
    void setGameSettings(const GameSettings& settings);
    void resetPlayers();
    void setPlayerCapacity(int count, bool initialiseOpenSlots);
    void selectSlot(std::size_t slot, PlayerInfo::Status status, const std::string& name);
    bool removeLobbyPlayer(const std::string& name);
    std::optional<MachPhys::Race> disconnectPlayer(const std::string& name);

    bool isRaceAvailable(MachPhys::Race race) const;
    bool isReady(const std::string& playerName) const;
    bool canStartMultiPlayerGame() const;
    bool includedInGame() const;
    bool updateIncludedInGame();
    bool terminalMultiPlayerGameProblem() const;
    void initMachLogNetwork();

    void receivedJoinMessage(const std::string& playerName, int uniqueMachineNumber);
    void receivedUpdatePlayersMessage(const Roster& players);
    void receivedUpdateGameSettingsMessage(const GameSettings& settings);
    void receivedRaceChangeRequest(const std::string& playerName, std::size_t playerIndex, MachPhys::Race race);
    void receivedImReadyMessage(const std::string& playerName, bool ready);
    void receivedHostCancelMessage();
    void receivedClientCancelMessage(const std::string& playerName);
    void receivedStartMessage();
    void receivedNameChangeMessage(const std::string& newPlayerName, int uniqueMachineNumber);
    void receivedLobbyChatMessage(const std::string& message);
    void receivedInGameChatMessage(const std::string& message, MachPhys::Race intendedRace);
    void receivedPlayerDefeat(const std::string& playerName);
    void sendUpdatePlayersMessage();
    void sendUpdateGameSettingsMessage();

private:
    void notifyLobby(LobbyChange change);
    void notifyLobbyNotice(LobbyNotice notice, const std::string& name = {});
    int getNextAvailablePlayerSlot() const;
    MachPhys::Race getNextAvailableRace() const;

    std::string playerName_;
    int uniqueMachineNumber_;
    GameSettings gameSettings_;
    bool host_{};
    bool includedInGame_{};
    bool terminalMultiPlayerGameProblem_{};
    std::vector<std::string> availablePlayers_{};
    Roster players_{};
    Transport transport_{};
    Events events_{};
    std::weak_ptr<const LobbyObserver> lobbyObserver_{};
};

} // namespace MachGui
