#pragma once

#include "machgui/Network/MultiplayerSession.hpp"

#include <iosfwd>
#include <string>

class MachGuiDbScenario;

namespace MachGui
{

class LobbySetup
{
public:
    LobbySetup();

    MultiplayerSession& multiplayerSession();

    const std::string& playerName() const;
    void playerName(const std::string& name);
    const std::string& newGameName() const;
    void newGameName(const std::string& name);
    void resetData();

    MachGuiDbScenario* scenario() const;
    void scenario(MachGuiDbScenario* scenario);
    void resolveLobbyScenario();
    void prepareLobbySettings();

private:
    MultiplayerSession multiplayerSession_;
    MachGuiDbScenario* pScenario_{};
    std::string newGameName_;
};

std::ostream& operator<<(std::ostream& out, const MultiplayerSession::PlayerInfo& player);
std::string lobbyPlayerDisplayName(const MultiplayerSession::PlayerInfo& player);

} // namespace MachGui
