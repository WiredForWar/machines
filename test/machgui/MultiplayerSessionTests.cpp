#include "machgui/Network/MultiplayerSession.hpp"

#include <gtest/gtest.h>

using MachGui::MultiplayerSession;

TEST(MultiplayerSessionTests, HostPublishesRosterAndWaitsForGuestReadiness)
{
    MultiplayerSession session("Host", 1, {});
    session.hostGame(true);
    int rosterUpdates = 0;
    int settingsUpdates = 0;
    session.setTransport({
        .sendPlayers = [&] { ++rosterUpdates; },
        .sendSettings = [&] { ++settingsUpdates; },
    });

    session.receivedJoinMessage("Guest", 2);

    EXPECT_EQ(rosterUpdates, 1);
    EXPECT_EQ(settingsUpdates, 1);
    EXPECT_STREQ(session.players()[1].playerName_, "Guest");
    EXPECT_NE(session.players()[0].race_, session.players()[1].race_);
    EXPECT_FALSE(session.canStartMultiPlayerGame());

    session.receivedImReadyMessage("Guest", true);
    EXPECT_TRUE(session.canStartMultiPlayerGame());

    session.receivedClientCancelMessage("Guest");
    EXPECT_FALSE(session.canStartMultiPlayerGame());
    EXPECT_EQ(session.players()[1].status_, MultiplayerSession::PlayerInfo::OPEN);
    EXPECT_EQ(rosterUpdates, 3);
}

TEST(MultiplayerSessionTests, LobbyObserverExpiresWhileSessionKeepsReceivingUpdates)
{
    MultiplayerSession session("Guest", 2, {});
    int notifications = 0;
    auto observer = session.observeLobby([&](MultiplayerSession::LobbyChange change) {
        EXPECT_EQ(change, MultiplayerSession::LobbyChange::Settings);
        EXPECT_EQ(session.gameSettings().numPlayers_, 3);
        ++notifications;
    });

    MultiplayerSession::GameSettings settings{};
    settings.numPlayers_ = 3;
    session.receivedUpdateGameSettingsMessage(settings);
    observer.reset();

    settings.numPlayers_ = 4;
    session.receivedUpdateGameSettingsMessage(settings);
    EXPECT_EQ(session.gameSettings().numPlayers_, 4);
    EXPECT_EQ(notifications, 1);
}

TEST(MultiplayerSessionTests, DuplicateMaximumLengthNameFitsInTheRoster)
{
    const std::string name(MAX_PLAYERNAME_LEN, 'a');
    MultiplayerSession session(name, 1, {});
    session.hostGame(true);
    std::string assignedName;
    session.setTransport({
        .sendNameChange = [&](const std::string& replacement, int machineNumber) {
            EXPECT_EQ(machineNumber, 2);
            assignedName = replacement;
        },
    });

    session.receivedJoinMessage(name, 2);

    ASSERT_EQ(assignedName.size(), name.size());
    EXPECT_NE(assignedName, name);
    EXPECT_EQ(session.availablePlayers().front(), assignedName);
    EXPECT_STREQ(session.players()[1].playerName_, assignedName.c_str());
}

TEST(MultiplayerSessionTests, DisconnectedGuestCanRejoinWithTheSameName)
{
    MultiplayerSession session("Host", 1, {});
    session.hostGame(true);
    session.receivedJoinMessage("Guest", 2);
    session.removeLobbyPlayer("Guest");

    EXPECT_TRUE(session.availablePlayers().empty());
    EXPECT_EQ(session.players()[1].status_, MultiplayerSession::PlayerInfo::OPEN);

    session.receivedJoinMessage("Guest", 2);

    ASSERT_EQ(session.availablePlayers().size(), 1);
    EXPECT_EQ(session.availablePlayers().front(), "Guest");
    EXPECT_STREQ(session.players()[1].playerName_, "Guest");
}
