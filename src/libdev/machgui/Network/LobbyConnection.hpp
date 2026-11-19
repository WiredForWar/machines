#pragma once

#include <optional>

enum class ConnectionType;

namespace MachGui
{

std::optional<ConnectionType> lobbyConnectionType();
void setLobbyConnectionType(ConnectionType type);

} // namespace MachGui
