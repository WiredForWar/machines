#include "machgui/Network/MultiplayerSession.hpp"

#include "base/Diag.hpp"
#include "base/compiler.hpp"
#include "machlog/Messaging/Network.hpp"

#include <algorithm>
#include <cstring>
#include <utility>

#if !defined(_MSC_VER)
#include <strings.h>
#endif

namespace MachGui
{
namespace
{

void setSlot(
    MultiplayerSession::PlayerInfo& player,
    MultiplayerSession::PlayerInfo::Status status,
    const std::string& name)
{
    using PlayerInfo = MultiplayerSession::PlayerInfo;
    if (status != PlayerInfo::HUMAN)
        player.hasMachinesCD_ = false;
    if (status != PlayerInfo::HUMAN && status != PlayerInfo::COMPUTER)
        player.race_ = MachPhys::NORACE;

    if (status != PlayerInfo::HUMAN || strcasecmp(player.playerName_, name.c_str()) != 0)
    {
        player.ready_ = false;
        const std::size_t length = std::min(name.size(), sizeof(player.playerName_) - 1);
        std::memcpy(player.playerName_, name.data(), length);
        player.playerName_[length] = '\0';
    }
    player.status_ = status;
}

bool isHumanNamed(const MultiplayerSession::PlayerInfo& player, const std::string& name)
{
    return player.status_ == MultiplayerSession::PlayerInfo::HUMAN
        && strcasecmp(player.playerName_, name.c_str()) == 0;
}

} // namespace

MultiplayerSession::MultiplayerSession(std::string playerName, int uniqueMachineNumber, GameSettings initialSettings)
    : playerName_(std::move(playerName))
    , uniqueMachineNumber_(uniqueMachineNumber)
    , gameSettings_(initialSettings)
{
}

void MultiplayerSession::setTransport(Transport transport)
{
    transport_ = std::move(transport);
}

void MultiplayerSession::setEvents(Events events)
{
    events_ = std::move(events);
}

std::shared_ptr<const MultiplayerSession::LobbyObserver> MultiplayerSession::observeLobby(LobbyObserver observer)
{
    auto subscription = std::make_shared<LobbyObserver>(std::move(observer));
    lobbyObserver_ = subscription;
    return subscription;
}

void MultiplayerSession::notifyLobby(LobbyChange change)
{
    if (const auto observer = lobbyObserver_.lock())
        (*observer)(change);
}

void MultiplayerSession::notifyLobbyNotice(LobbyNotice notice, const std::string& name)
{
    if (events_.lobbyNotice)
        events_.lobbyNotice(notice, name);
}

const std::string& MultiplayerSession::playerName() const
{
    return playerName_;
}

void MultiplayerSession::playerName(const std::string& playerName)
{
    playerName_ = playerName;
}

int MultiplayerSession::uniqueMachineNumber() const
{
    return uniqueMachineNumber_;
}

void MultiplayerSession::resetLobby()
{
    includedInGame_ = false;
    terminalMultiPlayerGameProblem_ = false;
}

const std::vector<std::string>& MultiplayerSession::availablePlayers() const
{
    return availablePlayers_;
}

const MultiplayerSession::Roster& MultiplayerSession::players() const
{
    return players_;
}

const MultiplayerSession::GameSettings& MultiplayerSession::gameSettings() const
{
    return gameSettings_;
}

void MultiplayerSession::setGameSettings(const GameSettings& settings)
{
    gameSettings_ = settings;
}

void MultiplayerSession::resetPlayers()
{
    players_ = {};
}

void MultiplayerSession::setPlayerCapacity(int count, bool initialiseOpenSlots)
{
    for (int slot = 0; slot < static_cast<int>(players_.size()); ++slot)
    {
        PlayerInfo& player = players_[slot];
        if (slot >= count)
            setSlot(player, PlayerInfo::UNAVAILABLE, {});
        else if (initialiseOpenSlots || player.status_ == PlayerInfo::UNAVAILABLE)
            setSlot(player, PlayerInfo::OPEN, {});
    }
}

void MultiplayerSession::selectSlot(std::size_t slot, PlayerInfo::Status status, const std::string& name)
{
    if (!isHost() || slot >= players_.size() || players_[slot].host_ || players_[slot].status_ == PlayerInfo::UNAVAILABLE)
        return;

    PlayerInfo& target = players_[slot];
    MachPhys::Race race = MachPhys::NORACE;
    if (status == PlayerInfo::HUMAN)
    {
        for (PlayerInfo& player : players_)
        {
            if (player.status_ == PlayerInfo::HUMAN && strcasecmp(player.playerName_, name.c_str()) == 0)
            {
                race = player.race_;
                setSlot(player, target.status_, target.playerName_);
                player.race_ = target.race_;
                break;
            }
        }
    }

    // A player may have left after the menu opened.
    if (status != PlayerInfo::HUMAN || std::ranges::find(availablePlayers_, name) != availablePlayers_.end())
    {
        setSlot(target, status, name);
        if (isRaceAvailable(race))
            target.race_ = race;
    }
    else
        setSlot(target, PlayerInfo::OPEN, {});

    sendUpdatePlayersMessage();
}

bool MultiplayerSession::removeLobbyPlayer(const std::string& name)
{
    if (isHost())
    {
        std::erase(availablePlayers_, name);
        for (PlayerInfo& player : players_)
            if (player.status_ == PlayerInfo::HUMAN && player.playerName_ == name)
                player = {};

        notifyLobby(LobbyChange::RebuildPlayers);
        sendUpdatePlayersMessage();
        return false;
    }

    return std::ranges::any_of(players_, [&name](const PlayerInfo& player) {
        return player.host_ && player.status_ == PlayerInfo::HUMAN && player.playerName_ == name;
    });
}

std::optional<MachPhys::Race> MultiplayerSession::disconnectPlayer(const std::string& name)
{
    for (PlayerInfo& player : players_)
    {
        if (player.status_ == PlayerInfo::HUMAN && player.playerName_ == name)
        {
            player.host_ = false;
            player.status_ = PlayerInfo::CONNECTION_LOST;
            return player.race_;
        }
    }
    return std::nullopt;
}

void MultiplayerSession::receivedUpdatePlayersMessage(const Roster& players)
{
    ASSERT(!host_, "host getting receivedUpdatePlayersMessage");
    players_ = players;
    notifyLobby(LobbyChange::Players);
}

void MultiplayerSession::receivedUpdateGameSettingsMessage(const GameSettings& settings)
{
    ASSERT(!host_, "host getting receivedUpdateGameSettingsMessage");
    gameSettings_ = settings;
    if (events_.settingsReceived)
        events_.settingsReceived();
    notifyLobby(LobbyChange::Settings);
}

void MultiplayerSession::sendUpdatePlayersMessage()
{
    ASSERT(isHost(), "Only the host can call sendUpdatePlayersMessage");
    notifyLobby(LobbyChange::Players);
    if (transport_.sendPlayers)
        transport_.sendPlayers();
}

void MultiplayerSession::sendUpdateGameSettingsMessage()
{
    ASSERT(isHost(), "Only the host can publish game settings");
    if (events_.prepareSettings)
        events_.prepareSettings();
    if (transport_.sendSettings)
        transport_.sendSettings();
}

void MultiplayerSession::receivedHostCancelMessage()
{
    ASSERT(!isHost(), "host shouldn't receive this message");
    terminalMultiPlayerGameProblem_ = true;
    notifyLobbyNotice(LobbyNotice::HostCancelled, getHostName());
    notifyLobby(LobbyChange::Players);
}

void MultiplayerSession::receivedStartMessage()
{
    if (events_.canReceiveStart && !events_.canReceiveStart())
        return;

    const bool accepted = updateIncludedInGame();
    if (!accepted)
    {
        terminalMultiPlayerGameProblem_ = true;
        notifyLobbyNotice(LobbyNotice::ExcludedFromStart);
    }
    if (events_.start)
        events_.start(accepted ? StartResult::Accepted : StartResult::Excluded);
}

void MultiplayerSession::receivedNameChangeMessage(const std::string& newPlayerName, int uniqueMachineNumber)
{
    if (uniqueMachineNumber == uniqueMachineNumber_)
    {
        const std::string previousName = playerName_;
        playerName(newPlayerName);
        if (events_.nameChanged)
            events_.nameChanged(newPlayerName, previousName);
    }
}

void MultiplayerSession::receivedLobbyChatMessage(const std::string& message)
{
    if (events_.lobbyChat)
        events_.lobbyChat(message);
}

void MultiplayerSession::receivedPlayerDefeat(const std::string& name)
{
    if (events_.playerDefeated)
        events_.playerDefeated(name);
}

void MultiplayerSession::receivedJoinMessage(const std::string& playerName, int uniqueMachineNumber)
{
    NETWORK_STREAM("MultiplayerSession::receivedJoinMessage " << playerName << std::endl);
    NETWORK_INDENT(2);
    if (host_)
    {
        const std::string hostName = getHostName();
        const auto nameInUse = [this, &hostName](const std::string& candidate) {
            return strcasecmp(hostName.c_str(), candidate.c_str()) == 0
                || std::ranges::any_of(availablePlayers_, [&candidate](const std::string& existing) {
                    return strcasecmp(existing.c_str(), candidate.c_str()) == 0;
                });
        };
        std::string newPlayerName = playerName.substr(0, MAX_PLAYERNAME_LEN);
        for (std::size_t suffixNumber = 2; nameInUse(newPlayerName); ++suffixNumber)
        {
            const std::string suffix = std::to_string(suffixNumber);
            newPlayerName = playerName.substr(0, MAX_PLAYERNAME_LEN - suffix.size()) + suffix;
        }

        availablePlayers_.push_back(newPlayerName);
        if (newPlayerName != playerName && transport_.sendNameChange)
            transport_.sendNameChange(newPlayerName, uniqueMachineNumber);

        int nextSlot = getNextAvailablePlayerSlot();
        NETWORK_STREAM("getNextAvailablePlayerSlot returned " << nextSlot << std::endl);

        if (nextSlot >= 0)
        {
            setSlot(players_[nextSlot], PlayerInfo::HUMAN, newPlayerName);
            players_[nextSlot].race_ = getNextAvailableRace();
            NETWORK_STREAM("sendUpdatePlayersMessage\n");
            sendUpdatePlayersMessage();
        }

        notifyLobbyNotice(LobbyNotice::PlayerJoined, newPlayerName);

        // Send out this message so that the new player knows what scenario etc is
        // being used.
        NETWORK_STREAM("sendUpdateGameSettingsMessage\n");
        sendUpdateGameSettingsMessage();
    }
    NETWORK_INDENT(-2);
    NETWORK_STREAM("MultiplayerSession::receivedJoinMessage DONE " << playerName << std::endl);
}

void MultiplayerSession::hostGame(bool host)
{
    host_ = host;

    if (host_)
    {
        // Clean down available players list
        availablePlayers_.clear();

        int nextSlot = getNextAvailablePlayerSlot();

        ASSERT(nextSlot >= 0, "Trying to host game but the players list is full already!!")

        setSlot(players_[nextSlot], PlayerInfo::HUMAN, playerName_);
        players_[nextSlot].race_ = getNextAvailableRace();
        players_[nextSlot].host_ = true;

        terminalMultiPlayerGameProblem_ = false;
        notifyLobbyNotice(LobbyNotice::WaitingForPlayers);
    }
}

void MultiplayerSession::receivedRaceChangeRequest(const std::string& playerName, std::size_t playerIndex, MachPhys::Race race)
{
    if (!isHost() || playerIndex >= players_.size() || !isRaceAvailable(race))
        return;

    PlayerInfo& player = players_[playerIndex];
    if (player.status_ == PlayerInfo::HUMAN && playerName == player.playerName_)
    {
        player.race_ = race;
        sendUpdatePlayersMessage();
    }
}

void MultiplayerSession::receivedClientCancelMessage(const std::string& playerName)
{
    if (!isHost())
        return;

    const auto cancelled = std::ranges::find_if(players_, [&playerName](const PlayerInfo& player) {
        return isHumanNamed(player, playerName);
    });
    if (cancelled != players_.end())
    {
        const auto waiting = std::ranges::find_if(availablePlayers_, [this](const std::string& name) {
            return std::ranges::none_of(players_, [&name](const PlayerInfo& player) {
                return isHumanNamed(player, name);
            });
        });

        if (waiting != availablePlayers_.end())
            setSlot(*cancelled, PlayerInfo::HUMAN, *waiting);
        else
            setSlot(*cancelled, PlayerInfo::OPEN, {});
    }

    const auto available = std::ranges::find(availablePlayers_, playerName);
    if (available != availablePlayers_.end())
        availablePlayers_.erase(available);

    notifyLobbyNotice(LobbyNotice::PlayerLeft, playerName);
    sendUpdatePlayersMessage();
}

void MultiplayerSession::receivedInGameChatMessage(const std::string& message, MachPhys::Race intendedRace)
{
    const bool intendedForLocalPlayer = intendedRace == MachPhys::N_RACES
        || std::ranges::any_of(players_, [this, intendedRace](const PlayerInfo& player) {
            return player.race_ == intendedRace && player.status_ == PlayerInfo::HUMAN
                && player.playerName_ == playerName_;
        });
    if (intendedForLocalPlayer && events_.gameChat)
        events_.gameChat(message);
}

std::string MultiplayerSession::getHostName() const
{
    const auto host = std::ranges::find_if(players_, &PlayerInfo::host_);
    return host == players_.end() ? std::string{} : host->playerName_;
}

void MultiplayerSession::receivedImReadyMessage(const std::string& playerName, bool ready)
{
    if (!isHost())
        return;

    for (PlayerInfo& player : players_)
        if (isHumanNamed(player, playerName))
            player.ready_ = ready;

    sendUpdatePlayersMessage();
}

int MultiplayerSession::getNextAvailablePlayerSlot() const
{
    const auto open = std::ranges::find(players_, PlayerInfo::OPEN, &PlayerInfo::status_);
    if (open != players_.end())
        return static_cast<int>(open - players_.begin());

    // Replace a computer with a human player when there are no open slots.
    const auto computer = std::ranges::find(players_, PlayerInfo::COMPUTER, &PlayerInfo::status_);
    return computer == players_.end() ? -1 : static_cast<int>(computer - players_.begin());
}

MachPhys::Race MultiplayerSession::getNextAvailableRace() const
{
    for (MachPhys::Race race : MachPhys::AllRaces)
    {
        if (isRaceAvailable(race)) // Found an available race
            return race;
    }

    return MachPhys::NORACE; // No free race colours
}

bool MultiplayerSession::isRaceAvailable(MachPhys::Race race) const
{
    return race == MachPhys::NORACE || std::ranges::find(players_, race, &PlayerInfo::race_) == players_.end();
}

bool MultiplayerSession::isHost() const
{
    return host_;
}

bool MultiplayerSession::isReady(const std::string& playerName) const
{
    const auto player = std::ranges::find_if(players_, [&playerName](const PlayerInfo& slot) {
        return isHumanNamed(slot, playerName);
    });
    return player != players_.end() && player->ready_;
}

bool MultiplayerSession::canStartMultiPlayerGame() const
{
    if (!isHost() || terminalMultiPlayerGameProblem_)
        return false;

    int humanPlayers = 0;
    for (const PlayerInfo& player : players_)
    {
        if (player.status_ != PlayerInfo::HUMAN)
            continue;

        if (!isHumanNamed(player, playerName_) && !player.ready_)
            return false;

        ++humanPlayers;
    }

    return humanPlayers >= 2;
}

bool MultiplayerSession::updateIncludedInGame()
{
    includedInGame_ = !playerName_.empty() && std::ranges::any_of(players_, [this](const PlayerInfo& player) {
        return isHumanNamed(player, playerName_);
    });
    return includedInGame_;
}

bool MultiplayerSession::includedInGame() const
{
    return includedInGame_;
}

bool MultiplayerSession::terminalMultiPlayerGameProblem() const
{
    return terminalMultiPlayerGameProblem_;
}

void MultiplayerSession::initMachLogNetwork()
{
    for (PlayerInfo& player : players_)
        if (player.race_ == MachPhys::NORACE)
            player.race_ = getNextAvailableRace();

    MachLogNetwork& network = MachLogNetwork::instance();
    for (const PlayerInfo& player : players_)
        if (player.status_ != PlayerInfo::HUMAN)
            network.ready(player.race_, true);

    for (const PlayerInfo& player : players_)
        if (isHumanNamed(player, playerName_))
            network.localRace(player.race_);
}

} // namespace MachGui
