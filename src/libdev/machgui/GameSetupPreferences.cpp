#include "machgui/GameSetupPreferences.hpp"

#include "system/Registry.hpp"

#include <string>
#include <string_view>

namespace MachGui
{
namespace
{

constexpr std::string_view skirmishKey = "Game Settings";
constexpr std::string_view multiplayerKey = "Multiplayer Game Settings";

std::string settingKey(std::string_view prefix, std::string_view name)
{
    return std::string(prefix) + "\\" + std::string(name);
}

template<typename T>
T read(std::string_view prefix, std::string_view name, T fallback)
{
    return static_cast<T>(SysRegistry::instance().queryIntegerValue(settingKey(prefix, name), "Value", fallback));
}

bool read(std::string_view prefix, std::string_view name, bool fallback)
{
    return SysRegistry::instance().queryBooleanValue(settingKey(prefix, name), "Value", fallback);
}

template<typename T>
void write(std::string_view prefix, std::string_view name, T value)
{
    SysRegistry::instance().setIntegerValue(settingKey(prefix, name), "Value", static_cast<int>(value));
}

GameRules loadRules(std::string_view key, const GameRules& defaults)
{
    return {
        .resources_ = read(key, "Resources", defaults.resources_),
        .fogOfWar_ = read(key, "Fog Of War", defaults.fogOfWar_),
        .startingResources_ = read(key, "Starting Resources", defaults.startingResources_),
        .startingPosition_ = read(key, "Starting Positions", defaults.startingPosition_),
        .victoryCondition_ = read(key, "Victory Condition", defaults.victoryCondition_),
        .techLevel_ = read(key, "Tech Level", defaults.techLevel_),
        .superWeapons_ = read(key, "Super Weapons", defaults.superWeapons_),
    };
}

void saveRules(std::string_view key, const GameRules& rules)
{
    write(key, "Resources", rules.resources_);
    write(key, "Fog Of War", rules.fogOfWar_);
    write(key, "Starting Resources", rules.startingResources_);
    write(key, "Starting Positions", rules.startingPosition_);
    write(key, "Victory Condition", rules.victoryCondition_);
    write(key, "Tech Level", rules.techLevel_);
    write(key, "Super Weapons", rules.superWeapons_);
}

} // namespace

SkirmishLaunch loadSkirmishDefaults()
{
    SkirmishLaunch setup{};
    setup.rules = loadRules(skirmishKey, {});
    setup.playerRace = MachPhys::toRace(read<int>(skirmishKey, "Player Race", MachPhys::RED)).value_or(MachPhys::RED);
    return setup;
}

void saveSkirmishDefaults(const SkirmishLaunch& setup)
{
    saveRules(skirmishKey, setup.rules);
    write(skirmishKey, "Player Race", setup.playerRace);
}

MultiplayerSettings loadMultiplayerDefaults()
{
    const GameRules rules = loadRules(multiplayerKey, loadRules(skirmishKey, {}));
    MultiplayerSettings settings{rules};
    settings.broadcastAlliances_ =
        read(multiplayerKey, "Broadcast Alliances", read(skirmishKey, "Broadcast Alliances", false));
    settings.disableFirstPerson_ =
        read(multiplayerKey, "Disable First Person", read(skirmishKey, "Disable First Person", false));
    return settings;
}

void saveMultiplayerDefaults(const MultiplayerSettings& settings)
{
    saveRules(multiplayerKey, settings);
    write(multiplayerKey, "Broadcast Alliances", settings.broadcastAlliances_);
    write(multiplayerKey, "Disable First Person", settings.disableFirstPerson_);
}

} // namespace MachGui
