#pragma once

#include "machgui/Network/MultiplayerSession.hpp"
#include "machgui/internal/strings.hpp"

#include "gui/ResourceString.hpp"

#include <algorithm>
#include <array>
#include <string>
#include <utility>

namespace MachGui::Menu
{

inline constexpr auto OnOff = std::to_array<std::pair<bool, Gui::StringId>>({
    { true, IDS_MENU_ON },
    { false, IDS_MENU_OFF },
});

inline constexpr auto Resources = std::to_array<std::pair<MachLog::ResourcesAvailable, Gui::StringId>>({
    { MachLog::RES_HIGH, IDS_MENU_HIGH },
    { MachLog::RES_MEDIUM, IDS_MENU_MEDIUM },
    { MachLog::RES_LOW, IDS_MENU_LOW },
});

inline constexpr auto StartingResources = std::to_array<std::pair<MachLog::StartingResources, Gui::StringId>>({
    { MachLog::STARTING_RESOURCES_DEFAULT, IDS_MENU_DEFAULT },
    { MachLog::STARTING_RESOURCES_RES_LOW, IDS_MENU_RESOURCESLEVEL1 },
    { MachLog::STARTING_RESOURCES_MEDIUM, IDS_MENU_RESOURCESLEVEL2 },
    { MachLog::STARTING_RESOURCES_HIGH, IDS_MENU_RESOURCESLEVEL3 },
    { MachLog::STARTING_RESOURCES_VERY_HIGH, IDS_MENU_RESOURCESLEVEL4 },
    { MachLog::STARTING_RESOURCES_SUPER_HIGH, IDS_MENU_RESOURCESLEVEL5 },
});

inline constexpr auto StartPositions = std::to_array<std::pair<MachLog::RandomStarts, Gui::StringId>>({
    { MachLog::FIXED_START_LOCATIONS, IDS_MENU_STARTFIXED },
    { MachLog::RANDOM_START_LOCATIONS, IDS_MENU_STARTRANDOM },
});

inline constexpr auto Victory = std::to_array<std::pair<MultiplayerSession::VictoryCondition, Gui::StringId>>({
    { MultiplayerSession::VC_DEFAULT, IDS_MENU_DEFAULT },
    { MultiplayerSession::VC_TOTALANNIHILATION, IDS_MENU_VICTORYTANNIHILATION },
    { MultiplayerSession::VC_DESTROYPOD, IDS_MENU_VICTORYDESTROYPOD },
    { MultiplayerSession::VC_TIMED5, IDS_MENU_VICTORYTIMED5 },
    { MultiplayerSession::VC_TIMED10, IDS_MENU_VICTORYTIMED10 },
    { MultiplayerSession::VC_TIMED15, IDS_MENU_VICTORYTIMED15 },
    { MultiplayerSession::VC_TIMED30, IDS_MENU_VICTORYTIMED30 },
    { MultiplayerSession::VC_TIMED45, IDS_MENU_VICTORYTIMED45 },
    { MultiplayerSession::VC_TIMED60, IDS_MENU_VICTORYTIMED60 },
    { MultiplayerSession::VC_TIMED90, IDS_MENU_VICTORYTIMED90 },
    { MultiplayerSession::VC_TIMED120, IDS_MENU_VICTORYTIMED120 },
    { MultiplayerSession::VC_TIMED180, IDS_MENU_VICTORYTIMED180 },
});

inline constexpr auto TechLevel = std::to_array<std::pair<MachLog::TechnologyLevel, Gui::StringId>>({
    { MachLog::TECH_LEVEL_DEFAULT, IDS_MENU_DEFAULT },
    { MachLog::TECH_LEVEL_LOW, IDS_MENU_TECHLEVELLOW },
    { MachLog::TECH_LEVEL_MEDIUM, IDS_MENU_TECHLEVELMED },
    { MachLog::TECH_LEVEL_HIGH, IDS_MENU_TECHLEVELHIGH },
});

inline constexpr auto PlayerColours = std::to_array<std::pair<MachPhys::Race, Gui::StringId>>({
    { MachPhys::RED, IDS_MENU_PLAYERCOLOURRED },
    { MachPhys::GREEN, IDS_MENU_PLAYERCOLOURGREEN },
    { MachPhys::BLUE, IDS_MENU_PLAYERCOLOURBLUE },
    { MachPhys::YELLOW, IDS_MENU_PLAYERCOLOURYELLOW },
});

template<typename T, std::size_t N>
std::string settingText(T value, const std::array<std::pair<T, Gui::StringId>, N>& choices)
{
    const auto choice = std::ranges::find(choices, value, &std::pair<T, Gui::StringId>::first);
    return choice != choices.end() ? GuiResourceString(choice->second).asString() : std::string{};
}

} // namespace MachGui::Menu
