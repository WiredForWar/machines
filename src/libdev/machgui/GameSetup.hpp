#pragma once

#include "machlog/World/MachLog.hpp"

class MachGuiDbScenario;

namespace MachGui
{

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

struct GameRules
{
    MachLog::ResourcesAvailable resources_{MachLog::RES_HIGH};
    bool fogOfWar_{true};
    MachLog::StartingResources startingResources_{MachLog::STARTING_RESOURCES_DEFAULT};
    MachLog::RandomStarts startingPosition_{MachLog::RANDOM_START_LOCATIONS};
    VictoryCondition victoryCondition_{VC_DEFAULT};
    MachLog::TechnologyLevel techLevel_{MachLog::TECH_LEVEL_DEFAULT};
    bool superWeapons_{true};
};

struct CampaignLaunch
{
    MachGuiDbScenario* scenario{};
};

struct SkirmishLaunch
{
    MachGuiDbScenario* scenario{};
    GameRules rules{};
    int numPlayers{4};
    MachPhys::Race playerRace{MachPhys::RED};
};

struct MultiplayerSettings : GameRules
{
    uint mapSizeId_{};
    uint terrainTypeId_{};
    uint scenarioId_{};
    int numPlayers_{4};
    MachPhys::Race playerRace_{MachPhys::RED};
    uint32_t randomStartsSeed_{};
    bool broadcastAlliances_{};
    bool disableFirstPerson_{};
};

struct MultiplayerLaunch
{
    MachGuiDbScenario* scenario{};
    MultiplayerSettings settings{};
};

} // namespace MachGui
