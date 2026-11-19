#include "machgui/Network/LobbyConnection.hpp"

#include "machgui/Network/ConnectionType.hpp"
#include "machgui/Network/NetworkVariables.hpp"

#include "machlog/GameSession.hpp"
#include "machlog/Messaging/Network.hpp"
#include "network/Network.hpp"

std::optional<ConnectionType> MachGui::lobbyConnectionType()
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
    return Config::netSelectedProtocol.get();
}

void MachGui::setLobbyConnectionType(ConnectionType ct)
{
    MachLogGameSession::instance().end();

    bool success{};
    switch(ct)
    {
    case ConnectionType::LAN:
        success = MachLogNetwork::instance().setDesiredProtocol(NetNetwork::NetworkProtocol::UDP);
        break;
    }

    Config::netSelectedProtocol.set(ct);

    ASSERT(success, "failed to set protocol");
}
